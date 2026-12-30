# SPDX-License-Identifier: Apache-2.0
"""AI sends a bounded Lua call. The host owns the accelerator and operations."""
import json
import math
import re
import sys

NUMBER = r"(?:0|[1-9][0-9]{0,3})(?:[.][0-9]{1,4})?"
EXPERIMENTS = {}


def _fmt_num(value):
    if value == int(value):
        return str(int(value))
    return f"{value:.4f}".rstrip("0").rstrip(".")


def register_experiment(name, *, pattern, validate_args, compute, build_plot, export_card):
    if not re.fullmatch(r"[a-z][a-z0-9_]{0,31}", name, re.ASCII):
        raise ValueError(f"Invalid experiment name: {name!r}")
    EXPERIMENTS[name] = {
        "name": name,
        "pattern": pattern,
        "validate": validate_args,
        "compute": compute,
        "plot": build_plot,
        "export": export_card,
    }


def _validate_braking(speed_s, limit_s, trials_s):
    speed, limit, trials = float(speed_s), float(limit_s), int(trials_s)
    if not (0 < speed <= 30 and 0 < limit <= 100 and 2 <= trials <= 65536 and trials % 2 == 0):
        raise ValueError("Use 0 < speed <= 30, 0 < limit <= 100, even samples 2..65536")
    return speed, limit, trials


def _compute_braking(torch, device, speed, limit, trials):
    # Synthetic grid. Level surface, constant friction, no reaction time.
    mu = torch.linspace(0.2, 0.9, trials, device=device, dtype=torch.float32)
    stopping = speed**2 / (2 * 9.81 * mu)
    low, high = (stopping <= limit).reshape(2, -1).sum(dim=1).tolist()
    half = trials // 2
    data = dict(
        experiment="braking",
        device=device,
        speed_m_s=speed,
        limit_m=limit,
        samples_per_group=half,
        low_friction_pass=low,
        high_friction_pass=high,
        model="synthetic mu=0.2..0.9",
    )
    return data, (stopping, half)


