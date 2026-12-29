# SPDX-License-Identifier: Apache-2.0
import json
from pathlib import Path
from experiment import experiment, validate

for invalid in ("return os.execute('date')", "return braking(1,2,4);while true do end",
                "return braking(1,2,3)", "return braking(0,2,1024)", "return braking(4,2,65538)"):
    try:
        validate(invalid)
    except ValueError:
        continue
    raise AssertionError(invalid)

for speed, expected in [(1, (512, 512)), (4, (208, 512)), (8, (0, 0))]:
    job = f"return braking({speed}, 2, 1024)"
    data, note = experiment(job)
    cpu = experiment(job, device="cpu")[0]
    assert note is None and data == dict(cpu, device=data["device"])
    assert (data["low_friction_pass"], data["high_friction_pass"]) == expected
    print(data)

here = Path(__file__).parent
book = json.loads((here.parent / "colab" / "playground.ipynb").read_text())
assert "".join(book["cells"][2]["source"]) == (here / "experiment.py").read_text().split('def calculate(', 1)[0]
scope = {"print": lambda *args: None}
for cell in book["cells"][2:5]:
    exec("".join(cell["source"]), scope)
assert scope["job"] == (here / "job.lua").read_text().strip()
assert scope["note"] == experiment(scope["job"], export=True)[1]
print("Portable notebook cells passed")
assert "low_friction_pass = 208," in scope["note"] and len(scope["note"]) < 512
assert "csv" not in scope["note"]

from experiment import calculate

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
