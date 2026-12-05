# LIBERTY MINI LEGEND — MPC EDITION v1.0.0 RC2

## Avant installation
Version d'évaluation, pas une publication commerciale. Cible prévue : MPC OS 3.10.1+ avec prise en charge des plugins externes. La compatibilité de chaque modèle et firmware reste à vérifier sur matériel. Sauvegarder les projets et conserver la précédente version fonctionnelle.

## Contenu
Le ZIP contient un dossier plugin unique « Liberty Music Software - VST - Liberty Mini Legend », avec les deux binaires ARM32 et ARM64, le manifeste, version.xml et Plugin Skins. Conserver cette arborescence intacte ; ne pas mélanger les fichiers de deux versions. Le dossier Documentation contient les rapports, aperçus statiques et la recette physique, et ne constitue pas un second plugin.

## Installation et premier essai
Décompresser l'archive. Selon le SDK épinglé, copier le dossier plugin complet dans le dossier nommé exactement « VST2 Plugins » à la racine du disque interne, d'une clé USB ou d'une carte SD. Sur le MPC, ouvrir Preferences > Enhancements (Beta), activer Enable Enhancements et External Plugin Support. Brancher le support ou redémarrer si nécessaire. Créer un programme Plugin et sélectionner Liberty Mini Legend dans External Plugins. Les libellés correspondent au guide du SDK épinglé et restent à confirmer sur le firmware physique. Ne pas déplacer séparément les binaires ou ressources graphiques. Actualiser la liste des plugins selon le firmware, ouvrir un projet de test et charger Liberty Mini Legend. Commencer à niveau modéré avec Init, vérifier le son, les pages, les Q-Links, puis sauvegarder et rouvrir le projet. Si le plugin n'est pas reconnu, conserver les fichiers d'origine et relever le modèle, firmware, architecture et message exact ; ne pas modifier le manifeste.

## Intégrité
INVENTAIRE-SHA256.json répertorie chaque fichier régulier du ZIP sauf l'inventaire lui-même, avec taille et empreinte SHA-256. Ce contrôle détecte des écarts de contenu ; il ne constitue pas une signature numérique d'authenticité. Les tests CI vérifient les structures des deux ELF et les dépendances graphiques. Ils ne certifient pas leur chargement sur un MPC physique.

## Recette
Suivre RECETTE-MPC.md. Aucun test matériel ni écoute humaine n'est déclaré réussi. Les aperçus sont des rendus de contrôle, pas des captures natives.

## Traçabilité de la RC2
Le fichier PROVENANCE-RC.json identifie le commit source, le commit du SDK et le canal RC2. La version numérique interne 1.0.0 n'est pas une autorisation de vente : les indicateurs d'approbation physique et d'écoute restent faux. Comparer les empreintes avec un exemplaire de confiance ; ni l'inventaire ni la provenance ne constituent une signature numérique.

La RC2 vérifie également les conflits de chemins fichier/dossier et rejette les types de fichiers spéciaux dans le ZIP. Les résultats des essais sur matériel restent à renseigner.
