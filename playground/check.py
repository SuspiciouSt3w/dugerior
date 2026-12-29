# SPDX-License-Identifier: Apache-2.0
import json
import math
from pathlib import Path
from experiment import (
    EXPERIMENTS,
    calculate,
    experiment,
    parse_colab_command,
    parse_target,
    validate,
    validate_ssh_config,
    _classify_colab_error,
    _classify_ssh_error,
)

assert set(EXPERIMENTS) >= {"braking", "projectile", "orbit"}
for exp_name in ("braking", "projectile", "orbit"):
    spec = EXPERIMENTS[exp_name]
    assert spec["name"] == exp_name
    for key in ("validate", "compute", "plot", "export"):
        assert callable(spec[key])

for invalid in (
    "return os.execute('date')",
    "return braking(1,2,4);while true do end",
    "return braking(1,2,3)",
    "return braking(0,2,1024)",
    "return braking(4,2,65538)",
    "return projectile(0, 45, 1024)",
    "return projectile(51, 45, 1024)",
    "return projectile(20, 4, 1024)",
    "return projectile(20, 86, 1024)",
    "return projectile(20, 45, 3)",
    "return projectile(20, 45, 65538)",
    "return projectile(20, 45, 1024); os.execute('id')",
    "return orbit(0.1, 25, 1024)",
    "return orbit(2.6, 25, 1024)",
    "return orbit(1.0, 86, 1024)",
    "return orbit(1.0, 25, 3)",
    "return orbit(1.0, 25, 65538)",
):
    try:
        validate(invalid)
    except ValueError:
        continue
    raise AssertionError(invalid)

for speed, expected in [(1, (512, 512)), (4, (208, 512)), (8, (0, 0))]:
    job = f"return braking({speed}, 2, 1024)"
    data, note = experiment(job)
    cpu = experiment(job, device="cpu")[0]
    assert data["experiment"] == "braking"
    assert note is None and data == dict(cpu, device=data["device"])
    assert (data["low_friction_pass"], data["high_friction_pass"]) == expected
    _, exported = experiment(job, export=True)
    score = {1: 10, 4: 4, 8: -10}[speed]
    assert exported.startswith(f"---\nbasari: {score}\ndugerior_basari_source: experiment\n---\n")
    assert "hiz:" not in exported
    print(data)

proj_job = "return projectile(20, 45, 1024)"
proj_data, proj_note = experiment(proj_job, export=True, plot=True)
proj_cpu, _ = experiment(proj_job, device="cpu", plot=True)
assert proj_data["experiment"] == "projectile"
assert proj_data["speed_m_s"] == 20 and proj_data["angle_deg"] == 45 and proj_data["samples"] == 1024
assert 0 < proj_data["min_range_m"] < proj_data["max_range_m"]
assert proj_data["max_height_m"] > 0
for key in ("min_range_m", "max_range_m", "max_height_m"):
    assert math.isclose(proj_data[key], proj_cpu[key], rel_tol=1e-4, abs_tol=1e-3), (key, proj_data[key], proj_cpu[key])
trajs = proj_data["trajectories"]
assert len(trajs) == 16 and all(len(curve) == 24 for curve in trajs)
assert all(curve[0] == [0.0, 0.0] and curve[-1][1] == 0.0 and curve[-1][0] > 0 for curve in trajs)
assert len(json.dumps(proj_data)) < 65536
assert "basari:" not in proj_note and "hiz:" not in proj_note
assert "[[projectile-model]]" in proj_note
assert "condition = " in proj_note and "result = " in proj_note
assert 'rerun = "return projectile(20, 45, 1024)",' in proj_note
assert len(proj_note) < 640

small_proj, _ = experiment("return projectile(15, 30, 4)", plot=True)
assert len(small_proj["trajectories"]) == 4

orbit_job = "return orbit(1.0, 25, 1024)"
orbit_data, orbit_note = experiment(orbit_job, export=True, plot=True)
orbit_cpu, _ = experiment(orbit_job, device="cpu", plot=True)
assert orbit_data["experiment"] == "orbit"
assert orbit_data["bound_orbits"] == 1024 and orbit_data["escaped"] == 0 and orbit_data["crashed"] == 0
assert orbit_data["bound_orbits"] == orbit_cpu["bound_orbits"]
assert orbit_data["escaped"] == orbit_cpu["escaped"] and orbit_data["crashed"] == orbit_cpu["crashed"]
for key in ("min_periapsis", "max_apoapsis"):
    assert math.isclose(orbit_data[key], orbit_cpu[key], rel_tol=1e-3, abs_tol=1e-3), (key, orbit_data[key], orbit_cpu[key])
assert len(orbit_data["orbits"]) == 12
assert all(o["status"] == "bound" and len(o["pts"]) == 48 for o in orbit_data["orbits"])
assert len(json.dumps(orbit_data)) < 65536
assert "[[orbit-model]]" in orbit_note and "condition = " in orbit_note and "result = " in orbit_note
assert 'rerun = "return orbit(1, 25, 1024)",' in orbit_note and len(orbit_note) < 640

esc_data, _ = experiment("return orbit(1.6, 20, 256)")
assert esc_data["escaped"] == 256 and esc_data["bound_orbits"] == 0 and esc_data["crashed"] == 0
crash_data, _ = experiment("return orbit(0.4, 15, 256)")
assert crash_data["crashed"] == 256 and crash_data["bound_orbits"] == 0 and crash_data["escaped"] == 0

