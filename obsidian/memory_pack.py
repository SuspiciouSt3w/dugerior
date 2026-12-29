# SPDX-License-Identifier: Apache-2.0
"""Portable, opt-in Markdown and Lua source bundles. No code execution."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import stat
import sys
import tempfile
import unicodedata
import zipfile

LIMIT = 16 * 1024 * 1024
FORMAT = "dugerior-memory/1"


def member(name):
    if not isinstance(name, str) or not name.endswith((".md", ".lua")):
        raise ValueError("Select Markdown or Lua files.")
    if len(name.encode()) > 512 or any(ord(c) < 32 or c in "\\:" for c in name):
        raise ValueError("Invalid filename.")
    if any(not p or p.startswith((".", "_")) or p.endswith((" ", ".")) for p in name.split("/")):
        raise ValueError("Use visible relative paths.")
    return ("notes/" if name.endswith(".md") else "lua/") + name


def validate_names(names):
    if not 1 <= len(names) <= 512:
        raise ValueError("Select 1 to 512 files.")
    folded = set()
    for name in names:
        member(name)
        key = unicodedata.normalize("NFC", name).casefold()
        if key in folded:
            raise ValueError("Duplicate filename.")
        folded.add(key)


def publish(root, dest, names):
    validate_names(names)
    contents = {}
    remaining = LIMIT
    for name in names:
        path = root
        for part in name.split("/"):
            path = path / part
            if path.is_symlink():
                raise ValueError("Symbolic links are not supported.")
        if not path.is_file():
            raise ValueError("Expected a regular file.")
        with path.open("rb") as stream:
            data = stream.read(remaining + 1)
        remaining -= len(data)
        if remaining < 0:
            raise ValueError("Memory pack exceeds 16 MiB.")
        data.decode("utf-8")
        contents[name] = data
    manifest = {"format": FORMAT, "files": [
        {"path": name, "sha256": hashlib.sha256(data).hexdigest()}
        for name, data in contents.items()
    ]}
    with tempfile.TemporaryDirectory(dir=dest.parent) as staging:
        archive = Path(staging) / "bundle.zip"
        with zipfile.ZipFile(archive, "x", compression=zipfile.ZIP_DEFLATED) as z:
            z.writestr("manifest.json", json.dumps(manifest, ensure_ascii=False, indent=2))
            for name, data in contents.items():
                z.writestr(member(name), data)
        os.link(archive, dest)
    return manifest


def unpack(archive, dest=None):
    if archive.stat().st_size > LIMIT * 2:
        raise ValueError("Archive too large.")
    with zipfile.ZipFile(archive) as z:
        items = z.infolist()
        if len(items) > 513 or sum(i.file_size for i in items) > LIMIT + 1024*1024:
            raise ValueError("Archive exceeds limits.")
        if any(stat.S_ISLNK(i.external_attr >> 16) for i in items):
            raise ValueError("Symbolic links are not supported.")
        if z.getinfo("manifest.json").file_size > 1024*1024:
            raise ValueError("Manifest too large.")
        manifest = json.loads(z.read("manifest.json"))
        if manifest["format"] != FORMAT:
            raise ValueError("Unknown pack format.")
        names = [row["path"] for row in manifest["files"]]
        validate_names(names)
        expected = ["manifest.json"] + [member(name) for name in names]
        if sorted(expected) != sorted(z.namelist()):
            raise ValueError("Archive does not match manifest.")
        contents = {}
        for row in manifest["files"]:
            name = row["path"]
            data = z.read(member(name))
            if hashlib.sha256(data).hexdigest() != row["sha256"]:
                raise ValueError("Content checksum mismatch.")
            data.decode("utf-8")
            contents[name] = data
    if dest is not None:
        dest.mkdir(mode=0o700)
        try:
            for name, data in contents.items():
                path = dest / name
                path.parent.mkdir(parents=True, exist_ok=True)
                with path.open("xb") as f:
                    f.write(data)
        except BaseException:
            shutil.rmtree(dest)
            raise
    return manifest


def board_main(args):
    import importlib.util, re
    if len(args) < 3 or args[1] not in ("board-publish", "board-preview", "board-import"):
        raise ValueError("Usage: bridge_path board-publish|board-preview|board-import archive [extra...]")
    bridge_path, action, archive, *extra = args
    bp = Path(bridge_path).resolve()
    spec = importlib.util.spec_from_file_location("_bridge", bp) if bp.is_file() else None
    if not spec or not spec.loader:
        raise ValueError("Invalid bridge file")
    bridge = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(bridge)
    def ok_name(n):
        return (isinstance(n, str) and bool(n) and not n.startswith(("-", "_"))
                and len(n.encode("utf-8")) <= 180 and all(c.isalnum() or c in "-_" for c in n))
    def decode_note(raw):
        if len(raw) > 4096 or b"\x00" in raw:
            raise ValueError("Invalid note content")
        return raw.decode("utf-8")
    def read_note(name):
        lit, buf = "".join(f"\\{b:03d}" for b in name.encode("utf-8")), bytearray()
        for off in range(0, 4097, 1024):
            res = bridge.yolla("betik -", f'local s=assert(kart.oku("{lit}.md",{off},1024)); print("MD:"..s:gsub(".",function(c) return string.format("%02x",string.byte(c)) end))')
            if not isinstance(res, str) or not re.fullmatch(r"MD:(?:[0-9a-f]{2}){0,1024}", res):
                raise RuntimeError("Unexpected board read response")
            chunk = bytes.fromhex(res[3:])
            buf.extend(chunk)
            if len(buf) > 4096:
                raise ValueError(f"Note exceeds 4096 bytes: {name}")
            if len(chunk) < 1024:
                break
        return bytes(buf)
    if action == "board-publish":
        if not (1 <= len(extra) <= 64) or len(set(extra)) != len(extra) or not all(ok_name(n) for n in extra):
            raise ValueError("Expected 1..64 unique valid note names")
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            for name in extra:
                decode_note(raw := read_note(name))
                (tmp / f"{name}.md").write_bytes(raw)
            return publish(tmp, Path(archive), [f"{n}.md" for n in extra])
    if action == "board-preview" and extra:
        raise ValueError("board-preview takes no extra arguments")
    src = Path(archive)
    if not src.is_file():
        raise ValueError("Archive not found")
    with tempfile.TemporaryDirectory() as td:
        snap, out_dir, h, total = Path(td) / "snap", Path(td) / "out", hashlib.sha256(), 0
        with src.open("rb") as fin, snap.open("wb") as fout:
            while chunk := fin.read(65536):
                total += len(chunk)
                if total > 2 * 1024 * 1024:
                    raise ValueError("Archive exceeds 2MB")
                h.update(chunk)
                fout.write(chunk)
        digest = h.hexdigest()
        if action == "board-import" and extra != [digest]:
            raise ValueError("Archive digest mismatch")
        manifest = unpack(snap, out_dir)
        files = manifest.get("files") if isinstance(manifest, dict) else None
        if not isinstance(files, list) or not (1 <= len(files) <= 64):
            raise ValueError("Manifest must list 1..64 files")
        notes, seen = [], set()
        for it in files:
            rel, sha = (it.get("path"), it.get("sha256")) if isinstance(it, dict) else (None, None)
            if (not isinstance(rel, str) or not rel.endswith(".md") or not isinstance(sha, str)
                    or not re.fullmatch(r"[0-9a-f]{64}", sha) or not ok_name(rel[:-3]) or rel[:-3] in seen):
                raise ValueError(f"Invalid manifest entry: {rel}")
            seen.add(rel[:-3])
            fp = out_dir / rel
            if fp.is_symlink() or not fp.is_file() or fp.stat().st_size > 4096:
                raise ValueError(f"Invalid unpacked file: {rel}")
            text = decode_note(raw := fp.read_bytes())
            if hashlib.sha256(raw).hexdigest() != sha:
                raise ValueError(f"Hash mismatch: {rel}")
            notes.append((rel[:-3], raw, text))
        if action == "board-preview":
            return {**manifest, "digest": digest}
        listing = bridge.yolla("noktalar")
        lines = listing.splitlines() if isinstance(listing, str) else []
        rows = [r.split("\t") for r in lines[1:]]
        if not lines or lines[0] != "x\ty\tscore\tchunks\tnote" or any(len(c) != 5 or not c[4] for c in rows):
            raise ValueError("Malformed noktalar response")
        if dup := [n for n, _, _ in notes if n in {c[4] for c in rows}]:
            raise ValueError(f"Note collision: {', '.join(dup)}")
        imported = []
        for idx, (name, raw, text) in enumerate(notes):
            try:
                bridge.yolla("yaz " + name, text)
                if read_note(name) != raw:
                    raise ValueError("Readback mismatch")
                imported.append(name)
            except Exception as exc:
                rest = [n for n, _, _ in notes[idx + 1:]]
                raise RuntimeError(f"Partial import error on {name}: {exc}; imported={imported}; remaining={rest}") from exc
        return {"digest": digest, "imported": imported}


if __name__ == "__main__":
    try:
        if len(sys.argv) > 2 and sys.argv[2] in ("board-publish", "board-preview", "board-import"):
            try:
                print(json.dumps(board_main(sys.argv[1:]), ensure_ascii=False))
            except Exception as exc:
                sys.exit(str(exc) or type(exc).__name__)
            sys.exit(0)
        command, *args = sys.argv[1:]
        if command == "publish" and len(args) >= 3:
            result = publish(Path(args[0]), Path(args[1]), args[2:])
        elif command == "import" and len(args) == 2:
            result = unpack(Path(args[0]), Path(args[1]))
        elif command == "inspect" and len(args) == 1:
            result = unpack(Path(args[0]))
        else:
            raise ValueError("Expected publish ROOT ZIP FILE... | inspect ZIP | import ZIP NEW_FOLDER")
        print(json.dumps(result, ensure_ascii=False))
    except (OSError, KeyError, ValueError, TypeError, RuntimeError, zipfile.BadZipFile) as exc:
        sys.exit(str(exc))
