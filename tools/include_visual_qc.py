from pathlib import Path
import zipfile
from PIL import Image
p=Path("plugins/MiniLegend");archives=list((p/"dist").glob("*.zip"))
assert len(archives)==1
with zipfile.ZipFile(archives[0],"a",zipfile.ZIP_DEFLATED) as z:
 for page in ("PRINCIPAL","LABO","MODULATION","ADSR","MATRICE 01-08","MATRICE 09-16","ARPÉGIATEUR","PAS 17-32","MOTIFS","EFFETS","COULEUR","PRÉRÉGLAGES"):
  for width,height in ((1280,628),(800,393)):
   f=p/"build"/"visual-qc"/f"{page}-{width}.png"
   with Image.open(f) as im:assert im.size==(width,height)
   z.write(f,"Documentation/"+f.name)
 f=p/"build"/"visual-qc"/"SELECTEURS-6-POSITIONS.png"
 with Image.open(f) as im:assert im.size==(768,232)
 z.write(f,"Documentation/"+f.name)
 for report in ("preset-levels-before.csv","preset-levels-after.csv"):
  z.write(Path(report),"Documentation/"+report)
 z.writestr("Documentation/LISEZ-MOI.txt","Aperçus statiques basés sur les valeurs par défaut du SDK, pas des captures MPC.\nNe copier que le dossier du plugin dans VST2 Plugins.\n")
