# Build Guide

[简体中文](build.zh-CN.md) · [日本語](build.ja.md) · [한국어](build.ko.md) · [Français](build.fr.md)

## Windows

Qt 6.10.3 with MSVC 2022 x64 is recommended for local development. Install Qt LinguistTools (`lupdate` and `lrelease`); both catalogs are embedded at build time. See [Interface Languages and Translation](internationalization.md) for catalog maintenance and standalone language tests.

### One-Click Build Script

`install\bin\build.bat`, the Windows equivalent of `install/bin/build.sh`, sets up the local Visual Studio 2022 MSVC x64 environment, builds the workbench and its six tools (IEC 104, IEC 61850, Modbus, IEC 103, File Browser, and Network Diagnostics), and installs all seven executables into `install\bin` by default. Incremental builds reconfigure older caches to enable IEC 103. The sibling PowerCommFramework checkout must contain IEC 103 diagnostic-master support (`91c97ff` or a later commit that includes it).

```bat
install\bin\build.bat                                  :: Release: automatically find Qt 6.10 or later
install\bin\build.bat Debug                            :: Debug build
install\bin\build.bat Release clean                    :: Clean this script’s build directory and rebuild
install\bin\build.bat -qt C:\Qt\6.10.3\msvc2022_64 -jobs 8
install\bin\build.bat -install-dir install\alternate  :: Install to a separate directory
```

When double-clicked, the console waits until the build completes, shows the result, and closes on a key press. Both success and failure output go to `.build/build-win.log`. For automation, set `POWERCOMMTOOLS_NO_PAUSE=1`; the script still exits with the build result. Incremental builds reuse existing executables when the source does not change, including their modification timestamps. To rebuild everything, use `Release clean`.

Keep `build.bat` as ASCII text with CRLF line endings so CMD can parse it regardless of the console language. The script checks that the initialized MSVC environment contains `cl.exe`. Before configuration, it checks both `CMakeCache.txt` and the generated C/C++ compiler descriptions in `CMakeFiles/<version>/CMakeCCompiler.cmake` and `CMakeCXXCompiler.cmake`. Visual Studio can retain a compiler path only in those descriptions, including a C compiler loaded later by Core. If a recorded compiler is no longer available, the script backs up the existing cache to `CMakeCache.beforecompilerreset.txt`, removes the cache and its `CMakeFiles` configuration metadata, and configures again with the installed toolchain. Valid configuration is retained. After a reset, any custom options previously set only in the cache must be reapplied; the script's Qt, installation, and suite options are passed again automatically.

The script builds in `.build\windows-local-<release|debug>`, independently of the preset's `.build\windows-msvc-<config>`. The total `-jobs` setting allocates parallelism across MSBuild projects and each project's MSVC tasks. Installation deploys the Qt runtime, QML modules, and `libexec\libredwg\dwg2dxf.exe` under `install`.

Windows deployment reuses unchanged libraries. If the log says a file requiring an update is in use, close the application using it and rerun the script. To install separately, pass `-install-dir <directory>`; its `bin` receives the new executables and runtime without updating the original installation.

#### Windows Installation Layout

- After a full `build.bat`, `install\bin` contains seven executables, `qt.conf`, the build scripts, and Qt runtime DLLs deployed by windeployqt.
- `qt.conf` points to the installation root with `Prefix = ..`. The plugins and QML modules are in `install\plugins` and `install\qml`.
- Deploy Qt DLLs next to the executable; `qt.conf` does not change the Windows loader's DLL search path. This layout supports double-click startup without changing `PATH`.

