from pathlib import Path
import sys,math,random
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"sdk/tools"))
import gen_ui as g
P=ROOT/"plugins/MiniLegend";out=P/"skins";out.mkdir(exist_ok=True)
params=g.load_params(str(P/"build/params.json"));by={p.index:p for p in params}
assert len(by)==38
o=g.obj
def rect(x,y,w,h):return f"{x} {y} {w} {h}"
fontpath="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(size):return ImageFont.truetype(fontpath,size)
def background(name,sections):
 # Deterministic original walnut and anodized-metal textures at native MPC resolution.
 im=Image.new("RGB",(1280,628)); pix=im.load(); rng=random.Random(1971)
 for y in range(628):
  for x in range(1280):
   if x<18 or x>=1262:
    xx=x if x<18 else 1279-x
    grain=12*math.sin(xx*2.7+.23*math.sin(y*.025))+7*math.sin(xx*.9+y*.004)+3*rng.random()
    edge=0.58+0.42*min(1,xx/5)
    pix[x,y]=tuple(max(0,min(255,int((b+grain)*edge))) for b in (146,96,60))
   else:
    c=29+3*math.sin(y*2.8)+2*math.cos(y*.11)+2*rng.random()
    pix[x,y]=(int(c+3),int(c+1),int(c-1))
 d=ImageDraw.Draw(im)
 d.rounded_rectangle((20,7,1259,67),radius=6,outline="#8b7554",width=2)
 d.rounded_rectangle((28,14,68,57),radius=3,fill="#30281e",outline="#d3ab6e",width=2)
 d.line([(37,23),(37,47),(52,47)],fill="#e1be83",width=2)
 d.line([(43,23),(51,39),(62,23)],fill="#e1be83",width=2)
 d.text((82,13),"L I B E R T Y   M U S I C   S O F T W A R E",font=font(11),fill="#d3ab6e")
 d.text((80,29),"LIBERTY MINI LEGEND",font=font(28),fill="#ede2c9",stroke_width=0)
 d.text((805,22),"SYNTHÉTISEUR ANALOGIQUE VIRTUEL",font=font(11),fill="#bba581",anchor="mm")
 d.text((805,42),"L’ÂME DE LA SYNTHÈSE ANALOGIQUE",font=font(10),fill="#9c8b70",anchor="mm")
 d.text((1244,36),"MPC EDITION  /  "+name,font=font(13),fill="#d3ab6e",anchor="ra")
 for i,(title,x,w) in enumerate(sections):
  d.rounded_rectangle((x,78,x+w,608),radius=4,outline="#756652",width=2)
  # Brushed finish inside the module. Never bake interactive controls into the panel.
  for y in range(112,607):
   c=39+int(2*math.sin(y*2.6))+int(2*math.cos(y*.009))
   d.line((x+2,y,x+w-2,y),fill=(c+3,c+1,c-1))
  for y in range(80,112):
   c=54-int((y-80)*.35)
   d.line((x+2,y,x+w-2,y),fill=(c+3,c,c-4))
  d.rectangle((x+7,85,x+28,105),outline="#a88859")
  d.text((x+17,95),f"{i+1:02d}",font=font(10),fill="#d3ab6e",anchor="mm")
  d.text((x+35,95),title,font=font(13),fill="#e8d9bc",anchor="lm")
  for xx in (x+5,x+w-5):
   for yy in (116,602):
    d.ellipse((xx-2,yy-2,xx+2,yy+2),fill="#a8936b")
    d.line((xx-1,yy+1,xx+1,yy-1),fill="#29231b")
 if name=="PRINCIPAL":
  for y in (241,363,485):
   d.line((230,y,512,y),fill="#685940")
  for label,x in (("OCTAVE",273),("FORME",369),("ACCORD",471)):
   d.text((x,124),label,font=font(11),fill="#c6a575",anchor="mm")
  d.text((540,120),"NIVEAU  /  0 = COUPÉ",font=font(10),fill="#b69a73")
  d.text((740,121),"FILTRE À TRANSISTORS   ·   LP 24 dB/OCT",font=font(10),fill="#c6a575")
  d.text((740,249),"CONTOUR DU FILTRE",font=font(10),fill="#c6a575")
  d.text((740,375),"CONTOUR D’AMPLITUDE",font=font(10),fill="#c6a575")
  for y in (243,369,495):
   d.line((738,y,1102,y),fill="#685940")
  d.rectangle((1130,477,1243,570),outline="#a58656",fill="#282218")
  d.text((1186,494),"ML–01",font=font(19),fill="#d3ab6e",anchor="mm")
  d.text((1186,520),"3 VCO",font=font(13),fill="#d3ab6e",anchor="mm")
  d.text((1186,541),"MONO",font=font(13),fill="#d3ab6e",anchor="mm")
 elif name=="LABO":
  d.text((40,132),"DÉRIVE ET CALIBRATION",font=font(13),fill="#c6a575")
  d.text((446,132),"ÉTAGES DE GAIN",font=font(13),fill="#c6a575")
 im.save(out/(name+".png"))
