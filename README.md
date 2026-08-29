# NuvoWatch

> **스마트폰 블루투스 통신 기반 아날로그-디지털 하이브리드 스마트 시계**
> 
> ARM Cortex-M0 MCU 및 실시간 운영체제(RTOS) 환경에서 멀티스레드와 타이머를 분리 제어하고, 3D 모델링 기어 메커니즘과 안드로이드 앱을 연동한 임베디드 프로젝트
> 
> 

---

## 1. 프로젝트 개요

* **수행 기간:** 2022. 04. ~ 2022. 06. (3개월)


* **참여 인원:** 2명 (기획, 펌웨어 개발, 앱 개발, 3D 모델링)


* **핵심 목표:**
* RTOS(CMSIS-RTOS RTX) 기반의 효율적인 멀티태스킹 펌웨어 아키텍처 설계


* A4988 및 스텝 모터의 가속/오차 보정 알고리즘을 통한 정밀 아날로그 무브먼트 제어


* Bluetooth SPP 프로토콜을 이용한 안드로이드 앱과 실시간 시각 동기화 및 원격 제어





---

## 2. 개발 환경 및 기술 스택

| 구분 | 사용 기술 / 도구 |
| --- | --- |
| **Hardware** | Nuvoton NUC130 (ARM Cortex-M0, RTOS-T37 보드), A4988 모터 드라이버, 12V 스텝모터, 16x2 Text LCD, Buzzer, Tact Switch (`IN8`, `IN15`) |
| **Firmware & RTOS** | C (Embedded C), Keil MDK-ARM (µVision), CMSIS-RTOS (Keil RTX) |
| **Mobile App** | Android (Java), Android Studio, Bluetooth SPP |
| **3D Modeling** | Autodesk Fusion 360 (기어비 1:60 분침, 1:12 시침 구조 설계 및 3D 프린팅) |

---

## 3. 시스템 아키텍처 및 멀티태스킹 설계

```
[ Android App ]
      │ (Bluetooth SPP / Packet 송신)
      ▼
[ UART0 ISR & Ring Buffer (q0) ]
      │
┌──────────────────────────── CMSIS-RTOS ────────────────────────────┐
│                                                                    │
│  [ BT_thread2 ] (Command & Event Handler)                          │
│   • 패킷 파싱 (Header: 0x5F 0x5D ... Tail: 0x0D 0x0A)              │
│   • 물리 버튼(IN8, IN15) 인터럽트/입력 감지 및 FSM 상태 전이        │
│                                                                    │
│  [ BT_thread1 ] (UI & Display Task)                                │
│   • 16x2 Text LCD 인터페이스 렌더링                                │
│   • 5개 모드(현재시각, 알람, 타이머, 스톱워치, 세계시각) 출력       │
│                                                                    │
│  [ Software Timers ]                                               │
│   • Timer1 (1000ms): 기준 시간(time++) 카운팅, 알람/타이머 부저 판정│
│   • Timer2 (10ms): 스텝모터 다단계 가속(PWM) 및 오차 누적 보정      │
│   • Timer3 (100ms): LCD 화면 주기적 리프레시 관리                   │
└────────────────────────────────────────────────────────────────────┘
      │                                     │
      ▼                                     ▼
[ A4988 스텝모터 (아날로그 시계) ]       [ 16x2 Text LCD (디지털 시계) ]

```

### 1) Thread 분리 설계

* **`BT_thread1` (Display Task):** 버튼 입력 또는 타이머 리프레시 신호를 감지하여 16x2 Serial Text LCD에 해당 모드의 화면 출력


* **`BT_thread2` (Command Task):** Bluetooth SPP를 통해 수신된 패킷을 검증하고, `IN8`(SET) / `IN15`(MODE) 버튼 입력을 처리하여 상태 플래그 전환



### 2) 3종 주기적 소프트웨어 타이머 (`osTimer`)

* **`Timer1` (주기 1000ms):** 1초 단위 기준 시각(`time++`) 갱신, 알람/타이머 만료 감지 및 부저 제어, 통신 타임아웃 검사


* **`Timer2` (주기 10ms):** 아날로그-디지털 시각 차이 계산에 따른 스텝모터 PWM 주파수 단계별 가속 및 방향 전환


* **`Timer3` (주기 100ms):** LCD 화면 깜빡임 없는 주기적 갱신 신호 생성



---

## 4. 핵심 기능

1. **5가지 모드 지원 (`BT_thread1`)**

* **현재 시각 (Current Time):** `HH:mm:ss` 포맷으로 실시간 출력


* **알람 (Alarm):** 지정 시각 도달 시 부저 동작


* **타이머 (Timer):** 설정 시간 카운트다운 및 종료 알림


* **스톱워치 (Stopwatch):** 시작 시점부터의 경과 시간 측정


