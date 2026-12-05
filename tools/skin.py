from pathlib import Path
import csv
from functools import lru_cache
import sys,math,random,unicodedata
from PIL import ImageFilter
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"sdk/tools"))
import gen_ui as g
P=ROOT/"plugins/MiniLegend";out=P/"skins";out.mkdir(exist_ok=True)
params=g.load_params(str(P/"build/params.json"));by={p.index:p for p in params}
assert len(by)==552
o=g.obj
def rect(x,y,w,h):return f"{x} {y} {w} {h}"
fontpath="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
@lru_cache(maxsize=32)
def font(size):return ImageFont.truetype(fontpath,size)
text_fit=[]
numeric_values={}
with Path("numeric-values.tsv").open(encoding="utf-8") as fp:
 for row in csv.DictReader(fp,delimiter="\t"):
  numeric_values.setdefault(int(row["parameter"]),set()).add(row["display"])
assert numeric_values and all(v for v in numeric_values.values())
def fit_values(i):
 return list(by[i].choices) if by[i].choices else sorted(numeric_values.get(i,{by[i].display}))
@lru_cache(maxsize=4096)
def measure_value(size,value):return font(size).getlength(value)

def choice_size(i,width,maximum,page,record=True):
 values=fit_values(i)
 if not values:return maximum
 size=maximum
 while size>9 and max(measure_value(size,v) for v in values)>width-6:size-=1
 longest=max(values,key=lambda v:measure_value(size,v))
 measured=measure_value(size,longest)
 assert measured<=width-6,(page,i,longest,width,size)
 if record:text_fit.append((page,i,len(values),width,size,longest,round(measured,2),round(width-measured,2)))
 return size
# Static help occupies its own footer, clear of native controls/readouts.
motif_help=((38,562,"COPIER LE MOTIF remplace les 32 pas et active Personnalisé."),
            (38,580,"Longueur, Swing, Gate et Octaves restent réglables."))
