"""Synthetic fixtures for the real RC2 distribution seal; never a release artifact."""
import hashlib
import json
import os
from pathlib import Path
import runpy
import stat
import sys
import tempfile
from unittest.mock import patch
import zipfile

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools/qc_distribution.py"
MANIFEST = json.loads((ROOT / "plugins/MiniLegend/plugin.json").read_text(encoding="utf-8"))
FOLDER = "Liberty Music Software - VST - Liberty Mini Legend/"
DOC = "Documentation/"
SOURCE = "1" * 40
SDK = "e78bad508a305a92443758eb2bc8b428e9e7a687"

def elf(cls, machine):
    h = bytearray(80)
    h[:6] = b"\x7fELF" + bytes([cls, 1])
    h[16:18] = (3).to_bytes(2, "little")
    h[18:20] = machine.to_bytes(2, "little")
    return bytes(h)

def exercise(case):
    with tempfile.TemporaryDirectory() as tmp:
        prev = Path.cwd()
        try:
            os.chdir(tmp)
            p = Path("plugins/MiniLegend")
            (p / "dist").mkdir(parents=True)
            (p / "plugin.json").write_text(json.dumps(MANIFEST), encoding="utf-8")
            Path("docs").mkdir()
            receipt = "Aucun résultat physique — fixture.\n"
            Path("docs/mpc-hardware-qualification.md").write_text(receipt, encoding="utf-8")
            Path("docs/installation-mpc.md").write_text("# v" + MANIFEST["version"] + " RC2\n", encoding="utf-8")
            archive = p / "dist/fixture.zip"
            packed = dict(MANIFEST)
            if case == "manifest":
                packed["uid"] = "wrong"
            with zipfile.ZipFile(archive, "w") as z:
                z.writestr("INSTALL.txt", FOLDER + " VST2 Plugins " + MANIFEST["version"])
                z.writestr(FOLDER + "plugin.json", json.dumps(packed))
                z.writestr(FOLDER + "version.xml", "<version/>")
                z.writestr(FOLDER + MANIFEST["file32"], elf(1, 40))
                z.writestr(FOLDER + MANIFEST["file64"], elf(2, 40 if case == "elf" else 183))
                z.writestr(FOLDER + "Plugin Skins/TUI.json", json.dumps({"pageData": {"tabs": [{} for _ in range(13)]}, "asset": "fixture.png"}))
                z.writestr(FOLDER + "Plugin Skins/Q-Links.json", json.dumps({"Screen Mode Q-Links": {"map": [{} for _ in range(13)]}}))
                if case != "asset":
                    z.writestr(FOLDER + "Plugin Skins/fixture.png", b"fixture, not a real image")
                if case != "receipt_missing":
                    z.writestr(DOC + "RECETTE-MPC.md", receipt if case != "receipt" else receipt + "changed")
                if case == "traversal":
                    z.writestr(DOC + "../outside.txt", b"bad")
                if case == "duplicate":
                    z.writestr(DOC + "recette-mpc.MD", receipt)
                if case == "symlink":
                    info = zipfile.ZipInfo(DOC + "link")
                    info.create_system = 3
                    info.external_attr = (stat.S_IFLNK | 0o777) << 16
                    z.writestr(info, "outside.txt")
                if case == "file_parent":
                    z.writestr(DOC + "conflict", b"file")
                    z.writestr(DOC + "CONFLICT/child.txt", b"child")
                if case == "special":
                    info = zipfile.ZipInfo(DOC + "fifo")
                    info.create_system = 3
                    info.external_attr = (stat.S_IFIFO | 0o600) << 16
                    z.writestr(info, b"")
                if case == "presealed":
                    z.writestr(DOC + "INVENTAIRE-SHA256.json", "{}")
            def fake_git(args, **kwargs):
                assert args[0] == "git" and args[-2:] == ["rev-parse", "HEAD"]
                return (("2" * 40 if case == "source" else SOURCE) if args[2] == "." else ("3" * 40 if case == "sdk" else SDK)) + "\n"
            try:
                with patch.dict(os.environ, {"GITHUB_SHA": SOURCE}), patch("subprocess.check_output", side_effect=fake_git):
                    runpy.run_path(str(SCRIPT), run_name="__main__")
            except AssertionError as exc:
                if case == "valid":
                    raise
                # Check that the actual seal rejected this fixture before final inventory.
                with zipfile.ZipFile(archive) as z:
                    if case != "presealed":
                        assert DOC + "INVENTAIRE-SHA256.json" not in z.namelist()
                if case == "file_parent":
                    assert "file used as directory" in str(exc)
                if case == "special":
                    assert "unsupported archive member type" in str(exc)
                print("PASS rejected", case, str(exc))
                return
            assert case == "valid", "unsafe fixture accepted: " + case
            with zipfile.ZipFile(archive) as z:
                inv = json.loads(z.read(DOC + "INVENTAIRE-SHA256.json"))
                prov = json.loads(z.read(DOC + "PROVENANCE-RC.json"))
                assert prov["source_commit"] == SOURCE and prov["sdk_commit"] == SDK
                assert prov["release_channel"] == "RC2"
                assert prov["commercial_release"] is False
                assert prov["physical_mpc_approved"] is False and prov["listening_approved"] is False
                assert set(r["path"] for r in inv["files"]) == set(z.namelist()) - {DOC + "INVENTAIRE-SHA256.json"}
                for r in inv["files"]:
                    payload = z.read(r["path"])
                    assert r["size"] == len(payload) and r["sha256"] == hashlib.sha256(payload).hexdigest()
            print("PASS valid fixture sealed and independently verified")
        finally:
            os.chdir(prev)

GROUPS = {
    "valid": ["valid"],
    "paths": ["traversal", "duplicate", "symlink", "file_parent", "special"],
    "documentation": ["receipt", "receipt_missing", "presealed"],
    "binaries": ["manifest", "elf"],
    "resources": ["asset"],
    "provenance": ["source", "sdk"],
}
if __name__ == "__main__":
    for case in GROUPS[sys.argv[1]]:
        exercise(case)
