# Playground

AI agents send a bounded Lua call; the host owns the accelerator, validation, and serialization. Markdown cards are never executed as code.

```sh
python3 -m venv ~/.dugerior/playground
~/.dugerior/playground/bin/python -m pip install torch lupa==2.9
~/.dugerior/playground/bin/python -B check.py
node ../cli.js play 'return braking(4, 2, 1024)'
node ../cli.js play 'return projectile(20, 45, 1024)'
```

## Registered experiments

- `return braking(speed, limit, samples)`: synthetic friction grid (`mu = 0.2..0.9`, level surface, no reaction time). Bounds: `0 < speed <= 30` m/s, `0 < limit <= 100` m, even `2 <= samples <= 65536`.
- `return projectile(speed, angle_deg, samples)`: synthetic linear-drag trajectories (`drag = 0..0.08 /s`, `g = 9.81` m/s²). Bounds: `0 < speed <= 50` m/s, `5 <= angle_deg <= 85` deg, even `2 <= samples <= 65536`.
- Bounded local numeric Lua expressions and `local` variables (e.g. `local v = 4; return v^2`).

## Execution targets

| Target | Syntax | Requirements |
| --- | --- | --- |
| Local auto | `return ...` | Auto-detects NVIDIA `cuda` → Apple `mps` → `cpu`. |
| Local explicit | `gpu return ...` / `cpu return ...` | `gpu` requires local CUDA or MPS; `cpu` forces CPU. |
| Google Colab CLI | `colab return ...` / `colab gpu return ...` / `colab gpu:T4\|L4\|A100 return ...` | Signed-in official Colab CLI (`DUGERIOR_COLAB=1` for AI tools). |
| Remote SSH GPU | `ssh return ...` | `DUGERIOR_SSH=1` + `DUGERIOR_SSH_HOST` (optional `DUGERIOR_SSH_PYTHON`, default `python3`), or Obsidian **Settings → Playground**. Useful for ESP32 or thin-client setups. |

## Recording and cards

`memory_playground` returns JSON metrics without writing files. `memory_record` (CLI `record`) saves a compact `lua dugerior` Markdown card (`summary`, `condition`, `result`, numeric metrics, and `rerun`) in a new `run-*` note via the C engine, and optionally appends a plain `[[link]]` or `Brain-Eq: =|≈|≠ [[link]]` relation. Before running a paid Colab GPU job, agents should check `memory_brief` for an existing card with the same `rerun` command.

For standalone notebook runs, open [colab/playground.ipynb](../colab/playground.ipynb). Regenerate it with `python3 notebook.py` after updating `experiment.py`.

## Local Lua Sandbox

Use `Shift+Enter` for multi-line input and run scripts in the local Lua sandbox (`--plot` mode). Local Lua input supports up to 16384 characters and executes with no file or system access. Remote execution remains unchanged.
