from pathlib import Path
import sys,math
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
 im=Image.new("RGB",(1280,628),"#211e1a");d=ImageDraw.Draw(im)
 for y in range(628):
  c=31+int(4*math.sin(y*.08));d.line((0,y,1279,y),fill=(c,c-1,c-3))
 for x in list(range(14))+list(range(1266,1280)):
  k=90+int(25*math.sin(x*1.6));d.line((x,0,x,627),fill=(k+40,k,k-28))
 d.rounded_rectangle((20,8,1259,67),radius=6,fill="#211e19",outline="#796343",width=2)
 d.text((34,15),"LIBERTY MUSIC SOFTWARE",font=font(14),fill="#d3ab6e")
 d.text((32,32),"LIBERTY MINI LEGEND",font=font(26),fill="#ede2c9")
 d.text((1244,36),"MPC EDITION   /   "+name,font=font(15),fill="#d3ab6e",anchor="ra")
 for title,x,w in sections:
  d.rounded_rectangle((x,78,x+w,608),radius=4,outline="#80705a",fill="#292722",width=2)
  d.rectangle((x+1,79,x+w-1,111),fill="#39342c")
  d.text((x+8,85),title,font=font(15),fill="#e8d9bc")
  for xx in (x+5,x+w-5):
   d.ellipse((xx-2,115,xx+2,119),fill="#b49c70")
 im.save(out/(name+".png"))
# All labels are drawn by the firmware from real parameter handles or static labels.
def knobs():
 sz=62;im=Image.new("RGBA",(sz,sz*127))
 for i in range(127):
  a=Image.new("RGBA",(sz,sz));d=ImageDraw.Draw(a);cx=cy=31
  d.ellipse((4,5,58,59),fill="#10100f",outline="#716857",width=2)
  for n in range(40):
   t=n*math.tau/40
   d.line((cx+23*math.cos(t),cy+23*math.sin(t),cx+26*math.cos(t),cy+26*math.sin(t)),fill="#716a58",width=1)
  d.ellipse((10,10,52,52),fill="#242424",outline="#4c4a43",width=2)
  for rad in range(13,0,-1):
   v=int(155+50*(13-rad)/13);d.ellipse((cx-rad,cy-rad,cx+rad,cy+rad),fill=(v,v-5,v-18))
  t=math.radians(135+270*i/126);d.line((cx+18*math.cos(t),cy+18*math.sin(t),cx+26*math.cos(t),cy+26*math.sin(t)),fill="#f3d9a6",width=3)
  im.paste(a,(0,i*sz))
 im.save(out/"knob.png")
 for state in (0,1):
  a=Image.new("RGBA",(52,27));d=ImageDraw.Draw(a)
  d.rounded_rectangle((0,0,51,26),radius=3,fill="#211f1a",outline="#9a8056",width=2)
  d.rectangle((5,5,46,21),fill="#151514");d.rounded_rectangle((19,10,32,16),radius=2,fill="#ffb05a" if state else "#4b3425")
  a.save(out/("switch_"+str(state)+".png"))
knobs()
defs=[];tabs=[];maps=[]
def lab(n,t,xy,size=13,color="ffe6d7b8",mode="Text"):
 return g.entry(n,"Label",g.label_data(mode,color,size,"horizontallyCentred verticallyCentred",t),xy,"No","Show","Always")
