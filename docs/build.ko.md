# 빌드 및 패키징 안내

[English](build.md) · [简体中文](build.zh-CN.md) · **한국어** · [日本語](build.ja.md) · [Français](build.fr.md)

이 문서는 Windows에서 작업대와 하위 도구 여섯 개를 설치하거나 단일 배포 EXE로 만드는 방법, 그리고 Linux 로컬 빌드 방법을 설명합니다. 수동 프리셋, CI, 의존성 재정의 옵션은 [영어 빌드 참조 문서](build.md)에 정리되어 있습니다.

## 필수 구성 요소

- **Windows:** Visual Studio 2022 C++ 도구(MSVC x64), CMake 3.22 이상, Qt 6.10 이상과 Qt LinguistTools(`lupdate`, `lrelease`). 권장 Qt 키트는 6.10.3 `msvc2022_64`입니다. 단일 EXE로 패키징하려면 7-Zip도 필요합니다.
- **Linux:** CMake 3.22 이상, Ninja, Qt 6.10 이상과 Qt LinguistTools. X11용 Qt xcb 키트라면 배포판의 libxcb 개발 및 런타임 패키지가 필요합니다. Ubuntu에서 예로 `libxcb1-dev`와, `libxcb-cursor.so.0`이 없을 때 사용하는 `libxcb-cursor0`이 있습니다.
- **공통:** 기본 소스 의존성 경로는 형제 체크아웃 `../powercommframework`입니다. 별도 경로는 CMake 변수 `POWERCOMM_FRAMEWORK_SOURCE_DIR`로 지정할 수 있습니다. 소스 대신 Qt 6용 `PowerCommCore`와 `PowerCommFoundation`의 Logging 구성 요소를 설치하여 사용할 수 있습니다. IEC 103까지 빌드하려면 진단 마스터를 지원하는 Framework가 필요합니다(`91c97ff` 변경사항 포함). IEC 61850 서버는 libiec61850 백엔드를 사용합니다. DWG 변환기 `dwg2dxf`는 저장소에 포함된 GNU LibreDWG 0.13.4 소스에서 빌드됩니다.

## Windows에서 전체 작업대 빌드

저장소 루트의 명령 프롬프트에서 실행합니다.

```bat
install\bin\build.bat
install\bin\build.bat Debug
install\bin\build.bat Release clean
install\bin\build.bat -qt C:\Qt\6.10.3\msvc2022_64 -jobs 8
```

인수 없이 실행하면 Release를 빌드합니다. 빌드 디렉터리는 `.build\windows-local-release` 또는 `.build\windows-local-debug`이고, 기본 설치 위치는 `install\bin`입니다. 첫 줄과 나머지 줄은 각각 독립적인 예시입니다. `clean`은 이 스크립트의 해당 빌드 디렉터리만 다시 만듭니다. 설치 위치를 바꾸려면 `-install-dir`를 사용합니다.

| 빌드 대상 | Windows 실행 파일 | 구성 요소 |
| --- | --- | --- |
| `powercommtools` | `PowerCommTools.exe` | 작업대 |
| `powercomm104` | `PowerComm104.exe` | IEC 104 |
| `powercomm61850` | `PowerComm61850.exe` | IEC 61850 |
| `powercommmodbus` | `PowerCommModbus.exe` | Modbus |
| `powercomm103` | `PowerComm103.exe` | IEC 103 |
| `powercommfiles` | `PowerCommFiles.exe` | 파일 탐색기 |
| `powercommnetwork` | `PowerCommNetwork.exe` | 네트워크 진단 |

설치 후에는 하위 실행 파일들과 같은 디렉터리의 `PowerCommTools.exe`를 시작하세요. Qt DLL은 실행 파일 옆에 있으며, QML과 플러그인은 기본 설치 루트의 `qml`과 `plugins`에 놓입니다. `qt.conf`는 Qt의 리소스 경로를 지정할 뿐 Windows DLL 검색 규칙을 바꾸지 않습니다. 일반 Windows 수동 프리셋은 작업대, IEC 104, IEC 61850, Modbus만 명시적으로 빌드하므로 일곱 개가 모두 필요하면 위 스크립트를 사용하세요.

