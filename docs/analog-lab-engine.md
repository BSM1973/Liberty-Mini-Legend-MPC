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