For a manual preset build:

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
cmake --install .build/windows-msvc-debug --config Debug
```

The general build preset explicitly builds only the workbench, IEC 104, IEC 61850, and Modbus. Use the script above for the complete suite. The workbench and tool targets are:

```text
powercommtools   -> PowerCommTools.exe
powercomm104     -> PowerComm104.exe
powercomm61850   -> PowerComm61850.exe
powercommmodbus  -> PowerCommModbus.exe
powercomm103     -> PowerComm103.exe
powercommfiles   -> PowerCommFiles.exe
powercommnetwork -> PowerCommNetwork.exe
```

> September 23, 2026: `powercomm104test` / `PowerComm104Test.exe` moved to a separate repository and is no longer built here.

When working on a specific application, build that target directly:

```powershell
cmake --build .build/windows-msvc-debug --config Debug --target powercomm104 --parallel 4
cmake --build .build/windows-msvc-debug --config Debug --target powercomm61850 --parallel 4
cmake --build .build/windows-msvc-debug --config Debug --target powercommmodbus --parallel 4
```

At configuration, use `POWERCOMMTOOLS_BUILD_SUITE`, `POWERCOMMTOOLS_BUILD_IEC104_APP`, `POWERCOMMTOOLS_BUILD_IEC61850_APP`, and `POWERCOMMTOOLS_BUILD_MODBUS_APP` to disable executables you do not need.

These applications share the QML modules `PowerComm.Controls`, `PowerComm.Services`, and `PowerComm.AppSupport`. The `powercomm104`, `powercomm61850`, and `powercommmodbus` targets add only their own protocol module. The full suite and both utilities reuse the `PowerCommTools` QML module. Building a standalone target explicitly does not pull in unrelated protocol modules or the full-suite QML module.

### Release Packaging

Double-click `install/bin/packagewindows.bat` to build and package the full workbench. The script writes `PowerCommTools_<version>_standalone.exe` next to itself. The executable opens the workbench and can launch IEC 104, IEC 61850, Modbus, IEC 103, File Browser, and Network Diagnostics separately. Packaging enables IEC 103 and verifies that the archive contains the main application, all six tools, and the DWG decoder. If any is missing, packaging fails instead of producing a reduced bundle. Update the sibling PowerCommFramework checkout to a version that supports the IEC 103 diagnostic master, such as `91c97ff` or a version containing that commit.

Double-click `install/bin/package104windows.bat` or `install/bin/package61850windows.bat` to build, install, and package an individual application as `<App>_<version>_standalone.exe` in `install/bin`. The console closes when packaging finishes. The build machine needs CMake, Visual Studio 2022 C++ tools, Qt 6.10, 7-Zip, and either a sibling PowerCommFramework source tree or installed Framework components. The single-file package uses the application icon and extracts to a temporary directory on startup.

The build defaults to the available CPU count; use `-Jobs 8` to override it. The default 7-Zip compression level is 5, and the script verifies the resulting archive. Use `packagewindows.bat` for routine builds (level 5); use `install/bin/packagewindowsrelease.bat` for releases (level 9, equivalent to `packagewindows.bat -CompressionLevel 9`). Both write the same filename. Save a copy of the old package first if you need both. The release script only creates a local file; nothing is automatically uploaded.

Run from the repository root to compare levels 5 and 9 using identical build and deployment output:

```powershell
.\install\bin\packagewindows.bat -CompareCompression
```

This mode verifies two temporary executables without creating or replacing the release EXE. It writes these reports to `install/bin`:

- `PowerCommTools_<version>_compression-comparison.txt` records the full EXE sizes in bytes, compression times (not build, deployment, or verification), and the percentage saved.
- `PowerCommTools_<version>_payload-size.csv` lists relative paths and uncompressed file sizes in descending order.

When packaging builds from source, it checks `.build/windows-msvc-release` for stale compiler paths and uses the same cache recovery as `build.bat`. After a reset, supply any custom CMake options that were stored only in that cache again.

For manual Windows Release packaging:

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
cmake --install .build/windows-msvc-release --config Release
powershell -ExecutionPolicy Bypass -File packaging/package_windows.ps1
```

Use `-App` to select an application for single-file delivery (default: `PowerCommTools`):

```powershell
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1 -App PowerCommTools
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1 -App PowerComm104
```

The script collects Qt, QML, plugins, transitive DLLs, and the VC runtime for the selected application from `install/windows-msvc-release` and writes `dist/<App>_<version>_standalone.exe`. On startup it extracts its runtime into a temporary directory, starts the application, and cleans up on exit through the SFX. Windows cannot load Qt DLLs directly out of the combined PE file, so “single-file” describes delivery, not runtime layout. The repository includes the SFX module at `packaging/tools/7zSD.sfx`; see [its provenance and license](../packaging/tools/README.md). Override it with `-SfxModule <path>`. Add `-Build` to rebuild and install the Release configuration first.

Even with `POWERCOMMTOOLS_BUILD_TESTS=ON`, an ordinary default build does not create test programs. Build and run explicit test targets as described below.

### Qt, Framework, and LibreDWG Dependencies

The local Qt fallback is `C:/Qt/6.10.3/msvc2022_64`. On other machines, use `-DCMAKE_PREFIX_PATH=<Qt directory>` or a user-level CMake preset. Do not commit machine-specific absolute paths.

For PowerCommFramework development, the default source tree is the sibling `../powercommframework` directory, set explicitly by the base preset via `POWERCOMM_FRAMEWORK_SOURCE_DIR`. Protocol and data components are under its `core/` directory; process logging uses the Logging component from `foundation/`. For a different layout, override the root with `-DPOWERCOMM_FRAMEWORK_SOURCE_DIR=<PowerCommFramework source directory>`, or specify the components separately with `POWERCOMMCORE_SOURCE_DIR` and `POWERCOMM_FOUNDATION_SOURCE_DIR`.

