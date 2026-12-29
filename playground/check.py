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
assert "".join(book["cells"][2]["source"]) == (here / "experiment.py").read_text().split('if __name__ ==')[0]
scope = {"print": lambda *args: None}
for cell in book["cells"][2:5]:
    exec("".join(cell["source"]), scope)
assert scope["job"] == (here / "job.lua").read_text().strip()
assert scope["note"] == experiment(scope["job"], export=True)[1]
print("Portable notebook cells passed")
assert "low_friction_pass = 208," in scope["note"] and len(scope["note"]) < 512
assert "csv" not in scope["note"]
