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


if __name__ == "__main__":
    try:
        save = sys.argv[1:] == ["--export"]
        plot = sys.argv[1:] == ["--plot"]
        record = sys.argv[1:] == ["--record"]
        data, note = experiment(sys.stdin.read(129), export=save or plot or record, plot=plot)
        if plot or record:
            data["markdown"] = note
        if save:
            with open("braking-run.md", "x", encoding="utf8") as out:
                out.write(note)
        print(json.dumps(data))
    except (ValueError, ImportError, FileExistsError) as error:
        sys.exit(str(error))
