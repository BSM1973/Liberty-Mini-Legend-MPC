# LIBERTY MINI LEGEND — MPC EDITION
## v0.6 — ANALOG LAB & MODULATION

Base v0.5.7 verte, build #60 (47074183263), SHA 5dfe0ef5dbd26bae34b310150b603496ab34a028, 77/77 étapes. Autorisation explicite du propriétaire « v0.6 » le 3 décembre 2026.

### v0.6.0 — Analog Lab Foundation
Trois réglages projet non automatisables indépendants, 540–542, tolerance1/2/3, -20 à +20 cents, zéro par défaut. Hors presets et A/B. Facteur de fréquence 2^(cents/1200), indépendant de la dérive temporelle, de la modulation et de l'accord de base. Appliqué aux deux chemins VCO, classique et précision, y compris LO. Lissage linéaire en rapport de fréquence, durée maximale 30 ms pour la plage totale, initialisation directe au reset ; aucun reset de phase imposé. Calcul des trois cibles une fois par bloc, pas d'allocation audio ; branche neutre exacte. Modèle de décalage statique expérimental, pas un modèle de composant mesuré. Les comportements thermiques et la dérive existants restent inchangés. LABO : TOL. 1/2/3 (ct) dans la zone libre, trois Q-Links, 543 paramètres, 201 presets, 13 pages. Les anciens IDs et Q-Links restent identiques. 45 mesures de phase/hauteur intégrées, 12 transitions, 1809 rendus comparatifs avec moteurs analogiques et mesure CPU hôte, test état et non-régression bit à bit contre v0.5.7. Approbation CI nécessaire. Pas de modification des 4 LFO, 4 ADSR et 16 routes existants.

### Suite proposée
- v0.6.1 : Analog Age & Circuit Profiles, macros bornées et optionnelles, sans modifier la compensation de gain.
- v0.6.2 : Thermal Drift & Instability Qualification, séparation des contributions.
- v0.6.3 : Modulation Lab Precision, qualification croisée LFO/ADSR/matrice et moteur analogique.
- v0.6.4 : Analog Lab Final Qualification, stress, CPU, RAM, graphisme et écoutes.
Aucun passage automatique à v0.7 sans autorisation explicite. Aucun résultat MPC physique ni authenticité acoustique Model D revendiqués.


Correctif build #61 : le banc `lab_tolerance` échouait sur `lab transition`. Une observation par échantillon hôte couvre deux pas du moteur suréchantillonné. La borne correcte est (2^(20/1200)-2^(-20/1200))/(rate*0,030), soit environ 1,7464e-5 à 44,1 kHz, et non 1e-5 indépendant du taux. Même borne dans le contrôle du ZIP, marge numérique 1e-12, retour exact à 1 toujours obligatoire, ajout de diagnostics. Aucun changement de DSP, durée, presets, graphisme ni version. Nouveau build complet requis.


## v0.6.1 — Analog Age & Circuit Profiles
Base cfc8dbdfca44d9f75749415796caef68a3a74746 verte, build #62, 79/79 étapes. Paramètres 543 analogage (0–100 %, défaut 0) et 544 circuitprofile (Équilibré/Chaud/Usé, défaut Équilibré), dans RÉGLAGES, deux commandes supplémentaires ; 545 paramètres, 201 presets, 13 pages, 26 commandes RÉGLAGES, Q-Links conservés. Hors presets/A/B, état projet. Profils expérimentaux à 100 % : Équilibré (-3,+2,-1 cents, -2,5 % coupure Ladder, +2,5 % drive VCA) ; Chaud (-6,+4,-3 cents,-7,5 %, +10 %) ; Usé (-12,+8,-6 cents,-12 %, +18 %). Interpolation des cents et ratios par la macro. Cibles calculées par bloc, rampes séparées en rapport de fréquence ou de gain avec bornes fixes, 30 ms maximum, sans allocation. Contribution VCO indépendante des tolérances manuelles et de la dérive ; décalage de la coupure uniquement dans le Ladder, changement du drive uniquement dans le VCA analogique (ces deux contributions nécessitent les moteurs correspondants). Aucun changement de paramètres individuels, compensation master ou preset. À zéro, tous les profils ont un rapport unité exact. Tests : 135 mesures intégrées des ratios et de l'indépendance des réglages, 12 transitions et restauration état, 2412 rendus Factory et mesures CPU hôte, taille statique de l'état et RSS hôte, neutralité bit à bit. Aucun gain CPU revendiqué ni comparaison physique Model D. Les profils ne sont pas des modèles de vieillissement mesurés. Écoute humaine et essais MPC restent requis.
