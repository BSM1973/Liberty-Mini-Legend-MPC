"""Read-only independent verification of a sealed RC2 package; not a release approval."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import stat
import unicodedata
import zipfile

DOC = "Documentation/"
INVENTORY = DOC + "INVENTAIRE-SHA256.json"
PROVENANCE = DOC + "PROVENANCE-RC.json"
FOLDER = "Liberty Music Software - VST - Liberty Mini Legend/"
SDK = "e78bad508a305a92443758eb2bc8b428e9e7a687"

def require(condition, message):
    if not condition:
        raise ValueError(message)

def sha256_file(path):
    with open(path, "rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()

def verify(path, expected_commit):
    require(bool(re.fullmatch(r"[0-9a-f]{40}", expected_commit)), "invalid expected commit")
    with zipfile.ZipFile(path, "r") as z:
        files, keys, regular = {}, set(), set()
        for info in z.infolist():
            name = info.filename
            parts = name.rstrip("/").split("/")
            require(all(p not in ("", ".", "..") for p in parts) and "\\" not in name and ":" not in name, "unsafe path")
            require(parts[0] in (FOLDER.rstrip("/"), "Documentation") or (name in ("INSTALL.txt", "README.md") and not info.is_dir()), "unexpected root")
            key = unicodedata.normalize("NFC", name.rstrip("/")).casefold()
            require(key not in keys, "duplicate path")
            keys.add(key)
            mode = stat.S_IFMT(info.external_attr >> 16)
            require(mode in (0, stat.S_IFDIR if info.is_dir() else stat.S_IFREG) and not info.flag_bits & 1, "unsupported member")
            if not info.is_dir():
                files[name] = info
                regular.add(key)
        for key in keys:
            parts = key.split("/")
            require(not any("/".join(parts[:i]) in regular for i in range(1,len(parts))), "file/directory conflict")
        required = {INVENTORY, PROVENANCE, DOC+"INSTALLATION-MPC.md", DOC+"RECETTE-MPC.md", DOC+"analog-master-approval.json", FOLDER+"plugin.json", "INSTALL.txt"}
        require(required <= files.keys(), "required payload missing")
        inv = json.loads(z.read(INVENTORY))
        require(inv["version"] == "1.0.0" and inv["algorithm"] == "SHA-256" and inv["scope"] == "all regular ZIP members except this inventory", "inventory metadata")
        records = inv["files"]
        names = [r["path"] for r in records]
        require(len(names) == len(set(names)) and set(names) == set(files)-{INVENTORY}, "inventory coverage")
        for record in records:
            name = record["path"]
            info = files[name]
            require(type(record["size"]) is int and record["size"] == info.file_size, "size mismatch: "+name)
            with z.open(info) as stream:
                digest = hashlib.file_digest(stream,"sha256").hexdigest()
            require(record["sha256"] == digest, "digest mismatch: "+name)
        provenance = json.loads(z.read(PROVENANCE))
        expected = {"version":"1.0.0","release_channel":"RC2","source_commit":expected_commit,"sdk_commit":SDK,"commercial_release":False,"physical_mpc_approved":False,"listening_approved":False}
        require(provenance == expected and all(provenance[k] is False for k in ("commercial_release","physical_mpc_approved","listening_approved")), "provenance mismatch")
        approval = json.loads(z.read(DOC+"analog-master-approval.json"))
        require(approval["version"] == "1.0.0" and approval["release_channel"] == "RC2" and approval["status"] == "software_checks_passed", "approval metadata")
        require(all(approval[k] is False for k in ("commercial_release","physical_mpc_approved","listening_approved")), "unverified approval")
        require(approval["professional_workflow"] == {"preset_cases":603,"state_security_cases":216,"browser_cases":156,"qlink_slots":224,"cross_host_cases":324,"software_only":True}, "qualification coverage")
        manifest = json.loads(z.read(FOLDER+"plugin.json"))
        require(manifest["version"]=="1.0.0" and manifest["uid"]=="LMlg" and manifest["kind"]=="instrument", "manifest identity")
        for field, cls, machine in (("file32",1,40),("file64",2,183)):
            with z.open(FOLDER+manifest[field]) as stream:
                h = stream.read(64)
            require(len(h)==64 and h[:6]==b"\x7fELF"+bytes([cls,1]) and int.from_bytes(h[16:18],"little")==3 and int.from_bytes(h[18:20],"little")==machine, "ELF mismatch")
        require("v1.0.0 RC2" in z.read(DOC+"INSTALLATION-MPC.md").decode("utf-8").splitlines()[0], "installation version")
        require("Aucun résultat physique" in z.read(DOC+"RECETTE-MPC.md").decode("utf-8"), "hardware status")
    return {"archive":Path(path).name,"archive_sha256":sha256_file(path),"source_commit":expected_commit,"payload_files":len(records),"integrity_verified":True,"commercial_release":False,"physical_mpc_approved":False,"listening_approved":False}

if __name__ == "__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("archive",type=Path)
    p.add_argument("--expected-commit",required=True)
    args=p.parse_args()
    print(json.dumps(verify(args.archive,args.expected_commit),ensure_ascii=False,indent=2))