def _plot_braking(data, state):
    stopping, half = state
    step = max(1, (half + 63) // 64)
    data["distances"] = stopping.reshape(2, half)[:, ::step].tolist()


def _export_braking(lua, torch, device, data):
    # Only trusted Lua serializes the numeric snapshot. Never load Markdown as code.
    trials = data["samples_per_group"] * 2
    passed = data["low_friction_pass"] + data["high_friction_pass"]
    success = round(20 * passed / trials - 10)
    condition = f"v={_fmt_num(data['speed_m_s'])} m/s, limit={_fmt_num(data['limit_m'])} m, mu=0.2..0.9, n={trials}, {device}"
    result = f"low {data['low_friction_pass']}/{data['samples_per_group']}, high {data['high_friction_pass']}/{data['samples_per_group']} pass"
    rerun = f"return braking({_fmt_num(data['speed_m_s'])}, {_fmt_num(data['limit_m'])}, {trials})"
    fields = lua.eval("""function(cond, res, v, limit, n, low, high, rerun)
      return string.format([[
  condition = %q,
  result = %q,
  speed_m_s = %.4f,
  limit_m = %.4f,
  samples_per_group = %d,
  low_friction_pass = %d,
  high_friction_pass = %d,
  rerun = %q,
]], cond, res, v, limit, n, low, high, rerun)
    end""")(
        condition,
        result,
        data["speed_m_s"],
        data["limit_m"],
        data["samples_per_group"],
        data["low_friction_pass"],
        data["high_friction_pass"],
        rerun,
    )
    return (
        f"---\nbasari: {success}\ndugerior_basari_source: experiment\n---\n"
        '```lua dugerior\nreturn {\n  summary = "Simulated braking v1, mu=0.2..0.9",\n'
        + fields + '}\n```\n\n[[braking-model]]\n\n'
        f"PyTorch {torch.__version__}, {device}. Synthetic grid, no reaction time. "
        "Distance = v² / (2 × 9.81 × mu). First half is low friction.\n"
    )


register_experiment(
    "braking",
    pattern=re.compile(
        rf"return\s+braking\s*\(\s*({NUMBER})\s*,\s*({NUMBER})\s*,\s*([1-9][0-9]{{0,4}})\s*\)",
        re.ASCII,
    ),
    validate_args=_validate_braking,
    compute=_compute_braking,
    build_plot=_plot_braking,
    export_card=_export_braking,
)


def _validate_projectile(speed_s, angle_s, samples_s):
    speed, angle_deg, samples = float(speed_s), float(angle_s), int(samples_s)
    if not (0 < speed <= 50 and 5 <= angle_deg <= 85 and 2 <= samples <= 65536 and samples % 2 == 0):
        raise ValueError("Use 0 < speed <= 50, 5 <= angle_deg <= 85, even samples 2..65536")
    return speed, angle_deg, samples


def _compute_projectile(torch, device, speed, angle_deg, samples):
    # Synthetic linear drag grid. Flat ground, g = 9.81 m/s^2.
    g = 9.81
    rad = math.radians(angle_deg)
    vx = speed * math.cos(rad)
    vz = speed * math.sin(rad)
    t0 = 2.0 * vz / g
    drag = torch.linspace(0.0, 0.08, samples, device=device, dtype=torch.float32)
    flight = t0 / (1.0 + 0.35 * drag * t0)
    height = (vz * vz) / (2.0 * g * (1.0 + 0.5 * drag * t0))
    u = drag * flight
    phi = torch.where(u > 1e-6, (1.0 - torch.exp(-u)) / u, 1.0 - 0.5 * u + (u * u) / 6.0)
    ranges = vx * flight * phi
    data = dict(
        experiment="projectile",
        device=device,
        speed_m_s=speed,
        angle_deg=angle_deg,
        samples=samples,
        min_range_m=round(float(ranges.min().item()), 4),
        max_range_m=round(float(ranges.max().item()), 4),
        max_height_m=round(float(height.max().item()), 4),
        model="synthetic drag=0..0.08",
    )
    return data, (torch, device, vx, drag, flight, height, samples)


def _plot_projectile(data, state):
    torch, device, vx, drag, flight, height, samples = state
    if samples > 16:
        idx = torch.linspace(0, samples - 1, 16, device=device).round().long()
    else:
        idx = torch.arange(samples, device=device)
    drag_sel = drag[idx]
    flight_sel = flight[idx]
    height_sel = height[idx]
    s = torch.linspace(0.0, 1.0, 24, device=device, dtype=torch.float32)
    t = flight_sel.unsqueeze(1) * s.unsqueeze(0)
    u = drag_sel.unsqueeze(1) * t
    phi = torch.where(u > 1e-6, (1.0 - torch.exp(-u)) / u, 1.0 - 0.5 * u + (u * u) / 6.0)
    x = vx * t * phi
    z = 4.0 * height_sel.unsqueeze(1) * s.unsqueeze(0) * (1.0 - s.unsqueeze(0))
    x[:, 0] = 0.0
    z[:, 0] = 0.0
    z[:, -1] = 0.0
    data["trajectories"] = [
        [[round(px, 3), round(pz, 3)] for px, pz in zip(xs, zs)]
        for xs, zs in zip(x.tolist(), z.tolist())
    ]


def _export_projectile(lua, torch, device, data):
    # Only trusted Lua serializes the numeric snapshot. Never load Markdown as code.
    condition = f"v={_fmt_num(data['speed_m_s'])} m/s, angle={_fmt_num(data['angle_deg'])} deg, drag=0..0.08, n={data['samples']}, {device}"
    result = f"range {_fmt_num(data['min_range_m'])}..{_fmt_num(data['max_range_m'])} m, peak {_fmt_num(data['max_height_m'])} m"
    rerun = f"return projectile({_fmt_num(data['speed_m_s'])}, {_fmt_num(data['angle_deg'])}, {data['samples']})"
    fields = lua.eval("""function(cond, res, v, angle, n, rmin, rmax, hmax, rerun)
      return string.format([[
  condition = %q,
  result = %q,
  speed_m_s = %.4f,
  angle_deg = %.4f,
  samples = %d,
  min_range_m = %.4f,
  max_range_m = %.4f,
  max_height_m = %.4f,
  rerun = %q,
]], cond, res, v, angle, n, rmin, rmax, hmax, rerun)
    end""")(
        condition,
        result,
        data["speed_m_s"],
        data["angle_deg"],
        data["samples"],
        data["min_range_m"],
        data["max_range_m"],
        data["max_height_m"],
        rerun,
    )
    return (
        '```lua dugerior\nreturn {\n  summary = "Simulated projectile v1, drag=0..0.08",\n'
        + fields + '}\n```\n\n[[projectile-model]]\n\n'
        f"PyTorch {torch.__version__}, {device}. Synthetic linear drag grid (0..0.08 /s), g = 9.81 m/s².\n"
    )


register_experiment(
    "projectile",
    pattern=re.compile(
        rf"return\s+projectile\s*\(\s*({NUMBER})\s*,\s*({NUMBER})\s*,\s*([1-9][0-9]{{0,4}})\s*\)",
        re.ASCII,
    ),
    validate_args=_validate_projectile,
    compute=_compute_projectile,
    build_plot=_plot_projectile,
    export_card=_export_projectile,
)


def _validate_orbit(v_ratio_s, tilt_s, samples_s):
    v_ratio, tilt_deg, samples = float(v_ratio_s), float(tilt_s), int(samples_s)
    if not (0.2 <= v_ratio <= 2.5 and 0 <= tilt_deg <= 85 and 2 <= samples <= 65536 and samples % 2 == 0):
        raise ValueError("Use 0.2 <= v_ratio <= 2.5, 0 <= tilt_deg <= 85, even samples 2..65536")
    return v_ratio, tilt_deg, samples


def _compute_orbit(torch, device, v_ratio, tilt_deg, samples):
    # 2-body Newtonian gravity (mu = 1, r0 = 1, v_circ = 1, v_esc = sqrt(2)) via Velocity-Verlet.
    v = v_ratio * torch.linspace(0.92, 1.08, samples, device=device, dtype=torch.float32)
    spread = torch.linspace(-3.0, 3.0, samples, device=device, dtype=torch.float32)
    tilt = torch.clamp(tilt_deg + spread, 0.0, 85.0) * (math.pi / 180.0)

    rx = torch.ones(samples, device=device, dtype=torch.float32)
    ry = torch.zeros_like(rx)
    rz = torch.zeros_like(rx)
    vx = torch.zeros_like(rx)
    vy = v * torch.cos(tilt)
    vz = v * torch.sin(tilt)

    dt = 0.04
    r_crash = 0.35
    steps = 240
    if samples > 12:
        sel_idx = torch.linspace(0, samples - 1, 12, device=device).round().long()
    else:
        sel_idx = torch.arange(samples, device=device)
    record_steps = {round(i * steps / 47) for i in range(48)}

    r = torch.sqrt(rx * rx + ry * ry + rz * rz + 1e-12)
    inv_r3 = 1.0 / (r * r * r + 1e-6)
    ax, ay, az = -rx * inv_r3, -ry * inv_r3, -rz * inv_r3
    min_r = r.clone()
    max_r = r.clone()
    alive = torch.ones(samples, device=device, dtype=torch.bool)

    hist_x = [rx[sel_idx]]
    hist_y = [ry[sel_idx]]
    hist_z = [rz[sel_idx]]

    for step in range(1, steps + 1):
        step_dt = alive.to(torch.float32) * dt
        vx = vx + 0.5 * step_dt * ax
        vy = vy + 0.5 * step_dt * ay
        vz = vz + 0.5 * step_dt * az
        rx = rx + step_dt * vx
        ry = ry + step_dt * vy
        rz = rz + step_dt * vz
        r = torch.sqrt(rx * rx + ry * ry + rz * rz + 1e-12)
        inv_r3 = 1.0 / (r * r * r + 1e-6)
        ax, ay, az = -rx * inv_r3, -ry * inv_r3, -rz * inv_r3
        vx = vx + 0.5 * step_dt * ax
        vy = vy + 0.5 * step_dt * ay
        vz = vz + 0.5 * step_dt * az
        min_r = torch.minimum(min_r, r)
        max_r = torch.maximum(max_r, r)
        alive = alive & (r >= r_crash)
        if step in record_steps:
            hist_x.append(rx[sel_idx])
            hist_y.append(ry[sel_idx])
            hist_z.append(rz[sel_idx])

    energy = 0.5 * (vx * vx + vy * vy + vz * vz) - 1.0 / r
    crashed_mask = ~alive
    escaped_mask = alive & (energy >= 0.0)
    bound_mask = alive & (energy < 0.0)

    data = dict(
        experiment="orbit",
        device=device,
        v_ratio=v_ratio,
        tilt_deg=tilt_deg,
        samples=samples,
        bound_orbits=int(bound_mask.sum().item()),
        escaped=int(escaped_mask.sum().item()),
        crashed=int(crashed_mask.sum().item()),
        min_periapsis=round(float(min_r.min().item()), 4),
        max_apoapsis=round(float(max_r.max().item()), 4),
        model="2-body Newtonian Verlet, v_esc=1.414",
    )
    return data, (torch, hist_x, hist_y, hist_z, sel_idx, crashed_mask, escaped_mask)


def _plot_orbit(data, state):
    torch, hist_x, hist_y, hist_z, sel_idx, crashed_mask, escaped_mask = state
    xs = torch.stack(hist_x, dim=1)
    ys = torch.stack(hist_y, dim=1)
    zs = torch.stack(hist_z, dim=1)
    rad = torch.sqrt(xs * xs + ys * ys + zs * zs + 1e-12)
    scale = torch.where(rad > 4.0, 4.0 / rad, torch.ones_like(rad))
    xs = (xs * scale).tolist()
    ys = (ys * scale).tolist()
    zs = (zs * scale).tolist()
    crashed_sel = crashed_mask[sel_idx].tolist()
    escaped_sel = escaped_mask[sel_idx].tolist()
    orbits = []
    for ox, oy, oz, is_crashed, is_escaped in zip(xs, ys, zs, crashed_sel, escaped_sel):
        status = "crashed" if is_crashed else ("escaped" if is_escaped else "bound")
        pts = [[round(px, 3), round(py, 3), round(pz, 3)] for px, py, pz in zip(ox, oy, oz)]
        orbits.append({"status": status, "pts": pts})
    data["orbits"] = orbits


def _export_orbit(lua, torch, device, data):
    # Only trusted Lua serializes the numeric snapshot. Never load Markdown as code.
    condition = f"v={_fmt_num(data['v_ratio'])} v_circ, tilt={_fmt_num(data['tilt_deg'])} deg, n={data['samples']}, {device}"
    result = f"bound {data['bound_orbits']}/{data['samples']}, escaped {data['escaped']}, crashed {data['crashed']}"
    rerun = f"return orbit({_fmt_num(data['v_ratio'])}, {_fmt_num(data['tilt_deg'])}, {data['samples']})"
    fields = lua.eval("""function(cond, res, vr, tilt, n, bound, esc, crash, rerun)
      return string.format([[
  condition = %q,
  result = %q,
  v_ratio = %.4f,
  tilt_deg = %.4f,
  samples = %d,
  bound_orbits = %d,
  escaped = %d,
  crashed = %d,
  rerun = %q,
]], cond, res, vr, tilt, n, bound, esc, crash, rerun)
    end""")(
        condition,
        result,
        data["v_ratio"],
        data["tilt_deg"],
        data["samples"],
        data["bound_orbits"],
        data["escaped"],
        data["crashed"],
        rerun,
    )
    return (
        '```lua dugerior\nreturn {\n  summary = "Simulated 2-body orbit v1, Verlet",\n'
        + fields + '}\n```\n\n[[orbit-model]]\n\n'
        f"PyTorch {torch.__version__}, {device}. 2-body Newtonian Verlet (mu=1, r0=1, v_esc=1.414).\n"
    )


register_experiment(
    "orbit",
    pattern=re.compile(
        rf"return\s+orbit\s*\(\s*({NUMBER})\s*,\s*({NUMBER})\s*,\s*([1-9][0-9]{{0,4}})\s*\)",
        re.ASCII,
    ),
    validate_args=_validate_orbit,
    compute=_compute_orbit,
    build_plot=_plot_orbit,
    export_card=_export_orbit,
)


def _parse_experiment(code):
    if not isinstance(code, str) or len(code) > 128:
        raise ValueError("Expected return braking(...), return projectile(...), or return orbit(...)")
    text = code.strip()
    for spec in EXPERIMENTS.values():
        match = spec["pattern"].fullmatch(text)
        if match:
            return spec, spec["validate"](*match.groups())
    raise ValueError("Expected return braking(...), return projectile(...), or return orbit(...)")


def validate(code):
    _parse_experiment(code)


def experiment(code, *, device=None, export=False, plot=False):
    spec, _ = _parse_experiment(code)
    import torch
    from lupa.lua54 import LuaRuntime
    device = device or ("cuda" if torch.cuda.is_available() else
                        "mps" if torch.backends.mps.is_available() else "cpu")

    # Strict grammar above excludes expressions, loops, additional calls and arbitrary Lua.
    lua = LuaRuntime(register_eval=False, register_builtins=False, max_memory=2**20)

    def runner(*args):
        data, state = spec["compute"](torch, device, *args)
        if plot:
            spec["plot"](data, state)
        if not export:
            return data, None
        return data, spec["export"](lua, torch, device, data)

    invoke = lua.eval("function(s, name, f) return assert(load(s, 'job', 't', {[name]=f}))() end")
    return invoke(code.strip(), spec["name"], runner)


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


COLAB_GPUS = frozenset({"T4", "L4", "A100"})
_COLAB_START = re.compile(r"^colab(?:\s+|$)", re.ASCII | re.IGNORECASE)
_COLAB_GPU_TOKEN = re.compile(r"^gpu(?::([^\s]*))?(?:\s+([\s\S]*))?$", re.ASCII | re.IGNORECASE)
_LOCAL_ACCEL_START = re.compile(r"^(gpu|cpu)(?:\s+([\s\S]*))?$", re.ASCII | re.IGNORECASE)
_SSH_START = re.compile(r"^ssh(?:\s+([\s\S]*))?$", re.ASCII | re.IGNORECASE)
_SSH_HOST_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._@:-]{0,127}$", re.ASCII)
_SSH_PYTHON_RE = re.compile(r"^[A-Za-z0-9_./~-]{1,128}$", re.ASCII)


