from pathlib import Path
import json,itertools,re,unicodedata,csv,hashlib
from PIL import Image

root=Path("plugins/MiniLegend")
skin=root/"skins"
tui=json.loads((skin/"TUI.json").read_text(encoding="utf-8"))["pageData"]
ql=json.loads((skin/"Q-Links.json").read_text(encoding="utf-8"))
defs={x["key"]:x["value"] for x in tui["componentDefinitions"]["localComponentDefinitions"]}
tabs=tui["tabs"]
maps={(m["Tab"]-1,m["SubTab"]-1):m for m in ql["Screen Mode Q-Links"]["map"]}
expected=("PRINCIPAL","LABO","MODULATION","ADSR","MATRICE 01-08","MATRICE 09-16","ARPÉGIATEUR","PAS 17-32","MOTIFS","EFFETS","COULEUR","PRÉRÉGLAGES","RÉGLAGES")
assert tuple(t["tabName"] for t in tabs)==expected
assert len(maps)==len(tabs)==13
def name(e):return e["componentData"]["name"]
def rect(e):return tuple(map(int,e["bounds"]["bounds"].split()))
def contained(a,b):
 x,y,w,h=a;xx,yy,ww,hh=b
 return x>=xx and y>=yy and x+w<=xx+ww and y+h<=yy+hh and w>0 and h>0
def overlap(a,b):
 x,y,w,h=a;xx,yy,ww,hh=b
 return x<xx+ww and xx<x+w and y<yy+hh and yy<y+h
def ids(e):
 out=set()
 for pair in e["handle remapping"]["map"]:
  value=pair["value"]
  m=re.fullmatch(r"Parameter (\d+)",value)
  if m:
   i=int(m[1]);assert 0<=i<548,value;out.add(i)
 return out
def conditional(e):
 v=e["bounds"].get("additionalInvalidatingHandles",[])
 if not v:return None
 assert len(v)==1,v
 m=re.fullmatch(r"IndexedEnabling/(\d+)/16/Parameter 432",v[0])
 assert m and 0<=int(m[1])<16,v
 return int(m[1])
def allowed_overlay(a,b):
 # Labels are the sole intentional overlays on their own selection button.
 for button,label in ((a,b),(b,a)):
  if button["componentData"]["type"]!="Button" or label["componentData"]["type"]!="Label":continue
  if label["bounds"]["acceptsHWFocus"]!="No":continue
  if not contained(rect(label),rect(button)):continue
  n,m=name(button),name(label)
  if n.startswith("stepSelect") and m=="arpMarker"+n[len("stepSelect"):]:return True
  if n.startswith("presetRow") and m.startswith("presetRead"):
   j=int(n[len("presetRow"):]);return ids(label) in ({507+j},{515+j})
 return False
def strings(v):
 if isinstance(v,str):yield v
 elif isinstance(v,dict):
  for k,x in v.items():yield from strings(k);yield from strings(x)
 elif isinstance(v,list):
  for x in v:yield from strings(x)
for text in strings(tui):
 assert unicodedata.normalize("NFC",text)==text,text
 assert not any(b in text for b in ("\ufffd","Ã©","Ã‰","Â°")),text
 if text.endswith(".png"):
  assert (skin/text).is_file(),text
# All discrete choices and names referenced by the host have valid IDs.
for r in tui["replacementStrings"]:
 m=re.fullmatch(r"Parameter (\d+)",r["key"])
 assert m and 0<=int(m[1])<548,r["key"]
 assert r["value"],r["key"]
hardware_report=[]
# Verify actual filmstrip dimensions, alpha content and uniqueness of every state.
from PIL import ImageChops
for asset,w,h,n in (("knob.png",72,72,127),("knob_large.png",96,96,127),("knob_lab.png",112,112,127),("knob_small.png",52,52,127),("octave.png",62,62,6),("wave.png",62,80,6)):
 with Image.open(skin/asset) as im:
  assert im.size==(w,h*n),asset
  prev=None;seen=set()
  for i in range(n):
   rgba=im.crop((0,i*h,w,(i+1)*h)).convert("RGBA")
   assert rgba.getchannel("A").getbbox() is not None,(asset,i)
   key=hashlib.sha256(rgba.tobytes()).hexdigest()
   assert key not in seen,(asset,i,"duplicate frame")
   seen.add(key)
   frame=rgba.convert("RGB")
   if prev is not None:assert ImageChops.difference(prev,frame).getbbox() is not None,(asset,i)
   prev=frame
  hardware_report.append([asset,w,h,n,len(seen)])
# Qualify every actual graphic state used by the vintage selector and switch skins.
for asset,n,w,h in (("switch_0.png",1,64,32),("switch_1.png",1,64,32)):
 with Image.open(skin/asset) as im:assert im.size==(w,h),asset
with Image.open(skin/"switch_0.png") as off, Image.open(skin/"switch_1.png") as on:
 a,b=off.convert("RGB"),on.convert("RGB")
 bbox=ImageChops.difference(a,b).getbbox()
 assert bbox is not None and contained((bbox[0],bbox[1],bbox[2]-bbox[0],bbox[3]-bbox[1]),(24,11,18,11)),bbox
