# GOLD MASTER HARDWARE CERTIFICATION — RC2 v1.0.0

## Paquet de référence figé
- Commit source : 2275cbfe3dc1a027f8ce02dcd5a5292a3f1928e1
- Build RC2 : 47512522879
- Artifact RC2 : 15929999638
- Validation indépendante : 47513377297
- Artifact de preuves logicielles : 15929999661
- SHA-256 du ZIP interne : 80361e14cb47de07d8032fa14a963a09fb5574b62f17578e38c00bf9c0031c64
- 393 fichiers du payload vérifiés par la CI.
- Statut : logiciel validé, matériel et écoute non approuvés, commercialisation non autorisée.

## Procédure
1. Télécharger l'artifact RC2 et, si nécessaire, extraire le ZIP du plugin de l'enveloppe GitHub Actions. Ne pas modifier le ZIP interne.
2. Sur macOS, vérifier l'empreinte avec `shasum -a 256 "/chemin/vers/le/ZIP-interne.zip"` et comparer au SHA ci-dessus. Ne pas utiliser un paquet différent.
3. Sauvegarder les projets. Consulter le guide INSTALLATION-MPC.md fourni dans le paquet. Installer le dossier plugin complet, sans mélanger les versions. Vérifier la compatibilité effective du firmware et les menus disponibles avant de poursuivre.
4. Exécuter chaque contrôle sur chacun des appareils disponibles, en commençant à niveau d'écoute modéré. Relever les configurations réellement exposées par le matériel, sans présumer la prise en charge de tous les buffers CI.
5. Conserver les captures et observations, remplir un exemplaire du rapport JSON par appareil. Pour les résultats, utiliser pass, fail ou not_tested ; renseigner la justification de chaque résultat et les références aux preuves. Aucun résultat n'est présumé.
6. Arrêter la recette en cas de crash récurrent ou risque de perte de projet. Aucun échec non résolu ne permet la certification de l'appareil concerné.

## Matrice matérielle
| ID | Domaine | Critère | MPC Live 3 | MPC Key 37 |
|---|---|---|---|---|
| H01 | Installation | Reconnaissance du plugin et chargement d'un programme Init | À tester | À tester |
| H02 | Interface | 13 pages, accents, valeurs longues, zéro texte tronqué ou chevauchement | À tester | À tester |
| H03 | Q-Links | Correspondance de chaque banque physique avec les commandes affichées | À tester | À tester |
| H04 | Synthèse | 3 VCO, six positions, filtre, mixeur, enveloppes, modulations ; son stable | À tester | À tester |
| H05 | Presets | Parcourir les 201 presets, vérifier chargement, favoris et A/B | À tester | À tester |
| H06 | Arpégiateur | 32 pas, 100 motifs, tempo, start/stop, aucune note bloquée | À tester | À tester |
| H07 | Effets | 8 effets, 3 routages, bypass et queues d'écho, absence de clic anormal | À tester | À tester |
| H08 | Sauvegarde | Sauvegarder et rouvrir le projet, redémarrer, comparer les réglages | À tester | À tester |
| H09 | MIDI | Pads, clavier externe si disponible, pitch bend, modulation et sustain selon les fonctions existantes | À tester | À tester |
| H10 | Endurance | 30 minutes minimum avec changement de presets et pages ; relever décrochages, CPU si disponible, crashs | À tester | À tester |
| H11 | Écoute | Comparaison à niveau égalisé, absence de défaut audible ; observations de fidélité distinctes | À tester | À tester |

## Décision de clôture
La validation est spécifique au modèle, firmware, architecture et ZIP testés. Ne pas supposer que les deux appareils couvrent ARM32 et ARM64 : relever l'architecture effective ; tout matériel non testé reste non certifié. La validation acoustique comparative et graphique doit être explicite. Les résultats doivent être examinés avant toute décision commerciale. Aucun tag Gold Master, publication GitHub, changement Shopify ou fusion de branche n'est réalisé par cette fiche.
