# LIBERTY MINI LEGEND — Qualification des oscillateurs v0.2.4
**Candidat à la qualification logicielle, non certifié matériellement.**
## Base contrôlée
v0.2.3, SHA 7af96dd21a2622de8bac60116a2f80a36b9a934f, run 46843336126 vert, artefact 15584749847. CRC des deux ZIP correct. 108 mesures de caractère et 90 transitions, erreur de phase maximale 0 cycle sur le protocole. 12 WAV mono 48 kHz/16 bits de 1 s, niveau RMS -18 dBFS à moins de 0,001 dB, aucune saturation. Écart RMS Vintage avant normalisation -0,512 à -0,342 dB. L'écoute humaine n'a pas été réalisée.
## Critères v0.2.4 (à confirmer par CI)
- 216 spectres cohérents Neutre/Vintage, 36 cas aigus Vintage avec résidu hors bins harmoniques < 1e-9, DC et RMS bornés ; pas une mesure de la chaîne entière.
- 324 mesures de fréquence via phase interne réellement intégrée (3 VCO, six gammes, trois notes, deux caractères, trois taux) : écart < 0,05 cent du modèle numérique attendu. 27 mesures FFT de la sortie audio conservées.
- 24 cas OSC3 avec suivi activé/désactivé, LO/8', pitch bend et CC1 routé par matrice, même seuil ; mesure de phase non indépendante de l'algorithme, pas une calibration matérielle.
- Optimisation du moteur historique, comparée bit à bit au noyau v0.2.3 sur 600000 échantillons, en plus de la comparaison des rendus de presets historiques ; 12 chronométrages hôte avant/après, aucune amélioration de temps garantie.
## Contrôles encore ouverts
- Écouter les 12 WAV à niveau égal, noter les différences et préférences. Comparaison avec un vrai Model D ou des enregistrements légitimes à acquérir, avec fréquence, niveau et conditions mesurés. Pas de calibration de l'authenticité faute de référence.
- Tester les ZIP ARM32/ARM64 sur MPC physiques, charge CPU, stabilité et interactions ; vérifier le comportement LO/OSC3 en modulation audio et les limites hautes. Coefficients thermiques et de caractère expérimentaux.
- Vérifier les écarts graphiques, recette matérielle et écoute des 201 presets. Le mode Historique reste le défaut.
**Ne pas passer à v0.3 avant qualification définitive et autorisation.**

### Correctif du build v0.2.4
Échec confirmé du run 46845353730 sur le seuil de résidu relatif Vintage. Le signe du coefficient expérimental H2 de l'impulsion large est corrigé pour éviter d'atténuer l'harmonique utile. Tous les seuils existants sont conservés. Une simulation FFT indépendante sur les 36 couples de forme/fréquence a satisfait les critères numériques après correction ; la qualification C++ complète, les WAV régénérés et le packaging ARM32/ARM64 restent à confirmer par la nouvelle CI. Aucun test matériel réalisé.
