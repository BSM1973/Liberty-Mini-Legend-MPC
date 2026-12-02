# v0.2 — ANALOG OSCILLATOR ENGINE
Autorisation explicite du propriétaire le 02/12/2026, après build v0.1.27 vert (46834831959). Graphisme et essais matériels restent ouverts.
## v0.2.0 — Precision VCO foundation
Trois VCO, six formes, accumulateur double dans le mode Précision, triangle analytique corrigé par intégration de PolyBLEP aux discontinuités de pente (PolyBLAMP), dents de scie/impulsions PolyBLEP. Phase libre, largeur 50/70/25 %, pas de suppression DC arbitraire. Transition linéaire 10 ms entre modes, historique maintenu pour compatibilité. Nouveau paramètre non automatisable 525 (vcoengine) dans RÉGLAGES, global au projet, hors programmes et A/B ; valeur historique par défaut. Les anciens identifiants sont inchangés. Le mode précis est opt-in, pas encore le défaut des presets. Aucun filtre, mixeur, enveloppe, effet, suréchantillonnage ou dérive modifié.
Tests prévus : 6 formes × 4 périodes × 3 fréquences internes, moyenne DC, amplitude finie, phase, compatibilité exacte, commutation, rendu plugin et restauration du réglage. Ce n'est pas une mesure de référence Model D, ni une preuve de réduction d'aliasing sur toute la tessiture. 
## Étapes suivantes, dans v0.2 uniquement
- v0.2.1 : qualification spectrale (FFT, harmoniques et repliement), mesures de justesse, stabilité temporelle et charge CPU ; corriger les écarts mesurés.
- v0.2.2 : dérive thermique et tolérances indépendantes des 3 VCO, reproductibles et bornées, mode neutre conservé.
- v0.2.3 : phase libre et comportement LO/OSC3, transitions de formes, tests MIDI et comparaison acoustique à niveau égal.
- v0.2.4 : calibration sur référence matérielle ou enregistrements autorisés si disponibles, tests ARM32/ARM64 sur MPC. Ne pas déclarer une authenticité mesurée en l'absence de référence ni passer à v0.3 filtre sans autorisation.