def parse_target(text):
    stripped = text.strip()
    if _COLAB_START.match(stripped):
        rest = stripped[5:].strip()
        if not rest:
            raise ValueError("Expected an experiment after colab")
        gpu_match = _COLAB_GPU_TOKEN.match(rest)
        if gpu_match:
            variant, job = gpu_match.group(1), (gpu_match.group(2) or "").strip()
            if variant is None:
                gpu = "T4"
            else:
                gpu = variant.upper()
                if gpu not in COLAB_GPUS:
                    raise ValueError("Unsupported Colab GPU variant; use T4, L4, or A100")
            if not job:
                raise ValueError("Expected an experiment after colab gpu")
            return "colab", gpu, job
        return "colab", None, rest

    ssh_match = _SSH_START.match(stripped)
    if ssh_match:
        job = (ssh_match.group(1) or "").strip()
        if not job:
            raise ValueError("Expected an experiment after ssh")
        return "ssh", None, job

    accel_match = _LOCAL_ACCEL_START.match(stripped)
    if accel_match:
        option = accel_match.group(1).lower()
        job = (accel_match.group(2) or "").strip()
        if not job:
            raise ValueError(f"Expected an experiment after {option}")
        return "local", option, job

    return "local", None, stripped


def parse_colab_command(text):
    mode, option, job = parse_target(text)
    if mode == "colab":
        return True, option, job
    return False, None, text.strip()


