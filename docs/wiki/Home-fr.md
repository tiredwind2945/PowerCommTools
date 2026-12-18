# Guide d'utilisation de PowerCommTools

[English](Home.md) · [简体中文](Home-zh-CN.md) · [日本語](Home-ja.md) · [한국어](Home-ko.md) · **Français** · [Accueil du projet](../../README.fr.md)

Choisissez l'outil adapté au travail à effectuer. Vérifiez le résultat attendu avec des exemples ou un simulateur local avant de passer à un environnement de test autorisé.

![Lanceur et six outils enregistrés avec l'interface anglaise](../images/demos/workbench-tour-en.gif)

## Répertoire des outils

| Outil | Fonctions principales |
| --- | --- |
| [**PowerComm104**](../../docs/iec104.fr.md) | **Client et simulateur de serveur IEC 60870-5-104.** Lancer une interrogation générale, comparer les télésignalisations et les télémesures à une liste de points, et examiner les APDU brutes, les événements de session et les instantanés hors ligne. |
| [**PowerComm61850**](../../docs/iec61850client.fr.md) | **Client MMS et simulateur de serveur IEC 61850.** Charger un fichier SCL, explorer un IED, lire les valeurs MMS et leurs attributs de qualité, puis vérifier les abonnements aux rapports. Démarrer un simulateur à partir d'un modèle SCL. |
| [**PowerCommModbus**](../../docs/design/modbusguide.fr.md) | **Maître Modbus TCP, maître RTU et simulateur TCP local.** Lire les registres, vérifier les décalages d'adresse, interpréter l'ordre des octets et des mots ainsi que le facteur d'échelle, et examiner les échanges TX/RX. Vérifier la lecture de valeurs connues avec le compteur simulé intégré, en boucle locale. |
| [**PowerComm103**](../../docs/design/iec103master.fr.md) | **Maître série IEC 60870-5-103 et simulateur de relais de protection.** Vérifier la liaison, le scrutage, l'interrogation générale et la séquence d'événements horodatés (SOE). Associer des noms de points par CSV et remonter d'un événement à sa trame FT1.2. |
| [**Explorateur de fichiers**](../../docs/sclcomparison.fr.md) | **Modèles, schémas et enregistrements techniques.** Parcourir les fichiers SCL/CCD, RCD, CIM/E et les listes de points, comparer des versions SCL et examiner les schémas SVG/DWG et les formes d'onde COMTRADE dans des onglets. |
| [**Diagnostic réseau**](../../docs/networktools.fr.md) | **Connectivité et informations réseau locales.** Tester Ping et TCP séparément, sélectionner une adresse source, consulter les interfaces, les routes IPv4 et la table ARP, et exporter les résultats du diagnostic. |

## Premiers essais par tâche

### Vérifier une liste de points et une interrogation générale IEC 104

Ouvrez le client ou le simulateur IEC 104. Dans un environnement isolé, ouvrez la [liste de points d'exemple](../examples/iec104points.csv), vérifiez les adresses et la fin de l'interrogation, puis comparez les valeurs, les attributs de qualité et les trames consignées. Enregistrez un instantané des communications ou un dossier de diagnostic pour le transmettre à une autre personne.

[Liste de vérification terrain (en anglais)](../iec104-field-checklist.md) · [Journaux de communication (en anglais)](../logging.md)

### Vérifier les données et les rapports IEC 61850

Chargez le [modèle SCL d'exemple](../examples/demostation.scd). Depuis le client MMS, vérifiez les références d'objet et les valeurs, puis examinez les blocs de commande de rapports (RCB), l'état des abonnements et les entrées de rapport. Le simulateur de serveur peut charger un modèle SCL. Une connexion MMS établie ne prouve pas qu'un abonnement à un rapport est actif.

[Client](../iec61850client.fr.md) · [Simulateur de serveur](../iec61850server.fr.md) · [Liste de vérification terrain (en anglais)](../iec61850-field-checklist.md)

### Vérifier des valeurs Modbus en boucle locale

Démarrez le compteur simulé TCP intégré et lancez une lecture d'essai depuis le maître. Comparez la numérotation du manuel avec le décalage réellement envoyé, puis vérifiez le nombre de registres, le type de valeur et l'ordre des octets et des mots. Le simulateur TCP n'écoute qu'en boucle locale et ne joue pas le rôle d'esclave RTU.

[Guide Modbus](../design/modbusguide.fr.md)

### Isoler un problème IEC 103 de liaison, de scrutage ou d'interrogation

Utilisez le maître et le relais simulé avec une paire de ports série virtuels isolée ou un banc d'essai. Vérifiez séparément l'ouverture du port, l'initialisation de la liaison, le scrutage et la fin de l'interrogation générale. Remontez d'un événement horodaté à sa trame et utilisez la correspondance CSV pour nommer les points. Le maître transmet des requêtes : ce n'est pas un moniteur passif. Il ne prend pas en charge la télécommande, la mise à l'heure ni l'écriture de paramètres.

[Banc d'essai et diagnostic IEC 103](../design/iec103master.fr.md)

### Examiner des fichiers techniques ou diagnostiquer la connectivité

Ouvrez un modèle, une seconde version SCL, un [schéma unifilaire SVG](../examples/demobay.svg) ou une forme d'onde COMTRADE dans des onglets distincts de l'explorateur. Dans le diagnostic réseau, sélectionnez l'adresse source voulue et relevez séparément les résultats Ping, TCP et de la recherche de route. Une connexion TCP établie ne prouve pas que la négociation du protocole applicatif a abouti.

[Comparaison SCL](../sclcomparison.fr.md) · [Diagnostic réseau](../networktools.fr.md)

## Compilation, empaquetage et périmètre de vérification

La suite utilise Qt 6.10, Qt Quick/QML, C++17, CMake et PowerCommFramework. Les deux scripts d'empaquetage Windows de la suite exigent les six outils. Une compilation personnalisée depuis les sources peut choisir les composants. Les démonstrations Linux, sessions en boucle locale et tests sur ports série virtuels ne constituent pas une validation des appareils de terrain ni des adaptateurs physiques.

[Architecture (en chinois)](../../ARCHITECTURE.md) · [Compilation et empaquetage](../build.fr.md) · [Index de la documentation](../README.fr.md)
