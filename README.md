# LIBERTY MINI LEGEND — MPC EDITION v0.1.0-alpha
Liberty Music Software — synthétiseur analogique virtuel original pour MPC, indépendant de PluginMaker.ai. SDK inMusic épinglé à e78bad508a305a92443758eb2bc8b428e9e7a687 (même base que Infinity).

## Première étape : façade et moteur jouable
Façade native 1280 × 628 inspirée des sept captures utilisateur : bois, métal sombre, ivoire et ambre, cinq sections PRINCIPAL. Onglets natifs inférieurs PRINCIPAL et LABO, commandes liées à des paramètres réels, Q-Links. Le clavier physique/pads MPC remplace provisoirement le clavier graphique : aucune touche fictive. Les images et potentiomètres sont générés par nos propres scripts, pas une copie de ressources tierces. Les captures originales restent la référence de validation visuelle ; elles ne sont pas incluses dans ce dépôt public.

Moteur monophonique à trois VCO, formes anti-alias PolyBLEP (triangle par intégration), bruit blanc/rose, mixeur saturé, filtre quatre étages non linéaire à rétroaction retardée, deux contours, VCA, portamento, priorité grave/aiguë/dernière, pitch bend, modulation par OSC 3 et bruit, retour interne. Suréchantillonnage interne fixe 2x avec décimation FIR courte. Ce moteur est une première approximation et NON une émulation Model D certifiée : calibration des circuits, aliasing, mesures comparatives et écoute indispensables.

Trois programmes natifs de démonstration + Init ; pas encore 200 sons. Pas encore d'arpégiateur, matrice avancée, effets, navigateur personnalisé, polyphonie, bilingue, clavier tactile, vue de sortie dynamique ou onglets dédiés non fonctionnels.

## Cible
MPC OS 3.10.1+ External Plugin Support (bêta), ARM32 et ARM64, un seul ZIP dans Actions. Sauvegarder les projets avant essai. Aucun test sur MPC physique à ce stade. Validation statique et tests audio natifs distincts de l'écoute et des performances sur matériel.
