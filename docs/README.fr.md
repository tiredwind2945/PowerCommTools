# Documentation de PowerCommTools

[English](README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · **Français** · [Présentation du projet](../README.fr.md)

PowerCommTools réunit six outils de mise au point et de simulation. Ouvrez chacun depuis le lanceur par un double-clic ; recliquer sur un outil déjà ouvert ramène sa fenêtre au premier plan. Les outils de communication qui se connectent à un appareil ne sont pas tous passifs. Pour une première prise en main, utilisez les données d’exemple et un banc isolé, sans connexion à un procédé en service.

## Choisir un outil

| Besoin | Guide |
| --- | --- |
| Vérifier une interrogation générale et suivre ses trames IEC 60870-5-104 | [IEC 104 : client et station simulée](iec104.fr.md) |
| Parcourir un modèle, lire des valeurs MMS et vérifier les rapports | [Client IEC 61850](iec61850client.fr.md) · [Simulateur IED](iec61850server.fr.md) |
| Lire des registres Modbus et vérifier l’offset et l’ordre des octets | [Maîtres TCP/RTU et simulateur TCP](design/modbusguide.fr.md) |
| Vérifier la liaison série d’un appareil IEC 60870-5-103 et retrouver la trame liée à un SOE | [Diagnostic maître et simulateur IEC 103](design/iec103master.fr.md) |
| Examiner un fichier SCL ou SVG, ou comparer deux révisions SCL | [Comparaison SCL](sclcomparison.fr.md) |
| Séparer les problèmes de connectivité IP et d’accès à un port TCP | [Diagnostic réseau](networktools.fr.md) |

## Premiers essais

- **IEC 104 :** lancez la station convenablement isolée et connectez le client à son adresse de test. Utilisez la [table CSV fournie](examples/iec104points.csv) si nécessaire. Déclenchez l’interrogation générale et distinguez la terminaison de la couverture effective des points attendus. Une connexion TCP réussie ne valide ni l’interrogation ni les données reçues.
- **IEC 61850 :** chargez le [modèle SCL de démonstration](examples/demostation.scd) côté simulateur et côté client. Sur le banc, sélectionnez l’IED et l’accès corrects, puis lisez une valeur MMS avec sa qualité et son horodatage, s’ils sont disponibles. Pour les rapports, vérifiez l’instance de bloc de contrôle exposée en ligne, et pas seulement la définition hors ligne. Un rapport observé sur le banc ne vaut pas validation d’un appareil de terrain.
- **Modbus :** lancez le simulateur sur `127.0.0.1:1502` avec l’unité `1`, sans autoriser l’écriture. La lecture de test préremplit le maître TCP ; elle ne connecte ni n’envoie automatiquement. Après connexion, lisez deux registres à l’offset `0` (fonction `03`, `Float32 ABCD`) et vérifiez **230,5 V** dans le modèle par défaut. Le simulateur TCP ne remplace pas un esclave RTU sur le banc série.
- **IEC 103 :** utilisez deux ports série de test reliés et distincts. Démarrez le simulateur, connectez le maître, puis lancez l’interrogation générale pour vérifier la signalisation. Les mesures viennent de la classe 2 et un changement de position simulé peut alimenter la vue SOE. La liaison est interrogée activement : ne branchez pas le maître pour « simplement écouter » un bus en service.
- **Explorateur de fichiers :** ouvrez le [modèle SCL](examples/demostation.scd) ou le [schéma SVG](examples/demobay.svg). Pour comparer des versions SCL, ouvrez une ancienne version et une nouvelle version, puis examinez les différences de références, de jeux de données et de blocs de rapports. L’ordre des membres d’un jeu de données peut compter. La comparaison est locale, en lecture seule, et ne teste pas un IED connecté.
- **Diagnostic réseau :** saisissez une cible autorisée et lancez séparément Ping et le test TCP du port voulu. Un échec Ping ne suffit pas à conclure que TCP est bloqué. Distinguez la route prévue de l’adresse source effectivement observée lors d’une connexion TCP. La vue des voisins consulte le cache local, sans balayage ; l’absence d’entrée ne signifie pas que la cible est hors ligne. Vérifiez le contenu des éléments exportés avant tout partage.

## Références

- [Compiler et empaqueter](build.fr.md)
- [Checklist de réception IEC 104 (anglais)](iec104-field-checklist.md) · [Checklist de réception IEC 61850 (anglais)](iec61850-field-checklist.md)
- [Paramètres persistants (anglais)](settings.md) · [Journalisation (anglais)](logging.md) · [Traduction de l’interface (anglais)](internationalization.md)
- [Fichiers de démonstration](examples/)