# Supersampled rotary graphics: knurled black rim, brushed metal cap, engraved markings.
def rotary(sz,frames,filename,selector=False,wave=False):
 scale=3;N=sz*scale;cx=cy=(N-1)/2;r=N*.43
 sheet=Image.new("RGBA",(sz,sz*frames))
 for i in range(frames):
  a=Image.new("RGBA",(N,N));d=ImageDraw.Draw(a)
  t=math.radians(135+270*i/max(1,frames-1))
  # tick marks on fixed dial, not a fake meter
  for n in range(11 if not selector else frames):
   th=math.radians(135+270*n/max(1,(10 if not selector else frames-1)))
   d.line((cx+r*.92*math.cos(th),cy+r*.92*math.sin(th),cx+r*1.10*math.cos(th),cy+r*1.10*math.sin(th)),fill="#ac9777",width=scale)
  d.ellipse((cx-r*.89,cy-r*.80+3*scale,cx+r*.89,cy+r*.98),fill="#141210")
  d.ellipse((cx-r*.90,cy-r*.90,cx+r*.90,cy+r*.90),fill="#151514",outline="#696255",width=scale)
  for n in range(44):
   th=math.tau*n/44
   d.line((cx+r*.73*math.cos(th),cy+r*.73*math.sin(th),cx+r*.88*math.cos(th),cy+r*.88*math.sin(th)),fill=("#70695c" if n%2 else "#3d3b36"),width=scale)
  d.ellipse((cx-r*.71,cy-r*.71,cx+r*.71,cy+r*.71),fill="#20211e",outline="#35332d",width=scale)
  cap=r*(.45 if not selector else .32)
  # metallic centre, shaded and brushed
  for yy in range(int(cy-cap),int(cy+cap)+1):
   half=math.sqrt(max(0,cap*cap-(yy-cy)**2))
   v=int(184+29*(cy-yy)/cap+5*math.sin(yy*.7))
   d.line((cx-half,yy,cx+half,yy),fill=(v,v-5,v-18))
  if selector:
   length=r*.61;th=t
   d.line((cx-length*.5*math.cos(th),cy-length*.5*math.sin(th),cx+length*math.cos(th),cy+length*math.sin(th)),fill="#d8cbb1",width=scale*5)
  else:
   d.line((cx+r*.56*math.cos(t),cy+r*.56*math.sin(t),cx+r*.85*math.cos(t),cy+r*.85*math.sin(t)),fill="#f3d9a6",width=scale*2)
  if wave:
   # The six glyphs follow the DSP choice order, not an independent cosmetic setting.
   glyphs=[[(0,1),(.5,0),(1,1)],[(0,1),(.5,0),(.75,.5),(1,0)],[(0,1),(1,0),(1,1)],[(0,1),(0,0),(.5,0),(.5,1),(1,1)],[(0,1),(0,0),(.7,0),(.7,1),(1,1)],[(0,1),(0,0),(.25,0),(.25,1),(1,1)]]
   pts=[(cx+(px-.5)*N*.28,cy+(py-.5)*N*.22) for px,py in glyphs[i]]
   d.line(pts,fill="#332c20",width=scale*2)
  sheet.paste(a.resize((sz,sz),Image.Resampling.LANCZOS),(0,i*sz))
 sheet.save(out/filename)
rotary(72,127,"knob.png")
rotary(52,127,"knob_small.png")
rotary(62,6,"octave.png",True)
rotary(62,6,"wave.png",True,True)
for state in (0,1):
 a=Image.new("RGBA",(64,32));d=ImageDraw.Draw(a)
 d.rounded_rectangle((0,0,63,31),radius=4,fill="#302a21",outline="#a18b64",width=2)
 d.rounded_rectangle((5,5,58,26),radius=3,fill="#10100e",outline="#544d3d")
 for y in range(7,25):
  v=50-int((y-7)*1.5);d.line((8,y,55,y),fill=(v+4,v,v-4))
 d.rounded_rectangle((26,13,39,19),radius=2,fill="#ffb05a" if state else "#4b3425")
 a.save(out/("switch_"+str(state)+".png"))