def background(name,sections):
 # Deterministic original walnut and anodized-metal textures at native MPC resolution.
 im=Image.new("RGB",(1280,628)); pix=im.load(); rng=random.Random(1971)
 for y in range(628):
  for x in range(1280):
   if x<18 or x>=1262:
    xx=x if x<18 else 1279-x
    # Layered longitudinal walnut grain and bevel highlights; maintain the original 18 px footprint.
    u=xx+1.15*math.sin(y*.008)+.55*math.sin(y*.029+xx*.31)
    grain=12*math.sin(u*1.73)+6*math.sin(u*4.9+y*.006)+4*math.sin(u*9.3)+2*rng.random()
    pore=-15*max(0,math.cos(u*2.3+y*.015))**12
    edge=.65+.35*min(1,xx/4)
    highlight=14*math.exp(-((xx-2)/1.35)**2)-12*math.exp(-((xx-16)/1.5)**2)
    pix[x,y]=tuple(max(0,min(255,int((b+grain+pore+highlight)*edge))) for b in (158,109,75))
   else:
    c=28+2.6*math.sin(y*2.8)+2*math.cos(y*.11)+2*rng.random()+3*math.sin(math.pi*x/1280)
    pix[x,y]=(int(c+3),int(c+1),int(c-1))
 d=ImageDraw.Draw(im)
 d.line((18,0,18,627),fill="#0b0907",width=3)
 d.line((1261,0,1261,627),fill="#0b0907",width=3)
 d.rounded_rectangle((20,7,1259,67),radius=6,outline="#8b7554",width=2)
 d.rounded_rectangle((28,14,68,57),radius=3,fill="#30281e",outline="#d3ab6e",width=2)
 d.line([(37,23),(37,47),(52,47)],fill="#e1be83",width=2)
 d.line([(43,23),(51,39),(62,23)],fill="#e1be83",width=2)
 d.text((82,13),"L I B E R T Y   M U S I C   S O F T W A R E",font=font(12),fill="#d3ab6e")
 d.text((80,29),"LIBERTY MINI LEGEND",font=font(30),fill="#ede2c9",stroke_width=0)
 d.text((781,22),"MPC EDITION · "+name,font=font(12),fill="#d3ab6e",anchor="mm")
 d.text((781,42),"L’ÂME DE LA SYNTHÈSE ANALOGIQUE",font=font(10),fill="#d0bc99",anchor="mm")
 # The reference's patch cartouche uses the actual preset-name parameter, not baked text.
 d.rounded_rectangle((965,14,1249,59),radius=4,fill="#191611",outline="#927951",width=1)
 d.text((979,18),"SON CHARGÉ",font=font(10),fill="#d8bb8b")
 top=164 if name in ("LABO","MODULATION","ADSR","MATRICE 01-08","MATRICE 09-16") else 210 if name in ("EFFETS","COULEUR") else 164 if name=="RÉGLAGES" else 150 if name=="PRÉRÉGLAGES" else 78
 if name=="RÉGLAGES":
  d.rounded_rectangle((22,78,1258,153),radius=4,fill="#302b24",outline="#756652",width=2)
  d.rectangle((35,91,77,139),outline="#a88859",width=2)
  d.text((56,115),"07",font=font(18),fill="#d3ab6e",anchor="mm")
  d.text((92,90),"MOTEUR AUDIO & PRÉFÉRENCES",font=font(11),fill="#d8bb8b")
  d.text((92,108),"Réglages",font=font(26),fill="#f0e2c7")
  d.text((1236,116),"SERVICE TECHNIQUE",font=font(13),fill="#d8bb8b",anchor="rm")
 elif name=="PRÉRÉGLAGES":
  d.rounded_rectangle((22,78,1258,140),radius=4,fill="#302b24",outline="#756652",width=2)
  d.text((40,90),"06 · BIBLIOTHÈQUE DE SONS",font=font(22),fill="#f0e2c7")
  d.text((1236,111),"INIT + 200 SONS D’USINE",font=font(14),fill="#d8bb8b",anchor="rm")
 elif name in ("EFFETS","COULEUR"):
  d.rounded_rectangle((22,78,1258,200),radius=4,fill="#302b24",outline="#756652",width=2)
  d.rectangle((35,91,77,139),outline="#a88859",width=2)
  d.text((56,115),"05",font=font(18),fill="#d3ab6e",anchor="mm")
  d.text((92,90),"TRAITEMENT STÉRÉO & ROUTAGE",font=font(11),fill="#d8bb8b")
  d.text((92,108),"Baie d’effets",font=font(26),fill="#f0e2c7")
  d.text((40,172),"01–04 · TEMPS ET MOUVEMENT" if name=="EFFETS" else "05–08 · COULEUR ET DYNAMIQUE",font=font(14),fill="#d3ab6e")
 elif name=="LABO":
  d.rounded_rectangle((22,78,1258,153),radius=4,fill="#302b24",outline="#756652",width=2)
  d.rectangle((35,91,77,139),outline="#a88859",width=2)
  d.text((56,115),"02",font=font(18),fill="#d3ab6e",anchor="mm")
  d.text((92,90),"COMPOSANTS & CALIBRATION",font=font(11),fill="#d8bb8b")
  d.text((92,108),"Laboratoire analogique",font=font(26),fill="#f0e2c7")
  d.rounded_rectangle((895,88,1244,143),radius=3,fill="#201b15",outline="#80694a")
  d.text((912,99),"CIRCUIT ACTUEL",font=font(11),fill="#d8bb8b")
  d.text((912,116),"ML-01 · BASE MONOPHONIQUE",font=font(14),fill="#f0e2c7")
  # Identification only, not a selector.
 elif name.startswith("MATRICE"):
  d.rounded_rectangle((22,78,1258,153),radius=4,fill="#302b24",outline="#756652",width=2)
  d.rectangle((35,91,77,139),outline="#a88859",width=2)
  d.text((56,115),"03",font=font(18),fill="#d3ab6e",anchor="mm")
  d.text((92,90),"ROUTAGE DE MODULATION",font=font(11),fill="#d8bb8b")
  d.text((92,108),"Matrice de modulation",font=font(26),fill="#f0e2c7")
  d.text((1236,116),"16 CONNEXIONS · "+name[-5:],font=font(13),fill="#d8bb8b",anchor="rm")
 elif name in ("MODULATION","ADSR"):
  d.rounded_rectangle((22,78,1258,153),radius=4,fill="#302b24",outline="#756652",width=2)
  d.rectangle((35,91,77,139),outline="#a88859",width=2)
  d.text((56,115),"03",font=font(18),fill="#d3ab6e",anchor="mm")
  d.text((92,90),"OSCILLATEURS DE COMMANDE" if name=="MODULATION" else "CONTOURS DE MODULATION",font=font(11),fill="#d8bb8b")
  d.text((92,108),"Studio de modulation" if name=="MODULATION" else "Enveloppes ADSR",font=font(26),fill="#f0e2c7")
  d.text((1236,116),"4 LFO INDÉPENDANTS" if name=="MODULATION" else "4 ENVELOPPES INDÉPENDANTES",font=font(13),fill="#d8bb8b",anchor="rm")
 for i,(title,x,w) in enumerate(sections):
  d.rounded_rectangle((x,top,x+w,608),radius=4,outline="#756652",width=2)
  d.line((x+3,top+1,x+w-3,top+1),fill="#ab9473")
  d.line((x+w-1,top+5,x+w-1,604),fill="#161412",width=2)
  d.line((x+3,top+35,x+3,604),fill="#554b3b")
  d.line((x+3,605,x+w-3,605),fill="#161412",width=2)
  # Brushed finish inside the module. Never bake interactive controls into the panel.
  for y in range(top+34,607):
   # Layered anodized-metal face with subtle horizontal grain and vertical light falloff.
   v=(y-top-34)/max(1,607-top-34)
   c=30+int(2*math.sin(y*2.6))+int(5*(1-v))+int(1.5*math.sin(y*.19))
   d.line((x+2,y,x+w-2,y),fill=(c+3,c+1,c-1))
  for y in range(top+2,top+34):
   c=47-int((y-top-2)*.29)+int(3*math.sin((y-top-2)*.11))
   d.line((x+2,y,x+w-2,y),fill=(c+3,c,c-4))
  d.line((x+3,top+34,x+w-3,top+34),fill="#8b7658")
  d.line((x+3,top+35,x+w-3,top+35),fill="#171411")
  d.line((x+2,top+39,x+2,604),fill="#665945")
  d.line((x+w-2,top+39,x+w-2,604),fill="#171411")
  d.rectangle((x+7,top+7,x+28,top+27),outline="#a88859")
  d.text((x+17,top+17),chr(65+i) if name in ("LABO","RÉGLAGES") else f"{i+1:02d}",font=font(10),fill="#d3ab6e",anchor="mm")
  title_size=14
  while title_size>10 and font(title_size).getlength(title)>w-43:title_size-=1
  assert font(title_size).getlength(title)<=w-43,(name,title,w)
  d.text((x+35,top+17),title,font=font(title_size),fill="#f0e2c7",anchor="lm")
  for xx in (x+5,x+w-5):
   for yy in (top+38,602):
    d.ellipse((xx-2,yy-2,xx+2,yy+2),fill="#a8936b")
    d.line((xx-1,yy+1,xx+1,yy-1),fill="#29231b")
 if name=="PRINCIPAL":
  for y in (241,363,485):
   d.line((230,y,512,y),fill="#685940")
  for label,x in (("OCTAVE",273),("FORME",369),("ACCORD",471)):
   d.text((x,124),label,font=font(11),fill="#d8bb8b",anchor="mm")
  d.text((581,120),"NIVEAU",font=font(10),fill="#b69a73",anchor="mm")
  d.text((678,120),"CIRCUIT",font=font(10),fill="#b69a73",anchor="mm")
  for y in (211,295,379,463,547):d.line((535,y,713,y),fill="#554b3b")
  d.text((740,121),"FILTRE À TRANSISTORS   ·   LP 24 dB/OCT",font=font(11),fill="#d8bb8b")
  d.text((740,249),"CONTOUR DU FILTRE",font=font(11),fill="#d8bb8b")
  d.text((740,375),"CONTOUR D’AMPLITUDE",font=font(11),fill="#d8bb8b")
  for y in (243,369,495):
   d.line((738,y,1102,y),fill="#685940")
  d.rectangle((1130,477,1243,570),outline="#a58656",fill="#282218")
  d.text((1186,494),"ML–01",font=font(19),fill="#d3ab6e",anchor="mm")
  d.text((1186,520),"3 VCO",font=font(13),fill="#d3ab6e",anchor="mm")
  d.text((1186,541),"MONO",font=font(13),fill="#d3ab6e",anchor="mm")
  d.text((1186,565),"2× DSP",font=font(10),fill="#d0bc99",anchor="mm")
  d.text((1187,318),"NIVEAU DE SORTIE",font=font(10),fill="#d8bb8b",anchor="mm")
  for x,t in [(1129,"-60"),(1167,"-40"),(1205,"-20"),(1245,"0")]:d.text((x,336),t,font=font(9),fill="#c6b99f",anchor="mm")
  d.text((1187,407),"CRÊTE · dBFS",font=font(10),fill="#d0bc99",anchor="mm")
 elif name=="LABO":
  for title,x,w,footer in [
   ("Accord et dérive",22,440,"Dérive : 0–20 cents · accords OSC : ±7 st"),
   ("Étages de gain et réaction",468,460,"Gain et boucle : 0–10 · coupure : Hz"),
   ("Expression et contours",934,324,"Suivi : 0–100 % · hauteur : 1–12 st")]:
   assert font(14).getlength(title)<w-32
   d.text((x+16,214),title,font=font(14),fill="#d8bb8b")
   d.line((x+15,233,x+w-15,233),fill="#685940")
   d.line((x+15,392,x+w-15,392),fill="#685940")
   d.line((x+15,566,x+w-15,566),fill="#685940")
   assert font(11).getlength(footer)<w-32
   d.text((x+w/2,582),footer,font=font(11),fill="#d0bc99",anchor="mm")
 if name=="MODULATION":
  for x in (22,332,642,952):
   d.text((x+154,215),"SORTIE BIPOLAIRE",font=font(11),fill="#d8bb8b",anchor="mm")
   d.rounded_rectangle((x+65,226,x+241,251),radius=3,fill="#201b15",outline="#80694a")
   d.line((x+12,367,x+294,367),fill="#685940")
   d.text((x+154,581),"PROFONDEUR 0 % = NEUTRE",font=font(10),fill="#d0bc99",anchor="mm")
 if name=="ADSR":
  for x in (22,332,642,952):
   d.text((x+154,212),"SORTIE RÉELLE · HISTORIQUE",font=font(11),fill="#d8bb8b",anchor="mm")
   d.rounded_rectangle((x+12,223,x+294,286),radius=3,fill="#201b15",outline="#80694a")
   d.line((x+12,400,x+294,400),fill="#685940")
   d.text((x+154,590),"PROFONDEUR 0 % = NEUTRE",font=font(10),fill="#d0bc99",anchor="mm")
 if name.startswith("MATRICE"):
  first=0 if name.endswith("01-08") else 8
  for col in range(2):
   x=22+col*622
   for row in range(4):
    y=236+row*87
    d.text((x+10,y-15),f"CONNEXION {first+col*4+row+1:02d}",font=font(11),fill="#d8bb8b")
    d.line((x+10,y-3,x+602,y-3),fill="#685940")
   d.text((x+306,589),"SORTIE RÉELLE · INTENSITÉ SIGNÉE",font=font(11),fill="#d0bc99",anchor="mm")
 if name in ("ARPÉGIATEUR","PAS 17-32"):
  bank=0 if name=="ARPÉGIATEUR" else 1
  d.text((267,121),"MOTIF PERSONNALISÉ · "+("01–16" if bank==0 else "17–32"),font=font(15),fill="#d8bb8b")
  d.text((1231,121),"ÉDITION DU PAS SÉLECTIONNÉ",font=font(12),fill="#d8bb8b",anchor="ra")
  d.line((265,318,1237,318),fill="#80694a")
  d.text((270,335),"PARAMÈTRES DU PAS · PERSONNALISÉ",font=font(13),fill="#d8bb8b")
  d.text((270,567),"Les réglages s'appliquent au motif personnalisé.",font=font(13),fill="#d0bc99")
  d.text((270,588),"Tenue : multiplicateur du Gate global. Fondamentale : 0 = note jouée.",font=font(12),fill="#d0bc99")
  for j in range(16):
   for on in (False,True):
    im2=Image.new("RGBA",(116,64),"#211e19");dd=ImageDraw.Draw(im2)
    dd.rounded_rectangle((1,1,114,62),radius=4,fill="#55402a" if on else "#26231e",outline="#d3ab6e" if on else "#70604b",width=2)
    dd.text((58,23),f"{bank*16+j+1:02d}",font=font(17),fill="#f0d7ae",anchor="mm")
    im2.save(out/f"step_{bank*16+j+1:02d}_{int(on)}.png")
 if name=="MOTIFS":
  d.text((38,126),"100 MOTIFS D'USINE",font=font(22),fill="#f0e2c7")
  d.text((38,160),"10 familles · 10 variations",font=font(13),fill="#d8bb8b")
  for x,y,t in motif_help:
   d.text((x,y),t,font=font(13),fill="#f0e2c7")
  d.text((850,126),"FAMILLES MUSICALES",font=font(16),fill="#d8bb8b")
  for i,t in enumerate(("Classique","Funk","Acid","Disco","Jazz","Séquences","Basses","Ciné","Progressif","Expérimental")):
   yy=165+i*40
   d.text((850,yy),f"{i+1:02d}  {t}",font=font(14),fill="#f0e2c7")
   d.text((1227,yy),"10 motifs",font=font(12),fill="#d8bb8b",anchor="ra")
   d.line((850,yy+22,1230,yy+22),fill="#685940")
 if name in ("EFFETS","COULEUR"):
  for x in (22,332,642,952):
   d.line((x+10,309,x+296,309),fill="#685940")
   d.text((x+153,567),"TRANSITIONS LISSÉES",font=font(10),fill="#d8bb8b",anchor="mm")
   d.text((x+153,588),"MÉLANGE 0 % = SIGNAL DIRECT",font=font(10),fill="#d0bc99",anchor="mm")
 if name=="PRÉRÉGLAGES":
  for j,(t,n) in enumerate(zip(("Basses analogiques","Leads vintage","Basses funk","Leads progressifs","Synthwave","Séquences","Cinéma","Cuivres vintage","Sons pincés","Nappes ambient","Expérimental"),(40,35,20,20,15,15,15,10,10,10,10))):
   yy=268+j*26
   d.text((34,yy),t,font=font(12),fill="#f0e2c7")
   d.text((251,yy),str(n),font=font(12),fill="#d8bb8b",anchor="ra")
  d.text((294,193),"N°",font=font(12),fill="#d8bb8b")
  d.text((337,193),"NOM DU SON",font=font(12),fill="#d8bb8b")
  d.text((896,193),"FAV.",font=font(12),fill="#d8bb8b",anchor="ma")
  for j in range(8):
   y=216+j*41
   d.rounded_rectangle((284,y,922,y+37),radius=3,fill="#221f19" if j%2==0 else "#2b2620",outline="#4e4537")
   d.text((300,y+18),f"{j+1:02d}",font=font(12),fill="#d8bb8b",anchor="mm")
   for on in (0,1):
    face=Image.new("RGBA",(638,37),"#25211c");dd=ImageDraw.Draw(face)
    dd.rounded_rectangle((0,0,637,36),radius=3,fill="#59412a" if on else ("#221f19" if j%2==0 else "#2b2620"),outline="#d3ab6e" if on else "#4e4537")
    dd.text((16,18),f"{j+1:02d}",font=font(12),fill="#f0e2c7",anchor="mm")
    face.save(out/f"preset_row_{j}_{on}.png")
  d.text((953,194),"SON CHARGÉ",font=font(13),fill="#d8bb8b")
  d.text((951,563),"Favoris et A/B : propres au projet.",font=font(11),fill="#d0bc99")
 if name=="RÉGLAGES":
  def info(x,y,w,title,value):
   d.text((x,y),title,font=font(11),fill="#d8bb8b")
   d.text((x,y+19),value,font=font(15),fill="#f0e2c7")
   d.line((x,y+43,x+w,y+43),fill="#685940")
  # Mono classique reste indiqué dans VOIX DU MOTEUR ; contrôle tactile de gain.
  # Suréchantillonnage 2x documenté ; emplacement du circuit retour.
  d.text((39,340),"CONTRÔLE MIDI",font=font(12),fill="#d3ab6e")
  d.text((39,586),"Vintage : moteur Précision uniquement.",font=font(11),fill="#d0bc99")
  # The synth remains monophonic; use the slot for the actual noise selector.
  # The synth/FX routing remains unchanged; real contour selector.
  d.text((446,340),"CONTOURS ET CALIBRATION",font=font(12),fill="#d3ab6e")
  d.text((446,586),"Ladder : quatre pôles, 24 dB/octave.",font=font(11),fill="#d0bc99")
  # The language remains French; replace static info with the mixer selector.
  # Native dimensions remain documented; this slot now holds the saturation selector.
  # The documentary size is still stated in the ZIP; use this slot for a real DSP control.
  d.text((891,523),"Comportement du moteur Précision.",font=font(11),fill="#d0bc99")
  d.text((891,541),"Intensité : DÉRIVE (ct).",font=font(11),fill="#d0bc99")
  d.text((891,565),"Version 1.0.0 · RC2",font=font(14),fill="#f0e2c7")
  d.text((891,586),"ARM32 / ARM64",font=font(12),fill="#d8bb8b")
 im.save(out/(name+".png"))
