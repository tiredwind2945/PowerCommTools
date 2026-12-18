# Explorateur de fichiers : comparer deux versions SCL

[English](sclcomparison.md) · [简体中文](sclcomparison.zh-CN.md) · [日本語](sclcomparison.ja.md) · [한국어](sclcomparison.ko.md) · **Français**

1. Ouvrez deux fichiers SCL (SCD, ICD, CID ou SSD) dans l’explorateur de fichiers.
2. Dans l’onglet de l’ancienne version, choisissez **Comparer les versions**. Vérifiez l’ordre ancien/nouveau, puis lancez la comparaison. Si l’un des fichiers a été modifié sur le disque, rechargez-le d’abord : l’outil compare les versions déjà ouvertes.
3. Examinez les ajouts, suppressions, modifications et correspondances ambiguës. Utilisez l’action de localisation pour ouvrir le nœud correspondant dans l’ancienne ou la nouvelle arborescence. Pour un attribut, l’outil ouvre l’objet de données qui le contient. Une identité dupliquée n’est pas appariée au hasard.
4. La comparaison est en lecture seule. Elle n’écrit aucun fichier et ne se connecte à aucun équipement.

La comparaison couvre notamment les IED, les points d’accès, les paramètres de communication lus, les objets et attributs de données, les jeux de données et les blocs de contrôle de rapport. Une modification de l’ordre des membres FCDA d’un jeu de données est signalée même si la liste des membres ne change pas : l’ordre peut modifier l’interprétation des rapports. Un renommage est affiché comme une suppression suivie d’un ajout. Cette comparaison ne remplace ni la validation SCL ni la vérification sur un IED actif.
