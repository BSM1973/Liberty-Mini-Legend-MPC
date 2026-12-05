# GOLD MASTER PREPARATION — v1.0.0

Statut : préparation uniquement, aucune autorisation commerciale. La version RC2 reste destinée à l'évaluation.

## Portes de validation
1. RC1 : six workflows verts sur le même SHA.
2. RC2 : six workflows DSP et six groupes de contrôle de distribution verts sur le même SHA. Récupérer le ZIP produit par le build principal RC2.
3. Vérifier ce ZIP en lecture seule : `python tools/verify_gold_candidate.py /chemin/vers/RC2.zip --expected-commit 2275cbfe3dc1a027f8ce02dcd5a5292a3f1928e1`. Relever l'empreinte complète de l'archive et le nombre de fichiers vérifiés. Comparer le SHA source attendu aux résultats CI, sans le déduire du ZIP seul.
4. Effectuer la recette physique documentée sur chaque architecture disponible. Renseigner appareil, firmware, SHA du ZIP, réglages, observations, captures, date et testeur. Les architectures indisponibles restent non certifiées.
5. Valider l'écoute comparative, la stabilité sur matériel, les 13 pages et les Q-Links. Conserver les rapports et le précédent paquet fonctionnel.
6. Décision humaine explicite de commercialisation ; aucune mise en vente, publication GitHub ou modification des indicateurs de validation par le vérificateur.

## Recette matérielle — à renseigner
| Contrôle | Critère | Résultat |
|---|---|---|
| Identification | Modèle, firmware, architecture et SHA du ZIP | À tester |
| Installation | Reconnaissance et chargement du plugin | À tester |
| Interface | 13 pages, accents, valeurs longues, absence de chevauchement | À tester |
| Q-Links | Correspondance des commandes physiques et affichées | À tester |
| Presets | 201 sons, favoris, A/B, restauration projet | À tester |
| Arpégiateur | 32 pas, transport, 100 motifs, aucune note bloquée | À tester |
| Effets | Huit modules, trois routages, bypass et queues d'écho | À tester |
| Endurance | 30 min sur matériel, changements de presets et sauvegarde | À tester |
| Écoute | Comparaisons niveau égalisé, absence de défaut audible | À tester |

Le contrôle SHA-256 détecte les écarts par rapport à l'inventaire ; il ne constitue pas une signature d'authenticité. Les tests synthétiques ne démontrent ni le chargement ARM réel ni la qualité sonore. Un résultat CI vert ne remplace jamais l'approbation physique.

## GOLD MASTER FINAL VALIDATION — automatisation CI
Le workflow `gold-master-final.yml` contrôle les identifiants et SHA exacts des 13 workflows RC1/RC2, attend leurs conclusions vertes pendant au maximum 35 minutes, puis télécharge uniquement l'artifact RC2 d'évaluation. Il vérifie le ZIP en lecture seule et produit deux rapports JSON. Échec, annulation, délai dépassé, artifact absent ou erreur d'intégrité bloquent la validation. Le workflow ne fusionne aucune branche, ne publie aucun produit et ne déclare aucune approbation physique ou acoustique.
