# EFFETS — préparation
Étudier la cinquième capture originale avant implémentation. Conserver le signal sec strictement identique quand les effets sont désactivés. Préparer chaînes d'effets réels et contrôles natifs, buffers préalloués, lissage des paramètres, reset des queues et tests audio et état à 44,1/48/96 kHz. Aucune commande fictive, aucun effet activé dans cette phase. Ne pas engager v0.2 avant validation graphique.

## Préparation v0.1.14
Priorité à une chaîne bypass neutre bit à bit, modules réellement raccordés, état stable par ID, aucun effet activé par défaut. Séparer design et DSP ; évaluer le routage, la latence et la mémoire des effets temporels, préserver le niveau et l'anti-aliasing. La cinquième capture doit guider la disposition ; aucun module d'effet n'a été ajouté à cette étape.

## v0.1.15
Première banque Temps et mouvement implémentée ; trois ordres de routage, quatre modules et bypass. Écoute et mesures de réponse, aliasing, transitions lissées et stabilité des queues à qualifier. Ensuite développer la seconde banque Couleur et dynamique selon la référence, avec bypass neutre. Pas de passage à v0.2.

## v0.1.16
Huit modules, activations et bypass avec rampes, écho avec extinction progressive. Le second panneau n'étant pas visible dans la référence fournie, choix original de quatre traitements de couleur et dynamique. Qualification suivante : transitions d'ordre, modulation de temps de délai, changements d'étages et coefficients lissés, tests limites et mesure CPU sur matériel. Limiteur sample peak sans lookahead/true peak ; la saturation et le limiteur doivent être qualifiés en aliasing. Aucun passage à v0.2.

## v0.1.17
Fondu séquentiel du routage vers le sec, lissage des paramètres continus et des étages du phaser. ADAA premier ordre sur saturation couleur, test de repliement ciblé (pas de mesure spectrale exhaustive), plafond du limiteur traité à plein mélange. Test de non-régression historique et des queues maintenu. Aucune certification true peak, aucune validation CPU sur MPC physique. Continuer les tests extrêmes et l'écoute avant commercialisation.


## v0.8.0 — EFFECTS PERFORMANCE & QUALIFICATION FOUNDATION
Le propriétaire autorise explicitement le 3 décembre 2026 la poursuite jusqu'à la version finale sans nouvelle autorisation de phase. Base v0.7.4 #73 verte (93/93, SHA 15d1c98da36dfe20a1bf4f7652bb8c8adf6d7a53), correctif MOTIFS inspecté aux deux tailles. Les anciens verrous documentaires sont historiques. Lot groupé : (1) lecture de délai circulaire sans modulo et sans lecture redondante, même interpolation flottante ; (2) qualification des huit modules actifs ; (3) trois routages et transitions sèches ; (4) bypass, extinction des queues et réinitialisation exacte ; (5) stabilité de capacité des buffers audio ; (6) comparaison de 600000 lectures de délai et mesures de coût hôte. Aucun nouveau paramètre, preset, effet ou changement graphique hormis version. 72 cas individuels, 9 chaînes combinées, 3 bancs de délai. Les mesures ne sont pas une certification matérielle ou true peak ; aucun gain CPU annoncé avant rapports. Prochaines phases proposées : v0.8 qualification et améliorations des effets, v0.9 presets/état et robustesse de distribution, v1.0 qualification finale logicielle et dossier de recette physique. Conserver intégralement les validations et la compatibilité des projets. Aucune publication commerciale automatique.

## v0.8.1 — EFFECTS ADVANCED QUALITY ENGINE
Base #74 verte 94/94. Qualification groupée de 72 scénarios d'automation (8 effets, 3 routages, 3 taux), changements de délai, modulation, feedback, étages, saturation, EQ, dynamique, bypass exact, reset reproductible et capacité des buffers stable. Rapport CSV et contrôle de couverture intégrés au dossier de validation. Aucun changement de DSP hors version : cette étape établit les mesures avant optimisation acoustique. Aucun gain CPU, aliasing ou true peak revendiqué. Tests complets précédents conservés.

## v0.8.2 — EFFECTS EXACT COEFFICIENT OPTIMIZATION
Base v0.8.1 #76 verte 95/95. Mise en cache exacte de tanh(drive) du module saturation : calcul unique commun aux deux canaux, renouvelé uniquement si drive lissé change, invalidé au reset. Aucune approximation, aucun changement de paramètres, aucune modification des presets. 2,4 millions de comparaisons exactes, 12 mesures de coût du coefficient, 27 rendus stéréo bit à bit contre v0.8.1 (saturation statique/dynamique, chaîne active, reset, bypass, trois routages et taux). Aucun gain CPU global revendiqué avant mesure, aucune réduction d'aliasing revendiquée. Tous les contrôles antérieurs restent actifs.

## Qualification parallèle v0.8.2 — base #77 verte
Cinq workflows FX QA indépendants, déclenchés sur main avec modifications DSP/tests ou de leur workflow. Le workflow MPC complet reste inchangé et obligatoire. 216 scénarios cumulés (8 effets × 3 taux × 3 routages × 3 profils : signal continu, automation, impulsions), rapports séparés, bypass/reset/capacité et bornes numériques. Aucun changement de DSP ni de version ; qualification de base avant les améliorations v0.8.3–v0.8.5. Les workflows partagent le même SHA et ne publient aucun paquet commercial. Les résultats des cinq lots ET du build principal doivent être verts avant intégration suivante. Temps de compilation et concurrence réels à vérifier.
