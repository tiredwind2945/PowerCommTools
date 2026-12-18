# PowerCommTools ビルドガイド

[English](build.md) · [简体中文](build.zh-CN.md) · **日本語** · [한국어](build.ko.md) · [Français](build.fr.md)

このガイドでは Windows・Linux のローカルビルド、Windows パッケージ作成、確認用テストを扱います。CI、個別アプリケーションの配布、依存コンポーネントを個別に指定する場合は、[詳細ビルドガイド（英語）](build.md)を参照してください。

## 前提条件

| 項目 | 必要なもの |
| --- | --- |
| 共通 | CMake 3.22 以降、Qt 6.10 以降の Qt Quick/QML と LinguistTools（`lupdate`、`lrelease`）、C++17 に対応するコンパイラー、PowerCommFramework |
| Windows | Visual Studio 2022 C++ ツール（MSVC x64）。ローカル開発には Qt 6.10.3 の `msvc2022_64` を推奨。パッケージ作成には 7-Zip が必要です。 |
| Linux | Ninja。Qt が xcb を使う場合は開発用 libxcb（Ubuntu では `libxcb1-dev`）と xcb プラグインの実行時依存関係が必要です。`libxcb-cursor.so.0` が不足する場合は Ubuntu の `libxcb-cursor0` を確認してください。 |

標準の構成は同階層の `../powercommframework` を使います。フルスイートの IEC 103 マスターには、PowerCommFramework の `91c97ff` またはその修正を含む版が必要です。別の場所から利用する場合は `-DPOWERCOMM_FRAMEWORK_SOURCE_DIR=<PowerCommFramework source directory>` を指定できます。ソースツリーを使用しない場合は、インストール済みの PowerCommCore と PowerCommFoundation の Logging コンポーネントを使用します。マシン固有の Qt パスは `CMAKE_PREFIX_PATH` またはユーザープリセットで設定し、共有プリセットにはコミットしないでください。

## Windows

リポジトリ直下のコマンドプロンプトで実行します。

```bat
install\bin\build.bat
install\bin\build.bat Debug
install\bin\build.bat Release clean
install\bin\build.bat -qt C:\Qt\6.10.3\msvc2022_64 -jobs 8
install\bin\build.bat -install-dir install\alternate
```

`build.bat` は MSVC x64 の環境を用意し、既定の Release 構成でワークベンチと 6 つのツールをビルドして `install\bin` に配置します。ログは `.build/build-win.log`、ビルド中間ファイルは `.build\windows-local-<release|debug>` にあります。自動実行時は `POWERCOMMTOOLS_NO_PAUSE=1` を設定できます。ソースを変更しない増分ビルドでは実行ファイルの時刻が変わらない場合があります。作り直す場合はスクリプトの `Release clean` を選択してください。更新対象ファイルが他のプロセスによって使用中の場合はアプリを閉じるか、別のインストール先を指定します。

`install\bin` には実行ファイル、Qt DLL、`qt.conf` が配置されます。`qt.conf` の `Prefix = ..` に対応して `install\plugins` と `install\qml` に依存ファイルを置きます。`qt.conf` は Windows の DLL 検索先を変更しないため、Qt DLL は実行ファイルと同じディレクトリに必要です。DWG ビューアー用の `libexec\libredwg\dwg2dxf.exe` は同梱ソースからビルドされ、別プロセスで起動します。

