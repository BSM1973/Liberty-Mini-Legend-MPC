"""Repair only the missing Plotter field in the exact verified RC2 ZIP.
Preserve ordered JSON and duplicate overlay version keys; preserve DSP binaries.
Output is an evaluation repair, not the previously certified RC2 archive.
"""
import argparse
from copy import copy
import hashlib
import json
from pathlib import Path
import re
import zipfile

EXPECTED="80361e14cb47de07d8032fa14a963a09fb5574b62f17578e38c00bf9c0031c64"
FOLDER="Liberty Music Software - VST - Liberty Mini Legend/"
TUI=FOLDER+"Plugin Skins/TUI.json"
INV="Documentation/INVENTAIRE-SHA256.json"
NOTE="Documentation/UI-REPAIR.json"
FIELDS=("version","backgroundColour","lineColourStart","lineColourEnd","horizLineGradient","lineWidth","fillColourStart","fillColourEnd","horizFillGradient","fillZero","dataHandle")
def check(data):
    parsed=json.loads(data)
    plots=[]
    def walk(v):
        if isinstance(v,dict):
            if v.get("type")=="Plotter" and "data" in v:
                plots.append(v["data"])
            for x in v.values(): walk(x)
        elif isinstance(v,list):
            for x in v: walk(x)
    walk(parsed)
    assert len(plots)==4, len(plots)
    for p in plots:
        assert all(k in p for k in FIELDS), [k for k in FIELDS if k not in p]
        assert type(p["horizFillGradient"]) is bool
        assert list(p)[:len(FIELDS)]==list(FIELDS),list(p)
    assert len(parsed["pageData"]["tabs"])==13
    print("PASS four Plotter schemas and 13 tabs")

def fix(data):
    # A textual insertion is essential: json.dumps(json.loads(...)) destroys
    # the intentional repeated version keys in the native overlay objects.
    pattern=rb'("fillColourEnd"\s*:\s*"00000000",)(\s*)("fillZero"\s*:)'
    def insert(m):
        return m[1]+m[2]+b'"horizFillGradient": false,'+m[2]+m[3]
    patched,n=re.subn(pattern,insert,data)
    assert n==4,n
    check(patched)
    assert patched.count(b'"version"')==data.count(b'"version"')
    return patched

def sha(data):
    return hashlib.sha256(data).hexdigest()

def repair(source,destination,repair_commit):
    with open(source,"rb") as f: assert hashlib.file_digest(f,"sha256").hexdigest()==EXPECTED
    assert re.fullmatch(r"[0-9a-f]{40}",repair_commit)
    with zipfile.ZipFile(source) as src:
        assert src.testzip() is None
        original=src.read(TUI)
        try:
            check(original)
        except AssertionError as e:
            assert "horizFillGradient" in str(e),str(e)
            print("PASS original RC2 reproduces missing field",str(e))
        else:
            raise AssertionError("Original did not reproduce defect")
        patched=fix(original)
        inv=json.loads(src.read(INV))
        records={r["path"]:r for r in inv["files"]}
        assert len(records)==393
        assert set(records)=={i.filename for i in src.infolist() if not i.is_dir()}-{INV}
        for name,r in records.items():
            raw=src.read(name)
            assert len(raw)==r["size"] and sha(raw)==r["sha256"],name
        note={"repair":"RC2 UI hotfix 1","base_archive_sha256":EXPECTED,"base_source_commit":"2275cbfe3dc1a027f8ce02dcd5a5292a3f1928e1","repair_source_commit":repair_commit,"modified_plugin_files":[TUI],"physical_mpc_approved":False,"commercial_release":False,"listening_approved":False}
        note_bytes=(json.dumps(note,indent=2)+"\n").encode()
        records[TUI]={"path":TUI,"size":len(patched),"sha256":sha(patched)}
        records[NOTE]={"path":NOTE,"size":len(note_bytes),"sha256":sha(note_bytes)}
        inv["files"]=[records[n] for n in sorted(records)]
        destination.mkdir(parents=True,exist_ok=True)
        output=destination/"Liberty-Mini-Legend-v1.0.0-RC2-UI-HOTFIX1-MPC.zip"
        with zipfile.ZipFile(output,"w",zipfile.ZIP_DEFLATED) as dst:
            for info in src.infolist():
                if info.filename==INV: continue
                dst.writestr(copy(info),patched if info.filename==TUI else src.read(info))
            dst.writestr(NOTE,note_bytes)
            dst.writestr(INV,json.dumps(inv,ensure_ascii=False,indent=2)+"\n")
        with zipfile.ZipFile(output) as dst:
            assert dst.testzip() is None
            check(dst.read(TUI))
            assert set(records)=={i.filename for i in dst.infolist() if not i.is_dir()}-{INV}
            for name,r in records.items():
                raw=dst.read(name)
                assert len(raw)==r["size"] and sha(raw)==r["sha256"],name
            for name in src.namelist():
                if name not in (TUI,INV): assert dst.read(name)==src.read(name),name
            print("PASS all original files unchanged except TUI and inventory; DSP identical")
        (destination/"TUI.json").write_bytes(patched)
        with open(output,"rb") as f:
            print("Repaired ZIP SHA256:",hashlib.file_digest(f,"sha256").hexdigest())
        print("PASS UI hotfix package:",output)

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("source",type=Path)
    p.add_argument("destination",type=Path)
    p.add_argument("--repair-commit",required=True)
    a=p.parse_args()
    repair(a.source,a.destination,a.repair_commit)
