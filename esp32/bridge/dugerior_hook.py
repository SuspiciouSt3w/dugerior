#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""A reminder so that agents do not forget to save. Claude Code, Codex and Antigravity use the same file.

  dugerior_hook.py hook claude|codex|agy   called by the agent program, JSON on standard input
  dugerior_hook.py save NOTE               short lines from standard input to the board; queued when the board is away
  dugerior_hook.py flush                   send what is queued
  dugerior_hook.py status                  queue and last events
  dugerior_hook.py settings claude|codex|agy   print the settings to add by hand, changes nothing

The hook decides nothing. When a session shows a decision, a measurement or a reaction and nothing was saved, it asks the
agent once. The agent judges whether it is worth a note. The board builds, checks and scores the note. A broken hook stays silent.
Settings: DUGERIOR_HOOK=0 turns it off, DUGERIOR_HOOK_SKIP is a pattern of folders where it never speaks,
DUGERIOR_HOOK_DATA is its own folder (default ~/.cache/dugerior-hook)."""
import signal
import fcntl
import hashlib
import json
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.realpath(__file__))
ME = os.path.join(HERE, os.path.basename(__file__))
DATA = os.environ.get("DUGERIOR_HOOK_DATA") or os.path.expanduser("~/.cache/dugerior-hook")
QUEUE, SESSIONS, LOG = (os.path.join(DATA, x) for x in ("queue", "sessions", "log.txt"))
PAUSE = 600         # least seconds between two reminders on weak signs
READ = 2_000_000    # most transcript bytes read at once

# English and Turkish. A miss costs one reminder, a false hit costs one short sentence.
STRONG = re.compile(r"\b(karar(ım|ımız)? |vazgeç|bundan sonra|artık .{0,40}(olsun|yap|kullan)|tercihim|beğen(dim|medim)|"
                    r"işe yara(dı|madı)|başarı(lı|sız)|çok uzun sürdü|çok hızlı|böyle kalsın|istemiyorum|hatırla|not al|"
                    r"(let's|we will) go with|from now on|i (like|hate|prefer)|(it|that) (worked|failed)|remember (this|that))", re.I)
MEASURED = re.compile(r"\d+([.,]\d+)? ?(%|sn\b|saniye|seconds?\b|minutes?\b|dakika|ms\b|mb\b|kb\b|bytes?\b|bayt|fps|dbm?\b|derece|/ ?\d+)|%\d+|"
                      r"\b(ölç(tüm|üldü)|deneme.{0,20}(geçti|kaldı)|sebebi bulundu|kök neden|measured|root cause|\d+ passed|\d+ failed)", re.I)
WRITER = re.compile(r"(memory_(save|write|append|replace|record|feedback|card)|hafiza_(kaydet|yaz|ekle|degistir))$")
WRITER_CMD = re.compile(r"((dugerior_board|synap_kopru)\.py['\"]?\s+(save|kaydet|yaz|ekle|degistir)\b|dugerior_hook\.py['\"]?\s+save\b)")
MARK = "nothing was saved to memory"
ASK = """This work may hold a decision, a measurement or a reaction of the user, and %s.
If nothing lasting came up, save nothing, do not mention this, and finish with one short sentence.
Otherwise save it now with memory_save, or: python3 '%s' save NOTE <<'EOF'  (lines)  EOF
Reuse the note of the same subject. Lines: s summary, r result, v key=number, l = other-note, t worked|failed|fast|slow (only the user's own reaction).
Never invent numbers, never write passwords or keys. Then tell the user in one sentence what you saved."""
KEEP = ("In the summary, open a heading 'To save': keep every decision, measured number and explicit user reaction "
        "(in the user's own words) that is not in memory yet. No passwords or keys.")


def folders():
    for d in (DATA, QUEUE, SESSIONS):
        os.makedirs(d, mode=0o700, exist_ok=True)


def write(path, text):
    tmp = f"{path}.{os.getpid()}.new"
    with os.fdopen(os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "w", encoding="utf-8") as f:
        f.write(text)
    os.replace(tmp, path)


def log(event):
    """Records only what happened, never what was said."""
    try:
        old = open(LOG, encoding="utf-8").read().splitlines()[-199:]
    except OSError:
        old = []
    try:
        folders()
        write(LOG, "\n".join(old + [time.strftime("%Y-%m-%d %H:%M:%S ") + event]) + "\n")
    except OSError:
        pass


# ---------- reading the transcript ----------
def texts(x):
    if isinstance(x, str):
        return x
    if isinstance(x, list):
        return "\n".join(texts(i.get("text", "")) if isinstance(i, dict) else texts(i) for i in x)
    return ""


def events(o):
    """One transcript line of any of the three programs as (user|ai, text), (tool, name, input, id) or (result, id, failed)."""
    if not isinstance(o, dict) or o.get("isSidechain") or o.get("isMeta"):
        return
    p = o["payload"] if o.get("type") == "response_item" and isinstance(o.get("payload"), dict) else None
    if p:  # Codex
        t = p.get("type")
        if t == "message" and p.get("role") in ("user", "assistant"):
            yield ("user" if p["role"] == "user" else "ai", texts(p.get("content")))
        elif t in ("function_call", "custom_tool_call", "local_shell_call"):
            yield ("tool", str(p.get("name") or t), str(p.get("arguments") or p.get("input") or p.get("action") or ""), p.get("call_id"))
        elif t in ("function_call_output", "custom_tool_call_output"):
            yield ("result", p.get("call_id"), bool(re.search(r"(exit code|exited with code):? [1-9]|\"isError\": ?true", texts(p.get("output")), re.I)))
    elif o.get("source") in ("USER_EXPLICIT", "MODEL"):  # Antigravity
        yield ("user" if o["source"] == "USER_EXPLICIT" else "ai", texts(o.get("content")) if o.get("type") != "GENERIC" else "")
        for c in o.get("tool_calls") or []:
            yield ("tool", str(c.get("name")), json.dumps(c.get("args"), ensure_ascii=False), None)
    elif o.get("type") in ("user", "assistant") and isinstance(o.get("message"), dict):  # Claude Code
        inner, who = o["message"].get("content"), "user" if o["type"] == "user" else "ai"
        if isinstance(inner, str):
            yield (who, inner)
        for b in inner if isinstance(inner, list) else []:
            if b.get("type") == "text":
                yield (who, b.get("text") or "")
            elif b.get("type") == "tool_use":
                yield ("tool", str(b.get("name")), json.dumps(b.get("input"), ensure_ascii=False), b.get("id"))
            elif b.get("type") == "tool_result":
                yield ("result", b.get("tool_use_id"), bool(b.get("is_error")))


def reset(d):
    d.update(strong=0, measured=0, tools=0, squeezed=0)


def scan(path, d):
    """Read on from the last position and count signs. A successful save clears them."""
    size, at = os.path.getsize(path), d.get("at", 0)
    if at > size:
        at = 0
    at = max(at, size - READ)
    with open(path, "rb") as f:
        f.seek(at)
        raw = f.read(READ)
    end = raw.rfind(b"\n") + 1
    d["at"], waiting = at + end, d.setdefault("waiting", [])
    for line in raw[:end].splitlines():
        try:
            o = json.loads(line)
        except ValueError:
            continue
        for e in events(o):
            if e[0] == "user":
                d["saved"]=False
                # Text from hooks, the system or pasted documents is not the user's own word.
                m = re.sub(r"<([\w-]+)[^>]*>[\s\S]*?</\1>", " ", e[1])[:6000]
                if m.lstrip()[:1] != "<" and MARK not in m and STRONG.search(m):
                    d["strong"] = d.get("strong", 0) + 1
            elif e[0] == "ai":
                d["measured"] = d.get("measured", 0) + bool(MEASURED.search(e[1]))
            elif e[0] == "tool":
                if not d.get("saved") and re.search(r"\.claude/projects/[^/]+/memory/", e[2]) and re.search("Write|Edit|Bash",e[1]):
                    d["strong"]=1
                if WRITER.search(e[1]) or WRITER_CMD.search(e[2]):
                    if e[3]:
                        waiting.append(e[3])
                    else:
                        reset(d)
                        d["saved"]=True
                else:
                    d["tools"] = d.get("tools", 0) + 1
            elif e[1] in waiting:
                waiting.remove(e[1])
                if not e[2]:
                    reset(d)
                    d["saved"]=True
    del waiting[:-20]


def needed(d):
    s, m, t = d.get("strong", 0), d.get("measured", 0), d.get("tools", 0)
    if s or (d.get("squeezed") and (m or t >= 3)):
        return "strong"
    if (m and not d.get("saved")) or t >= 25:
        return "weak"


# ---------- board ----------
def board():
    sys.path.insert(0, HERE)
    import dugerior_board as b
    b.SURE = b.limit("WRITE")
    return b


def twice_matters(lines):
    """Summary, values and links can be sent again safely. A reaction or added text cannot."""
    return bool(re.search(r"^(t |b\s*$)", lines, re.M))


def history(b, note):
    try:
        return b.yolla("gecmis " + note)
    except b.Ulasilamadi:
        raise
    except b.Hata as e:  # no such note yet
        return str(e)


def send(b, note, lines, before=None):
    """Returns the board's reply. before: history of the note when an earlier try may have gone through."""
    if before is not None and history(b, note) != before:
        return "already saved"
    return b.yolla("kaydet " + note, lines)


def save(note):
    if not re.fullmatch(r"\w[\w/-]{0,79}", note):
        raise SystemExit("Note name: letters, digits and dashes, such as project-subject")
    lines = sys.stdin.read().replace("\r\n", "\n")
    b, before = board(), None
    try:
        if twice_matters(lines) and not getattr(b.yolla,"durable",False):
            before = history(b, note)
        reply=send(b,note,lines)
        print(reply)
        log(("queued " if "queued" in reply.lower() else "saved ") + note)
    except b.Ulasilamadi as e:
        if hidden(lines):  # the board would refuse it, so it must not rest on disk either
            raise SystemExit("Looks like a password or key. Nothing was kept.")
        try:
            folders()
            write(os.path.join(QUEUE, f"{time.time_ns()}.json"), json.dumps({"note": note, "lines": lines, "before": before if e.belirsiz else None}, ensure_ascii=False))
        except OSError:
            raise SystemExit("Save unconfirmed. Nothing queued. Check history." if e.belirsiz else "Board and queue unavailable. Nothing saved.")
        log("queued " + note)
        print("The board is away. The note is queued and will be sent by itself. Do not retry:", note)
    except b.Hata as e:
        raise SystemExit(str(e))


def hidden(text):
    return re.search(r"-----BEGIN |\bsk-[\w-]{16,}|\bgh[pousr]_\w{20,}|\bgithub_pat_\w{20,}|\bAKIA\w{16}|\bAIza[\w-]{30,}|\bxox[\w-]{12,}|\beyJ[\w.-]{30,}|"
                     r"\bhf_\w{20,}|\bnpm_\w{20,}|\b[0-9a-f]{32,}\b|(parola|sifre|şifre|password|passwd|secret|token|api[ _-]?key|anahtar) *[:=] *['\"]?[^\s'\"]{6,}", text, re.I)


def queued():
    return sorted(f for f in os.listdir(QUEUE) if f.endswith(".json"))


def flush():
    folders()
    with open(os.path.join(DATA, "lock"), "w") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            return
        all_, n = queued(), 0
        b = board() if all_ else None
        for f in all_:
            path = os.path.join(QUEUE, f)
            j = json.load(open(path, encoding="utf-8"))
            try:
                if j["before"] is None and twice_matters(j["lines"]):  # remember, in case this very try loses its reply
                    j["before"] = history(b, j["note"])
                    write(path, json.dumps(j, ensure_ascii=False))
                send(b, j["note"], j["lines"], j["before"])
            except b.Ulasilamadi:
                log(f"waiting {len(all_) - n}")
                break
            except b.Hata as e:  # the board refused it; keep it for a person to look at
                os.replace(path, path + ".refused")
                log("refused " + j["note"])
                continue
            os.remove(path)
            n += 1
            log("sent from queue " + j["note"])
        if all_:
            print(f"{n}/{len(all_)} sent")


def flush_behind():
    try:
        b=board()
        root=b.storage()
        down=root/"away"
        if any(root.glob("pending-*")) and (not down.exists() or time.time()-down.stat().st_mtime>=float(os.getenv("DUGERIOR_BACKOFF","60"))):
            b.later()
    except (b.Hata, OSError):
        pass
    if os.path.isdir(QUEUE) and queued():
        subprocess.Popen([sys.executable, ME, "flush"], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)


# ---------- hook ----------
def hook(program):
    g = json.load(sys.stdin)
    get = lambda *a: next((g[x] for x in a if g.get(x) not in (None, "")), None)
    event, cwd, skip = get("hook_event_name", "hookEventName"), str(get("cwd") or os.getcwd()), os.environ.get("DUGERIOR_HOOK_SKIP")
    places = [cwd, os.path.realpath(cwd), *(g.get("workspacePaths") or [])]
    if os.environ.get("DUGERIOR_HOOK") == "0" or skip and any(re.search(skip, str(p), re.I) for p in places):
        return
    if event in ("SessionStart", "SessionEnd"):
        flush_behind()
        if event=="SessionEnd":
            return
        b=board()
        chunks=[b.KURAL]
        os.environ["DUGERIOR_READ_TIMEOUT"]=str(b.limit("HOOK")*.35)
        for line in ("oku "+b.PROFILE+" hepsi","ara "+os.path.basename(os.path.normpath(cwd)).replace("\n"," ")):
            try:
                chunks.append(b.sor(line).encode()[:550].decode(errors="ignore"))
            except b.Hata:
                pass
        context="\n".join(chunks).encode()[:2048].decode(errors="ignore")
        print(json.dumps({"additionalContext":context} if program=="agy" else {"hookSpecificOutput":{"hookEventName":"SessionStart","additionalContext":context}}))
        return True
    folders()
    who = str(get("session_id", "conversationId") or "")
    transcript = os.path.expanduser(str(get("transcript_path", "transcriptPath") or ""))
    if not who or not os.path.isfile(transcript):
        return
    state = os.path.join(SESSIONS, hashlib.sha256((program + who).encode()).hexdigest()[:24] + ".json")
    try:
        d = json.load(open(state, encoding="utf-8"))
    except (OSError, ValueError):
        d = {}
    scan(transcript, d)
    try:
        if event == "PreCompact":
            d["squeezed"] = 1
            if program == "claude" and needed(d):  # Claude Code adds this text to its summary instructions
                print(KEEP)
            return
        if event != "Stop":
            return
        flush_behind()
        if get("stop_hook_active", "continuationActive"):
            return reset(d)  # asked once; never ask again about the same work
        if g.get("background_tasks") or g.get("fullyIdle") is False or get("terminationReason") not in (None, "NO_TOOL_CALL"):
            return
        sign = needed(d)
        if not sign or (sign == "weak" and time.time() - d.get("asked", 0) < PAUSE):
            return
        reset(d)
        d["asked"] = time.time()
        log(f"asked {program} {sign}")
        print(json.dumps({"decision": "continue" if program == "agy" else "block", "reason": ASK % (MARK, ME)}, ensure_ascii=False))
        return True
    finally:
        write(state, json.dumps(d))


def settings(program):
    cmd = lambda t: {"type": "command", "command": shlex.join([sys.executable,ME,"hook",program]), "timeout": max(t,int(board().limit("HOOK"))+1)}
    if program == "agy":
        return {"dugerior": {"Stop": [cmd(max(6,int(board().limit("HOOK"))+1))], "SessionStart":[cmd(max(6,int(board().limit("HOOK"))+1))]}}
    return {"hooks": {e: [{"hooks": [cmd(t)]}] for e, t in (("Stop", 15), ("PreCompact", 15), ("SessionStart", 10), ("SessionEnd", 5))}}


from pathlib import Path
import base64, shlex, difflib

SERVER = os.environ.get("DUGERIOR_SERVER", "dugerior")   # npx uses another name, because "dugerior" is the desktop engine there

def without(o):
    """Settings minus our server and hook commands."""
    ours=lambda x: isinstance(x,dict) and (ME in str(x.get("command")) or any(ME in str(h.get("command")) for h in x.get("hooks",[]) if isinstance(h,dict)))
    if SERVER in o.get("mcpServers",{}) and any("dugerior_board.py" in str(a) for a in o["mcpServers"][SERVER].get("args",[])):
        del o["mcpServers"][SERVER]
        if not o["mcpServers"]:
            del o["mcpServers"]
    for key in ("hooks","dugerior"):
        for event,items in list(o.get(key,{}).items()):
            if isinstance(items,list):
                left=[x for x in items if not ours(x)]
                if left: o[key][event]=left
                elif items: del o[key][event]
        if key in o and not o[key]:
            del o[key]
    return o

def connect(program,restore,apply):
    home=Path.home()
    base=home/{"claude":".claude","codex":".codex","agy":".gemini"}[program]
    backup=home/".dugerior-backups"/(program+".json")
    if restore:
        saved=json.loads(backup.read_text())
        originals,files=saved["originals"],{}
        for k,v in originals.items():     # take out only what connect added, other changes made since stay
            f=home/k
            if not f.exists():
                continue
            now,first=f.read_bytes(),base64.b64decode(v["data"]) if v is not None else None
            if hashlib.sha256(now).hexdigest()==saved["written"][k]:
                files[f]=first
            elif f.suffix==".json":
                files[f]=(json.dumps(without(json.loads(now)),indent=2,ensure_ascii=False)+"\n").encode()
            else:
                block=base64.b64decode(saved["blocks"][k])
                if now.count(block)!=1:
                    raise SystemExit(f"Our block in {f} was edited. Remove it by hand, nothing changed.")
                files[f]=now.replace(block,b"")
    else:
        if backup.exists():
            raise SystemExit("Already connected. Disconnect first.")
        client=str(Path(HERE)/"dugerior_board.py")
        new=program=="agy" and ((base/"config/mcp_config.json").exists() or not (base/"antigravity/mcp_config.json").exists())   # older versions used the antigravity folder
        rule=base/{"claude":"CLAUDE.md","codex":"AGENTS.md","agy":"config/GEMINI.md" if new else "GEMINI.md"}[program]
        hooks=base/{"claude":"settings.json","codex":"hooks.json","agy":"config/hooks.json"}[program]
        server={"command":sys.executable,"args":[client]}
        read=lambda f:f.read_bytes().decode() if f.exists() else ""
        files={rule:(read(rule)+"\n"+board().KURAL+"\nShell: "+shlex.join([sys.executable,client])+" save NOTE (lines on stdin), ara PROJECT, oku NOTE hepsi\n").encode()}
        obj=json.loads(read(hooks) or "{}")
        for key,events_ in settings(program).items():
            for event,commands in events_.items():
                obj.setdefault(key,{}).setdefault(event,[]).extend(commands)
        files[hooks]=(json.dumps(obj,indent=2,ensure_ascii=False)+"\n").encode()
        if program=="codex":
            config=base/"config.toml"
            if re.search(r"mcp_servers\s*\.\s*['\"]?"+re.escape(SERVER)+r"['\"]?\s*[\].]",read(config)):
                raise SystemExit("Server already configured")
            files[config]=(read(config)+"\n[mcp_servers."+SERVER+"]\ncommand = "+json.dumps(sys.executable)+"\nargs = "+json.dumps([client])+"\n").encode()
        else:
            config=home/".claude.json" if program=="claude" else base/("config/mcp_config.json" if new else "antigravity/mcp_config.json")
            obj=json.loads(read(config) or "{}")
            if SERVER in obj.setdefault("mcpServers",{}):
                raise SystemExit("Server already configured")
            obj["mcpServers"][SERVER]=server
            files[config]=(json.dumps(obj,indent=2,ensure_ascii=False)+"\n").encode()
        originals={str(f.relative_to(home)):{"data":base64.b64encode(f.read_bytes()).decode(),"mode":f.stat().st_mode&0o777} if f.exists() else None for f in files}
    for f,data in files.items():
        if f.is_symlink() or home.resolve() not in f.resolve().parents:
            raise SystemExit("Unsafe settings path")
        old=f.read_bytes() if f.exists() else b""
        def preview(raw):
            if f.suffix==".json" and raw:
                return (json.dumps(json.loads(raw),indent=2,ensure_ascii=False)+"\n").splitlines(True)
            return raw.decode().splitlines(True)
        print("".join(difflib.unified_diff(preview(old),preview(data or b""),str(f),str(f),n=0)))
    if apply:
        if not restore:
            backup.parent.mkdir(mode=0o700,exist_ok=True)
            names={f:str(f.relative_to(home)) for f in files}
            write(backup,json.dumps({"originals":originals,"written":{names[f]:hashlib.sha256(x).hexdigest() for f,x in files.items()},
                "blocks":{names[f]:base64.b64encode(x[len(f.read_bytes()) if f.exists() else 0:]).decode() for f,x in files.items() if f.suffix!=".json"}}))
        for f,data in files.items():
            if data is None:
                f.unlink(missing_ok=True)
            else:
                f.parent.mkdir(parents=True,exist_ok=True)
                write(f,data.decode())
                if restore and originals[str(f.relative_to(home))]:
                    f.chmod(originals[str(f.relative_to(home))]["mode"])
        if restore:
            backup.unlink()

def memory_import(selected):
    base=Path.home()/".claude/projects"
    old={str(p.relative_to(base)):p for p in base.glob("*/memory/**/*.md") if base.resolve() in p.resolve().parents and not p.is_symlink()}
    if not selected:
        return print(*sorted(old),sep="\n")
    for key in selected:
        if key not in old:
            raise SystemExit("Choose a listed file")
        text=old[key].read_text()
        if hidden(text):
            raise SystemExit("Possible secret. Import refused.")
        name="import-"+hashlib.sha256(key.encode()).hexdigest()[:16]
        print(name,board().sor("kaydet "+name,"s Imported memory\nb\n"+text))

def main():
    a = sys.argv[1:]
    if a[:1] in (["connect"],["disconnect"]) and len(a)>=2 and a[1] in ("claude","codex","agy") and a[2:] in ([],["--apply"]):
        return connect(a[1],a[0]=="disconnect","--apply" in a)
    if a[:1]==["import"]:
        return memory_import(a[1:])
    if a[:1] == ["hook"]:
        program, said = a[1] if len(a) > 1 else "claude", None
        try:
            signal.signal(signal.SIGALRM, lambda *_: sys.exit(0))
            signal.setitimer(signal.ITIMER_REAL,board().limit("HOOK"))
            said = hook(program)
        except Exception as e:  # a hook never stops the work
            try:
                folders()
                log("hook error " + type(e).__name__)
            except Exception:
                pass
        if program == "agy" and not said:
            print("{}")
    elif a[:1] == ["save"] and len(a) == 2:
        save(a[1])
    elif a == ["flush"]:
        flush()
        try:
            b=board()
            b.background([])
        except b.Hata:
            pass
    elif a == ["status"]:
        folders()
        try:
            root=board().storage()
            print("board queue:",len(list(root.glob("pending-*.json"))),"review:",len(list(root.glob("review-*"))),"refused:",len(list(root.glob("refused-*"))))
        except board().Hata:
            pass
        print("queued:", *([f"{json.load(open(os.path.join(QUEUE, f), encoding='utf-8'))['note']}" for f in queued()] or ["nothing"]))
        print("needs a look:", *([f for f in sorted(os.listdir(QUEUE)) if f.endswith(".refused")] or ["nothing"]))
        print(*(open(LOG, encoding="utf-8").read().splitlines()[-15:] if os.path.exists(LOG) else []), sep="\n")
    elif a[:1] == ["settings"] and a[1:] in (["claude"], ["codex"], ["agy"]):
        print(json.dumps(settings(a[1]), indent=2))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
