# Playground alpha

The agent supplies a bounded Lua call. The host runs a synthetic braking model on CUDA, Apple MPS or CPU, in that order. No general Lua execution, cloud credentials or device access are required. Use a Python installation supported by PyTorch.

```sh
python3 -m venv ~/.dugerior/playground
~/.dugerior/playground/bin/python -m pip install torch lupa==2.9
~/.dugerior/playground/bin/python check.py
node ../cli.js play 'return braking(4, 2, 1024)'
```

The arguments are speed in m/s, distance limit in m and an even sample count. The synthetic friction grid spans 0.2–0.9. A pass means stopping within the limit assuming constant friction on flat ground with no reaction time. This example cannot validate real brakes.

`memory_playground` returns counts. `memory_record` (CLI `record`) reruns the job and writes a new Markdown snapshot using the C engine. The Lua table holds numbers, including zero. Re-run with changed inputs to create another snapshot. Only the visual preview requests sampled distances. No raw trial log is stored.

For Colab open [the notebook](../colab/playground.ipynb), select a runtime and run the cells. Change the Lua call in the job cell. Download the Markdown file from the last cell. No automatic connection to a hosted runtime is included. Regenerate the notebook with `python3 notebook.py` after changing the runner.