When reconfiguring a build directory that cached the pre-migration default `../powercommcore`, CMake switches to the new Core directory. Explicit custom Core paths are not changed. Without a source tree, CMake consumes preinstalled packages via `find_package(PowerCommCore)` and `find_package(PowerCommFoundation COMPONENTS Logging)`. The enabled Core components all use Qt 6. The IEC 61850 server uses the libiec61850 backend.

DWG viewing uses GNU LibreDWG's `dwg2dxf`, pinned to 0.13.4. The full tagged source is in `3rdparty/libredwg`. The main project builds a private static LibreDWG subset with write support and JSON disabled, builds only the `dwg2dxf` executable from it, and installs it into `libexec/libredwg`. PowerCommTools launches it as a separate process and does not link directly against LibreDWG.

`packaging/package_windows.ps1` consumes `dwg2dxf.exe` from `cmake --install` and does not download a prebuilt runtime. Packaging includes an archive of the matching vendored source. `-LibreDwgRuntimeDir` remains available as an explicit runtime override. Dependency sources, licenses, and local changes are documented in [the LibreDWG README](../3rdparty/libredwg/README.md).

## Linux

Install Qt 6.10+, CMake 3.22+, and Ninja. If Qt uses xcb, install the libxcb development files (`libxcb1-dev` on Ubuntu). The window shell uses the distribution's X.Org libxcb (system-supplied version, MIT-licensed, no local changes). The Qt xcb plugin also needs its system runtime dependencies; on Ubuntu, install `libxcb-cursor0` if `libxcb-cursor.so.0` is missing. The script checks the installed xcb plugin for missing shared libraries.

From the repository root, run the local Release build and installation:

```bash
sh install/bin/build.sh
```

The build directory is `.build/linux-local-release`; enabled executables install to `install/bin`. The default is four parallel jobs; change this with `BUILD_JOBS`. The script finds Qt under `~/Qt/6.10*/gcc_64` automatically. For other layouts, set `CMAKE_PREFIX_PATH`.

