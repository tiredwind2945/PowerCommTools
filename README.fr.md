# PowerCommTools

[English](README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · **Français**

Une suite bureautique pour la mise en service et le dépannage des postes électriques. Un lanceur réunit quatre outils de protocole, un explorateur de fichiers techniques et un outil de diagnostic réseau. Chaque outil s'ouvre dans un processus et une fenêtre distincts. IEC 104 et IEC 61850 peuvent donc rester ouverts côte à côte.

[Six outils](#six-outils) · [Démonstration](#démonstration) · [Démarrage rapide](#démarrage-rapide) · [Wiki en français](https://github.com/tiredwind2945/PowerCommTools/wiki/Home-fr)

## Six outils

| Outil | Fonctions principales |
| --- | --- |
| [**PowerComm104**](docs/iec104.fr.md) | **Client et simulateur de serveur IEC 60870-5-104.** Lancer une interrogation générale, comparer les télésignalisations et les télémesures à une liste de points, et examiner les APDU brutes, les événements de session et les instantanés hors ligne. |
| [**PowerComm61850**](docs/iec61850client.fr.md) | **Client MMS et simulateur de serveur IEC 61850.** Charger un fichier SCL, explorer un IED, lire les valeurs MMS et leurs attributs de qualité, puis vérifier les abonnements aux rapports. Démarrer un simulateur à partir d'un modèle SCL. |
| [**PowerCommModbus**](docs/design/modbusguide.fr.md) | **Maître Modbus TCP, maître RTU et simulateur TCP local.** Lire les registres, vérifier les décalages d'adresse, interpréter l'ordre des octets et des mots ainsi que le facteur d'échelle, et examiner les échanges TX/RX. Vérifier la lecture de valeurs connues avec le compteur simulé intégré, en boucle locale. |
| [**PowerComm103**](docs/design/iec103master.fr.md) | **Maître série IEC 60870-5-103 et simulateur de relais de protection.** Vérifier la liaison, le scrutage, l'interrogation générale et la séquence d'événements horodatés (SOE). Associer des noms de points par CSV et remonter d'un événement à sa trame FT1.2. |
| [**Explorateur de fichiers**](docs/sclcomparison.fr.md) | **Modèles, schémas et enregistrements techniques.** Parcourir les fichiers SCL/CCD, RCD, CIM/E et les listes de points, comparer des versions SCL et examiner les schémas SVG/DWG et les formes d'onde COMTRADE dans des onglets. |
| [**Diagnostic réseau**](docs/networktools.fr.md) | **Connectivité et informations réseau locales.** Tester Ping et TCP séparément, sélectionner une adresse source, consulter les interfaces, les routes IPv4 et la table ARP, et exporter les résultats du diagnostic. |

## Démonstration

L'enregistrement montre, sous Linux, le lanceur et les six outils : IEC 104, IEC 61850, Modbus, IEC 103, l'explorateur de fichiers et le diagnostic réseau. La démonstration utilise **l'interface anglaise**, des fichiers d'exemple et un environnement d'essai local isolé, sans appareil de terrain connecté. Certains messages bruts du journal de protocole restent dans leur langue d'origine.

![Lanceur PowerCommTools et ses six outils avec l'interface anglaise](docs/images/demos/workbench-tour-en.gif)

## Démarrage rapide

1. Lancez **PowerCommTools** depuis la suite complète. Double-cliquez sur un outil pour l'ouvrir. S'il est déjà ouvert, le double-clic ramène sa fenêtre au premier plan.
2. Sélectionnez le client, le maître ou le simulateur selon le travail à effectuer. Commencez avec des [fichiers d'exemple](docs/examples/) ou un simulateur local avant de vous connecter à un appareil de terrain.
3. Sous Windows, exécutez `install/bin/packagewindows.bat` pour créer un paquet courant ou `install/bin/packagewindowsrelease.bat` pour obtenir un paquet de distribution plus compact. Tous deux incluent les six outils. Consultez le [guide de compilation](docs/build.fr.md) pour les prérequis.

**Versions autonomes IEC 104 et IEC 61850 :** [Google Drive](https://drive.google.com/drive/folders/1HBaI4j30sVQY9RtrorIPzJyxIm3qhZdO?usp=sharing). Ces téléchargements ne contiennent pas la suite complète.

## Documentation

[Guide d'utilisation](docs/wiki/Home-fr.md) · [Architecture (en chinois)](ARCHITECTURE.md) · [Compilation et empaquetage](docs/build.fr.md) · [Journaux de communication (en anglais)](docs/logging.md) · [Index de la documentation](docs/README.fr.md)

Questions et suggestions : `wangjun7665@gmail.com`

## Langue de l’interface

Le bouton de langue, à côté du thème, s’applique au lanceur et à ses six outils, même s’ils sont déjà ouverts. Le français, le japonais et le coréen sont en préversion ; certaines consignes restent en anglais. Les journaux déjà enregistrés ne sont pas retraduits.
