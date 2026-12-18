# Client MMS IEC 61850

[English (référence détaillée)](iec61850client.md) · [Serveur de simulation](iec61850server.fr.md)

Le client PowerComm61850 permet de lire des points, de vérifier leur qualité et leur horodatage, puis de contrôler la réception de rapports MMS. Il s'appuie sur un fichier SCD, ICD ou CID, ou sur le modèle découvert en ligne. Avant de commencer, confirmez la cible et le périmètre autorisé. Pour un premier essai, utilisez un banc isolé et commencez par une lecture.

## Charger un modèle et se connecter

1. Ouvrez le mode client de PowerComm61850 et chargez le [SCL d'exemple](examples/demostation.scd) ou le fichier du banc d'essai. La connexion directe permet également d'interroger un équipement d'essai connu sans fichier SCL.
2. Sélectionnez l'IED et son point d'accès. Vérifiez l'adresse IP, le port (102 par défaut) et l'interface réseau locale. Pour un réseau redondant, vérifiez que vous avez bien sélectionné le réseau A ou B prévu.
3. Vérifiez séparément l'établissement de l'association MMS et la concordance du modèle en ligne. Si la vérification est incomplète, échoue ou détecte une divergence, les opérations d'écriture, de commande et de gestion des rapports sont bloquées. Consultez le détail des domaines avant d'incriminer le fichier SCL ou la cible.
4. Jusqu'à 10 IED peuvent être connectés ou en cours de connexion. Les valeurs, rapports et journaux sont propres à chaque session. Fermez toutes les connexions avant de remplacer le modèle. La reconnexion est manuelle.

Sans fichier SCL, les références proviennent de la découverte en ligne. Le client ne déduit pas des seuls noms les descriptions, les classes de données communes (CDC), les types de base, les jeux de données ou les déclencheurs de rapport. Utilisez un fichier SCL correspondant à l'équipement pour obtenir ces informations.

## Lire un point connu

- Commencez par une lecture individuelle. Vérifiez la référence d'objet et la contrainte fonctionnelle (FC). La première lecture et la relecture d'une valeur inchangée après reconnexion ne comptent pas comme des changements d'état.
- Une lecture par lot couvre jusqu'à 512 points, avec une seule requête en cours à la fois. Relancez la lecture pour traiter la tranche suivante. Un changement de catégorie ou de filtre remet le curseur au début. Vérifiez la position de départ et les résultats dans le résumé.
- La qualité et l'heure de l'équipement proviennent de ses attributs `q` et `t`. Le résultat local et l'heure de réception indiquent ce que l'outil a pu lire et quand. Un tiret indique un attribut non déclaré, pas une bonne qualité ni un horodatage récent.
- L'export CSV respecte la catégorie et le filtre actifs. Avant de partager le fichier, vérifiez la session et le périmètre exportés.

## Vérifier les rapports

1. Dans la session sélectionnée, ouvrez **Blocs de contrôle de rapport** (*Report Control Blocks*). Vérifiez la référence complète du bloc (RCB). Avec un SCL, l'abonnement requiert une instance identifiée sans ambiguïté sur le bon point d'accès et dont l'attribut `$RptEna` est visible en ligne. Ne vous fiez pas au seul nom de base.
2. Abonnez-vous au bloc voulu et vérifiez le résultat de l'opération sur sa ligne. L'état « abonné » indique le résultat local de l'opération ; il ne prouve pas une relecture de `RptEna` sur l'équipement. En cas d'échec, consultez le motif avant de réessayer sur la seule ligne concernée.
3. Consultez les entrées reçues dans **Entrées de rapport** (*Report Entries*). La liste appartient à la session sélectionnée ; choisir un RCB ne filtre pas ces entrées. En cas de structure incompatible ou de correspondance ambiguë, consultez les motifs affichés et le journal.
4. La restauration des abonnements après reconnexion est facultative. Elle ne garantit pas la récupération des rapports manqués et ne lance pas d'interrogation générale (GI). Pour un essai autorisé, lancez la GI manuellement si nécessaire.

## Isoler une panne

| Observation | Vérification utile |
| --- | --- |
| Le ping ou le test TCP réussit, mais la lecture échoue. | Un succès TCP prouve seulement que la connexion au port a pu s'établir. Vérifiez ensuite l'association MMS, l'IED et son point d'accès, puis la lecture de la référence ciblée. |
| L'association est établie, mais le modèle n'est pas validé. | Comparez les domaines visibles, le fichier SCL utilisé, l'adresse du service et le point d'accès. Ne contournez pas les restrictions d'opération. |
| La lecture fonctionne, mais aucun rapport n'apparaît. | Vérifiez le résultat d'abonnement, les conditions de déclenchement et si la liste a été effacée. Un tableau vide ne suffit pas à conclure que l'IED n'a rien envoyé. |
| Une commande a été acceptée. | L'accusé de réception ne prouve pas que l'appareil de coupure a changé d'état. Confirmez par une relecture d'état, un rapport ou un autre retour indépendant prévu dans la procédure d'essai. |

Voir aussi le [journal de communication](logging.md#iec-61850-field-diagnostics) et la [liste de vérification sur site](iec61850-field-checklist.md), en anglais. Un essai sur simulateur ou en boucle locale ne remplace pas la recette sur l'IED, le relais de protection et le câblage réels.