# Supersampled rotary graphics: knurled black rim, brushed metal cap, engraved markings.
def rotary(sz,frames,filename,selector=False,wave=False):
 scale=4;N=sz*scale;cx=cy=(N-1)/2;r=N*.43
 sheet=Image.new("RGBA",(sz,sz*frames))
 for i in range(frames):
  a=Image.new("RGBA",(N,N));d=ImageDraw.Draw(a)
  t=math.radians(135+270*i/max(1,frames-1))
  # tick marks on fixed dial, not a fake meter
  for n in range(11 if not selector else frames):
   th=math.radians(135+270*n/max(1,(10 if not selector else frames-1)))
   major=selector or n in (0,5,10)
   inner=r*(.92 if major else .98)
   d.line((cx+inner*math.cos(th),cy+inner*math.sin(th),cx+r*1.10*math.cos(th),cy+r*1.10*math.sin(th)),fill="#d6c3a1" if major else "#988268",width=scale if not major else max(scale, int(scale*1.35)))
  shadow=Image.new("RGBA",(N,N));sd=ImageDraw.Draw(shadow)
  sd.ellipse((cx-r*.9,cy-r*.82+scale,cx+r*.9,cy+r*.99),fill=(0,0,0,220))
  a=Image.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(2*scale)),a);d=ImageDraw.Draw(a)
  d.ellipse((cx-r*.89,cy-r*.80+3*scale,cx+r*.89,cy+r*.98),fill="#141210")
  d.ellipse((cx-r*.90,cy-r*.90,cx+r*.90,cy+r*.90),fill="#151514",outline="#696255",width=scale)
  for n in range(44):
   th=math.tau*n/44
   d.line((cx+r*.73*math.cos(th),cy+r*.73*math.sin(th),cx+r*.88*math.cos(th),cy+r*.88*math.sin(th)),fill=("#70695c" if n%2 else "#3d3b36"),width=scale)
  d.ellipse((cx-r*.71,cy-r*.71,cx+r*.71,cy+r*.71),fill="#20211e",outline="#35332d",width=scale)
  # Radial falloff and a restrained highlight model the black moulded shoulder.
  for rr in range(int(r*.70),int(r*.49),-scale):
   shade=int(26+15*(1-rr/(r*.71)))
   d.ellipse((cx-rr,cy-rr,cx+rr,cy+rr),outline=(shade+2,shade+1,shade),width=scale)
  for n in range(44):
   th=math.tau*n/44
   d.line((cx+r*.76*math.cos(th),cy+r*.76*math.sin(th),cx+r*.86*math.cos(th),cy+r*.86*math.sin(th)),fill="#918779" if math.sin(th)<-.3 else "#242320",width=scale)
  d.arc((cx-r*.89,cy-r*.89,cx+r*.89,cy+r*.89),195,310,fill="#9a9180",width=scale)
  d.arc((cx-r*.82,cy-r*.82,cx+r*.82,cy+r*.82),20,150,fill="#100f0d",width=scale)
  d.arc((cx-r*.69,cy-r*.69,cx+r*.69,cy+r*.69),15,145,fill="#11110f",width=scale*2)
  d.arc((cx-r*.58,cy-r*.58,cx+r*.58,cy+r*.58),195,315,fill="#49443a",width=scale)
  cap=r*(.45 if not selector else .32)
  # metallic centre, shaded and brushed
  for yy in range(int(cy-cap),int(cy+cap)+1):
   half=math.sqrt(max(0,cap*cap-(yy-cy)**2))
   v=int(166+32*(cy-yy)/cap+6*math.sin(yy*.7)+2*math.sin(yy*2.1))
   d.line((cx-half,yy,cx+half,yy),fill=(v,v-5,v-18))
  d.ellipse((cx-cap,cy-cap,cx+cap,cy+cap),outline="#a79a7f",width=scale)
  d.arc((cx-cap*.86,cy-cap*.86,cx+cap*.86,cy+cap*.86),205,315,fill="#e1d3b8",width=scale)
  if selector:
   length=r*.61;th=t
   d.line((cx-length*.5*math.cos(th),cy-length*.5*math.sin(th),cx+length*math.cos(th),cy+length*math.sin(th)),fill="#151310",width=scale*7)
   d.line((cx-length*.5*math.cos(th),cy-length*.5*math.sin(th),cx+length*math.cos(th),cy+length*math.sin(th)),fill="#d8cbb1",width=scale*4)
   tx=cx+r*.82*math.cos(th);ty=cy+r*.82*math.sin(th)
   d.ellipse((tx-scale,ty-scale,tx+scale,ty+scale),fill="#f3d9a6")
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
rotary(96,127,"knob_large.png")
rotary(112,127,"knob_lab.png")
rotary(52,127,"knob_small.png")
rotary(62,6,"octave.png",True)
# Separate the selected waveform glyph from the metal pointer, as in the reference.
rotary(62,6,"wave_base.png",True)
with Image.open(out/"wave_base.png") as base:
 wave_strip=Image.new("RGBA",(62,80*6))
 glyphs=[[(0,1),(.5,0),(1,1)],[(0,1),(.5,0),(.75,.5),(1,0)],[(0,1),(1,0),(1,1)],[(0,1),(0,0),(.5,0),(.5,1),(1,1)],[(0,1),(0,0),(.7,0),(.7,1),(1,1)],[(0,1),(0,0),(.25,0),(.25,1),(1,1)]]
 for i,glyph in enumerate(glyphs):
  frame=Image.new("RGBA",(62,80));frame.alpha_composite(base.crop((0,i*62,62,(i+1)*62)))
  d=ImageDraw.Draw(frame)
  d.line([(19+x*24,64+y*11) for x,y in glyph],fill="#e4d0a8",width=2)
  wave_strip.paste(frame,(0,i*80))
 wave_strip.save(out/"wave.png")
