# Guide de PowerComm103

[English](iec103master.md) · [简体中文](iec103master.zh-CN.md) · [日本語](iec103master.ja.md) · [한국어](iec103master.ko.md) · **Français** <!-- web-only -->

PowerComm103 comporte deux fenêtres indépendantes. Le **diagnostic maître** interroge activement un appareil IEC 60870-5-103 via un port série. Le **simulateur d’appareil** répond à ces interrogations sur un banc isolé. Le maître n’effectue ni télécommande, ni mise à l’heure, ni écriture de paramètres. Ce n’est toutefois **pas un outil d’écoute passive** : la connexion envoie une demande d’initialisation de la liaison, puis l’interrogation cyclique démarre automatiquement dès que la liaison est prête. Commencez sur un banc isolé, jamais sur un bus en service. Les libellés en anglais entre parenthèses correspondent aux captures existantes.

## Prise en main

[Sélecteur de mode, interface anglaise](../images/iec103/en/modes.png)

### Préparer les deux extrémités

Utilisez une paire de ports série virtuels reliés et reconnus par le système, ou un banc série physique isolé. On appelle **A** le port du simulateur et **B** celui du maître. Les rôles doivent utiliser deux ports distincts. N’utilisez aucun port raccordé à un équipement en service. S’il manque un port dans la liste, vérifiez qu’il est reconnu par le système, puis actualisez la liste (**Refresh**).

### Démarrer les deux rôles et vérifier les points

1. Ouvrez **PowerComm103** depuis le lanceur, puis **Station Simulator → Open Station Simulator**. Sur le port A, configurez par exemple **9600 bauds**, **`8-N-1`**, **adresse de liaison `1`** et **adresse commune `1`**. Utilisez les mêmes paramètres à l’autre extrémité. Ces valeurs sont des exemples de banc, pas des recommandations pour le terrain.
2. Démarrez le simulateur. L’attente du maître est normale : le port est ouvert, mais la liaison n’a pas été initialisée. Le simulateur n’émet pas de trames sans sollicitation.
3. Cliquez sur **Select Mode** dans la barre de titre, puis sur **Master Diagnostics → Open Master Diagnostics**. Le simulateur reste ouvert. Dans la fenêtre maître, sélectionnez le port B, vérifiez que les quatre paramètres concordent et ouvrez le port.
4. Dès que la liaison est prête, lancez une interrogation générale (GI). Le diagnostic de communication doit indiquer la réception de l’ASDU de fin. Dans **Indications**, comparez `FUN 160 / INF 16` à la position du disjoncteur (**Breaker position**). Dans **Measurements**, comparez la première valeur de `FUN 160 / INF 32` au courant normalisé (**Current (normalized)**). **La mesure provient des interrogations de classe 2 et ne nécessite pas une nouvelle GI.**
5. Changez réellement la position simulée avec **Set closed** ou **Set open**. La vue **SOE** du maître doit montrer un nouvel événement pour `160 / 16`, avec son horodatage d’appareil. Ouvrez le détail pour retrouver la trame. En fin d’essai, déconnectez le maître avant d’arrêter le simulateur.

Le sélecteur de mode ne ferme pas la fenêtre en cours. Rouvrir un mode actif remet sa fenêtre au premier plan sans ouvrir une nouvelle connexion. La fermeture d’une extrémité n’agit pas sur l’autre. Le bouton de documentation du sélecteur et des deux fenêtres ouvre ce guide.

## Simulateur d’appareil

[Simulateur, interface anglaise](../images/iec103/en/station.png)

Sélectionnez explicitement le port et vérifiez les réglages avant de démarrer. Le simulateur ne répond qu’aux demandes correspondantes du maître. Une initialisation réussie confirme que la liaison a été établie pendant la session du simulateur, pas que le maître est toujours connecté.

