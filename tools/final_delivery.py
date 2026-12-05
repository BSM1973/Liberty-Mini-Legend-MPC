"""Assemble the final v1.0.0 delivery from the validated TOUCH PRO 31 archive.
Do not modify any installed plugin file, including the native skin and DSP.
This is final delivery for owner acceptance, not a declaration of hardware certification.
"""
import argparse,hashlib,json,zipfile
from pathlib import Path
from touch_layout import load,dump,enc

BASE="f2a3c0c9235765d605d4056310fc6c5813953fa74c46d7dff862d50015af6537"
FOLDER="Liberty Music Software - VST - Liberty Mini Legend/"
INV="Documentation/INVENTAIRE-SHA256.json"
def sha(b):return hashlib.sha256(b).hexdigest()
def main(source,dest):
    assert sha(source.read_bytes())==BASE
    with zipfile.ZipFile(source) as z:
        assert z.testzip() is None
        raw={n:z.read(n) for n in z.namelist() if not n.endswith("/")}
    assert len(raw)==len(set(raw))
    inventory=json.loads(raw[INV])
    assert set(raw)-{INV}=={r["path"] for r in inventory["files"]}
    for r in inventory["files"]:
        b=raw[r["path"]];assert len(b)==r["size"] and sha(b)==r["sha256"]
    plugin={n:b for n,b in raw.items() if n.startswith(FOLDER)}
    t=load(plugin[FOLDER+"Plugin Skins/TUI.json"]);q=load(plugin[FOLDER+"Plugin Skins/Q-Links.json"])
    tabs=t["pageData"]["tabs"];maps=q["Screen Mode Q-Links"]["map"]
    assert len(tabs)==len(maps)==31 and not any(x["tabName"]=="SONS" for x in tabs)
    assert [(x["tabName"],x["fnKeySubIndex"]) for x in tabs if x["fnKeyIndex"]==5]==[("JEU",0),("MOTEURS",1),("AVANCÉS",2)]
    assert {(x["fnKeyIndex"]+1,x["fnKeySubIndex"]+1) for x in tabs}=={(x["Tab"],x["SubTab"]) for x in maps}
    manifest=json.loads(plugin[FOLDER+"plugin.json"]);assert manifest["version"]=="1.0.0"
    # Retain exact tested plugin folder; previous CI reports are archived as historical evidence.
    final=dict(plugin)
    final["INSTALLATION.txt"]=("""LIBERTY MINI LEGEND — MPC EDITION v1.0.0 FINAL
TOUCH PRO • 31 pages • ARM32 / ARM64

Installation :
1. Sauvegarder les projets MPC et conserver une copie du plugin précédent.
2. Extraire cette archive.
3. Copier uniquement le dossier Liberty Music Software - VST - Liberty Mini Legend
   dans le dossier VST2 Plugins du support utilisé par le MPC, à la place de l'ancienne version.
4. Redémarrer complètement le MPC.
5. Ouvrir le plugin dans Program Edit ; vérifier les 31 pages et le chargement du son.

Les 201 presets restent intégrés au moteur. La page SONS personnalisée est supprimée.
Le contenu du dossier plugin est identique au paquet TOUCH PRO 31 validé en CI.
Le design TOUCH PRO a été approuvé par le propriétaire ; la recette physique de cette version
sans SONS et la validation acoustique complète restent à confirmer.
Le statut FINAL identifie la livraison de développement, pas une certification matérielle.
""").encode()
    for n,b in raw.items():
        if n.startswith("Documentation/TOUCH-PRO/"):
            final[n]=b
        elif n=="Documentation/TOUCH-31-QA.json":
            final[n]=b
    final["Documentation/VALIDATION-FINALE.json"]=enc({"version":"1.0.0","delivery":"FINAL","base_sha256":BASE,"base_run":47543472783,"base_artifact":15942358745,"base_source_commit":"57fd0274f09e847fa4a264bd5428033381dec49a","ui_design_owner_approved":True,"page_count":31,"removed_page":"SONS","software_package_verified":True,"physical_mpc_approved":False,"listening_approved":False,"commercial_release":False,"installed_files_unchanged":True,"installed_file_count":len(plugin)})
    final["Documentation/RECETTE-FINALE.txt"]=("À confirmer sur MPC : démarrage, 31 pages, SONS absent, commandes tactiles, Q-Links, son, sauvegarde et réouverture, stabilité et écoute. Aucun résultat matériel n'est présumé. Les anciennes preuves RC2 restent disponibles dans les artifacts GitHub historiques.\n").encode()
    final[INV]=enc({"version":"1.0.0","algorithm":"SHA-256","scope":"all regular ZIP members except this inventory","files":[{"path":n,"size":len(b),"sha256":sha(b)} for n,b in sorted(final.items())]})
    dest.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(dest,"w",zipfile.ZIP_DEFLATED) as z:
        for n,b in final.items():z.writestr(n,b)
    with zipfile.ZipFile(dest) as z:
        assert z.testzip() is None
        assert {n:z.read(n) for n in z.namelist() if n.startswith(FOLDER)}==plugin
        inv=json.loads(z.read(INV))
        assert set(z.namelist())-{INV}=={r["path"] for r in inv["files"]}
        for r in inv["files"]:
            b=z.read(r["path"]);assert len(b)==r["size"] and sha(b)==r["sha256"]
    print("PASS final ZIP: 31 pages, SONS absent, all",len(plugin),"installed files byte-identical")
    print("SHA256",sha(dest.read_bytes()))
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("source",type=Path);p.add_argument("dest",type=Path);a=p.parse_args();main(a.source,a.dest)
