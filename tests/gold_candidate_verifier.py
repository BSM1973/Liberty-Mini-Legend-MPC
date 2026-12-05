"""Synthetic archives only; exercise independent verifier after sealing."""
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import zipfile
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from verify_gold_candidate import verify, INVENTORY, PROVENANCE, FOLDER, DOC, SDK, sha256_file

COMMIT="1"*40

def elf(cls,machine):
    h=bytearray(80)
    h[:6]=b"\x7fELF"+bytes([cls,1])
    h[16:18]=(3).to_bytes(2,"little")
    h[18:20]=machine.to_bytes(2,"little")
    return bytes(h)

def dump(obj):
    return json.dumps(obj).encode()

def fixture(path, case):
    p={"version":"1.0.0","release_channel":"RC2","source_commit":COMMIT,"sdk_commit":SDK,"commercial_release":False,"physical_mpc_approved":False,"listening_approved":False}
    a={**p,"status":"software_checks_passed","professional_workflow":{"preset_cases":603,"state_security_cases":216,"browser_cases":156,"qlink_slots":224,"cross_host_cases":324,"software_only":True}}
    if case=="wrong_source": p["source_commit"]="2"*40
    if case=="wrong_sdk": p["sdk_commit"]="3"*40
    if case=="false_approval": a["physical_mpc_approved"]=True
    if case=="coverage": a["professional_workflow"]["cross_host_cases"]=323
    m={"version":"1.0.0","uid":"LMlg","kind":"instrument","file32":"VST/32.so","file64":"VST/64.so"}
    files={PROVENANCE:dump(p),DOC+"analog-master-approval.json":dump(a),DOC+"INSTALLATION-MPC.md":b"# v1.0.0 RC2\n",DOC+"RECETTE-MPC.md":"Aucun résultat physique\n".encode(),FOLDER+"plugin.json":dump(m),"INSTALL.txt":b"fixture",FOLDER+m["file32"]:elf(1,40),FOLDER+m["file64"]:elf(2,40 if case=="elf" else 183)}
    rows=[{"path":n,"size":len(v),"sha256":hashlib.sha256(v).hexdigest()} for n,v in sorted(files.items())]
    if case=="missing_record": rows.pop()
    if case=="duplicate_record": rows.append(rows[0])
    if case=="size": rows[0]["size"]+=1
    if case=="digest": files["INSTALL.txt"]=b"altered" # same length, changed after sealing
    if case=="missing_file": del files["INSTALL.txt"]
    if case=="extra_file": files[DOC+"unexpected.txt"]=b"unexpected"
    files[INVENTORY]=dump({"version":"1.0.0","algorithm":"SHA-256","scope":"all regular ZIP members except this inventory","files":rows})
    with zipfile.ZipFile(path,"w") as z:
        for name,value in files.items(): z.writestr(name,value)

GROUPS={"valid":{"valid":None},"integrity":{"digest":"digest mismatch","size":"size mismatch"},"inventory":{"missing_record":"inventory coverage","duplicate_record":"inventory coverage","missing_file":"required payload missing","extra_file":"inventory coverage"},"provenance":{"wrong_source":"provenance mismatch","wrong_sdk":"provenance mismatch"},"approval":{"false_approval":"unverified approval","coverage":"qualification coverage"},"binary":{"elf":"ELF mismatch"}}

if __name__=="__main__":
    group=sys.argv[1]
    for case, message in GROUPS[group].items():
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/"candidate.zip"
            fixture(path,case)
            before=sha256_file(path)
            if message:
                with unittest.TestCase().assertRaisesRegex(ValueError,message):
                    verify(path,COMMIT)
            else:
                result=verify(path,COMMIT)
                assert result["integrity_verified"] is True and result["commercial_release"] is False
                assert result["archive_sha256"]==before
            assert sha256_file(path)==before, "verification modified ZIP"
            print("PASS",case)