# A visible menu frame is paired with actual native menu overlays.
a=Image.new("RGBA",(160,34));d=ImageDraw.Draw(a)
d.rounded_rectangle((0,0,159,33),radius=4,fill="#211b14",outline="#947c57",width=2)
d.line((144,12,149,17,154,12),fill="#d2c2a0",width=2);a.save(out/"selector.png")
defs=[];tabs=[];maps=[]
def lab(n,t,xy,size=13,color="ffe6d7b8",mode="Text"):
 return g.entry(n,"Label",g.label_data(mode,color,size,"horizontallyCentred verticallyCentred",t),xy,"No","Show","Always")
def control(i,title,x,y,w,h,kind):
 assert 0<=x<x+w<=1280 and 112<=y<y+h<=608
 name="control"+str(i)
 # Focus highlight follows native host focus, not a fabricated indicator.
 parts=[g.entry("focus","Focus",g.focus_data("ffbd955c"),rect(0,0,w,h),"No","Show","WhenFocussed")]
 if kind in ("knob","small","oct","wave"):
  sz,frames,asset={"knob":(72,127,"knob.png"),"small":(52,127,"knob_small.png"),"oct":(62,6,"octave.png"),"wave":(62,6,"wave.png")}[kind]
  parts += [g.entry("knob","Knob",g.knob_filmstrip_data(asset,frames,"Vertical"),rect((w-sz)//2,0,sz,sz),"No","Show","Always"),lab("name",title,rect(0,sz,w,16),12)]
  # Waveform value is drawn as a glyph in the filmstrip; the native popup contains its full name.
  if kind!="wave":parts.append(lab("value","",rect(0,sz+16,w,16),13,mode="Value"))
  overlay="menu overlay" if kind in ("oct","wave") else "knob overlay"
 elif kind=="toggle":
  parts += [g.entry("switch","Button",g.button_data("switch_1.png","switch_0.png",1,1),rect((w-64)//2,0,64,32),"No","Show","Always"),lab("name",title,rect(0,33,w,18),12)]
  overlay="menu overlay"
 else:
  fw=min(w-6,160);fx=(w-fw)//2
  parts += [lab("name",title,rect(0,0,w,18),12),g.entry("face","Image",o(("version",2),("imageType","Regular"),("colour","0"),("image","selector.png")),rect(fx,19,fw,34),"No","Show","Always"),lab("value","",rect(fx+2,19,fw-18,34),15,mode="Value")]
  overlay="menu overlay"
 defs.append(o(("key",name),("value",g.component_definition(g.control_actions(overlay,kind!="toggle"),parts,"00000000"))))
 return g.entry(name,name,o(("version",1),("handleName","Data")),rect(x,y,w,h),"Yes","Hide","Always",remap=[("Data",by[i].handle)])
# Classic five-column facade, all controls bound to original IDs.
sections=[("CONTRÔLEURS",22,196),("OSCILLATEURS",224,294),("MÉLANGEUR",524,200),("MODIFICATEURS",730,380),("SORTIE",1116,142)]
background("PRINCIPAL",sections);background("LABO",[("OSCILLATEURS",22,400),("TRAJET DU SIGNAL",428,510),("CONTRÔLES MIDI",944,314)])
main=[
(0,"ACCORD",58,126,126,104,"knob"),(1,"GLISSÉ",28,240,92,104,"knob"),(2,"MÉLANGE",120,240,92,104,"knob"),
(3,"OSC. MOD.",29,368,92,51,"toggle"),(4,"FILTRE MOD.",120,368,92,51,"toggle"),(5,"LEGATO",74,443,92,51,"toggle"),(6,"PRIORITÉ",28,535,184,56,"menu"),
(7,"OCTAVE 1",229,137,90,94,"oct"),(8,"FORME 1",321,137,100,94,"wave"),
(9,"OCTAVE 2",229,259,90,94,"oct"),(10,"FORME 2",321,259,100,94,"wave"),(11,"ACCORD 2",424,253,90,104,"knob"),
(12,"OCTAVE 3",229,381,90,94,"oct"),(13,"FORME 3",321,381,100,94,"wave"),(14,"ACCORD 3",424,375,90,104,"knob"),(15,"SUIVI OSC. 3",288,517,168,51,"toggle"),
(16,"OSC. 1",550,136,148,84,"small"),(17,"OSC. 2",550,220,148,84,"small"),(18,"OSC. 3",550,304,148,84,"small"),(19,"BRUIT",550,388,148,84,"small"),(20,"BOUCLE",550,472,148,84,"small"),(21,"TYPE DE BRUIT",535,550,178,56,"menu"),
(22,"COUPURE",735,134,122,104,"knob"),(23,"RÉSONANCE",859,134,122,104,"knob"),(24,"CONTOUR",983,134,122,104,"knob"),
(25,"ATTAQUE",735,260,122,104,"knob"),(26,"DÉCLIN",859,260,122,104,"knob"),(27,"MAINTIEN",983,260,122,104,"knob"),
(28,"ATTAQUE",735,386,122,104,"knob"),(29,"DÉCLIN",859,386,122,104,"knob"),(30,"MAINTIEN",983,386,122,104,"knob"),
(31,"SUIVI CLAVIER",748,501,152,104,"knob"),(32,"DÉCLIN ACTIF",935,519,165,51,"toggle"),(33,"VOLUME",1122,178,130,104,"knob")]
# Mixer has five compact rows, with separate last selector. Avoid any intersection.
main=[(i,t,x,y if i not in (16,17,18,19,20) else 127+(i-16)*84,w,h,k) for i,t,x,y,w,h,k in main]
labo=[(34,"DÉRIVE VCO",100,178,240,104,"knob"),(35,"SAT. MIXEUR",455,178,220,104,"knob"),(36,"SAT. VCA",690,178,220,104,"knob"),(37,"PITCH BEND",978,178,240,104,"knob")]
def add_page(name,idx,items,ql):
 for j,a in enumerate(items):
  _,_,x,y,w,h,_=a
  for b in items[:j]:
   _,_,xx,yy,ww,hh,_=b
   assert not (x<xx+ww and xx<x+w and y<yy+hh and yy<y+h),(a,b)
 children=[control(*c) for c in items]
 tabs.append(o(("version",1),("tabName",name),("fnKeyIndex",idx),("fnKeySubIndex",0),("componentDefinition",g.component_definition([],children,"ff211e1a",bg_image=name+".png")),("qlinkBoundsData",[])))
 maps.append(o(("Tab",idx+1),("SubTab",1),("Bank Direction","Column"),("Q-Links",g.Obj(("Q-Link %d"%(j+1),ql[j] if j<len(ql) else -1) for j in range(16)))))
ql=[22,23,24,33,16,17,18,20,25,26,27,31,28,29,30,1]
add_page("PRINCIPAL",0,main,ql);add_page("LABO",1,labo,[34,35,36,37])
assert sorted(c[0] for c in main+labo)==list(range(38))
# Geometry and asset QA, including minimum native touch region and correct frame counts.
for item in main+labo:
 i,t,x,y,w,h,k=item
 assert w>=88 and h>=51,(i,w,h)
 assert font(12).getlength(t)<=w-2,(i,t)
 height={"knob":104,"small":84,"oct":94,"wave":78,"toggle":51,"menu":53}[k]
 assert height<=h,(i,height,h)
for file,frames in [("knob.png",127),("knob_small.png",127),("octave.png",6),("wave.png",6)]:
 with Image.open(out/file) as im:assert im.height==frames*im.width,(file,im.size)
assert len(ql)==16 and len(set(ql))==16 and set(ql)<=set(c[0] for c in main)
assert len(tabs)==len(maps)==2
for n,typ,data in [("knob overlay","KnobOverlay",g.knob_overlay_data()),("menu overlay","MenuOverlay",g.menu_overlay_data())]:
 defs.append(o(("key",n),("value",g.overlay_component(typ,data,"ff211e1a"))))
repl=[o(("key",p.handle),("value",list(p.choices))) for p in params if p.is_discrete]
tui=o(("pageData",o(("version",1),("componentDefinitions",o(("version",2),("importFiles",[]),("localComponentDefinitions",defs))),("replacementStrings",repl),("info",o(("version",1),("type","CompleteDescription"))),("tabs",tabs))))
q=o(("version",4),("info",o(("version",1),("type","CompleteDescription"))),("Screen Mode Q-Links",o(("version",4),("map",maps))),("Program Mode Q-Links",g.Obj(("Q-Link %d"%(i+1),ql[i]) for i in range(16))))
for n,v in [("TUI.json",tui),("Q-Links.json",q)]: (out/n).write_text(g.dump_json(v)+"\n",encoding="utf-8")
print("PASS: 38 bound controls, 2 pages, 20 Q-Link mappings, nonoverlapping touch rectangles, 4 filmstrips, 38 label/child-size checks")