手動で Debug プリセットを使用する例：

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
cmake --install .build/windows-msvc-debug --config Debug
```

一般ビルドプリセットが明示的にビルドする対象は、ワークベンチ、IEC 104、IEC 61850、Modbus です。フルスイートは `build.bat` を使用してください。個別ビルドの例は `cmake --build .build/windows-msvc-debug --config Debug --target powercomm104 --parallel 4` です。

### ビルドターゲット

| CMake ターゲット | Windows 実行ファイル | 用途 |
| --- | --- | --- |
| `powercommtools` | `PowerCommTools.exe` | ワークベンチ |
| `powercomm104` | `PowerComm104.exe` | IEC 104 |
| `powercomm61850` | `PowerComm61850.exe` | IEC 61850 |
| `powercommmodbus` | `PowerCommModbus.exe` | Modbus TCP／RTU |
| `powercomm103` | `PowerComm103.exe` | IEC 103 |
| `powercommfiles` | `PowerCommFiles.exe` | ファイルビューアー |
| `powercommnetwork` | `PowerCommNetwork.exe` | ネットワーク診断 |

`PowerComm104Test.exe` は別リポジトリへ移管されており、本リポジトリではビルドしません。

### Windows の配布用パッケージを作る

| スクリプト | 出力・用途 |
| --- | --- |
| `install\bin\packagewindows.bat` | フルスイートをビルドし、標準圧縮レベル 5 の `PowerCommTools_<version>_standalone.exe` を `install\bin` に作成します。 |
| `install\bin\packagewindowsrelease.bat` | 正式配布向けに圧縮レベル 9 で同名ファイルを作成します。通常版を残す場合は事前に別の場所にコピーしてください。自動アップロードは行いません。 |
| `install\bin\package104windows.bat`／`install\bin\package61850windows.bat` | 単体版をビルドし、対応する `<App>_<version>_standalone.exe` を `install\bin` に作成します。 |

フルスイートではワークベンチ、6 つの子ツール、DWG デコーダーのすべてを検証します。不足時はツールが欠けたまま配布するのではなく、パッケージ作成が失敗します。自己展開形式は**配布ファイルが 1 個**という意味です。実行時は Qt DLL、QML、プラグインなどを一時ディレクトリに展開して起動し、終了時に後処理します。Windows が結合ファイルから直接 DLL を読み込むわけではありません。

同じビルド・配置結果を使い、圧縮レベル 5 と 9 を比較する場合：

```powershell
.\install\bin\packagewindows.bat -CompareCompression
```

このモードは比較用の一時実行ファイルを 2 つ検証し、配布用 EXE を作成・上書きしません。次のファイルを `install\bin` に出力します。

- `PowerCommTools_<version>_compression-comparison.txt`：EXE の全体サイズ（バイト）、圧縮時間、削減率。ビルド、依存ファイル配置、検証に要した時間は含みません。
- `PowerCommTools_<version>_payload-size.csv`：相対パスと非圧縮ファイルサイズ（容量の降順）。

手動 Release 構成からのパッケージ作成や `packaging/package_standalone_windows.ps1` の `-App`／`-Build`／`-SfxModule` の指定は、[Release Packaging（英語）](build.md#release-packaging)を参照してください。

## Linux

リポジトリ直下で実行します。

```bash
sh install/bin/build.sh
```

ローカル Release の出力先は `.build/linux-local-release`、有効なツールのインストール先は `install/bin` です。並列数は既定で 4 のため、必要に応じて `BUILD_JOBS` で変更します。スクリプトは `~/Qt/6.10*/gcc_64` を検索します。別の Qt を使用する場合は `CMAKE_PREFIX_PATH` を設定します。プリセットでビルドする場合は次のとおりです。

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
cmake --install .build/linux-debug
```

個別の配布や CI については [GitLab CI（英語）](build.md#gitlab-ci)を参照してください。CI では指定の PowerCommFramework コミットからビルドし、取得した依存関係に基づく Linux 用自己展開パッケージを生成します。実行先が供給する glibc、グラフィックスドライバー、デスクトップサービスは別途必要です。別のディストリビューションとの互換性は配置先で確認してください。

## ローカル検証と検証範囲

アプリケーションのビルド成功だけでは、テストの実行や実機検証を意味しません。`POWERCOMMTOOLS_BUILD_TESTS=ON` でも、既定の通常ビルドはテスト実行ファイルを作成しません。独立したビルドディレクトリで明示的にテストターゲットをビルドしてください。次は Windows で IEC 104 関連のテストを実行する例です（`<Qt6.10-directory>` は実際の Qt パスに置き換えてください）。

```powershell
cmake -S . -B .build/architecturetestsqt610 -G "Visual Studio 17 2022" -A x64 -DPOWERCOMMTOOLS_BUILD_TESTS=ON -DCMAKE_PREFIX_PATH=<Qt6.10-directory>
cmake --build .build/architecturetestsqt610 --config Debug --target iec104servertest iec104clienttest applicationnavigationtest --parallel 4
ctest --test-dir .build/architecturetestsqt610 -C Debug -R "^(iec104servercontroller|iec104clientcontroller|applicationnavigation)$" --output-on-failure --no-tests=error
```

Linux の分離 X11 環境でワークベンチの再起動・個別ウィンドウ・終了確認をテストする場合は、Xvfb、XTest、xauth、xwininfo、xprop、Python 3 を用意し、[Suite Launcher（英語）](build.md#suite-launcher)の `workbenchlauncherlifecycle` を実行します。この検証は現場機器に接続しません。Windows のタスクバーグループ化、前面表示、配布パッケージの起動は、Windows 実環境で別途確認してください。

[詳細ビルドガイド（英語）](build.md) · [アーキテクチャ（中国語）](../ARCHITECTURE.md) · [ドキュメント索引（英語）](README.md)
