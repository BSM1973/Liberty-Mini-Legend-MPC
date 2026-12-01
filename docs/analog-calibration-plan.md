# VINTAGE ANALOG CALIBRATION — étude v0.1.7
Spécification uniquement, aucun nouveau DSP ni bouton de profil activé. Les profils ne sont pas des mesures du Model D.

| Cible (capture LABO) | Modèle proposé, à qualifier | Mesure |
|---|---|---|
| Banque de circuits | Jeux de coefficients immuables par version, sélection atomique puis interpolation. Profil de référence neutre conservant le son actuel. Autres profils seulement après mesures. | A/B au même niveau, spectre et enveloppes |
| Âge analogique | Macro 0–100 % sur des écarts bornés et indépendants, non un simple ajout de bruit. Valeur zéro strictement neutre. | Comparaison à zéro et aux extrêmes, stabilité |
| Dérive thermique | État lent par VCO, démarrage et relaxation ; amplitude exprimée en cents, constante de temps en secondes ; graine reproductible. | Fréquence estimée sur note tenue, 44.1/48/96 kHz |
| Instabilité | Fluctuations lentes séparées de la dérive. | Variance de fréquence et spectre |
| Tolérance | Décalage fixe reproductible par circuit/VCO, distinct de la dérive temporelle ; bornes en cents, paramètres stables après restauration. | Plusieurs instances, état restauré et répétabilité |
| Phase aléatoire / asymétrie | Mode indépendant de phase de déclenchement ; asymétrie de forme et saturation dans les phases DSP dédiées. | Transitoires, DC, harmoniques et aliasing |
| Calibration filtre / retour / bruit | Coefficients et bruit calibrés contre signaux de référence légitimes. | Balayage, résonance, spectre de bruit, absence d'instabilité |
| Variation contours / stéréo | Variation de temps d'enveloppe bornée ; stéréo reportée à une vraie architecture de voix. | Temps attaque/déclin, corrélation |

Conserver les 43 paramètres et deux télémétries, ajouter les nouveaux identifiants en fin de liste quand leur DSP est réel. Aucun changement de preset historique par défaut. Ne pas mélanger caractère sonore et compensation de gain. Aucun nouveau calcul, allocation, verrou ou callback hôte dans process() à ce stade. Prévoir tests déterministes et écoute A/B aveugle sur vrais MPC ARM32/ARM64. Pas de revendication d'authenticité mesurée avant comparaison avec matériel ou enregistrements autorisés.