(out/"wave_base.png").unlink()
for state in (0,1):
 a=Image.new("RGBA",(64,32));d=ImageDraw.Draw(a)
 d.rounded_rectangle((0,0,63,31),radius=4,fill="#302a21",outline="#a18b64",width=2)
 d.rounded_rectangle((5,5,58,26),radius=3,fill="#10100e",outline="#544d3d")
 for y in range(7,25):
  v=50-int((y-7)*1.5);d.line((8,y,55,y),fill=(v+4,v,v-4))
 # Recessed amber lens. The two states are still driven exclusively by the actual bool parameter.
 d.rounded_rectangle((24,11,41,21),radius=3,fill="#0b0907",outline="#66543c")
 d.rounded_rectangle((26,13,39,19),radius=2,fill="#ffb05a" if state else "#4b3425")
 if state:
  d.line((28,14,37,14),fill="#ffe2a6")
  d.line((28,18,37,18),fill="#ce783a")
 a.save(out/("switch_"+str(state)+".png"))
# A visible menu frame is paired with actual native menu overlays.
a=Image.new("RGBA",(160,34));d=ImageDraw.Draw(a)
d.rounded_rectangle((0,0,159,33),radius=4,fill="#211b14",outline="#947c57",width=2)
d.line((4,3,155,3),fill="#b39a70")
d.line((4,30,155,30),fill="#100e0b")
d.line((138,5,138,28),fill="#66543c")
d.line((144,12,149,17,154,12),fill="#d2c2a0",width=2);a.save(out/"selector.png")
# Render selector faces at their native width, rather than stretching arrows and bevels.
def selector_spec(i,w,kind,page,record=True):
 fw=w-6;fx=3
 reserve=26 if kind=="menu" else 24
 tw=fw-reserve-6
 fs=15 if w>=110 else 11
 if record:fs=choice_size(i,tw,fs,page)
 else:
  values=fit_values(i)
  while fs>9 and max(measure_value(fs,v) for v in values)>tw-6:fs-=1
 asset=f"selector_{kind}_{fw}.png"
 if not (out/asset).exists():
  face=Image.new("RGBA",(fw,34));dd=ImageDraw.Draw(face)
  dd.rounded_rectangle((0,0,fw-1,33),radius=4,fill="#211b14",outline="#947c57",width=2)
  dd.line((4,3,fw-5,3),fill="#b39a70")
  dd.line((4,30,fw-5,30),fill="#100e0b")
  dd.line((fw-reserve,5,fw-reserve,28),fill="#66543c")
  cx=fw-reserve//2
  if kind=="menu":
   dd.line((cx-5,13,cx,18,cx+5,13),fill="#d2c2a0",width=2)
  else:
   # Rotary edit symbol: denotes the native knob overlay, not a second control.
   dd.ellipse((cx-6,11,cx+6,23),outline="#d2c2a0",width=1)
   dd.line((cx,17,cx+3,13),fill="#d2c2a0",width=1)
  face.save(out/asset)
 return fw,fx,tw,fs,asset
# Meter: 20 segments spanning -60 to 0 dBFS; actual signal handles only.
for filename,lit in (("meter_off.png",0),("meter_peak.png",1),("meter_rms.png",2)):
 a=Image.new("RGBA",(120,24),"#171511");d=ImageDraw.Draw(a)
 for j in range(20):
  x=2+j*6
  color=("#e5974e" if j>=16 else "#b8a05a") if lit==1 else ("#f0ad57" if j>=16 else "#d7c27d") if lit==2 else "#3b3326"
  d.rectangle((x,3,x+4,20),fill=color)
 a.save(out/filename)
defs=[];tabs=[];maps=[]
def lab(n,t,xy,size=14,color="ffe6d7b8",mode="Text"):
 return g.entry(n,"Label",g.label_data(mode,color,size,"horizontallyCentred verticallyCentred",t),xy,"No","Show","Always")