| Vérification | Action sur le simulateur | Preuve côté maître |
| --- | --- | --- |
| Position initiale du disjoncteur | Choisissez l’ouverture ou la fermeture avant de démarrer, sans générer d’événement. | Lancez une GI et vérifiez `160 / 16` dans les signalisations. |
| Changement horodaté | Après le démarrage, changez réellement la position. Le nombre d’événements SOE en attente augmente. | Après interrogation de classe 1, vérifiez l’événement et son horodatage d’appareil dans **SOE**. |
| Mise à jour d’une mesure | Modifiez le courant normalisé (**Edit value**) de `0.5` à `0.25`. | Après interrogation de classe 2, la première valeur brute de `160 / 32` passe de `0.5` à `0.25`. |

Le simulateur ne contient que ces deux points. La plage normalisée va de `-1` à `0.999755859375`, par pas de `1/4096`. La file contient au plus 64 événements SOE ; lorsqu’elle est pleine, aucun nouveau changement de position n’est accepté au lieu d’écraser les événements non relevés. L’arrêt libère le port et vide la file, sans effet sur un équipement réel. Le simulateur ne gère ni plusieurs appareils, ni télécommandes, ni trames arbitraires, ni enregistrements de perturbographie, ni injection de défauts.

## Dépannage

[Diagnostic de communication, interface chinoise](../images/iec103/diagnostics.png)

Dans le diagnostic maître, ouvrez le diagnostic de communication et repérez la première étape incomplète : **ouverture du port → initialisation de la liaison → interrogation cyclique → GI**. L’ouverture du diagnostic ne connecte pas le port, ne lance aucune GI et ne change pas le cycle d’interrogation.

| Symptôme | Vérification |
| --- | --- |
| Port absent ou impossible à ouvrir | Vérifiez que le système détecte le port, puis actualisez la liste. Vérifiez que A et B sont distincts, qu’aucun autre outil ne les occupe et consultez les dernières erreurs série locales. |
| Port ouvert, aucune réponse à l’initialisation | Dans le journal de communication, cherchez une réponse FT1.2 complète et comparez les réglages et les deux adresses. Le démarrage utilise **FC7** pour réinitialiser le bit de comptage de trames. Il ne bascule pas automatiquement vers FC0, qui pourrait effacer des événements en attente. Si le statut de liaison répond, mais pas FC7, consultez le manuel de l’appareil. Un délai dépassé ne suffit à prouver ni une incompatibilité, ni une mauvaise adresse, ni un défaut de ligne. |
| Adresse reçue différente | Distinguez l’adresse de liaison de l’adresse commune ASDU et comparez les valeurs reçues et configurées à la documentation. L’absence de réponse ne démontre pas une erreur d’adresse. |
| Réponse cyclique mais aucun point visible | Une réponse « aucune donnée » peut être valide au niveau liaison. Examinez la trame FT1.2 dans le journal. L’outil conserve les types applicatifs inconnus sous forme brute, sans inventer de points. Avec le simulateur, utilisez la GI pour la signalisation, la classe 2 pour la mesure et un changement effectif en cours de fonctionnement pour les SOE. |
| GI expirée alors que l’interrogation cyclique répond | Vérifiez que l’ASDU de fin correspond à l’adresse de l’appareil et au numéro de scrutation. Un acquittement de liaison ne prouve pas la fin de la GI. |
| Erreurs de contrôle ou octets reçus par fragments | Inspectez **Serial Bytes** dans le journal des trames et vérifiez les paramètres série et le câblage de banc. Des fragments ou plusieurs trames dans un même bloc ne constituent pas en soi une erreur ; le compteur relève les trames candidates complètes rejetées. |

L’heure de la dernière réponse valide est **locale**. Un message non accepté ou dont l’adresse commune ne correspond pas ne la rafraîchit pas. Les compteurs correspondent à la tentative en cours ou à la dernière tentative ; ils survivent à la déconnexion et sont réinitialisés à la tentative suivante. Une expiration ultérieure n’efface pas un écart d’adresse déjà observé. La déconnexion arrête le cycle ; le maître ne se reconnecte pas automatiquement.