assert parse_target("return braking(4, 2, 1024)") == ("local", None, "return braking(4, 2, 1024)")
assert parse_target("gpu return braking(4, 2, 1024)") == ("local", "gpu", "return braking(4, 2, 1024)")
assert parse_target("CPU return projectile(20, 45, 1024)") == ("local", "cpu", "return projectile(20, 45, 1024)")
assert parse_target("colab return braking(4, 2, 1024)") == ("colab", None, "return braking(4, 2, 1024)")
assert parse_target("colab gpu return braking(4, 2, 1024)") == ("colab", "T4", "return braking(4, 2, 1024)")
assert parse_target("colab gpu:L4 return projectile(20, 45, 1024)") == ("colab", "L4", "return projectile(20, 45, 1024)")
assert parse_target("ssh return projectile(20, 45, 1024)") == ("ssh", None, "return projectile(20, 45, 1024)")

assert parse_colab_command("return braking(4, 2, 1024)") == (False, None, "return braking(4, 2, 1024)")
assert parse_colab_command("colab return braking(4, 2, 1024)") == (True, None, "return braking(4, 2, 1024)")
assert parse_colab_command("colab gpu return braking(4, 2, 1024)") == (True, "T4", "return braking(4, 2, 1024)")
assert parse_colab_command("colab gpu:t4 return projectile(20, 45, 1024)") == (True, "T4", "return projectile(20, 45, 1024)")
assert parse_colab_command("colab gpu:L4 return projectile(20, 45, 1024)") == (True, "L4", "return projectile(20, 45, 1024)")
assert parse_colab_command("COLAB GPU:a100 return projectile(20, 45, 1024)") == (True, "A100", "return projectile(20, 45, 1024)")
for bad_target in (
    "colab",
    "colab gpu",
    "colab gpu: return braking(4, 2, 1024)",
    "colab gpu:H100 return braking(4, 2, 1024)",
    "colab gpu:v100 return projectile(20, 45, 1024)",
    "gpu",
    "cpu",
    "ssh",
):
    try:
        parse_target(bad_target)
    except ValueError:
        continue
    raise AssertionError(bad_target)

assert validate_ssh_config("user@gpu-pc.local", "~/.dugerior/playground/bin/python") == (
    "user@gpu-pc.local",
    "~/.dugerior/playground/bin/python",
)
assert validate_ssh_config("gpu-box", None) == ("gpu-box", "python3")
for bad_host, bad_py in (
    ("", "python3"),
    ("-oProxyCommand=sh", "python3"),
    ("user@host; rm -rf /", "python3"),
    ("user@host with spaces", "python3"),
    ("user@host", "python3; id"),
    ("user@host", "$(whoami)"),
    ("user@host", "python3 -c 'x'"),
):
    try:
        validate_ssh_config(bad_host, bad_py)
    except ValueError:
        continue
    raise AssertionError((bad_host, bad_py))

assert "authentication failed" in _classify_ssh_error(255, "", "Permission denied (publickey).")
assert "connection failed" in _classify_ssh_error(255, "", "ssh: Could not resolve hostname gpu-pc")
assert "missing torch or lupa" in _classify_ssh_error(1, "", "ModuleNotFoundError: No module named 'torch'")
assert "timed out" in _classify_ssh_error(255, "", "Connection timed out")

here = Path(__file__).parent
book = json.loads((here.parent / "colab" / "playground.ipynb").read_text())
assert "".join(book["cells"][2]["source"]) == (here / "experiment.py").read_text().split('def calculate(', 1)[0]
scope = {"print": lambda *args: None}
for cell in book["cells"][2:5]:
    exec("".join(cell["source"]), scope)
assert scope["job"] == (here / "job.lua").read_text().strip()
assert scope["note"] == experiment(scope["job"], export=True)[1]
print("Portable notebook cells passed")
assert "low_friction_pass = 208," in scope["note"] and len(scope["note"]) < 640
assert "condition = " in scope["note"] and "result = " in scope["note"]
assert 'rerun = "return braking(4, 2, 1024)",' in scope["note"]
assert "csv" not in scope["note"]

assert "TLS certificate" in _classify_colab_error(1, "", "[SSL: CERTIFICATE_VERIFY_FAILED] unable to get local issuer certificate")
assert "connection failed" in _classify_colab_error(1, "", "WebSocketConnectionClosedException: Connection is already closed.")
assert "authentication required" in _classify_colab_error(1, "", "HTTP 401 Unauthorized")
assert "authentication required" not in _classify_colab_error(1, "", "WebSocketConnectionClosedException: Connection is already closed.")
assert "timed out" in _classify_colab_error(1, "", "Timeout waiting for execute_reply")
assert "quota" in _classify_colab_error(1, "", "HTTP 429 resource exhausted")

for expr, expected in [
    ("return 0", 0),
    ("local x = 0\nreturn math.sqrt(x)", 0),
    ("local a = 3\nlocal b = 4\nreturn math.sqrt(a * a + b * b)", 5),
    ("local x = 10\nlocal y = 2\nreturn (x - y) / 4 + 1", 3),
]:
    result = calculate(expr)
    assert not isinstance(result, bool) and result == expected

for bad in (
    "",
    "return 'bad'",
    "return os.execute('date')",
    "return io.open('/etc/passwd')",
    "return load('return 1')()",
    "return _G",
    "return 0 / 0",
    "return math.sqrt(-1)",
    "return 1 / 0",
    "return -1 / 0",
    "return math.huge",
    "while true do end",
    "for i = 1, 5 do end\nreturn 1",
    "repeat until false",
    "return python.eval('1 + 1')",
    "return python.builtins",
):
    try:
        calculate(bad)
    except ValueError:
        continue
    raise AssertionError(bad)
