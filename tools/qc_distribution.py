"""Check package structure, then seal its payload with individual SHA-256 digests."""
from pathlib import Path,PurePosixPath
import hashlib,json,os,re,stat,subprocess,unicodedata,zipfile,xml.etree.ElementTree as ET
p=Path("plugins/MiniLegend")
archives=list((p/"dist").glob("*.zip"))
assert len(archives)==1
manifest=json.loads((p/"plugin.json").read_text(encoding="utf-8"))
folder="Liberty Music Software - VST - Liberty Mini Legend/"
guide="Documentation/INSTALLATION-MPC.md"
inventory="Documentation/INVENTAIRE-SHA256.json"
receipt="Documentation/RECETTE-MPC.md"
provenance="Documentation/PROVENANCE-RC.json"
def git_head(path):
 return subprocess.check_output(["git","-C",path,"rev-parse","HEAD"],text=True).strip()
source_sha=git_head(".")
sdk_sha=git_head("sdk")
assert re.fullmatch(r"[0-9a-f]{40}",source_sha) and source_sha==os.environ["GITHUB_SHA"]
assert sdk_sha=="e78bad508a305a92443758eb2bc8b428e9e7a687"
provenance_data={"version":manifest["version"],"release_channel":"RC2","source_commit":source_sha,"sdk_commit":sdk_sha,"commercial_release":False,"physical_mpc_approved":False,"listening_approved":False}
def members(z):
 files={}
 seen=set()
 regular=set()
 for info in z.infolist():
  n=info.filename
  parts=n.rstrip("/").split("/")
  assert n and not n.startswith("/") and "\\" not in n and ":" not in n and all(x not in ("",".","..") for x in parts),n
  # The pinned SDK emits INSTALL.txt and optionally README.md at the root.
  # Permit only these exact regular files, never a subtree under their names.
  assert parts[0] in (folder.rstrip("/"),"Documentation") or (len(parts)==1 and n in ("INSTALL.txt","README.md") and not info.is_dir()),n
  key=unicodedata.normalize("NFC",n.rstrip("/")).casefold()
  assert key not in seen,("duplicate archive member",n)
  seen.add(key)
  mode=stat.S_IFMT(info.external_attr>>16)
  assert not stat.S_ISLNK(info.external_attr>>16),n
  assert mode in (0,stat.S_IFDIR if info.is_dir() else stat.S_IFREG),("unsupported archive member type",n)
  assert not info.flag_bits&1,n
  if not info.is_dir():
   files[n]=info
   regular.add(key)
 for key in seen:
  parts=key.split("/")
  assert not any("/".join(parts[:i]) in regular for i in range(1,len(parts))),("file used as directory",key)
 return files
def record(z,name,info):
 h=hashlib.sha256();size=0
 with z.open(info) as src:
  for block in iter(lambda:src.read(1024*1024),b""):
   h.update(block);size+=len(block)
 assert size==info.file_size
 return {"path":name,"size":size,"sha256":h.hexdigest()}
def strings(v):
 if isinstance(v,str):yield v
 elif isinstance(v,dict):
  for x in v.values():yield from strings(x)
 elif isinstance(v,list):
  for x in v:yield from strings(x)
with zipfile.ZipFile(archives[0],"a",zipfile.ZIP_DEFLATED) as z:
 files=members(z)
 assert inventory not in files and guide not in files and provenance not in files
 # include_visual_qc.py already embeds the hardware acceptance checklist.
 assert receipt in files, "missing hardware acceptance checklist"
 assert z.read(receipt)==Path("docs/mpc-hardware-qualification.md").read_bytes(), "hardware checklist differs from source"
 assert "INSTALL.txt" in files,"missing SDK installation instructions"
 sdk_install=z.read("INSTALL.txt").decode("utf-8")
 assert folder.rstrip("/") in sdk_install and "VST2 Plugins" in sdk_install and manifest["version"] in sdk_install
 packed=json.loads(z.read(folder+"plugin.json"))
 for key in ("name","manufacturer","version","uid","kind","file32","file64"):
  assert packed[key]==manifest[key],key
 ET.fromstring(z.read(folder+"version.xml"))
 for key,cls,machine in (("file32",1,40),("file64",2,183)):
  name=folder+manifest[key]
  with z.open(name) as src:header=src.read(64)
  assert header[:4]==b"\x7fELF" and header[4]==cls and header[5]==1
  assert int.from_bytes(header[16:18],"little")==3 and int.from_bytes(header[18:20],"little")==machine
  assert files[name].file_size>64
 tui=json.loads(z.read(folder+"Plugin Skins/TUI.json"))
 q=json.loads(z.read(folder+"Plugin Skins/Q-Links.json"))
 assert len(tui["pageData"]["tabs"])==13 and len(q["Screen Mode Q-Links"]["map"])==13
 for asset in set(x for x in strings(tui) if x.endswith(".png")):
  assert folder+"Plugin Skins/"+asset in files,asset
 assert "v"+manifest["version"]+" RC2" in Path("docs/installation-mpc.md").read_text(encoding="utf-8").splitlines()[0]
 z.write(Path("docs/installation-mpc.md"),guide)
 z.writestr(provenance,json.dumps(provenance_data,ensure_ascii=False,indent=2)+"\n")
 assert "Aucun résultat physique" in z.read(receipt).decode("utf-8")
 files=members(z)
 records=[record(z,n,files[n]) for n in sorted(files)]
 payload={"version":manifest["version"],"algorithm":"SHA-256","scope":"all regular ZIP members except this inventory","files":records}
 z.writestr(inventory,json.dumps(payload,ensure_ascii=False,indent=2)+"\n")
with zipfile.ZipFile(archives[0]) as z:
 files=members(z)
 assert json.loads(z.read(provenance))==provenance_data
 saved=json.loads(z.read(inventory))
 assert saved["version"]==manifest["version"] and saved["algorithm"]=="SHA-256"
 assert set(files)-{inventory}=={r["path"] for r in saved["files"]}
 assert saved["files"]==[record(z,n,files[n]) for n in sorted(set(files)-{inventory})]
 assert z.testzip() is None
print("PASS: safe ZIP paths, matching manifest, ARM ELF shared objects, skin dependencies, installation guide and",len(records),"verified SHA-256 payload hashes")
