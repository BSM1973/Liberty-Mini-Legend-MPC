"""Remove SONS only, from the exact user-approved TOUCH PRO archive."""
import argparse,hashlib,io,json,zipfile
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from touch_layout import load,dump,enc
BASE="f56224f2245eddc39e6d1d1baa1f9e68f5889db1a4d5f8df22c100c002c59e37"
SKIN="Liberty Music Software - VST - Liberty Mini Legend/Plugin Skins/"
TUI=SKIN+"TUI.json";Q=SKIN+"Q-Links.json";INV="Documentation/INVENTAIRE-SHA256.json";QA="Documentation/TOUCH-32-QA.json";README="Documentation/TOUCH-32-README.txt"
def sha(b):return hashlib.sha256(b).hexdigest()
def renumber(b,n):
    im=Image.open(io.BytesIO(b)).convert("RGB");assert im.size==(1280,628)
    d=ImageDraw.Draw(im);d.rectangle((490,37,938,57),fill="#211e1a")
    d.text((714,47),f"PAGE {n}/3  ·  TOUCHE 6",font=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",16),fill="#d0bc99",anchor="mm")
    out=io.BytesIO();im.save(out,format="PNG");return out.getvalue()
def main(source,dest):
    assert sha(source.read_bytes())==BASE
    with zipfile.ZipFile(source) as z:
        assert z.testzip() is None
        original={n:z.read(n) for n in z.namelist() if not n.endswith("/")}
    raw=original.copy();t=load(raw[TUI]);q=load(raw[Q])
    tabs=t["pageData"]["tabs"];maps=q["Screen Mode Q-Links"]["map"]
    assert len(tabs)==len(maps)==32
    assert [(x["tabName"],x["fnKeySubIndex"]) for x in tabs if x["fnKeyIndex"]==5]==[("SONS",0),("JEU",1),("MOTEURS",2),("AVANCÉS",3)]
    t["pageData"]["tabs"]=[x for x in tabs if x["tabName"]!="SONS"]
    for x in t["pageData"]["tabs"]:
        if x["fnKeyIndex"]==5:x["fnKeySubIndex"]-=1
    q["Screen Mode Q-Links"]["map"]=[x for x in maps if (x["Tab"],x["SubTab"])!=(6,1)]
    for x in q["Screen Mode Q-Links"]["map"]:
        if x["Tab"]==6:x["SubTab"]-=1
    raw[TUI]=enc(t);raw[Q]=enc(q)
    for n in range(2,5):
        for key in (SKIN+f"TOUCH-6-{n}.png",f"Documentation/TOUCH-PRO/06-{n:02d}.png"):
            raw[key]=renumber(raw[key],n-1)
    del raw["Documentation/TOUCH-PRO/06-01.png"]
    qa=json.loads(raw.pop(QA));qa["pages"]=[x for x in qa["pages"] if x["tab"]!="SONS"]
    for x in qa["pages"]:
        if x["bank"]==5:x["sub"]-=1
    qa.update({"page_count":31,"base_touch_pro_sha256":BASE,"removed_page":"SONS","physical_mpc_approved":False,"commercial_release":False})
    raw["Documentation/TOUCH-31-QA.json"]=enc(qa)
    del raw[README]
    raw["Documentation/TOUCH-31-README.txt"]="TOUCH PRO — 31 pages. Seule la page SONS est retirée. Les trois pages restantes de la sixième touche sont renumérotées. Les presets, les Q-Links des autres pages et le DSP sont conservés. Les anciens rapports RC2 restent historiques. Version à tester sur MPC.\n".encode()
    inv=json.loads(raw[INV]);inv["files"]=[{"path":n,"size":len(b),"sha256":sha(b)} for n,b in sorted(raw.items()) if n!=INV];raw[INV]=enc(inv)
    oldt=load(original[TUI]);oldq=load(original[Q]);newt=load(raw[TUI]);newq=load(raw[Q])
    assert len(newt["pageData"]["tabs"])==len(newq["Screen Mode Q-Links"]["map"])==31
    for old,new in zip([x for x in oldt["pageData"]["tabs"] if x["tabName"]!="SONS"],newt["pageData"]["tabs"]):
        if old["fnKeyIndex"]==5:old["fnKeySubIndex"]-=1
        assert dump(old)==dump(new),new["tabName"]
    for old,new in zip([x for x in oldq["Screen Mode Q-Links"]["map"] if (x["Tab"],x["SubTab"])!=(6,1)],newq["Screen Mode Q-Links"]["map"]):
        if old["Tab"]==6:old["SubTab"]-=1
        assert dump(old)==dump(new)
    assert dump(oldt["pageData"]["componentDefinitions"])==dump(newt["pageData"]["componentDefinitions"])
    assert dump(oldq["Program Mode Q-Links"])==dump(newq["Program Mode Q-Links"])
    allowed={TUI,Q,INV,QA,README,"Documentation/TOUCH-PRO/06-01.png"}|{SKIN+f"TOUCH-6-{n}.png" for n in range(2,5)}|{f"Documentation/TOUCH-PRO/06-{n:02d}.png" for n in range(2,5)}
    assert all(raw.get(n)==b for n,b in original.items() if n not in allowed)
    dest.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(dest,"w",zipfile.ZIP_DEFLATED) as z:
        for n,b in raw.items():z.writestr(n,b)
    with zipfile.ZipFile(dest) as z:
        assert z.testzip() is None
        for r in inv["files"]:assert sha(z.read(r["path"]))==r["sha256"]
    print("PASS 31 pages; all retained controls and Q-Links identical; both ARM binaries unchanged; ZIP verified")
    print("SHA256",sha(dest.read_bytes()))
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("source",type=Path);p.add_argument("dest",type=Path);a=p.parse_args();main(a.source,a.dest)
