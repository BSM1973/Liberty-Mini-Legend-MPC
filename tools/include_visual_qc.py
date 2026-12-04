from pathlib import Path
import zipfile
from PIL import Image
p=Path("plugins/MiniLegend");archives=list((p/"dist").glob("*.zip"))
assert len(archives)==1
with zipfile.ZipFile(archives[0],"a",zipfile.ZIP_DEFLATED) as z:
 for page in ("PRINCIPAL","LABO","MODULATION","ADSR","MATRICE 01-08","MATRICE 09-16","ARPÉGIATEUR","PAS 17-32","MOTIFS","EFFETS","COULEUR","PRÉRÉGLAGES","RÉGLAGES"):
  for width,height in ((1280,628),(800,393)):
   f=p/"build"/"visual-qc"/f"{page}-{width}.png"
   with Image.open(f) as im:assert im.size==(width,height)
   z.write(f,"Documentation/"+f.name)
 f=p/"build"/"visual-qc"/"SELECTEURS-6-POSITIONS.png"
 with Image.open(f) as im:assert im.size==(768,232)
 z.write(f,"Documentation/"+f.name)
 # Contact sheet uses the actual generated static QC previews, without synthetic controls.
 from PIL import ImageDraw
 pages=("PRINCIPAL","LABO","MODULATION","ARPÉGIATEUR","EFFETS","PRÉRÉGLAGES","RÉGLAGES")
 sheet=Image.new("RGB",(1640,1720),"#211e1a")
 draw=ImageDraw.Draw(sheet)
 for i,page in enumerate(pages):
  x=10+(i%2)*820;y=10+(i//2)*425
  draw.text((x+4,y),page,fill="#e8d9bc")
  with Image.open(p/"build"/"visual-qc"/f"{page}-800.png") as im:
   sheet.paste(im.convert("RGB"),(x,y+22))
 import io
 buffer=io.BytesIO();sheet.save(buffer,format="PNG")
 z.writestr("Documentation/7-INTERFACES-QC.png",buffer.getvalue())
 # Complete 13-page overview for the human review; no simulated native captures.
 all_pages=("PRINCIPAL","LABO","MODULATION","ADSR","MATRICE 01-08","MATRICE 09-16","ARPÉGIATEUR","PAS 17-32","MOTIFS","EFFETS","COULEUR","PRÉRÉGLAGES","RÉGLAGES")
 full_sheet=Image.new("RGB",(1640,2985),"#211e1a");draw=ImageDraw.Draw(full_sheet)
 for i,page in enumerate(all_pages):
  x=10+i%2*820;y=10+i//2*425
  draw.text((x+4,y),page,fill="#e8d9bc")
  with Image.open(p/"build"/"visual-qc"/f"{page}-800.png") as im:full_sheet.paste(im.convert("RGB"),(x,y+22))
 buffer=io.BytesIO();full_sheet.save(buffer,format="PNG");z.writestr("Documentation/13-PAGES-QC.png",buffer.getvalue())
 for report in ("preset-levels-before.csv","preset-levels-after.csv","visual-qualification.csv","text-qualification.csv","numeric-values.tsv","hardware-graphics.csv","vco-spectrum.csv","vco-pitch.csv","vco-phase.csv","vco-cpu.csv","vco-thermal.csv","vco-character.csv","vco-transitions.csv","vco-vintage-spectrum.csv","vco-calibration.csv","vco-osc3.csv","vco-core-cpu.csv","vco-final-factory.csv","vco-final-stress.csv","ladder-response.csv","ladder-stress.csv","ladder-cutoff-map.csv","ladder-compensation.csv","ladder-modulation.csv","ladder-cpu.csv","ladder-saturation-spectrum.csv","ladder-saturation-stress.csv","ladder-resonance-decay.csv","ladder-listening.csv","ladder-final-factory.csv","ladder-final-stress.csv","ladder-pole-study.csv","ladder-stage-check.csv","ladder-solver-cpu.csv","mixer-foundation-spectrum.csv","mixer-foundation-routing.csv","mixer-gain-curve.csv","mixer-gain-harmonics.csv","mixer-gain-routing.csv","mixer-gain-cpu.csv","feedback-circuit-response.csv","feedback-circuit-stress.csv","feedback-circuit-routing.csv","noise-octaves.csv","noise-levels.csv","noise-routing.csv","noise-cpu.csv","mixer-final-factory.csv","mixer-final-stress.csv","mixer-final-noise-cpu.csv","contour-foundation-timing.csv","contour-foundation-routing.csv","contour-foundation-cpu.csv","vintage-contour-curves.csv","vintage-contour-midi.csv","vintage-contour-factory.csv","vca-transfer.csv","vca-harmonics.csv","vca-routing.csv","vca-factory.csv","precise-notes-midi.csv","precise-notes-factory.csv","precise-notes-offsets.csv","contour-final-factory.csv","contour-final-endurance.csv","contour-final-spectrum.csv","contour-final-cache.csv","analog-level-bank.csv","analog-level-ablation.csv","analog-level-listening.csv","analog-gain-factory.csv","analog-gain-transitions.csv","lab-tolerance-pitch.csv","lab-tolerance-transitions.csv","lab-tolerance-factory.csv","analog-age-profiles.csv","analog-age-transitions.csv","analog-age-factory.csv","lab-thermal-model.csv","lab-thermal-transitions.csv","lab-thermal-factory.csv","lab-thermal-spectrum.csv","lab-modulation-tempo.csv","lab-modulation-adsr.csv","lab-modulation-matrix.csv","lab-modulation-stress.csv","lab-modulation-factory.csv","lab-final-factory.csv","lab-final-extended.csv","arp-repeatable.csv","arp-seek.csv","arp-transport-grid.csv","arp-transport-host.csv","arp-transport-clock.csv","arp-articulation.csv","arp-articulation-factory.csv","arp-pattern-hold.csv","arp-pattern-transition.csv","arp-final-patterns.csv","arp-final-custom.csv","arp-final-presets.csv","arp-final-endurance.csv","fx-final-modules.csv","fx-final-routing.csv","fx-final-delay.csv","fx-advanced.csv","fx-saturation-cache.csv","fx-master.csv","workflow-presets.csv","workflow-state-security.csv","workflow-browser.csv","workflow-qlinks.csv","workflow-master.csv","lab-final-endurance.csv","lab-final-pitch.csv","lab-final-listening.csv","lab-final-cpu-baseline.csv","lab-final-cpu-current.csv"):
  z.write(Path(report),"Documentation/"+report)
 for wav in sorted(Path("vco-listening").glob("*.wav")):z.write(wav,"Documentation/ECOUTE-VCO/"+wav.name)
 for wav in sorted(Path("ladder-listening").glob("*.wav")):z.write(wav,"Documentation/ECOUTE-LADDER/"+wav.name)
 for wav in sorted(Path("mixer-listening").glob("*.wav")):z.write(wav,"Documentation/ECOUTE-MIXEUR/"+wav.name)
 for wav in sorted(Path("noise-listening").glob("*.wav")):z.write(wav,"Documentation/ECOUTE-BRUIT/"+wav.name)
 for wav in sorted(Path("vca-listening").glob("*.wav")):z.write(wav,"Documentation/ECOUTE-VCA/"+wav.name)
 for wav in sorted(Path("analog-level-listening").glob("*.wav")):z.write(wav,"Documentation/ECOUTE-NIVEAUX/"+wav.name)
 for wav in sorted(Path("lab-final-listening").glob("*.wav")):z.write(wav,"Documentation/ECOUTE-LABO/"+wav.name)
 z.write(Path("docs/mpc-hardware-qualification.md"),"Documentation/RECETTE-MPC.md")
 z.write(Path("docs/graphical-approval.md"),"Documentation/APPROBATION-GRAPHIQUE.md")
 z.write(Path("docs/analog-oscillator-engine.md"),"Documentation/MOTEUR-VCO.md")
 z.write(Path("docs/vco-certification.md"),"Documentation/CERTIFICATION-VCO.md")
 z.write(Path("docs/analog-ladder-filter.md"),"Documentation/FILTRE-LADDER.md")
 z.write(Path("docs/analog-mixer-engine.md"),"Documentation/MIXEUR-ANALOGIQUE.md")
 z.write(Path("docs/analog-contour-engine.md"),"Documentation/CONTOURS-ANALOGIQUES.md")
 z.write(Path("docs/analog-master-approval.md"),"Documentation/APPROBATION-MOTEUR-ANALOGIQUE.md")
 z.write(Path("docs/analog-lab-engine.md"),"Documentation/LABO-ANALOGIQUE.md")
 z.write(Path("analog-master-approval.json"),"Documentation/analog-master-approval.json")
 z.writestr("Documentation/LISEZ-MOI.txt","Aperçus statiques basés sur les valeurs par défaut du SDK, pas des captures MPC.\nNe copier que le dossier du plugin dans VST2 Plugins.\n")
