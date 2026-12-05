"""Reflow the working MPC native skin into 32 tactile pages, preserving bindings."""
from copy import deepcopy
import json,re,hashlib,zipfile,argparse,csv,math
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageFilter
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
def reflow(tui,q,assets,numeric,preset_names):
    pd=tui["pageData"]; old={t["tabName"]:t for t in pd["tabs"]}
    defs={x["key"]:x["value"] for x in pd["componentDefinitions"]["localComponentDefinitions"]}
    initial_defs=deepcopy(defs); newdefs={}; pages=[]; maps=[]; report=[]; graphics={}; previews={}; visual_report=[]
    choices={int(x['key'].split()[-1]):x['value'] for x in pd['replacementStrings']}
    choices[486]=preset_names
    for i in range(507,515):choices[i]=preset_names+['—']
    choices[489]=[f'{i:02d}' for i in range(1,9)]
    def values(i):return choices.get(i) or numeric.get(i) or ['0']
    def value_size(i,w,h,maxsize=33):
        samples=values(i)
        size=min(maxsize,int(h*.83))
        while size>12 and max(font(size).getlength(x) for x in samples)>w-12:size-=1
        return size
    def asset(name,im):
        if name not in graphics:graphics[name]=png(im)
        return name
    def make_label(text,w,h):
        name='T3-label-'+sha(f'{text}|{w}|{h}'.encode())[:16]+'.png'
        if name not in graphics:
            im=Image.new('RGBA',(w,h));d=ImageDraw.Draw(im)
            fs=fit(text,w-8,min(32,h-6))
            d.text((w/2,h/2),text,font=font(fs),fill='#f4e3bf',anchor='mm')
            asset(name,im)
        return name
    def image_data(e,file):
        e['componentData']['type']='Image';e['componentData']['data']={'version':2,'imageType':'Regular','colour':'0','image':file}
    def artwork(e,text,r):
        w,h=r[2:];image_data(e,make_label(text,w,h));move(e,r)
    def knob_strip(original,w,h,frames):
        # Cap total strip height for texture compatibility; keep all six discrete positions.
        n=frames if frames<=6 else min(frames, max(2, 16000//h))
        file=f'T3-{original[:-4]}-{w}x{h}-{n}.png'
        if file not in graphics:
            src=Image.open(io.BytesIO(assets[original])).convert('RGBA');fh=src.height//frames
            strip=Image.new('RGBA',(w,h*n))
            for k in range(n):
                j=round(k*(frames-1)/max(1,n-1));im=src.crop((0,j*fh,src.width,(j+1)*fh)).resize((w,h),Image.Resampling.LANCZOS)
                strip.paste(im,(0,k*h))
            asset(file,strip)
        return file,n
    def switch_face(w,h,state):
        file=f'T3-switch-{w}x{h}-{state}.png'
        if file not in graphics:
            im=Image.new('RGBA',(w,h));d=ImageDraw.Draw(im)
            d.rounded_rectangle((1,1,w-2,h-2),radius=max(6,h//9),fill='#191714',outline='#be9a61',width=3)
            d.rounded_rectangle((8,8,w-9,h-9),radius=max(4,h//12),fill='#b7732e' if state else '#39342b',outline='#6c5636',width=2)
            r=max(6,min(h//8,w//13));cx=18+r;cy=h//2
            d.ellipse((cx-r,cy-r,cx+r,cy+r),fill='#ffe4a0' if state else '#74604a',outline='#1e1a15',width=2)
            t='ON' if state else 'OFF';d.text((w*.58,h/2),t,font=font(fit(t,int(w*.62),min(36,h//2))),fill='#fff2d6',anchor='mm')
            asset(file,im)
        return file
    def selector_face(w,h,menu):
        file=f'T3-selector-{int(menu)}-{w}x{h}.png'
        if file not in graphics:
            im=Image.new('RGBA',(w,h));d=ImageDraw.Draw(im);reserve=min(50,max(32,w//5))
            d.rounded_rectangle((1,1,w-2,h-2),radius=8,fill='#191714',outline='#c0a16c',width=3)
            d.rounded_rectangle((6,6,w-7,h-7),radius=5,outline='#534837',width=1)
            x=w-reserve;d.line((x,8,x,h-9),fill='#927951',width=2)
            cx=x+reserve/2;cy=h/2
            if menu:d.line((cx-9,cy-5,cx,cy+5,cx+9,cy-5),fill='#f0dbaf',width=4)
            else:
                d.ellipse((cx-10,cy-10,cx+10,cy+10),outline='#f0dbaf',width=2);d.line((cx,cy,cx+5,cy-7),fill='#f0dbaf',width=3)
            asset(file,im)
        return file,min(50,max(32,w//5))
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
        d.rectangle((460,10,961,63),fill="#211e1a")
        d.rounded_rectangle((473,12,956,61),radius=4,fill="#211e1a",outline="#927951")
        d.text((714,25),title,font=font(fit(title,470,27)),fill="#e1be83",anchor="mm")
        d.text((714,47),f"PAGE {sub+1}/{total}  ·  TOUCHE {bank+1}",font=font(16),fill="#d0bc99",anchor="mm")
        return im
    def child_by(children,n):return next((e for e in children if nm(e)==n),None)
    def resize_control(e,r):
        e=deepcopy(e);oldtype=typ(e);d=deepcopy(initial_defs[oldtype]);x,y,w,h=r
        cs=d["componentsData"];ring=child_by(cs,"focus");k=child_by(cs,"knob");name=child_by(cs,"name");value=child_by(cs,"value");sw=child_by(cs,"switch");face=child_by(cs,"face")
        assert name is not None,oldtype
        i=bind(e)[0];title=dat(name)["text"]
        # Real label image, in its own region below the graphic. Value remains live.
        if ring:move(ring,(0,0,w,h))
        label_h=min(44,max(28,round(h*.19)))
        if k is not None:
            v_h=min(42,max(23,round(h*.17))) if value else 0
            area_h=h-label_h-v_h-14
            film=dat(k)["filmStrip"];frames=dat(k)["numFrames"]
            if film in ("knob_small.png","knob.png","knob_large.png"):film="knob_lab.png"
            ratio=62/80 if film=="wave.png" else 1
            hh=min(area_h,int((w-16)/ratio));ww=round(hh*ratio)
            # No fixed 132 px cap. Size is calculated from available space.
            top=max(4,(area_h-hh)//2+4)
            file,n=knob_strip(film,ww,hh,frames)
            dat(k)["filmStrip"]=file;dat(k)["numFrames"]=n
            move(k,((w-ww)//2,top,ww,hh))
            label_y=top+hh+3
            artwork(name,title,(4,label_y,w-8,label_h))
            if value:
                move(value,(5,label_y+label_h,w-10,v_h))
                labelsize(value,value_size(i,w-10,v_h));dat(value)["textStyle"]["font"]["style"]="Bold"
        elif sw is not None:
            hh=min(h-label_h-12,round(w*.48));ww=min(w-14,round(hh*2.35))
            top=max(4,(h-label_h-hh-10)//2)
            move(sw,((w-ww)//2,top,ww,hh))
            dat(sw)["onImage"]=switch_face(ww,hh,True);dat(sw)["offImage"]=switch_face(ww,hh,False)
            artwork(name,title,(4,top+hh+5,w-8,label_h))
        elif face is not None:
            hh=min(h-label_h-13, max(60,round(h*.60)));ww=w-14
            top=max(4,(h-label_h-hh-10)//2)
            menu=oldtype.endswith("_menu") or "selector_menu" in dat(face).get("image","")
            file,reserve=selector_face(ww,hh,menu)
            move(face,(7,top,ww,hh));dat(face)["image"]=file
            artwork(name,title,(4,top+hh+5,w-8,label_h))
            if value:
                move(value,(13,top+4,ww-reserve-10,hh-8))
                labelsize(value,value_size(i,ww-reserve-10,hh-8));dat(value)["textStyle"]["font"]["style"]="Bold"
        else:raise AssertionError(oldtype)
        newtype="touch3_"+oldtype+"_"+str(w)+"_"+str(h)
        newdefs[newtype]=d
        e["componentData"]["type"]=newtype
        move(e,r)
        return e
    def direct(e,r):
        e=deepcopy(e);ow=box(e)[2];oh=box(e)[3];move(e,r)
        if typ(e)=="Label":
            fs=dat(e)["textStyle"]["font"]["height"]
            if dat(e).get('type')=='Text':
                artwork(e,dat(e).get('text',''),r)
            else:
                labelsize(e,value_size(bind(e)[0] if bind(e) else 486,r[2],r[3],32));dat(e)['textStyle']['font']['style']='Bold'
        return e
    def grid(es,area,cols=None):
        n=len(es)
        if not n:return []
        # Balanced rows fill the entire width, including the final row.
        # Dense matrix uses four 4-control rows; other banks use 1–3 rows.
        cols=cols or (n if n<=4 else math.ceil(n/2) if n<=12 else math.ceil(n/3))
        rows=(n+cols-1)//cols;x,y,w,h=area
        gap=9;ch=(h-(rows-1)*gap)//rows
        assert ch>=100,(n,area,cols,ch)
        result=[];offset=0
        for row in range(rows):
            count=n//rows+(row<n%rows)
            for col in range(count):
                left=x+round(col*(w+gap)/count);right=x+round((col+1)*(w+gap)/count)-gap
                result.append(resize_control(es[offset],(left,y+row*(ch+gap),right-left,ch)));offset+=1
        return result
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
        result=custom if custom is not None else grid(es,(34,146 if read else 89,1212,465 if read else 522),cols)+simple_extras(read)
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
        pages.append(t)
        # Paint panel divisions at actual control bounds. Conditional editors share one panel per slot.
        draw=ImageDraw.Draw(im);seen=set()
        for e in result:
            if not focus(e):continue
            x,y,w,h=box(e)
            if (x,y,w,h) in seen:continue
            seen.add((x,y,w,h));draw.rounded_rectangle((x,y,x+w-1,y+h-1),radius=7,fill='#211e1a',outline='#69573e',width=2)
            draw.line((x+9,y+3,x+w-10,y+3),fill='#9d8055',width=1)
        graphics[fname]=png(im)
        hit=[box(e) for e in result if focus(e)]
        report.append({"title":title,"tab":short,"bank":bank,"sub":sub,"focusable":len(hit),"minimum_width":min(r[2] for r in hit),"minimum_height":min(r[3] for r in hit),"qlinks":len(qids)})
    p="PRINCIPAL"
    groups=[("CONTRÔLEURS","CTRL",set(range(7))),("OSCILLATEURS","VCO",set(range(7,16))),("MIXEUR","MIX",set(range(16,22))|set(range(38,43))),("FILTRE ET CONTOURS","VCF/VCA",set(range(22,38)))]
    for j,(title,short,ids) in enumerate(groups):
        if j==2:
            # One physical column per mixer channel: large dial above its switch.
            dials=selected(p,set(range(16,21)))
            switches=selected(p,set(range(38,43)))
            noise=selected(p,{21})
            # Place the noise type beside the noise channel and leave generous height.
            # Five matching columns, then a short full-width menu on the bottom.
            custom=grid(dials,(34,89,1212,280),cols=5)+grid(switches,(34,379,1212,116),cols=5)+grid(noise,(34,505,1212,106),cols=1)
            page(p,title,short,0,j,4,[],custom=custom)
        elif j==0:
            es=selected(p,ids);dials=[e for e in es if child_by(initial_defs[typ(e)]["componentsData"],"knob") is not None]
            rest=[e for e in es if e not in dials]
            custom=grid(dials,(34,89,1212,310),cols=len(dials))+grid(rest,(34,410,1212,201),cols=len(rest))
            page(p,title,short,0,j,4,[],custom=custom)
        else:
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
                be=direct(button,(x,y,286,94))
                for key,state in (("onImage",True),("offImage",False)):
                    file=f"T3-step-{b*16+k+1}-{state}.png"
                    im=Image.new("RGBA",(286,94));dd=ImageDraw.Draw(im)
                    dd.rounded_rectangle((1,1,284,92),radius=8,fill="#9a612c" if state else "#302b24",outline="#d3ab6e",width=3)
                    dd.text((143,29),f"PAS {b*16+k+1:02d}",font=font(30),fill="#fff1d2",anchor="mm")
                    asset(file,im);dat(be)[key]=file
                custom.append(be)
                custom.append(direct(marker,(x+8,y+52,270,35)))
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
            dials=[e for e in es if child_by(initial_defs[typ(e)]["componentsData"],"knob") is not None]
            top=[e for e in es if e not in dials]
            assert dials and top
            custom=grid(top,(34,89,1212,147),cols=len(top))+grid(dials,(34,247,1212,364),cols=len(dials))
            page(p,names[j],shorts[j],4,b*4+j,8,[],custom=custom)
    p="PRÉRÉGLAGES";custom=[]
    for j in range(8):
        x=40+(j//4)*414;y=94+(j%4)*126
        row=next(e for e in entries(p) if nm(e)==f"presetRow{j}")
        be=direct(row,(x,y,400,110))
        for key,state in (("onImage",True),("offImage",False)):
            file=f"T3-preset-row-{j}-{state}.png"
            im=Image.new("RGBA",(400,110));dd=ImageDraw.Draw(im)
            dd.rounded_rectangle((1,1,398,108),radius=8,fill="#795326" if state else "#302b24",outline="#c4a26c",width=3)
            dd.line((345,8,345,102),fill="#927951",width=2)
            asset(file,im);dat(be)[key]=file
        custom.append(be)
        for i,dx,w in ((507+j,15,328),(515+j,351,38)):
            lab=next(e for e in entries(p) if nm(e)==f"presetRead{i}")
            custom.append(direct(lab,(x+dx,y+21,w,66)))
    # Seven browser controls, including current preset, category and A/B, plus counts.
    cs=controls(p)
    # Right-hand column: 7 large touch zones in two columns, four rows.
    custom.extend(grid(cs,(875,150,365,452),cols=2))
    for j,(label,readout) in enumerate((("countLabel","presetRead523"),("pageLabel","presetRead524"))):
        x=875+j*181
        custom.append(direct(next(e for e in extras(p) if nm(e)==label),(x,84,176,24)))
        custom.append(direct(next(e for e in extras(p) if nm(e)==readout),(x,110,176,34)))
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
    # Offline composition uses exact generated backgrounds, art and widget bounds.
    # Values are representative strings, not a claim about the physical host's font.
    def getim(name):return Image.open(io.BytesIO(graphics.get(name,assets.get(name)))).convert("RGBA")
    def draw_tree(canvas,es,origin=(0,0),parent_id=None):
        for e in es:
            if cond(e) and not re.search(r"IndexedEnabling/0/16",cond(e)[0]) and not re.search(r"IndexedEnabling/8/16",cond(e)[0]):continue
            x,y,w,h=box(e);x+=origin[0];y+=origin[1];t=typ(e);d=dat(e);i=bind(e)[0] if bind(e) else parent_id
            if t in newdefs:
                draw_tree(canvas,newdefs[t]["componentsData"],(x,y),i)
            elif t=="Focus":continue
            elif t in ("Image","Knob","Button","Meter"):
                file=d.get("image") if t=="Image" else d.get("filmStrip") if t=="Knob" else d.get("offImage") if t=="Button" else d.get("inactiveImage")
                if not file:continue
                pic=getim(file)
                if t=="Knob":
                    fh=pic.height//d["numFrames"];k=d["numFrames"]//2;pic=pic.crop((0,k*fh,pic.width,(k+1)*fh))
                canvas.alpha_composite(pic.resize((w,h),Image.Resampling.LANCZOS),(x,y))
            elif t=="Label":
                txt=d.get("text") if d["type"]=="Text" else values(i if i is not None else 486)[0]
                if i is not None and d["type"]=="Value":
                    if 507<=i<=514:txt=preset_names[i-507]
                    elif i==486:txt=preset_names[0]
                    elif i==523:txt="201"
                    elif i==524:txt="26"
                    elif i==515:txt="★"
                fs=int(d["textStyle"]["font"]["height"]);dd=ImageDraw.Draw(canvas);f=font(fs)
                if f.getlength(txt)>w-2:fs=fit(txt,w,fs);f=font(fs)
                dd.text((x+w/2,y+h/2),txt,font=f,fill="#fff1d2",anchor="mm")
            elif t=="Plotter":
                dd=ImageDraw.Draw(canvas);dd.rectangle((x,y,x+w-1,y+h-1),fill="#191714",outline="#80694a")
                dd.line((x+3,y+h-5,x+w*.25,y+5,x+w*.45,y+h*.6,x+w*.75,y+h*.6,x+w-4,y+h-5),fill="#d7a765",width=2)
    for t,r in zip(pages,report):
        fname=f'TOUCH-{r["bank"]+1}-{r["sub"]+1}.png'
        canvas=getim(fname)
        # Select first step editor of this particular subpage for previews.
        es=t["componentDefinition"]["componentsData"]
        c=[cond(e)[0] for e in es if cond(e)]
        if c:
            first=c[0]
            es=[e for e in es if not cond(e) or cond(e)[0]==first]
        draw_tree(canvas,es)
        previews[f'{r["bank"]+1:02d}-{r["sub"]+1:02d}.png']=png(canvas.convert("RGB"))
        actual=[]
        for e in es:
            if typ(e) not in newdefs:continue
            children=newdefs[typ(e)]["componentsData"]
            name=child_by(children,"name");art=child_by(children,"knob") or child_by(children,"switch") or child_by(children,"face")
            ax,ay,aw,ah=box(art);lx,ly,lw,lh=box(name)
            assert ly>=ay+ah+2,(r["title"],nm(e),"label overlaps graphic")
            if typ(art)=="Knob":
                image=getim(dat(art)["filmStrip"]);assert image.size==(aw,ah*dat(art)["numFrames"])
            else:
                file=dat(art).get("offImage") or dat(art).get("image");assert getim(file).size==(aw,ah)
            actual.append({"parameter":bind(e)[0],"graphic":typ(art),"width":aw,"height":ah,"label_height":lh})
        r["actual_graphics"]=actual
        r["layout_preview"]=fname
    return enc(tui),enc(q),graphics,report,previews
def main():
    p=argparse.ArgumentParser();p.add_argument("source",type=Path);p.add_argument("output",type=Path);a=p.parse_args()
    assert sha(a.source.read_bytes())==BASE
    with zipfile.ZipFile(a.source) as z:
        assert z.testzip() is None
        raw={n:z.read(n) for n in z.namelist() if not n.endswith("/")}
    assets={n[len(SKIN):]:v for n,v in raw.items() if n.startswith(SKIN)}
    numeric={}
    with io.StringIO(raw['Documentation/numeric-values.tsv'].decode('utf-8')) as fp:
        for row in csv.DictReader(fp,delimiter='\t'):numeric.setdefault(int(row['parameter']),set()).add(row['display'])
    numeric={k:sorted(v) for k,v in numeric.items()}
    source=Path("plugins/MiniLegend/src/MiniLegend.cpp").read_text(encoding="utf-8")
    def strings(pattern):
        m=re.search(pattern,source);assert m,pattern
        return re.findall(r'"([^"]*)"',m[1])
    roots=strings(r'const char\* roots\[\]=\{([^}]+)\};')
    colors=strings(r'const char\* colors\[\]=\{([^}]+)\};')
    preset_names=strings(r'std::vector<std::string> names=\{([^}]+)\};')
    m=re.search(r'const int counts\[\]=\{([^}]+)\};',source);assert m
    counts=[int(x) for x in m[1].split(",")]
    for cat,count in enumerate(counts):
        for j in range(count-(cat<3)):preset_names.append(f"{colors[j%10]} {roots[cat]} {j//10+1}")
    assert len(preset_names)==201
    tui,q,graphics,report,previews=reflow(load(assets["TUI.json"]),load(assets["Q-Links.json"]),assets,numeric,preset_names)
    # Duplicate version keys on overlay data survive the ordered encoder.
    for pattern in (rb'"version"\s*:\s*2\s*,\s*"version"\s*:\s*1',rb'"version"\s*:\s*1\s*,\s*"version"\s*:\s*1'):
        assert re.search(pattern,tui),pattern
    raw[SKIN+"TUI.json"]=tui;raw[SKIN+"Q-Links.json"]=q
    raw.update({SKIN+n:v for n,v in graphics.items()})
    raw["Documentation/TOUCH-32-QA.json"]=enc({"base_sha256":BASE,"pages":report,"physical_mpc_approved":False,"commercial_release":False})
    # Prior qualification files describe the base archive, not this new native layout.
    raw["Documentation/TOUCH-32-README.txt"]=("TOUCH PRO : 32 pages reconstruites, graphismes à leur taille native, titres sous les commandes. Binaires DSP inchangés. Les aperçus TOUCH-PRO sont des compositions hors ligne ; les rapports RC2 décrivent l'ancienne interface. Nouvelle validation physique indispensable.\n").encode()
    raw.update({'Documentation/TOUCH-PRO/'+n:b for n,b in previews.items()})
    inv=json.loads(raw[INV]);inv["files"]=[{"path":n,"size":len(v),"sha256":sha(v)} for n,v in sorted(raw.items()) if n!=INV];raw[INV]=enc(inv)
    a.output.mkdir(parents=True,exist_ok=True)
    dest=a.output/"Liberty-Mini-Legend-v1.0.0-TOUCH-PRO-EVALUATION.zip"
    with zipfile.ZipFile(dest,"w",zipfile.ZIP_DEFLATED) as z:
        for n,v in raw.items():z.writestr(n,v)
    with zipfile.ZipFile(dest) as z:
        assert z.testzip() is None
        for r in inv["files"]:assert sha(z.read(r["path"]))==r["sha256"]
    (a.output/"TOUCH-32-QA.json").write_bytes(raw["Documentation/TOUCH-32-QA.json"])
    previewdir=a.output/"PREVIEWS-32";previewdir.mkdir(exist_ok=True)
    for n,b in previews.items():(previewdir/n).write_bytes(b)
    for r in report:
        print("GRAPHICS",r["title"],[(x["graphic"],x["width"],x["height"]) for x in r["actual_graphics"]])
    print("PASS 32 tabs, original parameter coverage and conditional editor bindings, touch hit areas, Q-Links, ZIP inventory")
    print("Touch areas:",[(r["title"],r["minimum_width"],r["minimum_height"]) for r in report])
    print("SHA256:",sha(dest.read_bytes()))
if __name__=="__main__":main()
