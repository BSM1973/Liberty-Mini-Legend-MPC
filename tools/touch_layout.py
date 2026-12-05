"""Reflow the working MPC native skin into 32 tactile pages, preserving bindings."""
from copy import deepcopy
import json,re,hashlib,zipfile,argparse
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import io
class Obj(dict):
    def __init__(self,pairs=()):
        super().__init__()
        self.versions=[]
        for k,v in pairs:
            if k=="version": self.versions.append(v)
            self[k]=v
def load(raw):return json.loads(raw,object_pairs_hook=Obj)
def dump(v):
    if isinstance(v,dict):
        p=[]
        for k,x in v.items():
            vs=v.versions if k=="version" and isinstance(v,Obj) and len(v.versions)>1 else [x]
            p.extend(json.dumps(k,ensure_ascii=False)+": "+dump(y) for y in vs)
        return "{"+", ".join(p)+"}"
    if isinstance(v,list):return "["+", ".join(map(dump,v))+"]"
    return json.dumps(v,ensure_ascii=False)
def enc(v):return (dump(v)+"\n").encode()
def nm(e):return e["componentData"]["name"]
def typ(e):return e["componentData"]["type"]
def dat(e):return e["componentData"]["data"]
def box(e):return tuple(map(int,e["bounds"]["bounds"].split()))
def move(e,r):e["bounds"]["bounds"]=" ".join(map(str,r));return e
def bind(e):return tuple(int(m.group(1)) for x in e["handle remapping"]["map"] if (m:=re.fullmatch(r"Parameter (\d+)",x["value"])))
def focus(e):return e["bounds"]["acceptsHWFocus"]=="Yes"
def cond(e):return tuple(e["bounds"].get("additionalInvalidatingHandles",[]))
def labelsize(e,s):
    if typ(e)=="Label":dat(e)["textStyle"]["font"]["height"]=float(s)
FONT="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(s):return ImageFont.truetype(FONT,s)
def fit(text,w,maxs):
    while maxs>11 and font(maxs).getlength(text)>w-8:maxs-=1
    return maxs
def png(im):
    b=io.BytesIO();im.save(b,format="PNG");return b.getvalue()