def validate_ssh_config(host, remote_python=None):
    host = (host or "").strip()
    if not host:
        raise ValueError("Set DUGERIOR_SSH_HOST to run experiments over SSH")
    if not _SSH_HOST_RE.fullmatch(host):
        raise ValueError("Invalid DUGERIOR_SSH_HOST; use hostname or user@host without spaces or shell characters")
    py = (remote_python or "python3").strip()
    if not _SSH_PYTHON_RE.fullmatch(py):
        raise ValueError("Invalid DUGERIOR_SSH_PYTHON; use a simple executable name or path")
    return host, py


def _classify_ssh_error(returncode, stdout, stderr):
    diag = ((stderr or "") + "\n" + (stdout or "")).lower()
    if any(k in diag for k in ("permission denied", "publickey", "authentication failed", "host key verification failed")):
        return "SSH authentication failed; check SSH key setup and known_hosts"
    if any(k in diag for k in (
        "could not resolve hostname", "name or service not known", "nodename nor servname",
        "connection refused", "no route to host", "network is unreachable",
    )):
        return "SSH connection failed; check host reachability"
    if any(k in diag for k in ("timed out", "timeout")):
        return "SSH execution timed out; retry or run locally"
    if any(k in diag for k in (
        "no module named 'torch'", 'no module named "torch"',
        "no module named 'lupa'", 'no module named "lupa"',
    )):
        return "Remote Python is missing torch or lupa; set DUGERIOR_SSH_PYTHON to the Playground venv"
    if "command not found" in diag or "no such file or directory" in diag:
        return "Remote Python not found; check DUGERIOR_SSH_PYTHON"
    return f"SSH run failed (exit {returncode}); check remote host or run locally"