* **세계 시각 (World Time):** UTC 기준 24개 타임존 시각 연산 및 표시




2. **블루투스 원격 연동 및 시각 동기화**

* 스마트폰의 현재 시각을 단일 패킷으로 전달해 동기화


* **시간 연동 (Time Interlocking):** 물리적 아날로그 시계 바늘의 위치를 앱에 입력하면, MCU가 차이값을 계산하여 자동으로 바늘을 고속 회전시켜 디지털 시계와 일치




3. **정밀 기어 메커니즘 (3D Modeling)**

* 초침 1회전(1RPM) 기준 분침 1:60, 시침 1:12 감속 기어트레인 직접 설계 및 3D 출력





---

## 5. 트러블슈팅 및 문제 해결

* **스텝모터 탈조(Step-out) 및 가속 시 시간 지연 오차 보정**

* **문제:** 아날로그 바늘을 맞추기 위해 저속에서 고속으로 급격히 주파수를 높일 경우 모터가 헛도는 탈조 현상이 발생하고, 회전 중 흘러간 시간만큼 목표 시각에 오차 누적


* **해결:** `Timer2` 콜백에서 남은 시간 구간에 따라 PWM 주파수(`ulpass`)를 610Hz $\rightarrow$ 1210Hz $\rightarrow$ 1810Hz $\rightarrow$ 2410Hz로 점진 가속하고, 목표 각도에 기준 회전 속도(10Hz)를 더해 회전 시간 동안 발생한 시간 지연을 상쇄하도록 보정 알고리즘 적용




* **물리 버튼(`IN8`, `IN15`) 입력 간섭 및 디바운싱**

* **문제:** 한정된 화면에서 두 버튼을 조작할 때 인터럽트가 겹치거나 원치 않는 모드로 전환되는 현상


* **해결:** `set_access`와 `mode_access` 플래그 변수를 분리하고, 소프트웨어 디바운스 딜레이 및 상호 배제 조건을 추가하여 입력 오동작 해결




* **모바일 초 단위 시간 설정 UI 구현**

* **문제:** 기본 Android `TimePickerDialog`는 시/분만 선택 가능하여 타이머 및 정밀 바늘 조정 한계


* **해결:** `NumberPicker` 3개를 조합한 커스텀 다이얼로그(`time_dialog.xml`)를 구현하여 시, 분, 초 단위까지 정밀 제어할 수 있도록 개선





---

## 6. 통신 프로토콜 정의 (Bluetooth SPP)

* **패킷 포맷:** `[Header 2B (0x5F, 0x5D)] [Command 1B] [Data 0~3B] [Tail 2B (0x0D, 0x0A)]`


| Command | 기능 | Payload (Data) |
| --- | --- | --- |
| `0x10` | 현재 시각 동기화 (Current Time Update) | `Hour (1B)`, `Min (1B)`, `Sec (1B)`<br> |
| `0x20` | 알람 시각 설정 (Set Alarm Time) | `Hour (1B)`, `Min (1B)`, `Sec (1B)`<br> |
| `0x30` | 타이머 시간 설정 (Set Timer Time) | `Hour (1B)`, `Min (1B)`, `Sec (1B)`<br> |
| `0x40` | 아날로그-디지털 시간 연동 (Time Interlocking) | `Hour (1B)`, `Min (1B)`, `Sec (1B)`<br> |
| `0x50` / `0x60` | 아날로그 바늘 수동 조정 (- / +) | `Hour (1B)`, `Min (1B)`, `Sec (1B)`<br> |
| `0x01` ~ `0x03` | 기능 On/Off (Alarm, Timer, Stopwatch) | 없음 (0B) |
| `0x04` ~ `0x06` | 타임존 변경 (World Time -1H, Display, +1H) | 없음 (0B) |

---

## 7. 디렉터리 구조

```text
NuvoWatch/
├── rtos-firmware/             # Keil MDK-ARM 임베디드 C 프로젝트
│   ├── AER.h                  # 핀 맵 및 제어 매크로 정의
│   ├── FWBSerialTextLCD.H     # 16x2 시리얼 Text LCD 드라이버 헤더
│   ├── FWBSerialTextLCD.C     # 16x2 시리얼 Text LCD 드라이버 소스
│   ├── NUC130main_RTX.c       # RTOS 커널, 스레드/타이머 및 모터 제어 메인
│   └── EventRecorderStub.scvd # RTOS 이벤트 레코더 설정
└── android-app/               # Android Studio 앱 소스코드
    └── app/src/main/
        ├── AndroidManifest.xml
        ├── java/com/cookandroid/sp/
        │   ├── MainActivity.java
        │   └── ConnectedThread.java
        └── res/layout/
            ├── activity_main.xml
            └── time_dialog.xml

```