PREFIX="Liberty Music Software - VST - Liberty Mini Legend/"
SKIN=PREFIX+"Plugin Skins/"
INV="Documentation/INVENTAIRE-SHA256.json"
BASE="1564fd8ddbe1ad5f8d81e036f75ad57ecd7ff6277825bebec83a603ddbc4dfc6"
def sha(b):return hashlib.sha256(b).hexdigest()
def reflow(tui,q,assets):
    pd=tui["pageData"]; old={t["tabName"]:t for t in pd["tabs"]}
    defs={x["key"]:x["value"] for x in pd["componentDefinitions"]["localComponentDefinitions"]}
    initial_defs=deepcopy(defs); newdefs={}; pages=[]; maps=[]; report=[]; graphics={}
    def entries(p):return old[p]["componentDefinition"]["componentsData"]
    def controls(p):return [e for e in entries(p) if focus(e) and typ(e) in defs and not cond(e)]
    def extras(p):return [e for e in entries(p) if not focus(e) and nm(e)!="headerPatch"]
    def selected(p,ids):return [e for e in controls(p) if bind(e)[0] in ids]
    def bg(src,title,bank,sub,total):
        orig=Image.open(io.BytesIO(assets[src+".png"])).convert("RGB")
        im=Image.new("RGB",(1280,628),"#211e1a")
        # Retain original walnut edges and branded header, use fresh uncluttered panel.
        im.paste(orig.crop((0,0,1280,70)),(0,0))
        im.paste(orig.crop((0,70,19,628)),(0,70))
        im.paste(orig.crop((1261,70,1280,628)),(1261,70))
        d=ImageDraw.Draw(im);d.rounded_rectangle((24,79,1256,619),radius=8,fill="#302b24",outline="#927951",width=2)
        d.rounded_rectangle((702,12,956,61),radius=4,fill="#211e1a",outline="#927951")
        d.text((829,24),title,font=font(fit(title,240,20)),fill="#e1be83",anchor="mm")
        d.text((829,46),f"PAGE {sub+1}/{total}  ·  TOUCHE {bank+1}",font=font(13),fill="#d0bc99",anchor="mm")
        return im
    def child_by(children,n):return next((e for e in children if nm(e)==n),None)
    def resize_control(e,r):
        e=deepcopy(e); oldtype=typ(e); d=deepcopy(initial_defs[oldtype]); x,y,w,h=r
        cs=d["componentsData"]; ring=child_by(cs,"focus"); k=child_by(cs,"knob"); name=child_by(cs,"name"); value=child_by(cs,"value"); sw=child_by(cs,"switch"); face=child_by(cs,"face")
        assert name is not None,oldtype
        if ring:move(ring,(0,0,w,h))
        # Standardize the mixer dial, preserving its actual parameter and actions.
        if k is not None:
            film=dat(k)["filmStrip"]
            if film in ("knob_small.png","knob.png"):dat(k)["filmStrip"]="knob_large.png"
            if film=="wave.png":
                hh=min(h-30,138);ww=min(w-12,round(hh*62/80))
            else:hh=ww=min(h-52 if value else h-28,132,w-20)
            move(k,((w-ww)//2,2,ww,hh))
            move(name,(4,hh+3,w-8,25))
            labelsize(name,fit(dat(name).get("text",""),w-8,19))
            if value:
                move(value,(4,hh+28,w-8,24));labelsize(value,min(22,max(15,round(dat(value)["textStyle"]["font"]["height"]*1.35))))
        elif sw is not None:
            hh=min(h-32,68);ww=min(w-12,hh*2)
            move(sw,((w-ww)//2,3,ww,hh));move(name,(4,hh+5,w-8,26));labelsize(name,fit(dat(name).get("text",""),w-8,20))
        elif face is not None:
            hh=min(62,h-35);ww=min(w-14,270)
            move(name,(4,2,w-8,29));labelsize(name,fit(dat(name).get("text",""),w-8,20))
            move(face,((w-ww)//2,34,ww,hh))
            if value:
                oldw=box(value)[2];oldh=box(value)[3]
                move(value,((w-ww)//2+5,34,ww-35,hh))
                fs=dat(value)["textStyle"]["font"]["height"]
                labelsize(value,max(11,min(23,round(fs*min((ww-35)/oldw,hh/oldh)))))
        else:raise AssertionError(oldtype)
        newtype="touch_"+oldtype+"_"+str(w)+"_"+str(h)
        newdefs[newtype]=d
        e["componentData"]["type"]=newtype
        move(e,r)
        return e
    def direct(e,r):
        e=deepcopy(e);ow=box(e)[2];oh=box(e)[3];move(e,r)
        if typ(e)=="Label":
            fs=dat(e)["textStyle"]["font"]["height"]
            labelsize(e,max(11,min(24,round(fs*min(r[2]/ow,r[3]/oh)))))
        return e
    def grid(es,area,cols=None):
        n=len(es)
        if not n:return []
        cols=cols or (3 if n<=6 else 4 if n<=16 else 5)
        rows=(n+cols-1)//cols;x,y,w,h=area
        gap=10;cw=(w-(cols-1)*gap)//cols;ch=(h-(rows-1)*gap)//rows
        assert ch>=100,(n,area,cols,ch)
        return [resize_control(e,(x+(i%cols)*(cw+gap),y+(i//cols)*(ch+gap),cw,ch)) for i,e in enumerate(es)]
    def simple_extras(es):
        if not es:return []
        # Each readout occupies its own unobstructed slot in a dedicated strip.
        cw=1200//len(es)
        return [direct(e,(40+i*cw,87,cw-8,49)) for i,e in enumerate(es)]
    def page(src,title,short,bank,sub,total,es,read=(),custom=None,cols=None):
        t=deepcopy(old[src]);t["tabName"]=short;t["fnKeyIndex"]=bank;t["fnKeySubIndex"]=sub
        t["qlinkBoundsData"]=[]
        root=t["componentDefinition"];fname=f"TOUCH-{bank+1}-{sub+1}.png"
        for state in ("focussed","unfocussed"):root["backgroundData"][state]["image"]=fname
        im=bg(src,title,bank,sub,total)
        # A fresh layout with an explicit larger hit area. Native actions and handles are untouched.
        result=custom if custom is not None else grid(es,(40,146 if read else 92,1200,460 if read else 514),cols)+simple_extras(read)
        header=next(e for e in entries(src) if nm(e)=="headerPatch")
        result.append(direct(header,(972,32,270,24)))
        root["componentsData"]=result
        qids=[]
        for e in result:
            if focus(e) and not cond(e):
                for i in bind(e):
                    if i not in qids:qids.append(i)
        assert len(qids)<=16,(title,qids)
        qmap={f"Q-Link {i+1}":qids[i] if i<len(qids) else -1 for i in range(16)}
        maps.append({"Tab":bank+1,"SubTab":sub+1,"Bank Direction":"RowTopDown","Q-Links":qmap})
        pages.append(t);graphics[fname]=png(im)
        hit=[box(e) for e in result if focus(e)]
        report.append({"title":title,"tab":short,"bank":bank,"sub":sub,"focusable":len(hit),"minimum_width":min(r[2] for r in hit),"minimum_height":min(r[3] for r in hit),"qlinks":len(qids)})
    p="PRINCIPAL"
    groups=[("CONTRÔLEURS","CTRL",set(range(7))),("OSCILLATEURS","VCO",set(range(7,16))),("MIXEUR","MIX",set(range(16,22))|set(range(38,43))),("FILTRE ET CONTOURS","VCF/VCA",set(range(22,38)))]
    for j,(title,short,ids) in enumerate(groups):
        page(p,title,short,0,j,4,selected(p,ids),extras(p) if j==3 else ())
    p="LABO";cs=controls(p)
    page(p,"OSCILLATEURS ET CIRCUITS","CIRCUITS",1,0,2,cs[:8])
    page(p,"VOIX ET CONTOURS","VOIX",1,1,2,cs[8:])
    p="MODULATION"
    for j in range(2):
        es=selected(p,set(range(45+j*14,45+(j+1)*14))|set(range(173+j*2,175+j*2)))
        read=[e for e in extras(p) if bind(e) and bind(e)[0] in range(73+j*2,75+j*2)]
        page(p,f"LFO {2*j+1}–{2*j+2}",f"LFO {2*j+1}-{2*j+2}",2,j,8,es,read,cols=8)
    p="ADSR"
    for j in range(2):
        es=selected(p,set(range(77+j*14,77+(j+1)*14)))
        read=[e for e in extras(p) if (nm(e) in [f"envPlot{k}" for k in range(j*2,j*2+2)]+[f"envRead{k}" for k in range(j*2,j*2+2)])]
        page(p,f"ADSR {2*j+1}–{2*j+2}",f"ENV {2*j+1}-{2*j+2}",2,j+2,8,es,read,cols=7)
    for b,p in enumerate(("MATRICE 01-08","MATRICE 09-16")):
        cs=controls(p)
        for j in range(2):
            read=[e for e in extras(p) if nm(e) in [f"routeLabel{k}" for k in range(j*4,j*4+4)]+[f"routeRead{k}" for k in range(j*4,j*4+4)]]
            # Pair route label and value side-by-side, four readouts across the strip.
            page(p,f"MATRICE {b*8+j*4+1:02d}–{b*8+j*4+4:02d}",f"MAT {b*2+j+1}",2,4+b*2+j,8,cs[j*16:j*16+16],read,cols=4)
    p="ARPÉGIATEUR";page(p,"COMMANDES DE JEU","ARP",3,0,6,controls(p))
    for b,p in enumerate(("ARPÉGIATEUR","PAS 17-32")):
        for j in range(2):
            custom=[]
            for k in range(j*8,j*8+8):
                ix=k-j*8;x=40+(ix%4)*302;y=91+(ix//4)*105
                button=next(e for e in entries(p) if nm(e)==f"stepSelect{k}")
                marker=next(e for e in entries(p) if nm(e)==f"arpMarker{k}")
                custom.append(direct(button,(x,y,286,94)))
                custom.append(direct(marker,(x+8,y+56,270,30)))
                group=[e for e in entries(p) if cond(e) and f"IndexedEnabling/{k}/16/Parameter 432" in cond(e)]
                assert len(group)==6,(p,k,len(group))
                custom.extend(grid(group,(40,307,1200,299),cols=3))
            page(p,f"PAS {b*16+j*8+1:02d}–{b*16+j*8+8:02d}",f"PAS {b*2+j+1}",3,1+b*2+j,6,[],custom=custom)
    p="MOTIFS";page(p,"BIBLIOTHÈQUE DE MOTIFS","MOTIFS",3,5,6,controls(p),extras(p))
    for b,p in enumerate(("EFFETS","COULEUR")):
        starts=(436,442,450,456,462) if b==0 else (462,467,474,481,486)
        names=("CHORUS","ÉCHO","PHASER","FLANGER") if b==0 else ("SATURATION","ÉGALISEUR","COMPRESSEUR","LIMITEUR")
        shorts=("CHORUS","ÉCHO","PHASER","FLANGER") if b==0 else ("SAT","EQ","COMP","LIMIT")
        for j in range(4):
            es=selected(p,{434,435}|set(range(starts[j],starts[j+1])))
            page(p,names[j],shorts[j],4,b*4+j,8,es)
    p="PRÉRÉGLAGES";custom=[]
    for j in range(8):
        x=40+(j//4)*414;y=94+(j%4)*126
        row=next(e for e in entries(p) if nm(e)==f"presetRow{j}")
        custom.append(direct(row,(x,y,400,110)))
        for i,dx,w in ((507+j,15,328),(515+j,351,38)):
            lab=next(e for e in entries(p) if nm(e)==f"presetRead{i}")
            custom.append(direct(lab,(x+dx,y+21,w,66)))
    # Seven browser controls, including current preset, category and A/B, plus counts.
    cs=controls(p)
    # Right-hand column: 7 large touch zones in two columns, four rows.
    custom.extend(grid(cs,(875,150,365,442),cols=2))
    remaining=[e for e in extras(p) if nm(e) not in [f"presetRead{i}" for i in range(507,523)]]
    for j,e in enumerate(remaining):
        # Current preset and count labels placed in the right column top strip.
        custom.append(direct(e,(875+(j%2)*181,83+(j//2)*22,176,22)))
    page(p,"BIBLIOTHÈQUE DE SONS","SONS",5,0,4,[],custom=custom)
    p="RÉGLAGES";cs=controls(p)
    for j,(title,short) in enumerate((("RÉGLAGES DE JEU","JEU"),("MOTEURS ANALOGIQUES","MOTEURS"),("RÉGLAGES AVANCÉS","AVANCÉS"))):
        page(p,title,short,5,j+1,4,cs[j*10:(j+1)*10])
    assert len(pages)==32 and len(maps)==32
    # Compare every original active control occurrence by parameter, including conditional editors.
    from collections import Counter
    old_ids=Counter((i,cond(e)) for t in old.values() for e in t["componentDefinition"]["componentsData"] if focus(e) for i in bind(e))
    new_ids=Counter((i,cond(e)) for t in pages for e in t["componentDefinition"]["componentsData"] if focus(e) for i in bind(e))
    assert set(old_ids)<=set(new_ids),set(old_ids)-set(new_ids)
    old_read={i for t in old.values() for e in t["componentDefinition"]["componentsData"] if not focus(e) for i in bind(e)}
    new_read={i for t in pages for e in t["componentDefinition"]["componentsData"] if not focus(e) for i in bind(e)}
    assert old_read<=new_read,old_read-new_read
    for t in pages:
        es=t["componentDefinition"]["componentsData"]
        for e in es:
            x,y,w,h=box(e);assert 0<=x<x+w<=1280 and 0<=y<y+h<=628,(t["tabName"],nm(e),box(e))
            if focus(e):assert w>=88 and h>=94,(t["tabName"],nm(e),box(e))
            if typ(e) in newdefs:
                for child in newdefs[typ(e)]["componentsData"]:
                    cx,cy,cw,ch=box(child)
                    assert 0<=cx<cx+cw<=w and 0<=cy<cy+ch<=h,(t["tabName"],nm(e),nm(child),box(child),w,h)
        for i,a in enumerate(es):
            if not focus(a):continue
            for b in es[:i]:
                if not focus(b):continue
                if cond(a) and cond(b) and cond(a)!=cond(b):continue
                x,y,w,h=box(a);xx,yy,ww,hh=box(b)
                assert not(x<xx+ww and xx<x+w and y<yy+hh and yy<y+h),(t["tabName"],nm(a),nm(b))
    # Keep overlay definitions byte-semantically intact, discard old unused custom controls.
    pd["componentDefinitions"]["localComponentDefinitions"]=[{"key":k,"value":v} for k,v in initial_defs.items() if k in ("knob overlay","menu overlay")]+[{"key":k,"value":v} for k,v in newdefs.items()]
    pd["tabs"]=pages;q["Screen Mode Q-Links"]["map"]=maps
    return enc(tui),enc(q),graphics,report
def main():
    p=argparse.ArgumentParser();p.add_argument("source",type=Path);p.add_argument("output",type=Path);a=p.parse_args()
    assert sha(a.source.read_bytes())==BASE
    with zipfile.ZipFile(a.source) as z:
        assert z.testzip() is None
        raw={n:z.read(n) for n in z.namelist() if not n.endswith("/")}
    assets={n[len(SKIN):]:v for n,v in raw.items() if n.startswith(SKIN)}
    tui,q,graphics,report=reflow(load(assets["TUI.json"]),load(assets["Q-Links.json"]),assets)
    # Duplicate version keys on overlay data survive the ordered encoder.
    for pattern in (rb'"version"\s*:\s*2\s*,\s*"version"\s*:\s*1',rb'"version"\s*:\s*1\s*,\s*"version"\s*:\s*1'):
        assert re.search(pattern,tui),pattern
    raw[SKIN+"TUI.json"]=tui;raw[SKIN+"Q-Links.json"]=q
    raw.update({SKIN+n:v for n,v in graphics.items()})
    raw["Documentation/TOUCH-32-QA.json"]=enc({"base_sha256":BASE,"pages":report,"physical_mpc_approved":False,"commercial_release":False})
    # Prior qualification files describe the base archive, not this new native layout.
    raw["Documentation/TOUCH-32-README.txt"]=("Évaluation tactile : 32 pages. Binaires DSP inchangés. Les rapports visuels de la RC2 décrivent l'ancienne interface. Nouvelle validation physique indispensable. Les pages sont accessibles par pressions successives sur les six touches de fonction.\n").encode()
    inv=json.loads(raw[INV]);inv["files"]=[{"path":n,"size":len(v),"sha256":sha(v)} for n,v in sorted(raw.items()) if n!=INV];raw[INV]=enc(inv)
    a.output.mkdir(parents=True,exist_ok=True)
    dest=a.output/"Liberty-Mini-Legend-v1.0.0-TOUCH32-EVALUATION.zip"
    with zipfile.ZipFile(dest,"w",zipfile.ZIP_DEFLATED) as z:
        for n,v in raw.items():z.writestr(n,v)
    with zipfile.ZipFile(dest) as z:
        assert z.testzip() is None
        for r in inv["files"]:assert sha(z.read(r["path"]))==r["sha256"]
    (a.output/"TOUCH-32-QA.json").write_bytes(raw["Documentation/TOUCH-32-QA.json"])
    print("PASS 32 tabs, original parameter coverage and conditional editor bindings, touch hit areas, Q-Links, ZIP inventory")
    print("Touch areas:",[(r["title"],r["minimum_width"],r["minimum_height"]) for r in report])
    print("SHA256:",sha(dest.read_bytes()))
if __name__=="__main__":main()