## Windows 단일 배포 EXE

```bat
install\bin\packagewindows.bat
install\bin\packagewindowsrelease.bat
install\bin\packagewindows.bat -CompareCompression
```

| 방식 | 압축 수준 | 결과 |
| --- | --- | --- |
| `packagewindows.bat` | 7-Zip 수준 5 | 일상용 단일 EXE |
| `packagewindowsrelease.bat` | 수준 9 | 배포용 고압축 EXE. `packagewindows.bat -CompressionLevel 9`와 같은 방식입니다. |
| `packagewindows.bat -CompareCompression` | 수준 5와 9 비교 | 두 임시 EXE를 검증하고 비교 보고서를 생성합니다. 기존 배포 EXE를 만들거나 덮어쓰지 않습니다. |

앞의 두 방식 모두 기본적으로 스크립트 옆에 `install\bin\PowerCommTools_<version>_standalone.exe`를 생성합니다. 두 파일을 비교할 계획이면 다음 패키징을 시작하기 전에 이전 결과물을 다른 이름으로 보관하세요. 패키징 과정에서는 작업대, 하위 프로그램 여섯 개, DWG 변환기가 모두 들어 있는지 검사합니다. 파일이 누락되면 일부 도구만 들어 있는 결과물을 내놓지 않고 실패합니다. EXE는 배포할 때는 한 파일이지만 실행 시 임시 디렉터리에 Qt 런타임과 구성 요소를 풀어 사용합니다. 고압축 스크립트는 로컬 파일만 생성하며 자동 업로드하지 않습니다.

비교 보고서는 `install\bin` 아래에 저장됩니다.

- `PowerCommTools_<version>_compression-comparison.txt`: 두 완성 EXE의 바이트 단위 크기, 압축 자체에 걸린 시간, 절감 비율입니다. 빌드·설치·검증 시간은 압축 시간에 포함되지 않습니다.
- `PowerCommTools_<version>_payload-size.csv`: 패키지 안 각 파일의 상대 경로와 압축 전 크기를 큰 순서대로 보여 줍니다. Windows 탐색기의 반올림된 MB 표시 대신 비교 보고서의 실제 바이트 수를 사용하세요.

IEC 104 또는 IEC 61850만 배포하려면 각각 `install\bin\package104windows.bat` 또는 `install\bin\package61850windows.bat`를 사용합니다.

## Linux 로컬 빌드

저장소 루트에서 실행합니다.

```bash
sh install/bin/build.sh
# Qt가 표준 설치 위치에 없는 경우
CMAKE_PREFIX_PATH="$HOME/Qt/6.10.3/gcc_64" BUILD_JOBS=8 sh install/bin/build.sh
```

이 스크립트는 기본적으로 `.build/linux-local-release`를 사용하고, 활성화된 실행 파일을 `install/bin`에 설치합니다. 기본 병렬 작업은 4개이며 `BUILD_JOBS`로 바꿀 수 있습니다. 보통 `~/Qt/6.10*/gcc_64`에서 Qt를 찾습니다. Debug 프리셋을 사용하려면 다음 명령을 별도로 실행합니다.

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
cmake --install .build/linux-debug
```

설치가 끝나면 작업대와 필요한 하위 도구가 실제로 열리는지 확인하세요. 빌드 성공이나 시뮬레이터 점검만으로 Windows 실제 환경 및 현장 호환성을 보증하지는 않습니다. 테스트, Linux 배포 패키지, GitLab CI는 [영어 빌드 참조 문서](build.md)를, 번역 카탈로그는 [인터페이스 언어 및 번역](internationalization.md)을 참고하세요.