# Each generated selector face must preserve its true size, not scale an arrow.
for asset in skin.glob("selector_*_*.png"):
 m=re.fullmatch(r"selector_(menu|field)_(\d+)\.png",asset.name)
 assert m,asset.name
 with Image.open(asset) as im:assert im.size==(int(m[2]),34),asset.name
report=[]
for tab in tabs:
 page=tab["tabName"];entries=tab["componentDefinition"]["componentsData"]
 assert len({name(e) for e in entries})==len(entries),page
 assert len([e for e in entries if name(e)=="headerPatch" and ids(e)=={486}])==1,page
 root_bounds=(0,0,1280,628)
 focus=[e for e in entries if e["bounds"]["acceptsHWFocus"]=="Yes"]
 params=set().union(*(ids(e) for e in focus))
 for e in entries:
  assert contained(rect(e),root_bounds),(page,name(e),rect(e))
  ids(e)
  typ=e["componentData"]["type"]
  if typ in defs:
   children=defs[typ]["componentsData"]
   _,_,w,h=rect(e)
   for child in children:
    assert contained(rect(child),(0,0,w,h)),(page,typ,name(child),rect(child),w,h)
    ids(child)
  elif typ not in ("Label","Button","Plotter","Meter"):
   raise AssertionError((page,typ))
 conditional_pairs=overlays=0
 for a,b in itertools.combinations(entries,2):
  if not overlap(rect(a),rect(b)):continue
  x,y=conditional(a),conditional(b)
  if x is not None and y is not None and x!=y and page in ("ARPÉGIATEUR","PAS 17-32"):
   conditional_pairs+=1;continue
  if allowed_overlay(a,b):
   overlays+=1;continue
  raise AssertionError((page,"overlap",name(a),name(b)))
 if page=="LABO":
  panels=[((22,164,440,444),{34,0,11,14}),((468,164,460,444),{35,36,20,22}),((934,164,324,444),{37,31,5,32,540,541,542})]
  for bounds,expected_ids in panels:
   assert set().union(*(ids(e) for e in focus if contained(rect(e),bounds)))==expected_ids,(page,bounds)
 if page=="PRINCIPAL":
  for j in range(5):
   channel=next(e for e in entries if name(e)=="PRINCIPAL_control"+str(16+j))
   switch=next(e for e in entries if name(e)=="PRINCIPAL_control"+str(38+j))
   assert rect(channel)==(528,131+j*84,106,79)
   assert rect(switch)==(634,145+j*84,88,51)
   assert ids(channel)=={16+j} and ids(switch)=={38+j}
   parts=defs[channel["componentData"]["type"]]["componentsData"]
   dial,label,value=(next(e for e in parts if name(e)==n) for n in ("knob","name","value"))
   assert rect(dial)==(1,12,52,52)
   assert rect(label)==(56,16,50,20) and rect(value)==(56,38,50,22)
   assert rect(channel)[2]>=88 and rect(switch)[2]>=88
   assert not any(overlap(rect(a),rect(b)) for a,b in itertools.combinations((dial,label,value),2))
 if page in ("ARPÉGIATEUR","PAS 17-32"):
  assert sorted(conditional(e) for e in focus if conditional(e) is not None)==[j for j in range(16) for _ in range(6)]
  assert overlays==16
 elif page=="PRÉRÉGLAGES":assert overlays==16
 else:assert not conditional_pairs and not overlays
 q=maps[(tab["fnKeyIndex"],tab["fnKeySubIndex"])]["Q-Links"]
 assert set(q)=={f"Q-Link {i}" for i in range(1,17)},page
 assigned=[v for v in q.values() if v!=-1]
 assert len(assigned)==len(set(assigned)),page
 assert set(assigned)<=params,(page,"unbound Q-Link",set(assigned)-params)
 for width,height in ((1280,628),(800,393)):
  with Image.open(root/"build"/"visual-qc"/f"{page}-{width}.png") as im:
   assert im.size==(width,height),(page,im.size)
   im.verify()
 with Image.open(root/"build"/"visual-qc"/f"{page}-1280.png") as full, Image.open(root/"build"/"visual-qc"/f"{page}-800.png") as small:
  assert ImageChops.difference(full.convert("RGB").resize((800,393),Image.Resampling.LANCZOS),small.convert("RGB")).getbbox() is None,(page,"preview mismatch")
 report.append([page,len(entries),len(focus),len(params),len(assigned),conditional_pairs,overlays,0])
program=ql["Program Mode Q-Links"]
assert len(program)==16 and set(program.values())<=set().union(*(ids(e) for e in tabs[0]["componentDefinition"]["componentsData"]))
with Path("visual-qualification.csv").open("w",encoding="utf-8",newline="") as out:
 w=csv.writer(out);w.writerow(["page","components","focusable_surfaces","bound_parameters","qlinks","exclusive_editor_overlaps","intentional_readout_overlays","unexpected_overlaps"]);w.writerows(report)
with Path("hardware-graphics.csv").open("w",encoding="utf-8",newline="") as out:
 w=csv.writer(out);w.writerow(["asset","width","frame_height","frames","unique_frames"]);w.writerows(hardware_report)
assert sum(r[3] for r in hardware_report)==520
print("PASS: 520 unique rotary/selector frames, 13 preview pairs pixel-exact")
print("PASS: 13 pages, %d root components, %d Q-Link mappings, 26 PNGs; no unexpected overlap" % (sum(x[1] for x in report),sum(x[4] for x in report)))
