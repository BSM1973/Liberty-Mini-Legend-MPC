# LIBERTY MINI LEGEND — MPC EDITION
## v0.5.7 — ANALOG MASTER APPROVAL

Révision de qualification uniquement, fondée sur le build [#59](https://github.com/BSM1973/Liberty-Mini-Legend-MPC/actions/runs/47071734577), commit 573582ca3ef6b317b59ce8aaa1c853b46e5bbd3e, 76/76 étapes vertes et archive 15701574471 du 3 décembre 2026.

### Bilan des mesures v0.5.6 effectivement observées
- 603 corrections sur 201 programmes et trois fréquences ; 201 cas programme/fréquence dépassaient 3 dB d'écart absolu avant correction, aucun après.
- Écart brut de -8,518620 à +2,321174 dB ; erreur résiduelle absolue maximale 0,0000016471 dB ; erreur de proportionnalité maximale rapportée 0.
- Crête corrigée maximale -10,586287 dBFS (programme 137 à 96 kHz), sur le phrasé court de référence. Aucun écrêtage dans ces rendus ; aucune garantie pour d'autres signaux.
- Velvet Cinema 2 (157), 48 kHz : +8,518620 dB de compensation mesurée ; Midnight Circuit 1 (194), 96 kHz : -2,321174 dB.
- 12 transitions validées, retour exact au gain unité. Pas de gain automatique ; la correction est manuelle et globale au projet.
- Comparaison bit à bit à 0 dB réussie sur les scénarios définis par la CI, ainsi que les régressions historiques.
- 13 pages natives, 639 composants racine, 177 affectations Q-Links, aucune collision inattendue. Aperçus statiques, pas des captures matérielles. ARM32/ARM64 compilés et identifiés.
- La comparaison RMS est spécifique au phrasé mesuré et ne garantit ni égalité perceptuelle ni reproduction du Model D.

### Décision
Qualification logicielle de la v0.5.6 réussie. La v0.5.7 reconduit les contrôles et produit un dossier JSON à partir des rapports réels du build. Les 540 paramètres, les 201 presets, les 13 pages, le DSP, les valeurs par défaut et le routage demeurent inchangés. La version est incrémentée uniquement.

### Points ouverts
Écoute humaine comparative, compatibilité des anciens états, endurance prolongée, fidélité Model D, tests physiques MPC et suivi des builds nocturnes. Pas de prétention de validation matérielle.

**ARRÊT AVANT v0.6 — aucune autorisation de passage.** Une validation CI n'est pas une autorisation du propriétaire.


### Clôture et autorisation ultérieures
Build #60 (47074183263), commit 5dfe0ef5dbd26bae34b310150b603496ab34a028, 77/77 étapes vertes. Le propriétaire a ensuite autorisé explicitement « v0.6 » le 3 décembre 2026. Le verrou historique v0.5 est levé pour v0.6.0 uniquement ; aucun passage automatique v0.7. Les approbations acoustique et matérielle restent ouvertes.
