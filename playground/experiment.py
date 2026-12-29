# SPDX-License-Identifier: Apache-2.0
"""AI sends a bounded Lua call. The host owns the accelerator and operations."""
import json
import re
import sys

NUMBER = r"(?:0|[1-9][0-9]{0,3})(?:[.][0-9]{1,4})?"
CALL = re.compile(rf"return\s+braking\s*\(\s*({NUMBER})\s*,\s*({NUMBER})\s*,\s*([1-9][0-9]{{0,4}})\s*\)", re.ASCII)


def validate(code):
    match = CALL.fullmatch(code.strip()) if isinstance(code, str) and len(code) <= 128 else None
    if not match:
        raise ValueError("Expected return braking(speed, limit, samples)")
    speed, limit, trials = map(float, match.groups())
    if not (0 < speed <= 30 and 0 < limit <= 100 and 2 <= trials <= 65536 and trials % 2 == 0):
        raise ValueError("Use 0 < speed <= 30, 0 < limit <= 100, even samples 2..65536")


def experiment(code, *, device=None, export=False, plot=False):
    validate(code)
    import torch
    from lupa.lua54 import LuaRuntime
    device = device or ("cuda" if torch.cuda.is_available() else
                        "mps" if torch.backends.mps.is_available() else "cpu")

    def braking(speed, limit, trials):
        # Synthetic grid. Level surface, constant friction, no reaction time.
        mu = torch.linspace(0.2, 0.9, trials, device=device, dtype=torch.float32)
        stopping = speed**2 / (2 * 9.81 * mu)
        low, high = (stopping <= limit).reshape(2, -1).sum(dim=1).tolist()
        half = trials // 2
        data = dict(device=device, speed_m_s=speed, limit_m=limit, samples_per_group=half,
                    low_friction_pass=low, high_friction_pass=high, model="synthetic mu=0.2..0.9")
        if plot:
            step = max(1, (half + 63) // 64)
            data["distances"] = stopping.reshape(2, half)[:, ::step].tolist()
        if not export:
            return data, None
        # Only trusted Lua serializes the numeric snapshot. Never load Markdown as code.
        fields = lua.eval("""function(v, limit, n, low, high)
          return string.format([[
  speed_m_s = %.4f,
  limit_m = %.4f,
  samples_per_group = %d,
  low_friction_pass = %d,
  high_friction_pass = %d,
]], v, limit, n, low, high)
        end""")(speed, limit, half, low, high)
        note = ('```lua dugerior\nreturn {\n  summary = "Simulated braking v1, mu=0.2..0.9",\n'
                + fields + '}\n```\n\n[[braking-model]]\n\n'
                f"PyTorch {torch.__version__}, {device}. Synthetic grid, no reaction time. "
                "Distance = v² / (2 × 9.81 × mu). First half is low friction.\n")
        return data, note

    # Strict grammar above excludes expressions, loops, additional calls and arbitrary Lua.
    lua = LuaRuntime(register_eval=False, register_builtins=False, max_memory=2**20)
    invoke = lua.eval("function(s, f) return assert(load(s, 'job', 't', {braking=f}))() end")
    return invoke(code.strip(), braking)


def calculate(code):
    import math
    import re
    from lupa import lua54

    if not isinstance(code, str) or not code or len(code) > 512:
        raise ValueError("code must be a non-empty string of at most 512 characters")
    if "--" in code or ".." in code or "//" in code:
        raise ValueError("forbidden operator or comment syntax")

    forbidden_idents = {
        "and",
        "break",
        "do",
        "else",
        "elseif",
        "end",
        "false",
        "for",
        "function",
        "goto",
        "if",
        "in",
        "nil",
        "not",
        "or",
        "repeat",
        "then",
        "true",
        "until",
        "while",
        "math",
        "_G",
        "_ENV",
        "_VERSION",
        "python",
    }

    token_re = re.compile(
        r"(?P<WS>[ \t\r\n]+)"
        r"|(?P<MATH_FN>math\.(?:sqrt|sin|cos|abs|min|max)(?![A-Za-z0-9_]))"
        r"|(?P<MATH_PI>math\.pi(?![A-Za-z0-9_]))"
        r"|(?P<NUMBER>(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?(?![A-Za-z0-9_.]))"
        r"|(?P<IDENT>[A-Za-z_][A-Za-z0-9_]*)"
        r"|(?P<PLUS>\+)"
        r"|(?P<MINUS>-)"
        r"|(?P<STAR>\*)"
        r"|(?P<SLASH>/)"
        r"|(?P<PERCENT>%)"
        r"|(?P<CARET>\^)"
        r"|(?P<LPAREN>\()"
        r"|(?P<RPAREN>\))"
        r"|(?P<COMMA>,)"
        r"|(?P<SEMI>;)"
        r"|(?P<EQ>=)",
        re.ASCII,
    )

    tokens = []
    pos = 0
    length = len(code)
    while pos < length:
        match = token_re.match(code, pos)
        if match is None:
            raise ValueError(f"illegal syntax at position {pos}")
        kind = match.lastgroup
        value = match.group()
        pos = match.end()
        if kind == "WS":
            continue
        if kind == "IDENT":
            if value == "local":
                kind = "LOCAL"
            elif value == "return":
                kind = "RETURN"
            elif value in forbidden_idents:
                raise ValueError(f"forbidden identifier: {value}")
        tokens.append((kind, value))

    total = len(tokens)
    if total == 0:
        raise ValueError("empty expression")

    idx = 0
    defined_locals = set()
    unary_math_fns = {"math.sqrt", "math.sin", "math.cos", "math.abs"}
    vararg_math_fns = {"math.min", "math.max"}
    max_depth = 64

    def peek():
        return tokens[idx] if idx < total else None

    def consume(expected=None):
        nonlocal idx
        if idx >= total:
            raise ValueError("unexpected end of input")
        tok = tokens[idx]
        if expected is not None and tok[0] != expected:
            raise ValueError(f"expected {expected}, got {tok[0]}")
        idx += 1
        return tok

    def parse_expr(depth=0):
        if depth > max_depth:
            raise ValueError("expression nesting too deep")
        parse_mul(depth)
        tok = peek()
        while tok is not None and tok[0] in ("PLUS", "MINUS"):
            consume()
            parse_mul(depth)
            tok = peek()

    def parse_mul(depth):
        parse_unary(depth)
        tok = peek()
        while tok is not None and tok[0] in ("STAR", "SLASH", "PERCENT"):
            consume()
            parse_unary(depth)
            tok = peek()

    def parse_unary(depth):
        if depth > max_depth:
            raise ValueError("expression nesting too deep")
        tok = peek()
        if tok is not None and tok[0] == "MINUS":
            consume()
            parse_unary(depth + 1)
            return
        parse_pow(depth)

    def parse_pow(depth):
        parse_primary(depth)
        tok = peek()
        if tok is not None and tok[0] == "CARET":
            consume()
            parse_unary(depth + 1)

    def parse_primary(depth):
        if depth > max_depth:
            raise ValueError("expression nesting too deep")
        tok = peek()
        if tok is None:
            raise ValueError("unexpected end of expression")
        kind, val = tok
        if kind in ("NUMBER", "MATH_PI"):
            consume()
            return
        if kind == "IDENT":
            if val not in defined_locals:
                raise ValueError(f"unknown identifier: {val}")
            consume()
            return
        if kind == "MATH_FN":
            consume()
            consume("LPAREN")
            parse_expr(depth + 1)
            arg_count = 1
            nxt = peek()
            while nxt is not None and nxt[0] == "COMMA":
                consume()
                parse_expr(depth + 1)
                arg_count += 1
                nxt = peek()
            consume("RPAREN")
            if val in unary_math_fns and arg_count != 1:
                raise ValueError(f"{val} expects exactly 1 argument")
            if val in vararg_math_fns and arg_count < 1:
                raise ValueError(f"{val} expects at least 1 argument")
            return
        if kind == "LPAREN":
            consume()
            parse_expr(depth + 1)
            consume("RPAREN")
            return
        raise ValueError(f"unexpected token: {val}")

    rebuilt = []
    tok = peek()
    while tok is not None and tok[0] == "LOCAL":
        stmt_start = idx
        consume("LOCAL")
        names = [consume("IDENT")[1]]
        nxt = peek()
        while nxt is not None and nxt[0] == "COMMA":
            consume()
            names.append(consume("IDENT")[1])
            nxt = peek()
        consume("EQ")
        parse_expr()
        expr_count = 1
        nxt = peek()
        while nxt is not None and nxt[0] == "COMMA":
            consume()
            parse_expr()
            expr_count += 1
            nxt = peek()
        if len(names) != expr_count:
            raise ValueError("mismatched local assignment count")
        defined_locals.update(names)
        rebuilt.extend(t[1] for t in tokens[stmt_start:idx])
        if peek() is not None and peek()[0] == "SEMI":
            consume("SEMI")
        rebuilt.append(";")
        tok = peek()

    if tok is None:
        raise ValueError("missing return expression")

    final_start = idx
    if tok[0] == "RETURN":
        consume("RETURN")
        parse_expr()
        rebuilt.extend(t[1] for t in tokens[final_start:idx])
    else:
        parse_expr()
        rebuilt.append("return")
        rebuilt.extend(t[1] for t in tokens[final_start:idx])

    tok = peek()
    if tok is not None and tok[0] == "SEMI":
        consume("SEMI")
        tok = peek()
    if tok is not None:
        raise ValueError(f"unexpected trailing token: {tok[1]}")

    lua_source = " ".join(rebuilt)

    lua_runner_src = """
    local _load = load
    local _pcall = pcall
    local _pack = table.pack
    local _type = type
    local _error = error
    local _sethook = debug and debug.sethook or nil
    local _math = {
        sqrt = math.sqrt,
        sin = math.sin,
        cos = math.cos,
        abs = math.abs,
        min = math.min,
        max = math.max,
        pi = math.pi,
    }
    io = nil
    os = nil
    package = nil
    debug = nil
    dofile = nil
    loadfile = nil
    require = nil
    python = nil
    return function(src)
        local env = {
            math = {
                sqrt = _math.sqrt,
                sin = _math.sin,
                cos = _math.cos,
                abs = _math.abs,
                min = _math.min,
                max = _math.max,
                pi = _math.pi,
            }
        }
        local fn, err = _load(src, "=calc", "t", env)
        if not fn then
            _error(err or "load error", 0)
        end
        if _sethook then
            _sethook(function() _error("execution limit exceeded", 0) end, "", 10000)
        end
        local packed = _pack(_pcall(fn))
        if _sethook then
            _sethook()
        end
        if not packed[1] then
            _error(packed[2] or "runtime error", 0)
        end
        if packed.n ~= 2 then
            _error("must return a single value", 0)
        end
        local res = packed[2]
        if _type(res) ~= "number" then
            _error("return value must be numeric", 0)
        end
        return res
    end
    """

    try:
        lua = lua54.LuaRuntime(
            unpack_returned_tuples=False,
            register_eval=False,
            register_builtins=False,
            max_memory=1024 * 1024,
        )
        runner = lua.execute(lua_runner_src)
        result = runner(lua_source)
    except Exception as exc:
        raise ValueError(f"lua evaluation failed: {exc}") from exc

    if isinstance(result, bool) or not isinstance(result, (int, float)):
        raise ValueError("result must be a single numeric value")
    try:
        is_finite = math.isfinite(result)
    except OverflowError as exc:
        raise ValueError("result must be finite") from exc
    if not is_finite:
        raise ValueError("result must be finite")
    return result


if __name__ == "__main__":
    import os
    import secrets
    import shutil
    import subprocess
    import tempfile

    try:
        args = sys.argv[1:]
        save = args == ["--export"]
        plot = args == ["--plot"]
        record = args == ["--record"]
        if args and not (save or plot or record):
            raise ValueError("Use no flags or one of --export, --plot, --record")

        raw = sys.stdin.read(513)
        if len(raw) > 512:
            raise ValueError("Input must be <= 512 characters")
        text = raw.strip()
        if not text:
            raise ValueError("Expected return braking(speed, limit, samples) or a math expression")

        export_flag = save or plot or record
        cloud = bool(re.match(r"^colab(?:\s+|$)", text, re.ASCII))
        job = text[5:].strip() if cloud else text

        if not cloud and not (CALL.fullmatch(job) or re.match(r"^return\s+braking\s*\(", job, re.ASCII)):
            if save or record:
                raise ValueError("Math mode does not support --export, or --record")
            if not callable(globals().get("calculate")):
                raise ValueError("Expected return braking(speed, limit, samples)")
            try:
                value = calculate(job)
            except (ValueError, ImportError):
                raise
            except Exception as exc:
                raise ValueError(f"Math evaluation failed: {type(exc).__name__}") from exc
            print(json.dumps({"value": value}))
        else:
            if cloud:
                validate(job)
                if save and os.path.exists("braking-run.md"):
                    raise FileExistsError("braking-run.md already exists")
                colab_bin = os.path.expanduser("~/.local/bin/colab")
                if not (os.path.isfile(colab_bin) and os.access(colab_bin, os.X_OK)):
                    colab_bin = shutil.which("colab")
                if not colab_bin:
                    raise RuntimeError("Colab CLI not found in ~/.local/bin/colab or PATH")

                with open(__file__, "r", encoding="utf8") as src:
                    parts = src.read().split("\ndef calculate(", 1)
                if len(parts) != 2:
                    raise RuntimeError("Failed to read trusted host code")

                prefix = "__BRAKING_RESULT_"
                nonce = secrets.token_hex(8)
                marker = f"{prefix}{nonce}:"
                remote_script = (
                    parts[0].rstrip()
                    + "\n\n"
                    + "try:\n"
                    + "    from lupa.lua54 import LuaRuntime as _LuaRuntime\n"
                    + "except ImportError:\n"
                    + "    import importlib as _importlib\n"
                    + "    import subprocess as _subprocess\n"
                    + "    _subprocess.check_call(\n"
                    + '        [sys.executable, "-m", "pip", "install", "-q", "lupa==2.9"],\n'
                    + "        stdout=_subprocess.DEVNULL,\n"
                    + "    )\n"
                    + "    _importlib.invalidate_caches()\n"
                    + f"_data, _note = experiment({repr(job)}, export={export_flag!r}, plot={plot!r})\n"
                    + f'print("\\n" + {prefix!r} + {nonce!r} + ":" + json.dumps([_data, _note]), flush=True)\n'
                )

                with tempfile.TemporaryDirectory() as tmpdir:
                    script_path = os.path.join(tmpdir, "braking_job.py")
                    with open(script_path, "w", encoding="utf8") as tmp:
                        tmp.write(remote_script)
                    try:
                        proc = subprocess.run(
                            [colab_bin, "--logtostderr", "run", "--timeout", "140", script_path],
                            capture_output=True,
                            text=True,
                            timeout=260,
                            check=False,
                        )
                    except subprocess.TimeoutExpired as exc:
                        raise RuntimeError("Colab run timed out after 260s; retry or run locally") from exc
                    except OSError as exc:
                        raise RuntimeError("Failed to launch colab CLI; check installation and permissions") from exc

                if proc.returncode != 0:
                    diag = ((proc.stderr or "") + "\n" + (proc.stdout or "")).lower()
                    if any(k in diag for k in ("auth", "login", "credential", "token", "unauthorized", "401", "403")):
                        raise RuntimeError("Colab authentication required; log in to colab CLI and retry")
                    if any(k in diag for k in ("timeout", "timed out", "deadline")):
                        raise RuntimeError("Colab execution timed out (140s limit); try fewer samples or run locally")
                    if any(k in diag for k in ("quota", "rate limit", "429", "capacity", "resource exhausted")):
                        raise RuntimeError("Colab runtime unavailable or quota exceeded; retry later or run locally")
                    if any(k in diag for k in ("lupa", "pip", "connection", "network", "dns")):
                        raise RuntimeError("Colab remote setup failed; retry or run locally")
                    raise RuntimeError(f"Colab run failed (exit {proc.returncode}); check colab CLI or run locally")

                stdout = proc.stdout or ""
                idx = stdout.rfind(marker)
                if idx == -1:
                    raise RuntimeError("Colab finished without a valid result; retry or run locally")
                try:
                    payload, _ = json.JSONDecoder().raw_decode(stdout[idx + len(marker):].lstrip())
                except ValueError as exc:
                    raise RuntimeError("Colab returned malformed JSON result; retry or run locally") from exc
                if (
                    not isinstance(payload, list)
                    or len(payload) != 2
                    or not isinstance(payload[0], dict)
                    or (payload[1] is not None and not isinstance(payload[1], str))
                    or (export_flag and payload[1] is None)
                ):
                    raise RuntimeError("Colab returned unexpected result format")
                data, note = payload
            else:
                data, note = experiment(job, export=export_flag, plot=plot)

            if plot or record:
                data["markdown"] = note
            if save:
                with open("braking-run.md", "x", encoding="utf8") as out:
                    out.write(note)
            print(json.dumps(data))
    except (ValueError, ImportError, FileExistsError, RuntimeError) as error:
        sys.exit(str(error))
