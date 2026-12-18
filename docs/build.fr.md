# Compilation et création des paquets

[English](build.md) · [简体中文](build.zh-CN.md) · **Français** · [日本語](build.ja.md) · [한국어](build.ko.md)

Ce guide explique comment compiler l’espace de travail et ses six outils, les réunir dans un seul exécutable de distribution Windows, et compiler le projet sous Linux. Les options avancées, les tests et la CI sont décrits dans le [guide de référence en anglais](build.md).

## Prérequis

- **Windows :** Visual Studio 2022 avec les outils C++ MSVC x64, CMake 3.22 ou ultérieur, Qt 6.10 ou ultérieur, et Qt LinguistTools (`lupdate` et `lrelease`). Kit Qt recommandé : 6.10.3 `msvc2022_64`. Pour créer l’exécutable de distribution, installez aussi 7-Zip.
- **Linux :** CMake 3.22 ou ultérieur, Ninja, Qt 6.10 ou ultérieur et Qt LinguistTools. Avec le greffon xcb de Qt, installez les dépendances de votre distribution ; sous Ubuntu, par exemple, `libxcb1-dev` et, si `libxcb-cursor.so.0` manque, `libxcb-cursor0`.
- **Commun :** par défaut, les sources de PowerCommFramework sont recherchées dans le dépôt voisin `../powercommframework`. Pour un autre emplacement, définissez `POWERCOMM_FRAMEWORK_SOURCE_DIR`. À défaut de sources, CMake peut utiliser les composants Qt 6 installés de `PowerCommCore` et `PowerCommFoundation` (composant Logging). Pour IEC 103, utilisez une version de Framework incluant le maître de diagnostic (changement `91c97ff` ou version ultérieure le contenant). Le serveur IEC 61850 utilise libiec61850. Le convertisseur DWG `dwg2dxf` est compilé à partir des sources GNU LibreDWG 0.13.4 incluses dans le dépôt.

## Compiler les sept exécutables sous Windows

Depuis la racine du dépôt, lancez l’une de ces commandes dans l’invite de commandes :

```bat
install\bin\build.bat
install\bin\build.bat Debug
install\bin\build.bat Release clean
install\bin\build.bat -qt C:\Qt\6.10.3\msvc2022_64 -jobs 8
```

Sans argument, le script compile en mode Release. Il utilise `.build\windows-local-release` ou `.build\windows-local-debug` et installe les exécutables dans `install\bin` par défaut. `clean` reconstruit le répertoire du script pour la configuration demandée ; `-install-dir` permet de choisir un autre emplacement d’installation.

| Cible CMake | Exécutable Windows | Composant |
| --- | --- | --- |
| `powercommtools` | `PowerCommTools.exe` | Espace de travail |
| `powercomm104` | `PowerComm104.exe` | IEC 104 |
| `powercomm61850` | `PowerComm61850.exe` | IEC 61850 |
| `powercommmodbus` | `PowerCommModbus.exe` | Modbus |
| `powercomm103` | `PowerComm103.exe` | IEC 103 |
| `powercommfiles` | `PowerCommFiles.exe` | Explorateur de fichiers |
| `powercommnetwork` | `PowerCommNetwork.exe` | Diagnostic réseau |

Lancez `PowerCommTools.exe` depuis le répertoire qui contient aussi les six outils. Les DLL Qt doivent rester à côté des exécutables ; les modules QML et les greffons sont placés dans les dossiers `qml` et `plugins` de l’installation. `qt.conf` configure les chemins de ressources Qt, pas la recherche des DLL par Windows. Le préréglage CMake Windows général ne compile explicitement que l’espace de travail, IEC 104, IEC 61850 et Modbus. Utilisez le script ci-dessus pour installer les sept exécutables.

## Créer un exécutable de distribution Windows

Depuis la racine du dépôt :

```bat
install\bin\packagewindows.bat
install\bin\packagewindowsrelease.bat
install\bin\packagewindows.bat -CompareCompression
```

| Commande | Compression 7-Zip | Résultat |
| --- | --- | --- |
| `packagewindows.bat` | Niveau 5 | Exécutable pour les compilations courantes |
| `packagewindowsrelease.bat` | Niveau 9 | Exécutable pour la distribution, équivalent à `packagewindows.bat -CompressionLevel 9` |
| `packagewindows.bat -CompareCompression` | Niveaux 5 et 9 | Compare deux exécutables temporaires vérifiés, sans créer ni remplacer le fichier de distribution |

Les deux premières commandes produisent le même nom : `install\bin\PowerCommTools_<version>_standalone.exe`. Pour comparer deux paquets finaux, renommez le premier avant de générer le second. Le script vérifie que l’espace de travail, les six outils et le convertisseur DWG sont présents ; il échoue si l’un d’eux manque. Le fichier est autonome pour la distribution : au démarrage, il extrait les exécutables et Qt dans un dossier temporaire. Le script de distribution n’effectue aucun téléversement.

Le mode de comparaison écrit deux rapports dans `install\bin` :

- `PowerCommTools_<version>_compression-comparison.txt` : taille exacte de chaque EXE en octets, durée de compression seule, pourcentage de réduction.
- `PowerCommTools_<version>_payload-size.csv` : chemins relatifs et tailles avant compression, de la plus grande à la plus petite.

Pour ne distribuer que l’application IEC 104 ou IEC 61850, utilisez respectivement `install\bin\package104windows.bat` ou `install\bin\package61850windows.bat`.

## Compiler et installer sous Linux

Depuis la racine du dépôt :

```bash
sh install/bin/build.sh
# Si Qt n’est pas installé à l’emplacement habituel :
CMAKE_PREFIX_PATH="$HOME/Qt/6.10.3/gcc_64" BUILD_JOBS=8 sh install/bin/build.sh
```

Le script utilise `.build/linux-local-release` et installe les exécutables activés dans `install/bin`. Il cherche automatiquement Qt dans `~/Qt/6.10*/gcc_64`. La valeur par défaut de `BUILD_JOBS` est 4. Pour compiler avec le préréglage de débogage :

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
cmake --install .build/linux-debug
```

Après l’installation, vérifiez que l’espace de travail et les outils nécessaires s’ouvrent effectivement. Une compilation réussie ne démontre ni le bon fonctionnement sur un poste Windows, ni la compatibilité avec un équipement de terrain. Voir aussi le [guide de référence](build.md) et la [gestion des langues de l’interface](internationalization.md).
