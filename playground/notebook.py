# SPDX-License-Identifier: Apache-2.0
"""Build a self-contained Colab notebook from the tested Lua job and runner."""
import json
from pathlib import Path

here = Path(__file__).parent


def cell(text, kind="code"):
    fields = dict(outputs=[], execution_count=None) if kind == "code" else {}
    return dict(cell_type=kind, metadata={}, source=text.splitlines(True), **fields)


cells = [
    cell("# Dugerior Playground · physics simulations\nChoose a GPU runtime for CUDA. CPU also works. "
         "Paste an AI-generated Lua job below: `return braking(speed, limit, samples)` or `return projectile(speed, angle_deg, samples)`. "
         "No vault upload, AI account or key required. These synthetic examples do not validate a physical robot.", "markdown"),
    cell("%pip -q install lupa==2.9"),
    cell((here / "experiment.py").read_text().split('def calculate(', 1)[0]),
    cell('job = ' + repr((here / "job.lua").read_text().strip())),
    cell('data, note = experiment(job, export=True)\nprint(data)'),
    cell('from google.colab import files\nwith open("braking-run.md", "x", encoding="utf8") as f:\n'
         '    f.write(note)\nfiles.download("braking-run.md")'),
]
book = dict(cells=cells, nbformat=4, nbformat_minor=0,
            metadata=dict(kernelspec=dict(name="python3", display_name="Python 3")))
(here.parent / "colab" / "playground.ipynb").write_text(json.dumps(book, indent=1) + "\n")
