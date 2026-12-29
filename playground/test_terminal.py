# SPDX-License-Identifier: Apache-2.0
import json
import math
import subprocess
import sys
import time
from pathlib import Path

EXPERIMENT = Path(__file__).resolve().with_name("experiment.py")


def _run(code: str, timeout: float = 5.0) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, "-I", "-B", str(EXPERIMENT), "--plot"],
        input=code,
        text=True,
        capture_output=True,
        timeout=timeout,
    )


def _is_number(value: object) -> bool:
    return isinstance(value, (int, float)) and not isinstance(value, bool)


def _run_json(code: str) -> dict:
    proc = _run(code)
    assert proc.returncode == 0, f"Expected exit 0, got {proc.returncode}: {proc.stderr!r}"
    data = json.loads(proc.stdout)
    assert isinstance(data, dict), f"Expected JSON object, got {type(data).__name__}"
    has_value = "value" in data and data["value"] is not None
    has_output = "output" in data and data["output"] is not None
    assert has_value or has_output, f"Missing value/output in {data!r}"
    if has_value:
        assert _is_number(data["value"]), f"Expected numeric value, got {data['value']!r}"
    if has_output:
        assert isinstance(data["output"], str), f"Expected string output, got {data['output']!r}"
    return data


def _assert_number(data: dict, expected: float) -> None:
    if data.get("value") is not None:
        actual = float(data["value"])
    else:
        actual = float(data["output"].strip())
    assert math.isclose(actual, expected, rel_tol=1e-9, abs_tol=1e-9), (
        f"Expected {expected}, got {actual} ({data!r})"
    )


def _assert_output(data: dict, expected: str) -> None:
    output = data.get("output")
    assert isinstance(output, str), f"Expected string output, got {data!r}"
    assert output.strip() == expected, f"Expected {expected!r}, got {output!r}"


def test_numeric_expressions() -> None:
    _assert_number(_run_json("2 + 3 * 4 - 1.5"), 12.5)
    _assert_number(_run_json("(10 + 2) / 3 + 2 ^ 3"), 12.0)


def test_for_loop() -> None:
    code = """
local total = 0
for i = 1, 10 do
  total = total + i
end
print(total)
"""
    _assert_output(_run_json(code), "55")


def test_class_constructor() -> None:
    code = """
local Counter = {}
Counter.__index = Counter

function Counter.new(value)
  return setmetatable({ value = value }, Counter)
end

function Counter:add(delta)
  self.value = self.value + delta
  return self.value
end

local c = Counter.new(10)
return c:add(5)
"""
    _assert_number(_run_json(code), 15)


def test_functions() -> None:
    code = """
local function fib(n)
  if n <= 1 then
    return n
  end
  return fib(n - 1) + fib(n - 2)
end
print(fib(7))
"""
    _assert_output(_run_json(code), "13")


def test_table() -> None:
    code = """
local t = {10, 20, 30, label = "ok"}
local total = 0
for i = 1, #t do
  total = total + t[i]
end
print(t.label .. ":" .. total)
"""
    _assert_output(_run_json(code), "ok:60")


def test_multiline_print() -> None:
    code = 'print("alpha")\nprint("beta")\nprint("gamma")\n'
    data = _run_json(code)
    assert isinstance(data.get("output"), str)
    assert data["output"].strip().splitlines() == ["alpha", "beta", "gamma"]


def test_over_512_chars() -> None:
    lines = ["local acc = 0"]
    lines.extend(f"local step_{i:02d} = {i}; acc = acc + step_{i:02d}" for i in range(1, 21))
    lines.append("print(acc)")
    code = "\n".join(lines)
    assert len(code) > 512
    _assert_output(_run_json(code), "210")


def test_sandbox_and_reject_os_execute() -> None:
    check_nil = """
if os == nil and io == nil and python == nil and debug == nil and require == nil then
  print("sandbox_ok")
else
  print("sandbox_leak")
end
"""
    _assert_output(_run_json(check_nil), "sandbox_ok")

    proc = _run('os.execute("echo blocked")')
    assert proc.returncode != 0, f"os.execute should fail, got stdout={proc.stdout!r}"
    assert "blocked" not in proc.stdout


def test_infinite_loop_timeout() -> None:
    start = time.monotonic()
    proc = _run("while true do end", timeout=5.0)
    elapsed = time.monotonic() - start
    assert proc.returncode != 0, "Infinite loop must exit nonzero"
    assert elapsed < 5.0, f"Infinite loop took {elapsed:.2f}s"


def main() -> None:
    for test in (
        test_numeric_expressions,
        test_for_loop,
        test_class_constructor,
        test_functions,
        test_table,
        test_multiline_print,
        test_over_512_chars,
        test_sandbox_and_reject_os_execute,
        test_infinite_loop_timeout,
    ):
        test()


if __name__ == "__main__":
    main()
