# LIBERTY MINI LEGEND — MPC EDITION
## Fiche de recette physique v1.0.0 RC2 (à réaliser)

**Aucun résultat physique n'est déclaré validé par ce document.** Les captures statiques et les tests CI ne remplacent pas le firmware MPC. Relever modèle, version firmware, architecture, mode autonome ou contrôleur, date, SHA et version du ZIP utilisé. Tester au volume d'écoute modéré.

| Vérification | Critère d'acceptation | Résultat |
|---|---|---|
| Installation | Un seul dossier plugin, reconnaissance du plugin et ouverture d'un programme | À tester |
| PRINCIPAL | 5 panneaux, 3 VCO, 5 niveaux et 5 interrupteurs indépendants, 6 positions d'octave et forme d'onde, aucun texte tronqué | À tester |
| LABO | 3 panneaux, 12 réglages, aucun focus incohérent | À tester |
| MODULATION / ADSR / MATRICES | 4 LFO, 4 enveloppes et 16 routes, valeurs temps réel lisibles | À tester |
| ARPÉGIATEUR / PAS 17-32 / MOTIFS | Sélection des 32 pas, affichage de l'éditeur correspondant, changement des 100 motifs, MIDI sans note bloquée | À tester |
| EFFETS / COULEUR | 8 modules, bypass, ordre et queues d'écho, pas de clic anormal | À tester |
| PRÉRÉGLAGES | 201 sons, sélection tactile des lignes, chargement, favoris et A/B après restauration du projet | À tester |
| RÉGLAGES | Deuxième sous-onglet de PRÉRÉGLAGES, neuf paramètres actifs, informations fixes non éditables | À tester |
| Q-Links | Parcourir les 13 pages et toutes les banques assignées, vérifier correspondance écran/commande physique | À tester |
| Limites des paramètres | Vérifier min/max et valeurs longues, accents, police firmware et absence de chevauchement | À tester |
| Jeu | Pads natifs, clavier externe, pitch bend, CC1, sustain/relâchement selon fonctions existantes, absence de note bloquée | À tester |
| Stabilité | 30 min de jeu, changements de presets et de pages, sauvegarde puis réouverture | À tester |
| Fidélité | Comparer les sept captures originales et les captures natives du matériel | À tester |

Photographier/capturer les sept pages principales et les six sous-pages supplémentaires. Pour chaque anomalie indiquer page, geste, valeur, attendu, observé, fréquence de reproduction et photo. Ne pas considérer les 26 aperçus documentaires comme des captures natives. Le clavier intégré, les molettes graphiques, les fonctions non implémentées et les différences de proportions restent des écarts. La validation physique et graphique humaine reste indispensable avant publication commerciale. Les anciennes restrictions de phase sont historiques ; le développement logiciel jusqu'à la v1.0 est autorisé.

## Recette Release Candidate
Tester chaque architecture sur un appareil compatible disponible. Relever les tailles de buffers et fréquences réellement exposées par le firmware (ne pas supposer que toutes les combinaisons CI sont accessibles). Vérifier un projet avec les huit effets, les trois routages, A/B et favoris, puis redémarrer le MPC et restaurer le projet. Comparer les réglages et relever tout décrochage ou clic. Tous ces résultats restent à renseigner.

La matrice CI v0.9.8 vise six profils : aucun effet, chorus/écho, huit effets dans chacun des trois routages, huit effets avec bypass général. Sur MPC, vérifier également la mémorisation de chaque routage et du bypass après fermeture du projet, puis le retour du signal avec le bypass désactivé. À tester sur matériel.

La v0.9.9 élargit la recette logicielle de sécurité A/B aux six tailles de buffers et porte la durée de chaque scénario combiné d'effets à trois secondes simulées. Ces tests hors ligne ne remplacent pas une session physique prolongée. Tester sauvegarde, réouverture et changements A/B pendant la session matérielle de 30 minutes.

## Décision de publication
Relever le commit du fichier PROVENANCE-RC.json et la version de firmware pour chaque essai. La RC2 est destinée exclusivement à l'évaluation. Ne pas déclarer la version commerciale validée avant approbation explicite du matériel, de l'interface et de l'écoute.

La RC2 vérifie également les conflits de chemins fichier/dossier et rejette les types de fichiers spéciaux dans le ZIP. Les résultats des essais sur matériel restent à renseigner.
