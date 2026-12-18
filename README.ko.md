# PowerCommTools

[English](README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · **한국어** · [Français](README.fr.md)

변전소 시운전과 장애 진단을 위한 데스크톱 작업대입니다. 하나의 실행 화면에서 프로토콜 도구 네 가지, 엔지니어링 파일 브라우저, 네트워크 진단을 열 수 있습니다. 도구마다 프로세스와 창이 독립적이어서 IEC 104와 IEC 61850을 나란히 실행할 수 있습니다.

[도구 6종](#도구-6종) · [작업대 데모](#작업대-데모) · [빠른 시작](#빠른-시작) · [한국어 Wiki](https://github.com/tiredwind2945/PowerCommTools/wiki/Home-ko)

## 도구 6종

| 도구 | 주요 기능 |
| --- | --- |
| [**PowerComm104**](docs/iec104.ko.md) | **IEC 60870-5-104 클라이언트 및 서버 시뮬레이터.** 총호출(GI)을 실행하고, 실시간 상태 및 계측값을 포인트 목록과 대조합니다. 원본 APDU, 세션 이벤트, 오프라인 스냅샷을 확인할 수 있습니다. |
| [**PowerComm61850**](docs/iec61850client.ko.md) | **IEC 61850 MMS 클라이언트 및 서버 시뮬레이터.** SCL을 불러와 IED의 객체를 탐색하고, MMS 값과 품질을 읽고, 보고 구독 상태를 확인합니다. SCL 모델로 서버를 모의 실행할 수도 있습니다. |
| [**PowerCommModbus**](docs/design/modbusguide.ko.md) | **Modbus TCP 마스터, RTU 마스터 및 로컬 TCP 시뮬레이터.** 레지스터를 읽어 주소 오프셋, 바이트·워드 순서, 스케일링, 송수신(TX/RX)을 확인합니다. 내장 루프백 계측기로 알려진 값과 대조할 수 있습니다. |
| [**PowerComm103**](docs/design/iec103master.ko.md) | **IEC 60870-5-103 직렬 마스터 및 시험용 보호계전기 시뮬레이터.** 직렬 링크, 폴링, 총호출, 타임스탬프가 있는 이벤트 순서 기록(SOE)을 확인합니다. CSV로 포인트 이름을 매핑하고 이벤트에 해당하는 FT1.2 프레임을 추적합니다. |
| [**파일 브라우저**](docs/sclcomparison.ko.md) | **엔지니어링 모델·도면·기록 검토.** SCL/CCD, RCD, CIM/E 및 포인트 목록을 탐색하고, SCL 버전을 비교하고, SVG/DWG 도면과 COMTRADE 파형을 탭별로 엽니다. |
| [**네트워크 진단**](docs/networktools.ko.md) | **연결 및 로컬 네트워크 정보 확인.** Ping과 TCP를 따로 검사하고, 출발지 주소를 선택하고, 어댑터·IPv4 경로·ARP 정보를 확인하고, 진단 근거를 내보냅니다. |

## 작업대 데모

Linux에서 작업대와 IEC 104, IEC 61850, Modbus, IEC 103, 파일 브라우저, 네트워크 진단의 **영어 UI**를 실제로 녹화했습니다. 샘플 파일과 격리된 로컬 시험 환경을 사용했으며 현장 장치에는 연결하지 않았습니다. 일부 원본 프로토콜 로그 메시지는 생성된 언어 그대로 표시됩니다.

![PowerCommTools 작업대 및 도구 6종의 영어 UI 데모](docs/images/demos/workbench-tour-en.gif)

## 빠른 시작

1. 전체 패키지에서 **PowerCommTools**를 실행합니다. 도구를 두 번 클릭하면 열리고, 이미 열려 있으면 기존 창으로 돌아갑니다.
2. 작업에 맞춰 클라이언트, 마스터 또는 시뮬레이터를 선택합니다. 현장 장치에 연결하기 전에 [샘플 파일](docs/examples/) 또는 로컬 시뮬레이터로 먼저 확인합니다.
3. Windows에서는 일반 빌드에 `install/bin/packagewindows.bat`, 더 작은 배포 패키지에는 `install/bin/packagewindowsrelease.bat`를 실행합니다. 두 패키지 모두 도구 6종을 포함합니다. 준비 사항은 [빌드 가이드](docs/build.ko.md)를 참조하세요.

**IEC 104 및 IEC 61850 독립 실행판 다운로드:** [Google Drive](https://drive.google.com/drive/folders/1HBaI4j30sVQY9RtrorIPzJyxIm3qhZdO?usp=sharing). 전체 작업대 패키지가 아닙니다.

## 표시 언어

설정에서 **한국어**로 전환할 수 있습니다. 한국어 UI는 첫 버전입니다. 장치 원문, 기존 로그, 포인트 이름은 번역하지 않습니다. 표시의 뜻이 모호할 때는 영어판도 확인하세요.

## 문서

[사용자 가이드](docs/wiki/Home-ko.md) · [아키텍처 (중국어)](ARCHITECTURE.md) · [빌드 및 패키징](docs/build.ko.md) · [통신 로그 (영어)](docs/logging.md) · [문서 색인](docs/README.ko.md)

문의 및 피드백: `wangjun7665@gmail.com`