Le maître décode les états horodatés de base TI 1/2 et les mesures TI 3/9. Les autres types restent consultables sous forme de trames brutes. Diffusion générale, commandes, mise à l’heure, perturbographie et décodage propriétaire ne sont pas pris en charge. L’essai décrit a été vérifié sous Linux sur une paire série virtuelle isolée, pas sous Windows avec un adaptateur physique ni avec un relais de protection sur site. Suivez la documentation du matériel et les procédures d’autorisation et de réception avant un raccordement physique.

## Table de points CSV

Enregistrez l’exemple ci-dessous dans un fichier `.csv` **UTF-8**, avec ou sans BOM, et importez-le dans le maître. Le nom du fichier et le nombre de correspondances s’affichent une fois l’import réussi.

```csv
fun,inf,channel,name,scale,unit
160,16,,Breaker position,,
160,32,1,Current (test scaling),100,A
```

- Une signalisation correspond à **FUN + INF** : laissez le canal vide. Une mesure correspond à **FUN + INF + canal** : le canal va de **1 à 127**. FUN et INF sont des entiers décimaux de **0 à 255**.
- **FUN, INF et name** sont obligatoires. Le facteur vaut 1 s’il est vide. L’en-tête de l’édition chinoise est également accepté. Placez entre guillemets doubles les noms contenant une virgule.
- Le facteur 100 est un exemple : `0.25` devient `25 A` à l’écran, sans changement des données brutes, adresses ou réglages. Il ne s’agit pas d’un courant mesuré ni du rapport de conversion d’un appareil. Les points sans correspondance restent visibles par adresse.

Limites : **1 Mio et 5 000 correspondances** par fichier. En cas de rejet, vérifiez l’encodage, les virgules, le nombre de champs, les noms, les facteurs et les doublons. La dernière table valide reste en place. En cas d’absence de libellé, vérifiez d’abord FUN et INF, puis qu’une mesure n’a pas le canal 0 et qu’une signalisation n’a pas de canal renseigné. Un changement de port ou d’adresse d’appareil décharge la table ; il est aussi possible de la décharger sans changer la connexion. Elle n’est pas conservée au redémarrage.

## Trames et événements SOE

[Événement reçu sur port virtuel et trame associée, interface chinoise](../images/iec103/evidence.png)

1. Dans **SOE**, cherchez le point et l’**heure de réception**. Parmi les **2 000** derniers événements reçus, le plus récent figure en tête. L’horodatage d’appareil est l’heure émise par l’appareil, sans date déduite ; s’il manque ou est invalide, « — » s’affiche. La GI actualise l’état sans créer d’événement.
2. Ouvrez le détail de l’événement. Le journal retrouve la trame de réception exacte par session et identifiant de trame, pas par proximité horaire. Le détail contient le résumé et la trame brute. Vérifiez si l’affichage est en pause si cette preuve n’est pas disponible. Une trame sortie du tampon ne peut pas être récupérée depuis l’événement ; ne la remplacez pas par une trame voisine.
3. Pour conserver une preuve, filtrez puis exportez le journal. Seuls les résultats du filtre courant sont exportés : assurez-vous que les lignes utiles sont encore présentes. Vérifiez les adresses, libellés et autres informations de site avant partage.

Dépliez le journal au besoin et sélectionnez la vue protocolaire :

- **FT1.2** : trames complètes validées en longueur et somme de contrôle, avec contrôle, adresse de liaison et champs ASDU reconnus. Une validation de liaison n’établit pas la validité des données applicatives, ni l’acquittement d’une commande ou demande. L’octet d’acquittement `E5` ne contient pas d’adresse.
- **Serial Bytes** : blocs d’octets reçus sans modification. Un bloc peut contenir une trame partielle, plusieurs trames ou une trame invalide ; ce n’est pas une trame décodée.
