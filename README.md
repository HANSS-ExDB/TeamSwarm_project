# HORDE BREAKER

> 4인 협동 **호드 슈터 / 거점 방어 TPS** — 수백 마리의 좀비 떼를 화력과 방어 시설로 막아내는 게임

Unreal Engine 5.5 · C++ · 4인 멀티플레이 (Listen Server)

> 기획은 진행 중입니다. 현재는 **기본 시스템을 먼저 구현하고 세부 수치와 규칙은 나중에 확정**하는 방향으로 개발하고 있으며, 아래 내용은 바뀔 수 있습니다.

---

## 목차

- [게임 소개](#게임-소개)
- [팀 구성](#팀-구성)
- [개발 환경](#개발-환경)
- [시작하기](#시작하기)
- [브랜치 전략](#브랜치-전략)
- [커밋 컨벤션](#커밋-컨벤션)
- [프로젝트 구조](#프로젝트-구조)
- [코딩 규칙](#코딩-규칙)

---

## 게임 소개

### 장르

| 요소 | 설명 |
|---|---|
| **TPS** | 기본 3인칭, 조준 시 카메라가 어깨 뒤로 당겨지는 숄더뷰 (좌우 전환 가능) |
| **호드 슈터** | 수백 마리 규모의 좀비 물량을 화력으로 쓸어버리는 전투 |
| **웨이브 디펜스** | 목적지로 이동하는 캠페인이 아니라, 한정된 거점을 웨이브 단위로 사수 |

### 핵심 루프

**탐색·파밍 → 진지 구축 → 호드 섬멸 → 재정비 → (다음 웨이브) ↺**

1. **탐색 및 파밍** — 무기·투척물·방어 키트와 탄약 확보
2. **방어 진지 구축** — 준비 시간 동안 진입로와 병목에 방어 시설을 설치하고 4명의 사격 방향 분담
3. **호드 섬멸 및 목표 사수** — 좀비 떼와 특수 좀비를 막아내며 방어 목표물의 내구도 유지
4. **재정비** — 다운된 아군 소생, 탄약 보급, 방어 시설 설치·수리 후 다음 웨이브로

### 주요 시스템

| 시스템 | 내용 |
|---|---|
| 부위별 피격 | 머리·몸통·팔다리에 따라 데미지 배율이 다르고, 다리 누적 피해 시 **크롤러**로 전환 |
| 관통·밀치기 | 일렬로 몰려오는 좀비를 관통 사격, 근접 시 밀치기로 거리 확보 |
| 상태 이상 | 화상(지속 피해), 감전(감속·경직). 중첩 대신 지속 시간 갱신 |
| 방어 소켓 | 정해진 위치에 자동 포탑, 전기 철조망 등을 자원으로 설치 |
| 거점 방어 | 방어 목표물 내구도가 0이 되거나 4인 전원이 쓰러지면 패배 |
| 다운·소생 | 체력 0이면 빈사 상태, 아군이 일정 시간 상호작용해 소생 |
| 난입·이탈 | 빈자리는 AI 봇이 채우고, 플레이어가 들어오면 봇과 교체 |

---

## 팀 구성

| 파트 | 담당 영역 | 주요 내용 | 담당자 |
|:-:|---|---|---|
| 1 | **팀장 · Core / Network** | 프로젝트 기반 설계, 시스템 통합, 네트워크, 기획 | 한승수 |
| 2 | **Player** | 캐릭터, 애니메이션 | 김동협 |
| 3 | **Combat** | 무기, 전투, 데미지 | 오경록 |
| 4 | **Monster AI** | 일반 좀비, 특수 좀비 | 이현웅 |
| 5 | **Horde / Optimization** | 웨이브, 군집, 최적화 | 한승수 |
| 6 | **Gameplay** | 아이템, 미션, 상호작용 | 이효영 |
| 7 | **UI / Level** | UI, HUD, 레벨 구성 | 임성민 |

파트 간 연동은 `Interfaces/`의 인터페이스와 `Types/`의 공용 타입을 통해 이루어집니다. 다른 파트의 클래스를 직접 참조하기보다 인터페이스를 거치는 것을 원칙으로 합니다.

---

## 개발 환경

| 항목 | 버전 / 내용 |
|---|---|
| 엔진 | Unreal Engine **5.5** |
| IDE | Visual Studio 2022 (필요 구성 요소는 `.vsconfig` 참고) 또는 Rider |
| 언어 | C++ + Blueprint |
| 버전 관리 | Git + **Git LFS** (`.uasset`, `.umap`, 이미지·사운드 등) |
| 네트워크 | Listen Server, 최대 4인 |

---

## 시작하기

### 1. 클론

```bash
git lfs install
git clone https://github.com/HANSS-ExDB/TeamSwarm_project.git
cd TeamSwarm_project
git switch Develop
```

> Git LFS 없이 클론하면 에셋이 포인터 파일로만 받아져 에디터에서 열리지 않습니다.

### 2. Git 훅 활성화 (main 직접 push 방지)

```bash
git config core.hooksPath .githooks
```

### 3. 프로젝트 파일 생성 및 빌드

1. `TeamSwarm_project.uproject` 우클릭 → **Generate Visual Studio project files**
2. 생성된 `.sln`을 열고 `TeamSwarm_projectEditor` / `Development Editor` / `Win64`로 빌드
3. `TeamSwarm_project.uproject` 실행 → 시작 맵은 `Content/Maps/L_Prototype`

> 빌드 오류가 나거나 모듈을 찾지 못한다는 창이 뜨면 `Binaries/`, `Intermediate/`, `.sln`을 지우고 1번부터 다시 진행하세요.

### 4. 멀티플레이 테스트

Play 옵션에서 **Net Mode: Play As Listen Server**, **Number of Players: 2~4**로 설정합니다.

---

## 브랜치 전략

```
main          ── 배포/안정 버전. 직접 push 금지, PR로만 머지
 └─ Develop   ── 통합 브랜치. 각 기능 브랜치가 PR로 모이는 곳
     ├─ feature/<파트>/<주제>   예) feature/Horde/Base-System, feature/Combat/Damage-System
     └─ fix/<주제>             예) fix/Revert-Temp-Merge
```

- 새 작업은 항상 **최신 Develop에서** 브랜치를 만듭니다.
- 작업이 끝나면 **Develop 대상으로 PR**을 열고, 다른 파트와 맞물리는 부분은 해당 담당자에게 리뷰를 요청합니다.
- 공유 브랜치(main, Develop)에 **강제 push(`--force`)는 하지 않습니다.** 꼭 필요하면 팀에 먼저 알립니다.
- 파트 이름은 위 [팀 구성](#팀-구성)의 영역 이름을 씁니다: `Core`, `Player`, `Combat`, `Monster`, `Horde`, `Gameplay`, `UI`, `Level`

---

## 커밋 컨벤션

```
[태그] 한 줄 요약

(필요하면) 무엇을, 왜 바꿨는지
```

| 태그 | 용도 |
|---|---|
| `[Feat]` | 새 기능 |
| `[Fix]` | 버그 수정 |
| `[Refactor]` | 동작 변화 없는 구조 개선 |
| `[Core]` | 공용 프레임워크(Core, Interfaces, Types) 변경 |
| `[Asset]` | 에셋·맵·블루프린트 추가/변경 |
| `[Config]` | 프로젝트 설정(`Config/*.ini`, `.uproject`, `Build.cs`) 변경 |
| `[Docs]` | 문서 |

> `Config/`, `.uproject`, `Build.cs`는 팀 전체 빌드에 영향을 주므로 변경 시 PR 설명에 이유를 꼭 적어 주세요.

---

## 프로젝트 구조

```
TeamSwarm_project/
├─ Config/                       프로젝트 설정 (콜리전 채널, 시작 맵, 기본 GameMode 등)
├─ Content/
│  ├─ Core/                      BP_HBGameMode, BP_HBGameState 등 Core 블루프린트
│  ├─ Maps/                      L_Prototype (시작 맵)
│  └─ ...
└─ Source/TeamSwarm_project/
   ├─ Core/                      GameMode, GameState, PlayerController, PlayerState, CharacterBase
   ├─ Interfaces/                파트 간 연동 인터페이스 (Damageable, Interactable 등)
   ├─ Types/                     공용 enum / struct (HordeTypes 등)
   ├─ Horde/                     웨이브 매니저, 스폰 포인트, 오브젝트 풀, 최적화 컴포넌트 (머지 예정)
   └─ ...                        각 파트 폴더 (MonsterCharacters, DataAssets 등)
```

---

## 코딩 규칙

- **클래스 접두사**: 팀 공용 클래스는 `HB` 접두사를 씁니다. 예) `AHBGameMode`, `UHBHordePoolSubsystem`
- **서버 권한**: 게임 규칙(데미지, 스폰, 웨이브 진행 등)은 서버에서만 처리하고, 클라이언트는 복제된 값을 사용합니다.
- **데이터 주도**: 수치와 구성은 코드에 박지 않고 DataTable / DataAsset으로 뺍니다. 기획이 확정되면 데이터만 바꿀 수 있도록 합니다.
- **파일 인코딩**: 소스 파일은 **UTF-8**로 저장합니다. 한글 주석이 다른 PC에서 깨지지 않도록 하기 위함입니다.
- **좀비 콜리전**: 좀비 캡슐은 `Zombie`, 메시는 `ZombieMesh` 콜리전 프로필을 사용합니다. 좀비끼리는 충돌하지 않습니다. *(`feature/Horde/Base-System` 머지 후 적용)*
- **풀링**: 대량으로 스폰되는 액터는 `Destroy()` 대신 `UHBHordePoolSubsystem::ReleaseActor()`로 반납합니다. *(`feature/Horde/Base-System` 머지 후 적용)*