def control(i,title,x,y,w,h,kind,page,invalidating=None):
 assert 0<=x<x+w<=1280 and 112<=y<y+h<=608
 name=page+"_control"+str(i)
 # Focus highlight follows native host focus, not a fabricated indicator.
 parts=[g.entry("focus","Focus",g.focus_data("ffbd955c"),rect(0,0,w,h),"No","Show","WhenFocussed")]
 if kind=="mix":
  # Hardware-style channel: rotary on the left, its two real labels on the right.
  assert w==106 and h==79
  assert font(10).getlength(title)<=w-56-4,(i,title)
  parts += [g.entry("knob","Knob",g.knob_filmstrip_data("knob_small.png",127,"Vertical"),rect(1,12,52,52),"No","Show","Always"),lab("name",title,rect(56,16,w-56,20),10),lab("value","",rect(56,38,w-56,22),choice_size(i,w-56,12,page),mode="Value")]
  overlay="knob overlay"
 elif kind=="wave":
  parts += [g.entry("knob","Knob",g.knob_filmstrip_data("wave.png",6,"Vertical"),rect((w-62)//2,0,62,80),"No","Show","Always"),lab("name",title,rect(0,80,w,14),12)]
  overlay="menu overlay"
 elif kind in ("knob","small","oct","large","lab"):
  sz,frames,asset={"knob":(72,127,"knob.png"),"small":(52,127,"knob_small.png"),"oct":(62,6,"octave.png"),"wave":(62,6,"wave.png"),"large":(96,127,"knob_large.png"),"lab":(112,127,"knob_lab.png")}[kind]
  parts += [g.entry("knob","Knob",g.knob_filmstrip_data(asset,frames,"Vertical"),rect((w-sz)//2,0,sz,sz),"No","Show","Always"),lab("name",title,rect(0,sz,w,16),13)]
  # Waveform value is drawn as a glyph in the filmstrip; the native popup contains its full name.
  if kind!="wave":parts.append(lab("value","",rect(0,sz+16,w,16),choice_size(i,w,14,page),mode="Value"))
  overlay="menu overlay" if kind in ("oct","wave") else "knob overlay"
 elif kind=="toggle":
  parts += [g.entry("switch","Button",g.button_data("switch_1.png","switch_0.png",1,1),rect((w-64)//2,0,64,32),"No","Show","Always"),lab("name",title,rect(0,33,w,18),13)]
  overlay="menu overlay"
 else:
  fw,fx,tw,fs,asset=selector_spec(i,w,kind,page)
  parts += [lab("name",title,rect(0,0,w,18),13),g.entry("face","Image",o(("version",2),("imageType","Regular"),("colour","0"),("image",asset)),rect(fx,19,fw,34),"No","Show","Always"),lab("value","",rect(fx+3,19,tw,34),fs,mode="Value")]
  overlay="knob overlay" if kind=="field" else "menu overlay"
 defs.append(o(("key",name),("value",g.component_definition(g.control_actions(overlay,kind!="toggle"),parts,"00000000"))))
 return g.entry(name,name,o(("version",1),("handleName","Data")),rect(x,y,w,h),"Yes","Hide","Always",remap=[("Data",by[i].handle)],invalidating=invalidating)
# Classic five-column facade, all controls bound to original IDs.
sections=[("CONTRÔLEURS",22,196),("OSCILLATEURS",224,294),("MÉLANGEUR",524,200),("MODIFICATEURS",730,380),("SORTIE",1116,142)]
background("PRINCIPAL",sections);background("LABO",[("OSCILLATEURS",22,440),("TRAJET DU SIGNAL",468,460),("VOIX ET CONTOURS",934,324)])
background("MODULATION",[(f"LFO {i+1}",22+i*310,306) for i in range(4)])
background("ADSR",[(f"ENV {i+1}",22+i*310,306) for i in range(4)])
background("MATRICE 01-08",[("CONNEXIONS 01–04",22,612),("CONNEXIONS 05–08",644,612)])
background("MATRICE 09-16",[("CONNEXIONS 09–12",22,612),("CONNEXIONS 13–16",644,612)])
for bank,name in enumerate(("ARPÉGIATEUR","PAS 17-32")):
 background(name,[("COMMANDES DE JEU",22,216),("SÉQUENCEUR · MOTIF",244,1014)])
background("MOTIFS",[("NAVIGATEUR",22,805),("CATÉGORIES",833,425)])
background("EFFETS",[("CHORUS ANALOGIQUE",22,306),("ÉCHO À BANDE",332,306),("PHASER ANALOGIQUE",642,306),("FLANGER VINTAGE",952,306)])
background("COULEUR",[("SATURATION",22,306),("ÉGALISEUR",332,306),("COMPRESSEUR",642,306),("LIMITEUR",952,306)])
background("PRÉRÉGLAGES",[("CATÉGORIES",22,246),("BIBLIOTHÈQUE",274,660),("SON COURANT",940,318)])
background("RÉGLAGES",[("MOTEUR AUDIO",22,400),("VOIX & CONTOURS AVANCÉS",428,440),("INTERFACE",874,384)])
main=[
(0,"ACCORD",57,126,126,104,"knob"),(1,"GLISSÉ",28,240,92,104,"knob"),(2,"MÉLANGE",120,240,92,104,"knob"),
(3,"OSC. MOD.",28,368,92,51,"toggle"),(4,"MOD. VCF",120,368,92,51,"toggle"),(5,"LEGATO",74,443,92,51,"toggle"),(6,"PRIORITÉ",28,535,184,56,"menu"),
(7,"OCTAVE 1",229,137,90,94,"oct"),(8,"FORME 1",321,137,100,94,"wave"),
(9,"OCTAVE 2",229,259,90,94,"oct"),(10,"FORME 2",321,259,100,94,"wave"),(11,"ACCORD 2",424,253,90,104,"knob"),
(12,"OCTAVE 3",229,381,90,94,"oct"),(13,"FORME 3",321,381,100,94,"wave"),(14,"ACCORD 3",424,375,90,104,"knob"),(15,"SUIVI OSC. 3",288,517,168,51,"toggle"),
(16,"OSC. 1",550,136,148,84,"small"),(17,"OSC. 2",550,220,148,84,"small"),(18,"OSC. 3",550,304,148,84,"small"),(19,"BRUIT",550,388,148,84,"small"),(20,"BOUCLE",550,472,148,84,"small"),(21,"TYPE DE BRUIT",535,550,178,56,"menu"),
(22,"COUPURE",735,134,122,104,"knob"),(23,"RÉSONANCE",859,134,122,104,"knob"),(24,"CONTOUR",983,134,122,104,"knob"),
(25,"ATTAQUE",735,260,122,104,"knob"),(26,"DÉCLIN",859,260,122,104,"knob"),(27,"MAINTIEN",983,260,122,104,"knob"),
(28,"ATTAQUE",735,386,122,104,"knob"),(29,"DÉCLIN",859,386,122,104,"knob"),(30,"MAINTIEN",983,386,122,104,"knob"),
(31,"SUIVI CLAVIER",748,501,152,104,"knob"),(32,"DÉCLIN ACTIF",935,519,165,51,"toggle"),(33,"VOLUME",1122,175,130,128,"large")]
# Mixer has five compact rows, with separate last selector. Avoid any intersection.
main=[(i,t,x,y,w,h,k) if i not in (16,17,18,19,20) else (i,t,528,131+(i-16)*84,106,79,"mix") for i,t,x,y,w,h,k in main]
main += [(38+j,"ACTIF",634,145+j*84,88,51,"toggle") for j in range(5)]
# Keep both control surfaces inside the 200 px mixer, with the established touch minimum.
for i,t,x,y,w,h,k in main:
 if i in range(16,21) or i in range(38,43):
  assert 524<x and x+w<724 and w>=88 and h>=51,(i,x,y,w,h)
# Existing DSP parameters are deliberately shared with PRINCIPAL, using distinct components per page.
labo=[
(34,"DÉRIVE VCO (ct)",42,243,192,144,"lab"),(0,"ACCORD (ct)",248,243,192,144,"lab"),
(11,"ACCORD OSC. 2 (st)",42,410,192,144,"lab"),(14,"ACCORD OSC. 3 (st)",248,410,192,144,"lab"),
(35,"SAT. MIXEUR",493,243,192,144,"lab"),(36,"SAT. VCA",712,243,192,144,"lab"),
(20,"BOUCLE",493,410,192,144,"lab"),(22,"COUPURE (Hz)",712,410,192,144,"lab"),
(37,"HAUTEUR (st)",942,243,150,144,"lab"),(31,"SUIVI CLAVIER (%)",1098,243,150,144,"lab"),
(5,"LEGATO",942,449,150,51,"toggle"),(32,"DÉCLIN ACTIF",1098,449,150,51,"toggle"),
(540,"TOL. 1 (ct)",942,505,98,56,"field"),(541,"TOL. 2 (ct)",1046,505,98,56,"field"),(542,"TOL. 3 (ct)",1150,505,98,56,"field")]
mod=[]
for j in range(4):
 x=22+j*310;b=45+j*7
 mod.extend([(b,"CADENCE (Hz)",x+12,260,138,104,"knob"),(b+5,"PROFONDEUR (%)",x+156,260,138,104,"knob"),
 (b+2,"SYNCHRO",x+12,377,138,51,"toggle"),(b+4,"REDÉCL.",x+156,377,138,51,"toggle"),
 (b+1,"FORME",x+12,435,138,56,"menu"),(b+3,"DIVISION",x+156,435,138,56,"menu"),
 (b+6,"DESTINATION",x+12,500,170,56,"menu"),(173+j,"PHASE HÔTE",x+184,500,110,51,"toggle")])
adsr=[]
for j in range(4):
 x=22+j*310;b=77+j*7
 adsr.extend([(b,"ATTAQUE (ms)",x+12,292,138,104,"knob"),(b+1,"DÉCLIN (ms)",x+156,292,138,104,"knob"),
 (b+2,"MAINTIEN (%)",x+12,406,138,104,"knob"),(b+3,"RELÂCH. (ms)",x+156,406,138,104,"knob"),
 (b+4,"REDÉCL.",x+12,516,88,51,"toggle"),(b+5,"PROF. (%)",x+102,516,88,56,"field"),(b+6,"DEST.",x+192,516,102,56,"menu")])
matrix_pages=[]
for bank in range(2):
 items=[]
 for j in range(8):
  x=22+(j//4)*622;y=236+(j%4)*87;b=109+(bank*8+j)*4
  items.extend([(b,"ACTIF",x+10,y,92,51,"toggle"),(b+1,"SOURCE",x+108,y,166,56,"menu"),(b+2,"DESTINATION",x+280,y,166,56,"menu"),(b+3,"INTENSITÉ (%)",x+452,y,150,56,"field")])
 matrix_pages.append(items)
# Depth is continuous, so use the native knob overlay and value-only field with no fake menu.
def adsr_read_entries():
 result=[]
 for j in range(4):
  x=22+j*310;handle=by[105+j].handle
  plot=o(("version",1),("backgroundColour","ff201b15"),("lineColourStart","ffe6b36c"),("lineColourEnd","ffe6b36c"),("horizLineGradient",False),("lineWidth",2.0),("fillColourStart","40e6b36c"),("fillColourEnd","00000000"),("horizFillGradient",False),("fillZero",0.0),("dataHandle",handle),("dataMin",0.0),("dataMax",1.0),("drawHistory",True),("historyDirection","Left"),("historyTime",3.0),("historySkipFrames",1))
  result.append(g.entry("envPlot"+str(j),"Plotter",plot,rect(x+15,226,276,44),"No","Hide","Always"))
  data=g.label_data("Value","fff0e2c7",choice_size(105+j,276,12,"ADSR"),"horizontallyCentred verticallyCentred")
  result.append(g.entry("envRead"+str(j),"Label",data,rect(x+15,270,276,14),"No","Hide","Always",remap=[("Data",handle)]))
 return result
def lfo_read_entries():
 result=[]
 for j in range(4):
  x=22+j*310
  data=g.label_data("Value","fff0e2c7",choice_size(73+j,176,14,"MODULATION"),"horizontallyCentred verticallyCentred")
  result.append(g.entry("lfoRead"+str(j),"Label",data,rect(x+65,226,176,25),"No","Hide","Always",remap=[("Data",by[73+j].handle)]))
 return result
def matrix_read_entries(bank):
 result=[]
 for j in range(8):
  x=22+(j//4)*622;y=236+(j%4)*87
  result.append(lab("routeLabel"+str(j),"SORTIE (%)",rect(x+300,y+59,130,15),11))
  data=g.label_data("Value","fff0e2c7",choice_size(177+bank*8+j,150,12,("MATRICE 01-08","MATRICE 09-16")[bank]),"horizontallyCentred verticallyCentred")
  result.append(g.entry("routeRead"+str(j),"Label",data,rect(x+452,y+59,150,15),"No","Hide","Always",remap=[("Data",by[177+bank*8+j].handle)]))
 return result
arp_pages=[]
arp_globals=[
(193,"ACTIF",29,120,98,51,"toggle"),(200,"MAINTIEN",137,120,94,51,"toggle"),
(194,"MODE",29,182,202,56,"menu"),(195,"DIVISION",29,244,98,56,"menu"),(196,"LONGUEUR",137,244,94,56,"field"),
(197,"OCTAVES",29,306,98,56,"field"),(198,"GATE (%)",137,306,94,56,"field"),
(199,"SWING (%)",29,368,98,56,"field"),(201,"BPM",137,368,94,56,"field"),
(202,"SYNCHRO HÔTE",29,430,202,51,"toggle"),(431,"FONDAMENTALE",29,490,202,56,"field"),(365,"CATÉGORIE",29,551,202,53,"menu")]
for bank in range(2):arp_pages.append(list(arp_globals))
def editor_items(bank,j):
 b=203+(bank*16+j)*5
 return [(b,"ACTIF",270,364,145,51,"toggle"),(b+1,"TRANSPOSITION",430,364,244,56,"field"),(399+bank*16+j,"TENUE (%)",690,364,245,56,"field"),(b+2,"VÉLOCITÉ",951,364,285,56,"field"),
 (b+3,"ACCENT",270,445,180,51,"toggle"),(b+4,"GLISSÉ",470,445,180,51,"toggle")]
library=[(365,"CATÉGORIE",38,204,372,56,"menu"),(366,"VARIATION",422,204,390,56,"menu"),(193,"ACTIF",38,279,180,51,"toggle"),(196,"LONGUEUR",224,279,180,56,"field"),(198,"GATE (%)",410,279,180,56,"field"),(199,"SWING (%)",596,279,216,56,"field"),(433,"COPIER LE MOTIF",38,338,372,51,"toggle"),(547,"ALÉATOIRE FIXE",422,338,390,51,"toggle"),(548,"HORLOGE PRÉCISE",38,400,178,51,"toggle"),(549,"LIAISON GLISSÉ",224,400,186,51,"toggle"),(550,"MOTIF SYNCHRO",422,400,186,51,"toggle"),(551,"HOLD ACCORD",620,400,192,51,"toggle")]
def arp_reads(name):
 result=[]
 if name=="MOTIFS":
  for i,x in ((363,48),(364,410)):
   result.append(lab("arpTitle"+str(i),"PAS JOUÉ" if i==363 else "NOTE MIDI + 1",rect(x,492,340,20),13))
   data=g.label_data("Value","fff0e2c7",choice_size(i,340,18,"MOTIFS"),"horizontallyCentred verticallyCentred")
   result.append(g.entry("arpRead"+str(i),"Label",data,rect(x,518,340,34),"No","Hide","Always",remap=[("Data",by[i].handle)]))
 else:
  bank=0 if name=="ARPÉGIATEUR" else 1
  for j in range(16):
   x=266+(j%8)*122;y=160+(j//8)*78;n=bank*16+j+1
   result.append(g.entry("stepSelect"+str(j),"Button",g.button_data(f"step_{n:02d}_1.png",f"step_{n:02d}_0.png",j,16),rect(x,y,116,64),"Yes","Hide","Always",remap=[("Data",by[432].handle)]))
   data=g.label_data("Value","fff0e2c7",choice_size(367+bank*16+j,106,12,name),"horizontallyCentred verticallyCentred")
   result.append(g.entry("arpMarker"+str(j),"Label",data,rect(x+5,y+39,106,20),"No","Hide","Always",remap=[("Data",by[367+bank*16+j].handle)]))
   group=editor_items(bank,j)
   for k,(_,_,xx,yy,ww,hh,_) in enumerate(group):
    assert all(not(xx<a+aw and a<xx+ww and yy<b+bh and b<yy+hh) for _,_,a,b,aw,bh,_ in group[:k]+arp_globals)
   for item in group:result.append(control(*item,name,invalidating=[f"IndexedEnabling/{j}/16/"+by[432].handle]))
 return result
effects_items=[(435,"ORDRE DES EFFETS",625,145,306,53,"menu"),(434,"BYPASS GÉNÉRAL",971,146,265,51,"toggle")]
def effect_knobs(x,params):
 for j,(i,t) in enumerate(params):
  effects_items.append((i,t,x+9+(j%3)*97,318+(j//3)*88,94,84,"small"))
for x,on in ((22,436),(332,442),(642,450),(952,456)):
 effects_items.append((on,"EN CIRCUIT",x+12,252,282,51,"toggle"))
effect_knobs(22,[(437,"CADENCE"),(438,"PROFOND."),(439,"DÉLAI"),(440,"LARGEUR"),(441,"MÉLANGE")])
effect_knobs(332,[(443,"TEMPS"),(444,"RÉTROACT."),(445,"SATUR."),(446,"PLEURAGE"),(447,"SCINTILL."),(449,"MÉLANGE")])
effects_items.append((448,"SYNCHRO",344,499,282,56,"menu"))
effects_items.append((451,"ÉTAGES",654,318,185,56,"menu"))
effects_items.extend([(452,"CADENCE",848,318,94,84,"small"),(453,"PROFOND.",651,406,94,84,"small"),(454,"RÉTROACT.",748,406,94,84,"small"),(455,"MÉLANGE",845,406,94,84,"small")])
effect_knobs(952,[(457,"CADENCE"),(458,"PROFOND."),(459,"RÉTROACT."),(460,"DÉLAI"),(461,"MÉLANGE")])
colour_items=list(effects_items[:2])
for x,on in ((22,462),(332,467),(642,474),(952,481)):
 colour_items.append((on,"EN CIRCUIT",x+12,252,282,51,"toggle"))
def colour_knobs(x,params):
 for j,(i,t) in enumerate(params):
  colour_items.append((i,t,x+9+(j%3)*97,318+(j//3)*88,94,84,"small"))
colour_knobs(22,[(463,"GAIN"),(464,"TONALITÉ"),(465,"SORTIE"),(466,"MÉLANGE")])
colour_knobs(332,[(468,"GRAVES"),(469,"MÉDIUMS"),(470,"AIGUS"),(471,"FRÉQ. B."),(472,"FRÉQ. H."),(473,"MÉLANGE")])
colour_knobs(642,[(475,"SEUIL"),(476,"RATIO"),(477,"ATTAQUE"),(478,"RELÂCH."),(479,"COMPENS."),(480,"MÉLANGE")])
colour_knobs(952,[(482,"PLAFOND"),(483,"RELÂCH."),(484,"ENTRÉE"),(485,"MÉLANGE")])
preset_items=[(487,"CATÉGORIE",34,198,222,56,"menu"),(489,"LIGNE",285,553,140,53,"menu"),(488,"PAGE",437,553,140,53,"field"),(490,"CHARGER",949,269,148,51,"toggle"),(491,"FAVORI",1103,269,146,51,"toggle"),(492,"INITIALISER",949,334,300,51,"toggle"),(493,"COMPARAISON A/B",949,402,300,56,"menu")]
def preset_values():
 return [(486,949,212,300,42,16),(523,598,572,144,30,15),(524,757,572,164,30,15)]+[(507+j,337,218+j*41,527,32,16) for j in range(8)]+[(515+j,875,218+j*41,43,32,16) for j in range(8)]
def preset_reads():
 result=[lab("countLabel","SONS",rect(598,553,144,18),13),lab("pageLabel","NB. PAGES",rect(757,553,164,18),13)]
 for j in range(8):
  x,y,w,h=284,216+j*41,638,37
  assert all(not(x<xx+ww and xx<x+w and y<yy+hh and yy<y+h) for _,_,xx,yy,ww,hh,_ in preset_items)
  result.append(g.entry("presetRow"+str(j),"Button",g.button_data(f"preset_row_{j}_1.png",f"preset_row_{j}_0.png",j,8),rect(x,y,w,h),"Yes","Hide","Always",remap=[("Data",by[489].handle)]))
 # The name and star labels are intentional nonfocus overlays on each selection surface.
 for i,x,y,w,h,size in preset_values():
  align="left verticallyCentred" if 507<=i<=514 else "horizontallyCentred verticallyCentred"
  data=g.label_data("Value","fff0e2c7",choice_size(i,w,size,"PRÉRÉGLAGES"),align)
  result.append(g.entry("presetRead"+str(i),"Label",data,rect(x,y,w,h),"No","Hide","Always",remap=[("Data",by[i].handle)]))
 return result
settings_items=[
 (6,"PRIORITÉ DES NOTES",38,365,178,56,"menu"),(37,"PITCH BEND (st)",224,365,182,56,"field"),
 (5,"LEGATO",38,442,178,51,"toggle"),(1,"GLISSÉ (ms)",224,442,182,56,"field"),
 (26,"DÉCLIN FILTRE (ms)",444,365,202,56,"field"),(29,"DÉCLIN AMPLI (ms)",654,365,198,56,"field"),
 (32,"DÉCLIN ACTIF",444,442,132,51,"toggle"),(34,"DÉRIVE (ct)",582,442,128,56,"field"),(31,"SUIVI (%)",716,442,136,56,"field"),
 (525,"MOTEUR VCO",891,390,166,56,"menu"),(545,"THERMIQUE (ct)",1065,390,175,56,"field"),(526,"COMPORT. VCO",891,457,166,56,"menu"),(546,"INSTABILITÉ (ct)",1065,457,175,56,"field"),(527,"CARACTÈRE VCO",38,515,178,56,"menu"),(543,"ÂGE ANALOGIQUE (%)",224,515,182,56,"field"),(528,"MOTEUR FILTRE",444,515,202,56,"menu"),(544,"PROFIL CIRCUIT",654,515,198,56,"menu"),(529,"COMP. GRAVES",891,328,349,56,"menu"),(530,"SAT. LADDER",891,267,349,56,"menu"),(531,"MOTEUR MIXAGE",891,206,349,56,"menu"),(532,"GAIN VINTAGE",38,212,178,56,"menu"),(537,"MOTEUR VCA",224,212,182,56,"menu"),(533,"CIRCUIT RETOUR",38,273,178,56,"menu"),(539,"GAIN SORTIE (dB)",224,273,182,56,"field"),(534,"MOTEUR BRUIT",444,212,202,56,"menu"),(538,"MODE DE JEU",654,212,198,56,"menu"),(535,"MOTEUR CONTOURS",444,273,202,56,"menu"),(536,"COURBES VINTAGE",654,273,198,56,"menu")]
def meter_entries():
 # No focus, editing actions or Q-Link mapping. Framework cannot guarantee true read-only outside this UI.
 meter=o(("version",3),("direction","Right"),("invert",False),("inactiveImage","meter_off.png"),("peakImage","meter_peak.png"),("rmsImage","meter_rms.png"),("peakHandle",by[43].handle),("rmsHandle",by[44].handle),("peakHoldHandle","Hold/"+by[43].handle),("peakHoldSize",2),("peakHoldColour","ffe8d9bc"))
 data=g.label_data("Value","fff0e2c7",choice_size(43,128,13,"PRINCIPAL"),"horizontallyCentred verticallyCentred")
 return [g.entry("outputMeter","Meter",meter,rect(1127,346,120,24),"No","Hide","Always"),
         g.entry("outputPeak","Label",data,rect(1123,375,128,22),"No","Hide","Always",remap=[("Data",by[43].handle)])]
def add_page(name,idx,items,ql,focus_bounds=(),sub=0):
 for j,a in enumerate(items):
  _,_,x,y,w,h,_=a
  for b in items[:j]:
   _,_,xx,yy,ww,hh,_=b
   assert not (x<xx+ww and xx<x+w and y<yy+hh and yy<y+h),(a,b)
 children=[control(*c,name) for c in items]
 children.append(g.entry("headerPatch","Label",g.label_data("Value","ffe6d7b8",choice_size(486,270,15,name),"horizontallyCentred verticallyCentred"),rect(972,32,270,24),"No","Hide","Always",remap=[("Data",by[486].handle)]))
 if name=="PRINCIPAL":
  for x,y,w,h in ((1127,346,120,24),(1123,375,128,22)):
   assert all(not(x<xx+ww and xx<x+w and y<yy+hh and yy<y+h) for _,_,xx,yy,ww,hh,_ in items)
  children+=meter_entries()
 if name=="MODULATION":children+=lfo_read_entries()
 if name=="ADSR":children+=adsr_read_entries()
 if name=="PRÉRÉGLAGES":children+=preset_reads()
 if name in ("ARPÉGIATEUR","PAS 17-32","MOTIFS"):children+=arp_reads(name)
 if name.startswith("MATRICE"):
  bank=0 if name.endswith("01-08") else 1
  for j in range(8):
   x=22+(j//4)*622;y=236+(j%4)*87
   for xx,yy,ww,hh in ((x+300,y+59,130,15),(x+452,y+59,150,15)):
    assert all(not(xx<a+aw and a<xx+ww and yy<b+bh and b<yy+hh) for _,_,a,b,aw,bh,_ in items)
  children+=matrix_read_entries(bank)
 tabs.append(o(("version",1),("tabName",name),("fnKeyIndex",idx),("fnKeySubIndex",sub),("componentDefinition",g.component_definition([],children,"ff211e1a",bg_image=name+".png")),("qlinkBoundsData",list(focus_bounds))))
 maps.append(o(("Tab",idx+1),("SubTab",sub+1),("Bank Direction","Column"),("Q-Links",g.Obj(("Q-Link %d"%(j+1),ql[j] if j<len(ql) else -1) for j in range(16)))))
ql=[22,23,24,31,16,17,18,19,25,26,27,32,28,29,30,33]
lab_ql=[34,35,37,540,0,36,31,541,11,20,5,542,14,22,32,-1]
# Column-major physical bank: indexes g,g+4,g+8,g+12. Fourth column: component tolerances.
lab_bounds=[rect(36,239,410,319),rect(482,239,432,319),rect(938,239,314,263),rect(938,503,314,60)]
for bank in range(4):
 ids={lab_ql[bank+4*j] for j in range(4) if lab_ql[bank+4*j]>=0}
 x,y,w,h=map(int,lab_bounds[bank].split())
 enclosed={i for i,t,xx,yy,ww,hh,k in labo if x<=xx and y<=yy and xx+ww<=x+w and yy+hh<=y+h}
 assert ids==enclosed,(bank,ids,enclosed)
add_page("PRINCIPAL",0,main,ql);add_page("LABO",1,labo,lab_ql,lab_bounds)
mod_ql=[45+j*7+field for field in (0,5,1,6) for j in range(4)]
mod_bounds=[rect(26+j*310,256,298,304) for j in range(4)]
add_page("MODULATION",2,mod,mod_ql,mod_bounds)
adsr_ql=[77+j*7+field for field in (0,1,2,3) for j in range(4)]
adsr_bounds=[rect(26+j*310,288,298,226) for j in range(4)]
add_page("ADSR",2,adsr,adsr_ql,adsr_bounds,sub=1)
for bank,items in enumerate(matrix_pages):
 indices=[109+(bank*8+j)*4+field for field in (1,3) for j in range(8)]
 assert len(set(indices))==16 and set(indices)<=set(c[0] for c in items)
 add_page(("MATRICE 01-08","MATRICE 09-16")[bank],2,items,indices,sub=2+bank)
for bank,items in enumerate(arp_pages):
 indices=[193,194,195,196,197,198,199,200,201,202,431,365,432,-1,-1,-1]
 assert len(set(i for i in indices if i>=0))==13
 add_page(("ARPÉGIATEUR","PAS 17-32")[bank],3,items,indices,sub=bank)
# Baked-in text is not part of the native component tree: check its actual
# rendered bounds explicitly against controls and both live readouts.
_motif_draw=ImageDraw.Draw(Image.new("RGB",(1280,628)))
_motif_boxes=[(x,y,x+w,y+h) for _,_,x,y,w,h,_ in library]
_motif_boxes += [(x,492,x+340,512) for x in (48,410)]
_motif_boxes += [(x,518,x+340,552) for x in (48,410)]
for x,y,t in motif_help:
 box=_motif_draw.textbbox((x,y),t,font=font(13))
 assert 30<=box[0]<box[2]<=817 and 558<=box[1]<box[3]<=600,(t,box)
 for scale in (1.,.625):
  def scaled(b):return (math.floor(b[0]*scale),math.floor(b[1]*scale),math.ceil(b[2]*scale),math.ceil(b[3]*scale))
  l,top,r,bottom=scaled(box)
  for other in _motif_boxes:
   ol,ot,orr,ob=scaled(other)
   assert not(l<orr and ol<r and top<ob and ot<bottom),("MOTIFS help overlap",t,scale,box,other)
 _motif_boxes.append(box)
print("PASS: MOTIFS static help bounds at 1280 and 800 pixels; no native control or readout overlap")
add_page("MOTIFS",3,library,[365,366,193,196,198,199,433,547,548,549,550,551],sub=2)
fx_ql=[437,443,452,457,438,444,453,458,439,445,454,459,441,449,455,461]
add_page("EFFETS",4,effects_items,fx_ql,[rect(26+j*310,314,298,246) for j in range(4)])
assert len(effects_items)==28 and len(set(fx_ql))==16
colour_ql=[463,468,475,482,464,469,476,483,465,470,477,484,466,473,480,485]
add_page("COULEUR",4,colour_items,colour_ql,[rect(26+j*310,314,298,246) for j in range(4)],sub=1)
assert len(colour_items)==26 and len(set(colour_ql))==16
add_page("PRÉRÉGLAGES",5,preset_items,[487,488,489,493])
# Preserve the existing six function-key banks; settings is the second native subtab of key 6.
add_page("RÉGLAGES",5,settings_items,[6,26,29,37,5,32,34,1,31,525,526,527,528,529,530,531],sub=1)
assert len(set(i for i,_,_,_,_,_,_ in settings_items))==28
all_items=main+labo+mod+adsr+matrix_pages[0]+matrix_pages[1]+arp_pages[0]+arp_pages[1]+library+[item for bank in range(2) for j in range(16) for item in editor_items(bank,j)]+effects_items+colour_items+preset_items+settings_items
assert len(adsr)==28 and len(set(adsr_ql))==16
assert sorted(set(c[0] for c in all_items))==list(range(43))+list(range(45,73))+list(range(77,105))+list(range(109,177))+list(range(193,363))+list(range(365,367))+list(range(399,432))+[433]+list(range(434,486))+list(range(487,494))+[525,526,527,528,529,530,531,532,533,534,535,536,537,538,539,540,541,542,543,544,545,546,547,548,549,550,551]
assert all(not by[i].is_discrete for i in range(105,109))
assert len(mod)==32 and len(set(mod_ql))==16 and set(mod_ql)<=set(c[0] for c in mod)
assert all(not by[i].is_discrete for i in range(73,77))
assert len(set(c[0] for c in main))==len(main)
assert len(set(c[0] for c in labo))==len(labo)
assert len(lab_ql)==16 and len([i for i in lab_ql if i>=0])==15 and set(i for i in lab_ql if i>=0)==set(c[0] for c in labo)
assert all(by[i].kind=="bool" for i in range(38,43))
assert all(not by[i].is_discrete for i in (43,44))
# Geometry and asset QA, including minimum native touch region and correct frame counts.
for item in all_items:
 i,t,x,y,w,h,k=item
 assert w>=88 and h>=51,(i,w,h)
 assert font(13).getlength(t)<=w-2,(i,t)
 height={"knob":104,"small":84,"oct":94,"wave":94,"toggle":51,"menu":53,"field":53,"large":128,"lab":144,"mix":79}[k]
 if k=="mix":assert font(10).getlength(t)<=w-60
 assert height<=h,(i,height,h)
for file,frames in [("knob.png",127),("knob_small.png",127),("octave.png",6),("wave.png",6),("knob_large.png",127),("knob_lab.png",127)]:
 with Image.open(out/file) as im:
  assert im.height==frames*(80 if file=="wave.png" else im.width),(file,im.size)
  if file=="wave.png":assert im.width==62
assert len(ql)==16 and len(set(ql))==16 and set(ql)<=set(c[0] for c in main)
assert len(tabs)==len(maps)==13
for n,typ,data in [("knob overlay","KnobOverlay",g.knob_overlay_data()),("menu overlay","MenuOverlay",g.menu_overlay_data())]:
 defs.append(o(("key",n),("value",g.overlay_component(typ,data,"ff211e1a"))))
repl=[o(("key",p.handle),("value",list(p.choices))) for p in params if p.is_discrete]
tui=o(("pageData",o(("version",1),("componentDefinitions",o(("version",2),("importFiles",[]),("localComponentDefinitions",defs))),("replacementStrings",repl),("info",o(("version",1),("type","CompleteDescription"))),("tabs",tabs))))
q=o(("version",4),("info",o(("version",1),("type","CompleteDescription"))),("Screen Mode Q-Links",o(("version",4),("map",maps))),("Program Mode Q-Links",g.Obj(("Q-Link %d"%(i+1),ql[i]) for i in range(16))))
for n,v in [("TUI.json",tui),("Q-Links.json",q)]:
 payload=g.dump_json(v)
 assert "\ufffd" not in payload and "Ã©" not in payload and "Ã‰" not in payload and "Â°" not in payload
 (out/n).write_text(payload+"\n",encoding="utf-8")
 assert (out/n).read_text(encoding="utf-8")==payload+"\n"
for label in [c[1] for c in all_items]+["Laboratoire analogique","CIRCUIT ACTUEL","DÉRIVE VCO","RÉSONANCE","DÉCLIN ACTIF","CRÊTE · dBFS"]:
 assert label==unicodedata.normalize("NFC",label)
 assert "\ufffd" not in label
print("PASS UTF-8 round trip and NFC visible labels (not firmware font validation)")
print("PASS: native 2x8 grid, 32 mutually exclusive editors, 13 pages and all playable parameters bound")

# Static QC renders, not MPC screenshots. Use exact native parameter defaults.
preview_dir=P/"build"/"visual-qc";preview_dir.mkdir(exist_ok=True)
def preview(page,items):
 im=Image.open(out/(page+".png")).convert("RGBA");d=ImageDraw.Draw(im)
 def center(text,x,y,w,h,size=13,left=False):
  f=font(size)
  while f.getlength(text)>w-2 and size>9:
   size-=1;f=font(size)
  assert f.getlength(text)<=w-2,(page,text,w)
  d.text((x if left else x+w/2,y+h/2),text,font=f,fill="#f0e2c7",anchor="lm" if left else "mm")
 center(by[486].display,972,32,270,24,choice_size(486,270,15,page,False))
 for i,t,x,y,w,h,k in items:
  p=by[i];assert p.default is not None
  if k=="mix":
   idx=max(0,min(126,round(p.default*126)))
   with Image.open(out/"knob_small.png") as strip:frame=strip.crop((0,idx*52,52,(idx+1)*52))
   im.alpha_composite(frame,(x+1,y+12))
   center(t,x+56,y+16,w-56,20,10)
   center(p.display,x+56,y+38,w-56,22,choice_size(i,w-56,12,page,False))
  elif k=="wave":
   idx=max(0,min(5,round(p.default*5)))
   with Image.open(out/"wave.png") as strip:frame=strip.crop((0,idx*80,62,(idx+1)*80))
   im.alpha_composite(frame,(x+(w-62)//2,y))
   center(t,x,y+80,w,14,12)
  elif k in ("knob","small","oct","large","lab"):
   sz,frames,asset={"knob":(72,127,"knob.png"),"small":(52,127,"knob_small.png"),"oct":(62,6,"octave.png"),"wave":(62,6,"wave.png"),"large":(96,127,"knob_large.png"),"lab":(112,127,"knob_lab.png")}[k]
   idx=max(0,min(frames-1,round(p.default*(frames-1))))
   with Image.open(out/asset) as strip:frame=strip.crop((0,idx*sz,sz,(idx+1)*sz))
   im.alpha_composite(frame,(x+(w-sz)//2,y))
   center(t,x,y+sz,w,16,13)
   if k!="wave":center(p.display,x,y+sz+16,w,16,choice_size(i,w,14,page,False))
  elif k=="toggle":
   with Image.open(out/("switch_"+str(int(p.default>=.5))+".png")) as a:im.alpha_composite(a,(x+(w-64)//2,y))
   center(t,x,y+33,w,18)
  else:
   fw,fx,tw,fs,asset=selector_spec(i,w,k,page,False)
   with Image.open(out/asset) as a:im.alpha_composite(a,(x+fx,y+19))
   center(t,x,y,w,18)
   center(p.display,x+fx+3,y+19,tw,34,fs)
 if page=="PRINCIPAL":
  with Image.open(out/"meter_off.png") as a:im.alpha_composite(a,(1127,346))
  center(by[43].display,1123,375,128,22,choice_size(43,128,13,page,False))
 if page=="MODULATION":
  for j in range(4):center(by[73+j].display,22+j*310+65,226,176,25,choice_size(73+j,176,14,page,False))
 if page=="ADSR":
  for j in range(4):center(by[105+j].display,22+j*310+15,270,276,14,choice_size(105+j,276,12,page,False))
 if page.startswith("MATRICE"):
  bank=0 if page.endswith("01-08") else 1
  for j in range(8):
   x=22+(j//4)*622;y=236+(j%4)*87
   center("SORTIE (%)",x+300,y+59,130,15,11)
   center(by[177+bank*8+j].display,x+452,y+59,150,15,choice_size(177+bank*8+j,150,12,page,False))
 if page in ("ARPÉGIATEUR","PAS 17-32"):
  bank=0 if page=="ARPÉGIATEUR" else 1
  for j in range(16):
   x=266+(j%8)*122;y=160+(j//8)*78
   with Image.open(out/f"step_{bank*16+j+1:02d}_{int(j==0)}.png") as im2:im.alpha_composite(im2,(x,y))
 if page=="MOTIFS":
  for i,x in ((363,48),(364,410)):
   center("PAS JOUÉ" if i==363 else "NOTE MIDI + 1",x,492,340,20,13)
   center(by[i].display,x,518,340,34,choice_size(i,340,18,page,False))
 if page=="PRÉRÉGLAGES":
  for j in range(8):
   with Image.open(out/f"preset_row_{j}_{int(j==0)}.png") as face:im.alpha_composite(face,(284,216+j*41))
  center("SONS",598,553,144,18,13);center("NB. PAGES",757,553,164,18,13)
  for i,x,y,w,h,size in preset_values():center(by[i].display,x,y,w,h,choice_size(i,w,size,page,False),left=507<=i<=514)
 im=im.convert("RGB");im.save(preview_dir/(page+"-1280.png"))
 im.resize((800,393),Image.Resampling.LANCZOS).save(preview_dir/(page+"-800.png"))
preview("PRINCIPAL",main);preview("LABO",labo);preview("MODULATION",mod);preview("ADSR",adsr)
preview("MATRICE 01-08",matrix_pages[0]);preview("MATRICE 09-16",matrix_pages[1])
preview("ARPÉGIATEUR",arp_pages[0]+editor_items(0,0));preview("PAS 17-32",arp_pages[1]+editor_items(1,0))
preview("MOTIFS",library)
preview("EFFETS",effects_items);preview("COULEUR",colour_items)
preview("PRÉRÉGLAGES",preset_items);preview("RÉGLAGES",settings_items)
print("PASS: twenty-six static QC previews generated from SDK defaults (1280 and 800 pixels wide)")

# Inspect all discrete frames, not only the default patch. No additional artifact.
with Image.open(out/"wave.png") as ws, Image.open(out/"octave.png") as os:
 board=Image.new("RGBA",(768,232),"#25211c");d=ImageDraw.Draw(board)
 d.text((12,8),"Sélecteurs : six positions réelles",font=font(17),fill="#e6d7b8")
 for i,name in enumerate(("Triangle","Tri / Scie","Dent de scie","Carré","Imp. large","Imp. étroite")):
  x=i*128+33
  board.alpha_composite(ws.crop((0,i*80,62,(i+1)*80)),(x,33))
  board.alpha_composite(os.crop((0,i*62,62,(i+1)*62)),(x,142))
  d.text((i*128+64,123),name,font=font(12),fill="#e6d7b8",anchor="mm")
  d.text((i*128+64,217),("LO","32'","16'","8'","4'","2'")[i],font=font(12),fill="#e6d7b8",anchor="mm")
 assert len({ws.crop((0,i*80+62,62,(i+1)*80)).tobytes() for i in range(6)})==6
 assert len({os.crop((0,i*62,62,(i+1)*62)).tobytes() for i in range(6)})==6
 board.convert("RGB").save(preview_dir/"SELECTEURS-6-POSITIONS.png")
print("PASS: six distinct waveform glyphs and six distinct octave frames")
with Path("text-qualification.csv").open("w",encoding="utf-8",newline="") as fp:
 writer=csv.writer(fp)
 writer.writerow(["page","parameter","tested_values","width_px","font_px","longest_value","measured_px","remaining_px"])
 writer.writerows(text_fit)
assert text_fit and all(r[-1]>=6 for r in text_fit)
print(f"PASS: {len(text_fit)} value-label instances, {sum(r[2] for r in text_fit)} measured strings with >=6 px reserve (DejaVu proxy, not firmware font)")