def _parse_remote_payload(stdout, marker, require_note, label):
    stdout = stdout or ""
    idx = stdout.rfind(marker)
    if idx == -1:
        raise RuntimeError(f"{label} finished without a valid result; retry or run locally")
    try:
        payload, _ = json.JSONDecoder().raw_decode(stdout[idx + len(marker):].lstrip())
    except ValueError as exc:
        raise RuntimeError(f"{label} returned malformed JSON result; retry or run locally") from exc
    if (
        not isinstance(payload, list)
        or len(payload) != 2
        or not isinstance(payload[0], dict)
        or (payload[1] is not None and not isinstance(payload[1], str))
        or (require_note and payload[1] is None)
    ):
        raise RuntimeError(f"{label} returned unexpected result format")
    return payload[0], payload[1]


def _looks_like_experiment(text):
    return any(
        re.match(rf"^return\s+{re.escape(name)}\s*\(", text, re.ASCII)
        for name in EXPERIMENTS
    )


def _colab_env():
    import os
    import ssl

    env = os.environ.copy()
    existing = env.get("SSL_CERT_FILE")
    if existing and os.path.isfile(existing):
        return env
    default_ca = ssl.get_default_verify_paths().cafile
    if default_ca and os.path.isfile(default_ca):
        return env
    candidates = []
    try:
        import certifi
        candidates.append(certifi.where())
    except ImportError:
        pass
    candidates.extend((
        "/etc/ssl/cert.pem",
        "/etc/ssl/certs/ca-certificates.crt",
        "/etc/pki/tls/certs/ca-bundle.crt",
        "/etc/ssl/ca-bundle.pem",
    ))
    for ca in candidates:
        if ca and os.path.isfile(ca):
            env["SSL_CERT_FILE"] = ca
            break
    return env


def _classify_colab_error(returncode, stdout, stderr):
    diag = ((stderr or "") + "\n" + (stdout or "")).lower()
    if any(k in diag for k in (
        "certificate_verify_failed", "ssl:", "sslcertverificationerror", "unable to get local issuer certificate",
    )):
        return "Colab TLS certificate verification failed; set SSL_CERT_FILE or run locally"
    if any(k in diag for k in (
        "unauthorized", "unauthenticated", "invalid_grant", "token expired",
        "not logged in", "login required", "authentication required", "authentication failed",
        "401 ", " 401", "403 ", " 403", "oauth", "credentials not found",
    )):
        return "Colab authentication required; log in to colab CLI and retry"
    if any(k in diag for k in ("timeout", "timed out", "deadline")):
        return "Colab execution timed out (140s limit); try fewer samples or run locally"
    if any(k in diag for k in ("quota", "rate limit", "429", "capacity", "resource exhausted")):
        return "Colab runtime unavailable or quota exceeded; retry later or run locally"
    if any(k in diag for k in (
        "websocket", "connection is already closed", "connection refused",
        "connection reset", "name or service not known", "nodename nor servname", "network", "dns",
    )):
        return "Colab connection failed; retry or run locally"
    if any(k in diag for k in ("lupa", "pip")):
        return "Colab remote setup failed; retry or run locally"
    return f"Colab run failed (exit {returncode}); check colab CLI or run locally"


def _clean_card_str(text, limit=160):
    cleaned = re.sub(r'["\\\x00-\x1f]+', " ", str(text)).strip()
    cleaned = re.sub(r"\s+", " ", cleaned)
    return cleaned[:limit].strip() or "n/a"


