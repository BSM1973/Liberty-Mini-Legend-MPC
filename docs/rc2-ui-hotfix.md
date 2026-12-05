# RC2 UI HOTFIX 1 — défaut bloquant rapporté sur MPC
Le test physique indique une interface absente. La certification reste bloquée. Le générateur omettait la propriété obligatoire horizFillGradient dans les quatre Plotter ADSR (SDK ui-reference §6.16). Le SDK §1.3 indique qu'une propriété manquante peut entraîner le rejet entier de TUI.json. Cause physique à confirmer.

Correction ciblée du générateur et réparation textuelle du ZIP RC2 exact, sans re-sérialiser le TUI (conservation des clés version répétées exigées par le firmware). Les binaires, les 13 pages, les images, les Q-Links et les paramètres ne sont pas modifiés. Le paquet réparé contient une note de provenance distincte ; la preuve précédente ne s'applique pas à son nouveau SHA. Aucun résultat matériel n'est déclaré.

Installer le dossier complet après avoir sauvegardé les projets et retiré la copie précédente du plugin du support. Redémarrer le MPC. Si le défaut persiste, relever modèle, firmware, écran exact (Program Edit, onglets absents ou écran vide), et si le son est présent. Ne pas commercialiser avant la validation physique.