def control(i,title,x,y,w,h,kind):
 assert 0<=x<x+w<=1280 and 112<=y<y+h<=608
 name="control"+str(i);parts=[]
 if kind=="knob":
  parts=[g.entry("knob","Knob",g.knob_filmstrip_data("knob.png",127,"Vertical"),rect((w-62)//2,0,62,62),"No","Show","Always"),lab("name",title,rect(0,62,w,18)),lab("value","",rect(0,80,w,18),13,mode="Value")]
  overlay="knob overlay"
 elif kind=="toggle":
  parts=[g.entry("switch","Button",g.button_data("switch_1.png","switch_0.png",1,1),rect((w-52)//2,0,52,27),"No","Show","Always"),lab("name",title,rect(0,29,w,20))]
  overlay="menu overlay"
 else:
  parts=[lab("name",title,rect(0,0,w,18)),lab("value","",rect(0,20,w,34),16,mode="Value")]
  overlay="menu overlay"
 defs.append(o(("key",name),("value",g.component_definition(g.control_actions(overlay,kind!="toggle"),parts,"00000000"))))
 return g.entry(name,name,o(("version",1),("handleName","Data")),rect(x,y,w,h),"Yes","Hide","Always",remap=[("Data",by[i].handle)])
# Explicit geometry, grouped in five classic sections. Native MPC bottom tabs, no duplicated navigation.
sections=[("CONTRÔLEURS",22,196),("OSCILLATEURS",224,294),("MÉLANGEUR",524,200),("MODIFICATEURS",730,380),("SORTIE",1116,142)]
background("PRINCIPAL",sections);background("LABO",[("OSCILLATEURS",22,400),("TRAJET DU SIGNAL",428,510),("CONTRÔLES MIDI",944,314)])
main=[
(0,"ACCORD",58,126,126,100,"knob"),(1,"GLISSÉ",28,240,92,100,"knob"),(2,"MÉLANGE",120,240,92,100,"knob"),
(3,"OSC. MOD.",29,357,92,50,"toggle"),(4,"FILTRE MOD.",120,411,92,50,"toggle"),(5,"LEGATO",29,465,92,50,"toggle"),(6,"PRIORITÉ",28,535,184,56,"menu"),
(7,"OCTAVE 1",229,136,92,56,"menu"),(8,"FORME 1",323,136,190,56,"menu"),
(9,"OCTAVE 2",229,236,92,56,"menu"),(10,"FORME 2",323,236,100,56,"menu"),(11,"ACCORD 2",424,219,92,100,"knob"),
(12,"OCTAVE 3",229,367,92,56,"menu"),(13,"FORME 3",323,367,100,56,"menu"),(14,"ACCORD 3",424,350,92,100,"knob"),(15,"SUIVI OSC. 3",288,517,168,50,"toggle"),
(16,"OSC. 1",531,121,90,100,"knob"),(17,"OSC. 2",624,121,90,100,"knob"),(18,"OSC. 3",531,233,90,100,"knob"),(19,"BRUIT",624,233,90,100,"knob"),(20,"BOUCLE",578,348,90,100,"knob"),(21,"TYPE DE BRUIT",535,498,178,56,"menu"),
(22,"COUPURE",735,124,122,100,"knob"),(23,"RÉSONANCE",859,124,122,100,"knob"),(24,"CONTOUR",983,124,122,100,"knob"),
(25,"ATT. FILTRE",735,251,122,100,"knob"),(26,"DÉCL. FILTRE",859,251,122,100,"knob"),(27,"MAINT. FILTRE",983,251,122,100,"knob"),
(28,"ATT. AMPLI",735,378,122,100,"knob"),(29,"DÉCL. AMPLI",859,378,122,100,"knob"),(30,"MAINT. AMPLI",983,378,122,100,"knob"),
(31,"SUIVI CLAVIER",748,499,152,100,"knob"),(32,"DÉCLIN ACTIF",935,519,165,50,"toggle"),(33,"VOLUME",1122,178,130,100,"knob")]
# Fix 1px shared edges: rectangles are half-open; no area overlaps.
labo=[(34,"DÉRIVE VCO",100,178,240,100,"knob"),(35,"SAT. MIXEUR",455,178,220,100,"knob"),(36,"SAT. VCA",690,178,220,100,"knob"),(37,"PITCH BEND",978,178,240,100,"knob")]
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
for n,typ,data in [("knob overlay","KnobOverlay",g.knob_overlay_data()),("menu overlay","MenuOverlay",g.menu_overlay_data())]:
 defs.append(o(("key",n),("value",g.overlay_component(typ,data,"ff211e1a"))))
repl=[o(("key",p.handle),("value",list(p.choices))) for p in params if p.is_discrete]
tui=o(("pageData",o(("version",1),("componentDefinitions",o(("version",2),("importFiles",[]),("localComponentDefinitions",defs))),("replacementStrings",repl),("info",o(("version",1),("type","CompleteDescription"))),("tabs",tabs))))
q=o(("version",4),("info",o(("version",1),("type","CompleteDescription"))),("Screen Mode Q-Links",o(("version",4),("map",maps))),("Program Mode Q-Links",g.Obj(("Q-Link %d"%(i+1),ql[i]) for i in range(16))))
for n,v in [("TUI.json",tui),("Q-Links.json",q)]: (out/n).write_text(g.dump_json(v)+"\n",encoding="utf-8")
print("38 real controls, 2 pages, no overlapping rectangles")