def terminal_lua(source, *, export=False, plot=True, include_markdown=None):
    if not isinstance(source, str):
        raise ValueError("source must be a string")
    if include_markdown is not None:
        export = bool(include_markdown)
    from lupa.lua54 import LuaRuntime

    curves = []
    points = []
    rings = []
    readout = []
    title_box = [None]
    cur_curve = []

    def add_point(x, y, z, color, r):
        if len(points) >= 128:
            raise ValueError("scene.point limit exceeded (max 128)")
        points.append({
            "x": round(float(x), 3),
            "y": round(float(y), 3),
            "z": round(float(z), 3),
            "color": str(color),
            "r": round(float(r), 2),
        })

    def start_curve():
        if len(curves) >= 64:
            raise ValueError("scene.curve limit exceeded (max 64)")
        cur_curve.clear()

    def curve_pt(x, y, z):
        if len(cur_curve) >= 256:
            raise ValueError("scene.curve point limit exceeded (max 256)")
        cur_curve.append([round(float(x), 3), round(float(y), 3), round(float(z), 3)])

    def finish_curve(color, width):
        if len(cur_curve) > 0:
            curves.append({
                "color": str(color),
                "width": round(float(width), 2),
                "pts": list(cur_curve),
            })
        cur_curve.clear()

    def add_ring(r, color, z):
        if len(rings) >= 32:
            raise ValueError("scene.ring limit exceeded (max 32)")
        rings.append({
            "r": round(float(r), 3),
            "color": str(color),
            "z": round(float(z), 3),
        })

    def add_metric(label, value):
        if len(readout) >= 6:
            raise ValueError("scene.metric limit exceeded (max 6)")
        readout.append([str(label)[:48], str(value)[:48]])

    def set_title(text):
        title_box[0] = str(text)[:80]

    runner = r"""function(src, add_point, start_curve, curve_pt, finish_curve, add_ring, add_metric, set_title)
  local load, sethook, pack, concat = load, debug.sethook, table.pack, table.concat
  local tostring, type, next, huge = tostring, type, next, math.huge
  local function copy(t) local r = {}; for k, v in next, t do r[k] = v end; return r end
  local out, bytes, cap, printed = {}, 0, 8192, false
  local function emit(s)
    if bytes >= cap then return end
    if #out > 0 then s = "\n" .. s end
    local rem = cap - bytes
    if #s > rem then
      while rem > 0 and s:byte(rem + 1) >= 128 and s:byte(rem + 1) < 192 do rem = rem - 1 end
      s, bytes = s:sub(1, rem), cap
    else
      bytes = bytes + #s
    end
    out[#out + 1] = s
  end
  local function fmt(n, t) local p = {}; for i = 1, n do p[i] = tostring(t[i]) end; return concat(p, "\t") end
  local function num_ok(v) return type(v) == "number" and v == v and v ~= huge and v ~= -huge end
  local function clean_color(c, def)
    if c == nil then return def end
    if type(c) ~= "string" then error("color must be a hex string", 2) end
    if c:match("^#%x%x%x$") or c:match("^#%x%x%x%x%x%x$") then return c end
    error("color must be #rgb or #rrggbb", 2)
  end
  local scene = {
    point = function(x, y, z, color, r)
      if not (num_ok(x) and num_ok(y) and num_ok(z)) then error("scene.point expects finite x, y, z", 2) end
      local c = clean_color(color, "#57dec4")
      local rad = r == nil and 3.5 or r
      if not (num_ok(rad) and rad >= 1 and rad <= 12) then error("scene.point radius must be 1..12", 2) end
      add_point(x, y, z, c, rad)
    end,
    curve = function(pts, color, width)
      if type(pts) ~= "table" then error("scene.curve expects a table of points", 2) end
      local c = clean_color(color, "#57dec4")
      local w = width == nil and 1.5 or width
      if not (num_ok(w) and w >= 0.5 and w <= 4) then error("scene.curve width must be 0.5..4", 2) end
      start_curve()
      local n = #pts
      if n > 256 then error("scene.curve point limit exceeded (max 256)", 2) end
      for i = 1, n do
        local p = pts[i]
        if type(p) ~= "table" then error("scene.curve point must be a table", 2) end
        local px = p[1] ~= nil and p[1] or p.x
        local py = p[2] ~= nil and p[2] or p.y
        local pz = p[3] ~= nil and p[3] or p.z
        if not (num_ok(px) and num_ok(py) and num_ok(pz)) then error("scene.curve point expects finite x, y, z", 2) end
        curve_pt(px, py, pz)
      end
      finish_curve(c, w)
    end,
    ring = function(r, color, z)
      if not (num_ok(r) and r > 0) then error("scene.ring expects finite r > 0", 2) end
      local c = clean_color(color, "#889bad")
      local zv = z == nil and 0 or z
      if not num_ok(zv) then error("scene.ring expects finite z", 2) end
      add_ring(r, c, zv)
    end,
    metric = function(label, value)
      if label == nil or value == nil then error("scene.metric expects label and value", 2) end
      add_metric(tostring(label), tostring(value))
    end,
    title = function(text)
      if type(text) ~= "string" then error("scene.title expects a string", 2) end
      set_title(text)
    end,
  }
  local _setmetatable, _getmetatable, _rawget, _sub = setmetatable, getmetatable, rawget, string.sub
  local function safe_setmetatable(t, mt)
    if type(t) ~= "table" then error("setmetatable expects a table", 2) end
    local cur = _getmetatable(t)
    if cur ~= nil and (type(cur) ~= "table" or _rawget(cur, "__metatable") ~= nil) then
      error("cannot change a protected metatable", 2)
    end
    if mt == nil then return _setmetatable(t, nil) end
    if type(mt) ~= "table" then error("setmetatable expects nil or a table", 2) end
    for k in next, mt do
      if type(k) == "string" and _sub(k, 1, 2) == "__" and k ~= "__index" and k ~= "__newindex" then
        error("unsupported metamethod: " .. k, 2)
      end
    end
    local clean = {}
    local idx = _rawget(mt, "__index")
    if idx ~= nil then
      if type(idx) ~= "table" and type(idx) ~= "function" then error("bad __index metamethod", 2) end
      clean.__index = idx
    end
    local newidx = _rawget(mt, "__newindex")
    if newidx ~= nil then
      if type(newidx) ~= "table" and type(newidx) ~= "function" then error("bad __newindex metamethod", 2) end
      clean.__newindex = newidx
    end
    return _setmetatable(t, clean)
  end
  local env = {
    math = copy(math), string = copy(string), table = copy(table), utf8 = copy(utf8),
    pairs = pairs, next = next, ipairs = ipairs, type = type,
    tonumber = tonumber, tostring = tostring, assert = assert, error = error, select = select,
    setmetatable = safe_setmetatable,
    scene = scene,
    print = function(...) printed = true; if bytes < cap then local t = pack(...); emit(fmt(t.n, t)) end end,
  }
  local fn, err = load("return \n" .. src, "=lua", "t", env)
  if not fn then fn, err = load(src, "=lua", "t", env) end
  if not fn then error(err, 0) end
  sethook(function() error("instruction limit exceeded", 0) end, "", 200000)
  local res = pack(fn())
  sethook()
  if not printed and res.n == 1 and type(res[1]) == "number" and res[1] == res[1] and res[1] ~= huge and res[1] ~= -huge then
    return true, res[1]
  end
  if res.n > 0 then emit(fmt(res.n, res)) end
  return false, concat(out)
end"""
    try:
        lua = LuaRuntime(register_eval=False, register_builtins=False, max_memory=2 * 1024 * 1024, unpack_returned_tuples=True)
        is_num, payload = lua.eval(runner)(
            source, add_point, start_curve, curve_pt, finish_curve, add_ring, add_metric, set_title
        )
    except Exception as exc:
        raise ValueError(str(exc)) from exc

    if curves or points or rings:
        scene_title = title_box[0] or "lua scene"
        data = {
            "experiment": "scene",
            "device": "lua",
            "title": scene_title,
            "readout": readout,
            "counts": {
                "curves": len(curves),
                "points": len(points),
                "rings": len(rings),
            },
        }
        if plot:
            data["curves"] = curves
            data["points"] = points
            data["rings"] = rings
        if export or plot:
            summary = _clean_card_str(f"Lua 3D scene: {scene_title}")
            condition = _clean_card_str(f"curves={len(curves)}, points={len(points)}, rings={len(rings)}, lua")
            if readout:
                result_str = _clean_card_str(", ".join(f"{k}={v}" for k, v in readout[:3]))
            else:
                result_str = _clean_card_str(f"{len(curves)} curves, {len(points)} points, {len(rings)} rings")
            data["markdown"] = (
                "```lua dugerior\nreturn {\n"
                f'  summary = "{summary}",\n'
                f'  condition = "{condition}",\n'
                f'  result = "{result_str}",\n'
                "}\n```\n\n[[playground-scene]]\n\n"
                "Sandboxed Lua 3D scene snapshot.\n"
            )
        return data

    if is_num and isinstance(payload, (int, float)) and not isinstance(payload, bool) and math.isfinite(payload):
        return {"value": payload}
    return {"output": payload}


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

        max_chars = 16384 if plot else 4096
        raw = sys.stdin.read(max_chars + 1)
        if len(raw) > max_chars:
            raise ValueError(f"Input must be <= {max_chars} characters")
        text = raw.strip()
        if not text:
            raise ValueError("Expected return braking(...), return projectile(...), return orbit(...), or a Lua expression")

        export_flag = save or plot or record
        mode, option, job = parse_target(text)

        if mode == "local" and option is None and not _looks_like_experiment(job):
            if plot:
                print(json.dumps(terminal_lua(job, export=True, plot=True)))
                sys.exit(0)
            if record or save:
                res = terminal_lua(job, export=True, plot=False)
                if res.get("experiment") != "scene":
                    raise ValueError("Math mode does not support --export or --record")
                if save:
                    if os.path.exists("scene-run.md"):
                        raise FileExistsError("scene-run.md already exists")
                    with open("scene-run.md", "x", encoding="utf8") as out:
                        out.write(res["markdown"])
                print(json.dumps(res))
                sys.exit(0)
            if re.search(r"\bscene\s*\.", job, re.ASCII):
                print(json.dumps(terminal_lua(job, export=False, plot=False)))
                sys.exit(0)
            if not callable(globals().get("calculate")):
                raise ValueError("Expected return braking(speed, limit, samples) or return projectile(speed, angle_deg, samples)")
            try:
                value = calculate(job)
            except (ValueError, ImportError):
                raise
            except Exception as exc:
                raise ValueError(f"Math evaluation failed: {type(exc).__name__}") from exc
            print(json.dumps({"value": value}))
        else:
            is_registry = _looks_like_experiment(job)
            if is_registry or mode == "local":
                spec, _ = _parse_experiment(job)
                export_file = f"{spec['name']}-run.md"
            else:
                if not job:
                    raise ValueError("Expected an experiment or Lua script")
                export_file = "scene-run.md"
            if mode in ("colab", "ssh"):
                if save and os.path.exists(export_file):
                    raise FileExistsError(f"{export_file} already exists")
                with open(__file__, "r", encoding="utf8") as src:
                    full_src = src.read()

                prefix = "__EXPERIMENT_RESULT_"
                nonce = secrets.token_hex(8)
                marker = f"{prefix}{nonce}:"

                if is_registry:
                    parts = full_src.split("\ndef calculate(", 1)
                    if len(parts) != 2:
                        raise RuntimeError("Failed to read trusted host code")
                    trusted_body = parts[0].rstrip()
                    run_lines = (
                        f"_data, _note = experiment({repr(job)}, export={export_flag!r}, plot={plot!r})\n"
                        + f'print("\\n" + {prefix!r} + {nonce!r} + ":" + json.dumps([_data, _note]), flush=True)\n'
                    )
                else:
                    term_split = full_src.split("\ndef _clean_card_str(", 1)
                    if len(term_split) != 2:
                        raise RuntimeError("Failed to read trusted Lua runner")
                    term_body = term_split[1].split('\nif __name__ == "__main__":', 1)[0].rstrip()
                    trusted_body = (
                        "import json\nimport math\nimport re\nimport sys\n\n"
                        + "def _clean_card_str(" + term_body
                    )
                    run_lines = (
                        f"_data = terminal_lua({repr(job)}, export={export_flag!r}, plot={plot!r})\n"
                        + '_note = _data.get("markdown")\n'
                        + f'print("\\n" + {prefix!r} + {nonce!r} + ":" + json.dumps([_data, _note]), flush=True)\n'
                    )

                if mode == "colab":
                    colab_bin = os.path.expanduser("~/.local/bin/colab")
                    if not (os.path.isfile(colab_bin) and os.access(colab_bin, os.X_OK)):
                        colab_bin = shutil.which("colab")
                    if not colab_bin:
                        raise RuntimeError("Colab CLI not found in ~/.local/bin/colab or PATH")

                    remote_script = (
                        trusted_body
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
                        + run_lines
                    )

                    with tempfile.TemporaryDirectory() as tmpdir:
                        script_path = os.path.join(tmpdir, "experiment_job.py")
                        with open(script_path, "w", encoding="utf8") as tmp:
                            tmp.write(remote_script)
                        cmd = [colab_bin, "run", "--timeout", "140"]
                        if option:
                            cmd.extend(["--gpu", option])
                        cmd.append(script_path)
                        try:
                            proc = subprocess.run(
                                cmd,
                                capture_output=True,
                                text=True,
                                env=_colab_env(),
                                timeout=260,
                                check=False,
                            )
                        except subprocess.TimeoutExpired as exc:
                            raise RuntimeError("Colab run timed out after 260s; retry or run locally") from exc
                        except OSError as exc:
                            raise RuntimeError("Failed to launch colab CLI; check installation and permissions") from exc

                    if proc.returncode != 0:
                        raise RuntimeError(_classify_colab_error(proc.returncode, proc.stdout, proc.stderr))
                    data, note = _parse_remote_payload(proc.stdout, marker, export_flag and is_registry, "Colab")
                else:
                    host, remote_python = validate_ssh_config(
                        os.environ.get("DUGERIOR_SSH_HOST"),
                        os.environ.get("DUGERIOR_SSH_PYTHON"),
                    )
                    remote_script = trusted_body + "\n\n" + run_lines
                    try:
                        proc = subprocess.run(
                            ["ssh", "-o", "BatchMode=yes", "-o", "ConnectTimeout=10", host, remote_python, "-I", "-B", "-"],
                            input=remote_script,
                            capture_output=True,
                            text=True,
                            timeout=180,
                            check=False,
                        )
                    except subprocess.TimeoutExpired as exc:
                        raise RuntimeError("SSH run timed out after 180s; retry or run locally") from exc
                    except OSError as exc:
                        raise RuntimeError("Failed to launch ssh; check installation and permissions") from exc

                    if proc.returncode != 0:
                        raise RuntimeError(_classify_ssh_error(proc.returncode, proc.stdout, proc.stderr))
                    data, note = _parse_remote_payload(proc.stdout, marker, export_flag and is_registry, "SSH")
                if not is_registry and (save or record) and note is None:
                    raise ValueError("Remote Lua script did not produce a scene card for --export/--record")
            else:
                local_device = None
                if option == "cpu":
                    local_device = "cpu"
                elif option == "gpu":
                    import torch
                    if torch.cuda.is_available():
                        local_device = "cuda"
                    elif torch.backends.mps.is_available():
                        local_device = "mps"
                    else:
                        raise ValueError("No local GPU (CUDA or MPS) is available; use cpu, colab, or ssh")
                data, note = experiment(job, device=local_device, export=export_flag, plot=plot)

            if (plot or record) and note is not None:
                data["markdown"] = note
            if save:
                with open(export_file, "x", encoding="utf8") as out:
                    out.write(note)
            print(json.dumps(data))
    except (ValueError, ImportError, FileExistsError, RuntimeError) as error:
        sys.exit(str(error))
