# Qualification graphique — v0.1.21

Comparaison visuelle des sept captures originales (2048×1351) avec les sept rendus statiques 1280×628 effectivement extraits du ZIP v0.1.20, build 46672370831, artefact 15502550919. La géométrie est adaptée à la zone native MPC, pas un redimensionnement pixel à pixel.

| Interface | Éléments correspondants | Différences restant à traiter |
|---|---|---|
| PRINCIPAL | Cinq sections, trois VCO, mixeur à interrupteurs, contours, mesure de sortie | Clavier et molettes absents, proportions, boutons et sélecteurs différents |
| LABO | Trois sections et paramètres analogiques disponibles | Profils de circuit et calibration avancée non disponibles |
| MODULATION | Quatre colonnes LFO, sélecteurs, télémétrie | Référence plus compacte, affichage de phase différent, clavier absent |
| ARPÉGIATEUR | Commandes de jeu, grille 2×8, éditeur par pas | Deux banques natives, éditeur sous la grille, pas de clavier ni de vraie liaison de notes |
| EFFETS | Quatre modules visibles, bypass et ordre | Potentiomètres plus denses, deuxième banque adaptée, pas de clavier |
| PRÉRÉGLAGES | Catégories, bibliothèque centrale, son chargé, favoris et A/B | Pagination de huit, recherche/écoute/utilisateur/import/export absents |
| RÉGLAGES | Trois panneaux A/B/C et réglages MIDI/contours existants | Unisson, qualité variable, release indépendant, anglais et taille dynamique absents |

v0.1.21 : cartouche SON CHARGÉ réel sur 13 pages, contraste métal et finition des potentiomètres harmonisés, deux Q-Links vers une commande non visible supprimés des banques arpège. Contrôle exhaustif des rectangles racine, enfants, liaisons, assets, NFC/UTF-8, Q-Links locaux, sous-pages et dimensions des PNG. Superpositions autorisées uniquement pour les éditeurs mutuellement exclusifs et les labels à l'intérieur de leurs propres boutons. Rapport CSV dans ZIP. Les tests de géométrie ne prouvent pas le comportement du firmware ni l'absence de débordement de toutes les valeurs dynamiques. La planche comparative reste un outil de revue, pas une certification. Ne pas clôturer la phase graphique avant approbation du propriétaire, tests physiques et décision sur les fonctions manquantes. Aucun passage à v0.2.

## Revue v0.1.22 et correctif v0.1.23
Sept références originales et sept aperçus effectivement ouverts et comparés. La structure est conservée mais le clavier et les molettes, les proportions et les fonctions avancées restent des écarts. Les menus précédents étaient limités à 160 px et leur image était étirée ; nouvelle génération à largeur exacte, distinction menu/édition numérique, taille de caractères adaptée à tous les choix déclarés. Cartouche preset soumis au même contrôle. Rapport text-qualification.csv : mesure de largeur via DejaVu Sans Bold, approximation conservatrice et non certification du rendu Titillium du firmware. Pas de test des extrêmes numériques, ni de validation graphique ou tactile physique. Ne pas clôturer la phase graphique automatiquement.

## v0.1.24 — Hardware Finish
Les sept références et les sept aperçus extraits du ZIP v0.1.23 (artefact 15579330735) ont été réouverts. Rapport précédent : 217 lignes de contrôle typographique, 595 valeurs mesurées, réserve minimale 6 px ; zéro chevauchement imprévu déclaré. Les différences de proportions, clavier/molettes absents et réglages non implémentés persistent. Finition du bois, graduations et relief de potentiomètres, interrupteurs. Échantillonnage de l'affichage numérique via Plugin::displayText() réel, non exhaustif des flottants, et adaptation de police pour les contrôles. Rapport TSV et CSV dans le ZIP, validation physique et approbation visuelle encore requises.
