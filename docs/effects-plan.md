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
