import json
from pathlib import Path
import subprocess
import sys
import tempfile

BRIDGE_SOURCE = r'''from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent


def yolla(cmd, metin=""):
    text = cmd.strip()
    if text == "betik -":
        match = re.search(
            r'kart\.oku\(\s*"[^"]*"\s*,\s*(\d+)\s*,\s*(\d+)\s*\)',
            metin,
        )
        if not match:
            raise ValueError(f"Unsupported betik script: {metin!r}")
        offset = int(match.group(1))
        length = int(match.group(2))
        raw = (ROOT / "Demo.md").read_bytes()
        return "MD:" + raw[offset : offset + length].hex()
    if text.startswith("yaz "):
        name = text[4:].strip()
        if name.endswith(".md"):
            name = name[:-3]
        data = metin.encode("utf-8") if isinstance(metin, str) else metin
        (ROOT / f"{name}.md").write_bytes(data)
        return "OK"
    rows = ["x\ty\tscore\tchunks\tnote"]
    for path in sorted(ROOT.glob("*.md")):
        size = path.stat().st_size
        chunks = max(1, (size + 1023) // 1024)
        rows.append(f"0\t0\t1\t{chunks}\t{path.stem}")
    return "\n".join(rows)
'''

DEMO_MARKDOWN = (
    "---\n"
    "title: Demo\n"
    "tags:\n"
    "  - smoke\n"
    "  - board\n"
    "author: test\n"
    "---\n\n"
    "# Demo Note\n\n"
    "Verbatim round-trip smoke test note with YAML frontmatter and inert Lua.\n\n"
    "```lua\n"
    "-- Inert embedded Lua block (must never execute)\n"
    "local function inert_demo(name)\n"
    '  local raw = kart.oku(name .. ".md", 0, 1024)\n'
    '  return "MD:" .. tostring(raw)\n'
    "end\n"
    + "".join(
        f"-- payload line {i:02d}: keep exact bytes, quotes 'a' \"b\", escapes \\068\\101\\109\\111\n"
        for i in range(20)
    )
    + "```\n\n"
    "End of Demo note.\n"
)


def run_pack(bridge_path, action, archive_path, *args):
    cmd = [
        sys.executable,
        "-I",
        "-B",
        "obsidian/memory_pack.py",
        str(bridge_path),
        action,
        str(archive_path),
        *args,
    ]
    return subprocess.run(cmd, capture_output=True, text=True, check=False)


def main():
    expected_bytes = DEMO_MARKDOWN.encode("utf-8")
    assert len(expected_bytes) > 1024

    with tempfile.TemporaryDirectory() as tmpdir:
        root = Path(tmpdir)
        bridge_path = root / "bridge.py"
        demo_path = root / "Demo.md"
        archive_path = root / "archive.pack"

        bridge_path.write_text(BRIDGE_SOURCE, encoding="utf-8")
        demo_path.write_bytes(expected_bytes)

        pub = run_pack(bridge_path, "board-publish", archive_path, "Demo")
        assert pub.returncode == 0, f"board-publish failed: {pub.stdout}\n{pub.stderr}"
        assert archive_path.exists(), "archive was not created"

        demo_path.unlink()
        assert not demo_path.exists()

        prev = run_pack(bridge_path, "board-preview", archive_path)
        assert prev.returncode == 0, f"board-preview failed: {prev.stdout}\n{prev.stderr}"
        preview_data = json.loads(prev.stdout)
        digest = preview_data["digest"]
        assert isinstance(digest, str) and digest, f"Missing digest: {preview_data!r}"

        wrong_digest = digest[:-1] + ("0" if digest[-1] != "0" else "1")
        bad = run_pack(bridge_path, "board-import", archive_path, wrong_digest)
        assert bad.returncode != 0, "board-import accepted wrong digest"
        assert not demo_path.exists(), "wrong digest should not restore Demo.md"

        imp = run_pack(bridge_path, "board-import", archive_path, digest)
        assert imp.returncode == 0, f"board-import failed: {imp.stdout}\n{imp.stderr}"
        assert demo_path.exists(), "Demo.md was not restored"
        assert demo_path.read_bytes() == expected_bytes, "Restored Markdown differs"

        dup = run_pack(bridge_path, "board-import", archive_path, digest)
        assert dup.returncode != 0, "board-import accepted duplicate note"
        assert demo_path.read_bytes() == expected_bytes, "Duplicate attempt altered Demo.md"


if __name__ == "__main__":
    main()
