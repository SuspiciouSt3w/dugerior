import json, stat, subprocess, sys, tempfile, unittest, zipfile
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "obsidian" / "memory_pack.py"

def run_cli(*args):
    return subprocess.run([sys.executable, str(SCRIPT), *map(str, args)], capture_output=True, text=True)

def clone_zip(src_path, dst_path, replace=None, extra=None):
    with zipfile.ZipFile(src_path) as s, zipfile.ZipFile(dst_path, "w") as d:
        for n in s.namelist():
            d.writestr(n, replace[n] if replace and n in replace else s.read(n))
        for k, v in (extra or []):
            d.writestr(k, v)

class TestMemoryPack(unittest.TestCase):
    def setUp(self):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        self.tmp = Path(td.name)
        self.root = self.tmp / "vault"
        self.root.mkdir()
        self.a = "# Başlık — 日本語\nSee [[b]] and [ref](b.md)\n"
        self.b = "Backlink [[a]] & [web](https://example.com)\n"
        for name, body in (("a.md", self.a), ("b.md", self.b), ("secret.md", "UNSELECTED\n")):
            (self.root / name).write_text(body, encoding="utf-8")
        self.pkg = self.tmp / "pack.dugerior.zip"
        r = run_cli("publish", self.root, self.pkg, "a.md", "b.md")
        self.assertEqual(r.returncode, 0, r.stderr)

    def test_publish_inspect_import_utf8_links_selection(self):
        with zipfile.ZipFile(self.pkg) as zf:
            self.assertEqual(set(zf.namelist()), {"manifest.json", "notes/a.md", "notes/b.md"})
        ins = run_cli("inspect", self.pkg)
        self.assertEqual(ins.returncode, 0, ins.stderr)
        self.assertIsInstance(json.loads(ins.stdout), dict)
        self.assertNotIn("secret.md", ins.stdout)
        dest = self.tmp / "imported"
        self.assertEqual(run_cli("import", self.pkg, dest).returncode, 0)
        got = {p.name: p.read_text(encoding="utf-8") for p in dest.rglob("*.md")}
        self.assertEqual(got, {"a.md": self.a, "b.md": self.b})

    def test_no_overwrite_on_reimport(self):
        dest = self.tmp / "reimport"
        self.assertEqual(run_cli("import", self.pkg, dest).returncode, 0)
        f = next(dest.rglob("a.md"))
        f.write_text("LOCAL_EDIT", encoding="utf-8")
        self.assertNotEqual(run_cli("import", self.pkg, dest).returncode, 0)
        self.assertEqual(f.read_text(encoding="utf-8"), "LOCAL_EDIT")

    def test_symlink_and_traversal_rejected(self):
        out = self.tmp / "outside.md"
        out.write_text("OUTSIDE\n", encoding="utf-8")
        (self.root / "sym.md").symlink_to(out)
        for bad in ("sym.md", "../outside.md", out):
            self.assertNotEqual(run_cli("publish", self.root, self.tmp / "x.dugerior.zip", bad).returncode, 0)
        clone_zip(self.pkg, self.tmp / "trav.dugerior.zip", extra=[("../escape.md", "BAD")])
        self.assertNotEqual(run_cli("import", self.tmp / "trav.dugerior.zip", self.tmp / "tout").returncode, 0)
        self.assertFalse((self.tmp / "escape.md").exists())
        zi = zipfile.ZipInfo("notes/link.md")
        zi.external_attr = (stat.S_IFLNK | 0o777) << 16
        clone_zip(self.pkg, self.tmp / "symz.dugerior.zip", extra=[(zi, "../outside.md")])
        self.assertNotEqual(run_cli("import", self.tmp / "symz.dugerior.zip", self.tmp / "sout").returncode, 0)

    def test_tamper_and_no_code_execution(self):
        clone_zip(self.pkg, self.tmp / "tamp.dugerior.zip", replace={"notes/a.md": b"TAMPERED"})
        tout = self.tmp / "tamp_out"
        self.assertNotEqual(run_cli("import", self.tmp / "tamp.dugerior.zip", tout).returncode, 0)
        self.assertFalse(tout.exists() and any(tout.rglob("*.md")))
        pwn = self.tmp / "pwned"
        code = f"$(touch {pwn})\n!!python/object/apply:os.system ['touch {pwn}']\n__import__('os').system('touch {pwn}')\n"
        (self.root / "exec.md").write_text(code, encoding="utf-8")
        epkg = self.tmp / "exec.dugerior.zip"
        for args in (("publish", self.root, epkg, "exec.md"), ("inspect", epkg), ("import", epkg, self.tmp / "eout")):
            self.assertEqual(run_cli(*args).returncode, 0)
        self.assertFalse(pwn.exists())

if __name__ == "__main__":
    unittest.main()