To build and install with a preset instead:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
cmake --install .build/linux-debug
```

## GitLab CI

The repository's `.gitlab-ci.yml` defines automatic publishing after a push to `main`:

- `build_linux`: runs the Qt 6 Release build on a runner tagged `qt5-ubuntu20`, using PointMatchGuide's `local/qt-builder:6.10.3-pointmatchguide-ubuntu20.04` image. Before compiling, it checks the Qt plugins and QML modules to be packaged for missing dynamic dependencies. The [CI build script](../packaging/gitlablinuxbuild.sh) fetches PowerCommFramework in the job's temporary directory and checks out the full commit pinned in the script, not the latest branch tip. Ninja builds `powercomm104`, `powercomm61850`, and `powercommmodbus` and installs to a temporary prefix. The repository's `install/`, local build directories, and sibling Framework checkout are not cleaned. `packaging/packagerunlinux.sh` gathers each application's Qt, QML, and shared-library dependencies into `PowerComm104_<version>.run`, `PowerComm61850_<version>.run`, and `PowerCommModbus_<version>.run`. Xvfb checks that each package opens and closes its main window. Packages and `build-metadata.json` are retained as job artifacts under `package/<pipeline ID>/` for seven days. The Modbus package stays in the artifacts and is not uploaded automatically. Metadata records the product version and actual commits for both repositories. Traceable source does not imply bit-for-bit identical binaries.
- `publish_to_nextcloud`: uploads the two release packages to the existing `104测试工具` and `61850测试工具` subdirectories of `NEXTCLOUD_DAV_URL`.

The runner injects `NEXTCLOUD_PASSWORD` (upload password), `GITLAB_DEPENDENCY_USER`, and `GITLAB_DEPENDENCY_PASSWORD` (dependency clone credentials) through the `environment` section of `config.toml`. No duplicate project-level variables are needed under **Settings → CI/CD → Variables**. The authentication method and public WebDAV address follow PointMatchGuide's setup.

A `.run` is a self-extracting executable; grant execute permission with `chmod +x`. It extracts and starts from a temporary directory and cleans it up on exit. The package supplies Qt, QML, ICU, XCB/XKB, and other required non-system libraries; the target system supplies glibc, graphics drivers, and desktop services. Release packages are built on Ubuntu 20.04 in CI. Verify cross-distribution compatibility on the target machine.

`packaging/package_linux.sh` also supports local releases. It packages the installed Release executables from `install/` with Qt and PowerCommCore libraries found by `ldd`, plugins, and QML modules into a self-contained tar.gz. It adds launcher scripts that set `LD_LIBRARY_PATH`, `QT_PLUGIN_PATH`, and `QML2_IMPORT_PATH`. To check a local package explicitly:

```bash
bash packaging/package_linux.sh install/linux-release dist
```

## Output Directories

- `.build/<preset>`: build intermediates.
- `install/<preset>`: runnable installation.
- `install/bin`: local `build.sh` and installed executables.
- `dist/`: deployment directories and final archives.

## Standalone Test Verification

Use Qt 6.10 and MSVC 2022 in a separate build directory. Build only the specified tests and their dependencies:

```powershell
cmake -S . -B .build/architecturetestsqt610 -G "Visual Studio 17 2022" -A x64 -DPOWERCOMMTOOLS_BUILD_TESTS=ON -DCMAKE_PREFIX_PATH=<Qt6.10-directory>
cmake --build .build/architecturetestsqt610 --config Debug --target scdviewercontrollertest networkdiagnostichelperstest iec104clienttest communicationlogtest applicationnavigationtest --parallel 4
ctest --test-dir .build/architecturetestsqt610 -C Debug -R "^(scdviewercontroller|networkdiagnostichelpers|iec104clientcontroller|communicationlog|applicationnavigation)$" --output-on-failure
```

Independent application logging regression:

```powershell
cmake --build .build/architecturetestsqt610/tests/applicationlogging --config Debug --target applicationloggingtest --parallel 4
ctest --test-dir .build/architecturetestsqt610 -C Debug -R "^applicationlogging$" --output-on-failure --no-tests=error
```

`applicationnavigation` checks page composition and home navigation without creating the main window or starting the application. Tests and applications link the same static module libraries. See [Architecture](../ARCHITECTURE.md) for dependencies and QML registration boundaries. Test lists are in `tests/<module>/CMakeLists.txt`. Retained visual screenshots go to the applicable test target's build directory, never the source tree or process startup directory.

Independent IEC 104 server regression:

```powershell
cmake --build .build/architecturetestsqt610 --config Debug --target iec104servertest iec104clienttest applicationnavigationtest --parallel 4
ctest --test-dir .build/architecturetestsqt610 -C Debug -R "^(iec104servercontroller|iec104clientcontroller|applicationnavigation)$" --output-on-failure
```

Server tests under `tests/iec104server` use a separate CMake binary directory so hosts using the same QML URI do not overwrite each other's generated qmldir resources. For Core changes, verify the protocol and installed dependency consumption in a separate Core build. A successful application build does not replace those checks. Link robustness stress and endurance tests live in the `iec104robustnesstest` target and `iec104robustness` CTest case; see the test source for scale and environment variables.

## Standalone Shared Controls Tests

`tests/CMakeLists.txt` registers shared controls testing through its `controls` subdirectory. For shared QML controls only, configure separately without protocol or file parsing modules:

```powershell
cmake -S tests/controls -B .build/controlsqt610 -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=<Qt6.10-directory>
cmake --build .build/controlsqt610 --config Debug --target styledcontrolstest --parallel 4
ctest --test-dir .build/controlsqt610 -C Debug -R "^styledcontrols$" --output-on-failure
```

These tests cover input, read-only and disabled states, keyboard selection, scrollbar dragging, menu triggers, and dialog confirmation and cancellation. They produce control screenshots in the test directory without creating the main window or launching the main application.

### Suite Launcher

Start `PowerCommTools` from the same installation directory as its child executables. The complete Windows suite requires IEC 104, IEC 61850, Modbus, IEC 103, File Browser, and Network Diagnostics next to the launcher. An individual protocol package opens its standalone application directly. Use `PowerCommTools --classic` for the legacy navigation layout. The workbench does not close tools opened independently from other entry points.

In a build configured with `POWERCOMMTOOLS_BUILD_TESTS=ON`, verify the workbench in an isolated X11 session. Xvfb, XTest, xauth, xwininfo, xprop, and Python 3 are required:

```sh
cmake --build .build/workbench-check --target powercommtools --parallel 4
ctest --test-dir .build/workbench-check -R '^workbenchlauncherlifecycle$' --output-on-failure --no-tests=error
```

This test opens available tools in independent windows and checks repeat launches, individual closure, and suite exit confirmation. Isolated processes cover the unsaved-content exit veto; the test does not connect to field equipment. Verify Windows taskbar grouping and foreground activation separately on actual Windows.
