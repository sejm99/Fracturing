# Changelog — Mask Studio (`Fracturing`)

이 문서는 **Mask Studio**의 모든 기능 추가, 버그 수정, 개선 이력을 시간순(최신순)으로 관리합니다.  
**저작권 / 만든이 (Copyright / Author):** © DB HiTek Mask팀 서정민 · Jung-Min Seo, Mask Team, DB HiTek (`jungmin.seo@dbhitek.com` / `sejm21@gmail.com`)

---

## [Unreleased]

- **단축키 `F3` 속성 편집기 & 좌표 폴리곤 그리기 + 셀 내부 레이어 정의/저장**:
  - **편집 바 `+ 새 레이어`**: 현재 셀 또는 Top 도면에 없는 새 `Layer:DT` (예: `50:0`, `100:1`)를 즉시 정의해 그리기 가능
  - **셀 내부 편집 반영 (`💾 셀 변경 적용` · `/api/cell-edit-save`)**: `셀 진입(🔍)` 상태에서 도형을 수정하거나 새 `Layer:DT`에 도형을 추가해 저장하면 원본 셀 정의와 **Top 레벨의 모든 인스턴스**에 자동 반영
  - **단축키 `F3` (`속성 [F3]` 모달)**:
    - **선택 도형 속성**: `Layer:DT` 변경(미존재 시 자동 생성), 센터 `(Cx, Cy)` / 크기 `(W, H)` / 상대 이동 `(ΔX, ΔY)`, 꼭짓점 좌표 직접 수정
    - **레이어 / 셀 속성**: `Layer:DT`/이름 변경, 레이어 또는 DB 전체 좌표 이동, 현재 셀 변경 저장/복귀
    - **좌표로 폴리곤 그리기**: 대상 `Layer:DT`에 꼭짓점 `(x, y)` 목록 또는 사각형(`X1,Y1,X2,Y2` / `Cx,Cy,W,H`)을 입력해 정밀 도형 즉시 생성
- **`줌 [Z]` / `이동 [P]` 모드 클릭 시 해당 지점으로 화면 중앙 이동 (Click-to-Center)**:
  - `줌 [Z]` 또는 `이동 [P]` 모드에서 드래그하지 않고 왼쪽 클릭만 하면 클릭한 포인트가 화면 정중앙으로 즉시 이동
- **GDS / OASIS 계층 뎁스(Depth) 조절 · 셀 디스플레이(Cell Display) · `+ 새 Cell` 추가/배치**:
  - **계층 뎁스 조절 (`Depth: All / 0 / 1 / ...` + `-/+`)**: 폴리곤별 `hierarchy_depth`를 추적해 원하는 깊이까지만 도형을 표시하고, 하위 서브셀은 **경계 박스(BBox) + 셀 이름**으로 시각화
  - **상단 메뉴 `셀 디스플레이` & 셀 내부 진입(Descend) / 복귀(Ascend)**:
    - 검색 가능한 전체 셀 계층 트리에서 **`📍 위치`** 클릭 시 Top 레벨의 셀 배치 위치로 자동 이동·하이라이트 (다중 인스턴스 시 `◀ 이전 / 다음 ▶` 순회)
    - **`🔍 진입`** 클릭 시 해당 셀 내부 로컬 도면(`/api/cell-view`)으로 진입하며, 상단 경로 바(`📂 TOP > SUB_CELL`)에서 **`⬆ 상위 셀`**, **`🏠 Top 복귀`**, **`📍 Top에서 위치 보기`** 즉시 전환
  - **편집 ON 바 `+ 새 Cell` 추가 & 배치 (`/api/edit/add-cell`)**: 선택 도형 또는 사각형(`W×H`)으로 새 Cell을 생성하고 `Top` 아래 지정 좌표/배열(`Cols×Rows`, `Pitch`)로 배치 (`GdsWriter::write_hierarchy_stream`으로 실제 `BGNSTR`+`SREF` 계층 구조 GDSII 저장 지원)
- **마우스 직접 조작 레이아웃 에디터 (`레이어 편집 ON/OFF` 토글 모드)**:
  - **안전한 편집 잠금 (`레이어 편집 OFF` 기본)**: 평상시 읽기 전용 뷰어 모드로 오작동 방지 — 상단 **`레이어 편집`** 버튼을 **ON**으로 켰을 때만 도형 수정·그리기·삭제 활성화
  - **간단한 레탱글 그리기 (`▭ 레탱글 [B]`) & 다각형 (`⬠ 다각형 [N]`)**: 편집 ON 바에서 선택 후 캔버스 좌드래그로 즉시 사각형 도형 추가 (그리드 스냅 적용)
  - **도형 드래그 이동 · 변 스트레치 (`◇`) · 꼭짓점 편집 (`□`)**: `선택/수정 [Q]`에서 도형 내부 드래그 이동(`Shift`: 직교), 변 잡고 수직 스트레치, 꼭짓점 직접 이동 (실시간 `W×H`·`Δ` 표시)
  - **편집 퀵 바 & 단축키**: 대상 레이어 선택, 그리드 스냅(`Off / 1nm ~ 1µm`), **`Ctrl+D` 복제 · `Ctrl+C/V` 복사/붙여넣기 · `↻ 90°` · `↔/↕ 반전` · 화살표 미세이동 · `⚙ 일괄연산`(Remap/Bias/Tone/Clip/Boolean)** 및 `Ctrl+Z/Y` Undo/Redo 완벽 연동
- **Mask Studio Viewer 간단한 레이어 & 도형 편집 기능 (Phase 1 + 2)**:
  - **도형 직접 편집**: **`사각형 [B]`** 드래그 추가, **`다각형 [N]`** 자유 그리기(더블클릭/`Enter` 완성), 선택 도형(`선택 [Q]` HUD) **정밀 이동(`ΔX, ΔY`) · 복제 · 타 레이어 변경 · 삭제(`Delete`)**
  - **레이어 일괄 편집 (`레이어 편집` 모달)**: **`Layer:DT` 번호 변경(Remap)**, **레이어 복제**, **일괄 Bias/Sizing(`±µm`)**, **Tone 반전(`Clear ↔ Dark`)**, **영역 잘라내기(`Clip / Crop`)**, **2D Boolean(`Union / Diff / Intersect / XOR`)**, **정밀 좌표 사각형 추가**
  - **Undo (`Ctrl+Z`) / Redo (`Ctrl+Y`)** 30단계 안전 복구 및 백엔드 실시간 동기화 (`/api/edit/sync-layer`, `/api/edit/layer-op`) + **`다른 이름으로 저장`** 모달에 **OASIS (`.oas`) / GDSII (`.gds`)** 포맷 선택 추가
- **CD Map Guide 마커 표기 & PDF 저장 업그레이드**:
  - 뷰어 캔버스·전체 개요도·포인트별 확대 스냅샷의 모든 CD 마커에 **좌표 `(X, Y)` + 측정 라인 사이즈(`nm` · 방향/Tone)**를 함께 표시
  - **`PDF 저장 (그림 포함)`** 버튼 추가: 전체 맵과 포인트별 확대 스냅샷 그림이 그대로 보존되는 A4 가로 인쇄/PDF 저장 창 자동 실행 (`print-color-adjust: exact`)
- **리포트 / CD 가이드 출력 파일명 규칙 통일 (`<GDS파일명>_<레이어번호>_<YYYYMMDD>`)**:
  - **덴시티 리포트 (`.txt`)**: `<파일명>_L<레이어>_<YYYYMMDD>.txt` (다중 활성 레이어 시 `L1-L2` 표기)
  - **CD Map Guide (`.csv` / `.html` / PDF 제목)**: `<파일명>_L<레이어>_<YYYYMMDD>_CD_Guide.(csv|html|pdf)`
- **코너 / 엣지 측정 도구 4종 분리 재구성**:
  - **`원코너 [C]`**: 꼭짓점 1개 클릭 시 좌표(µm)·내각(°)·인접 두 변 길이·레이어 정보 즉시 표시
  - **`코너↔코너 [X]`** (기존 `코너·엣지` 대체): 꼭짓점 2개 클릭 거리(`D, ΔX, ΔY, Center`) 측정
  - **`원엣지 [V]`**: 변(Edge) 1개 클릭 시 길이(µm/nm)·방향(`H/V/°`)·양끝/중심 좌표·레이어 즉시 표시 (`+ CD` 등록 지원)
  - **`엣지↔엣지 [E]`**: 두 변 사이 수직 거리(`CD / Space`) 측정
  - **측정 중 좌드래그 확대/축소 지원**: `코너↔코너`, `엣지↔엣지`, `줄자`, `각도` 등 측정 도구를 사용하면서 첫 번째 점을 찍은 상태에서도 **왼쪽 드래그(위→아래 확대 / 아래→위 축소)** 및 **오른쪽 드래그(이동)**로 화면을 자유롭게 옮긴 뒤 두 번째 점을 이어서 측정 가능
- **네비게이션 `좌표 이동` 화면 중앙 정렬 및 `+` 타깃 마크 표시**:
  - `X, Y` 입력 후 **`좌표 이동`**(또는 `원점`) 클릭 시 해당 좌표가 뷰어 정중앙으로 이동하며, 캔버스와 미니맵에 **`+ (X, Y) µm`** 타깃 마크 표시 (`지우기 [K]`로 해제)
- **DB 그룹 관리 · 전체 닫기 정리 · 인라인 쉬프트 & 미러 반전**:
  - **DB 전체 닫기 시 잔여 표시 일괄 초기화**: `전체 비우기` 또는 마지막 레이어/그룹 삭제 시 화면에 남아있던 **마커, CD 핀, 측정선, `+` 좌표핀, Cell Tree, MCD 오버레이**를 모두 깨끗하게 정리
  - **동일 파일명 DB 반복 오픈 시 자동 분리**: 같은 이름의 GDS/OASIS/MEBES를 여러 번 열어도 `chip.gds`, `chip.gds (#2)`, `chip.gds (#3)` 별도 그룹으로 분리되어 독립 이동·반전·비교 가능
  - **DB별 인라인 쉬프트(`ΔX / ΔY` 입력 + `◀ ▶ ▲ ▼` 방향 이동) & 미러 반전(`↔ 미러X` 좌우 / `↕ 미러Y` 상하)**: Layer Info 각 DB 카드에서 즉시 이동·좌우/상하 반전·원복(`↺ 원복`) 및 백엔드 동기화 지원
- **레이어 색상 & 10종 무늬 패턴 (Stipple / Hatch) 선택 팝오버**:
  - Layer Info에서 레이어 색상 스와치 클릭 시 **12종 프리셋 + 직접 색상 + 투명도**와 함께 **10종 CAD 무늬 패턴**(`단색`, `사선 ///`, `역사선 \\\`, `교차해치 ✕`, `격자 #`, `바둑판 ▦`, `가로줄 ≡`, `세로줄 |||`, `점무늬 ⋮⋮`, `외곽선만 □`) 선택 및 **`이 DB 전체에 무늬 적용`** 지원 (CD 가이드 스냅샷·PDF에도 동일 반영)
- **MCD 프레임 — Scribe Lane & Main Chip Pitch 자동 계산 업그레이드**:
  - `Main Chip 크기 (W×H)` + `Scribe Lane 폭 (X×Y)` + `1X Wafer / Mask 기준` 분리 입력 및 **Reticle Pitch = `(Chip + Scribe) × Scale`** 실시간 자동 산출·Field Margin(`PASS / OUT-OF-FIELD`) 검증 · **`노광 필드 최대 배열`** 버튼 추가
  - 캔버스 오버레이에서 **바깥쪽 Scribe Lane 포함 Pitch 경계(노란 점선)**와 **안쪽 실제 Main Chip 영역(보라 실선)**을 이중 표시하고, 적용 시 6인치 레티클 전체가 화면 중앙에 자동 정렬되도록 수정
- **마스크샵 전달용 CD Map Guide 생성기 (`CD 가이드`)**:
  - **Job Deck 기준 (Mask 4X/5X)** 또는 **GDS / OASIS 기준 (Wafer 1X → 원점·4X/5X·Mirror 자동 환산)** 두 가지 좌표 기준 모드 지원
  - **4가지 포인트 등록**: 뷰어 측정 결과(`E2E/C2C/줄자`)에서 원클릭 **`+ CD`** 등록(중심좌표·방향·폭 자동 입력), **`5/9/13/25-Pt` 자동 균일 배치**, **`마커 → CD 변환`**, 수동 편집 및 캔버스 초록 다이아몬드 핀(`CD01~`) 실시간 표시
  - **마스크샵 전달 산출물 2종**: 전체 개요도 + 포인트별 **확대 레이아웃 스냅샷(FOV + 빨간 측정 화살표)**이 포함된 인쇄/PDF용 **`CD_Map_Guide.html`** 및 장비 입력용 **`CD_Guide_Coords.csv`** 출력
- **실제 도형 2D Boolean XOR 엔진 & GDSII / OASIS 내보내기 (`BooleanEngine`, `GdsWriter`)**:
  - 기존 픽셀 래스터 방식의 XOR를 대체하여, 두 레이어의 **실제 벡터 폴리곤끼리 정밀 2D Boolean XOR (`A ⊕ B`, `A-B`, `B-A`) 연산**을 수행하는 C++20 엔진 내장
  - XOR 결과 차이 도형을 지정한 레이어 번호(`Layer:DT`, 단일 또는 A-only/B-only 분리)로 **`Layer Info`에 실제 벡터 레이어로 생성** (측정·속성 인스펙터 가능)
  - 생성된 XOR 결과 레이어를 모달에서 바로 **OASIS (`.oas`)** 또는 **GDSII (`.gds`, 신규 `GdsWriter`)** 파일로 저장 지원
  - **XOR 마커 클릭 시 자동 확대 & 하이라이트**: XOR 마커(`D1~`) 클릭 시 해당 차이 도형의 정확한 BBox 크기에 맞춰 자동 확대·중앙 정렬하고 파란 점선 하이라이트 박스 표시
- **GDS / OASIS Cell Hierarchy 트리 & 도면 위치 하이라이트 (`Cell Tree`)**:
  - `Layer Info` 패널에 **`Layer Info | Cell Tree`** 전환 탭을 추가해 GDSII(`SREF/AREF` 계층 포함) · OASIS의 **Cell 계층 트리(`▾/▸`)**, 인스턴스 수, 도형 수를 한눈에 표시
  - 트리에서 특정 Cell을 클릭하면 **도면 위 해당 Cell이 배치된 모든 위치를 노란 점선 박스로 하이라이트**하고 자동으로 해당 위치로 확대·이동 (DB 이동·배율 변환 자동 반영)
- **Mask Studio Viewer UI 정리**:
  - `mask_viewer` 전용 실행 시 **`PG Work (6단계)` 탭 숨김** (`mask_fracture`에서만 표시)
  - 우측 기본 패널 순서를 **`네비게이션 → Layer Info → 칩 면적 & 패턴 덴시티 → 측정 결과`**로 변경 (`Layer Info`가 네비게이션 바로 아래 표시)
  - **`하단 바둑판 (2×2)` 배치 개선**: 선택 시 **`네비게이션`과 `Layer Info`는 오른쪽에 그대로 유지**하고, 나머지 패널(`칩 면적 & 패턴 덴시티`, `측정 결과`)만 하단 바둑판으로 이동
  - **마커 기능 UX 대폭 개선**: 상단 툴바 **`마커 [M]`** 및 **`+ 찍기[M]`** 토글로 캔버스 위 원하는 위치를 자유 클릭(꼭짓점 자동 스냅 지원)으로 찍기, **`좌표핀`**으로 입력한 X/Y 좌표에 즉시 찍기, 개별 **이름 변경(`✎`) / 삭제(`×`)** 및 마커 점프 카메라 중앙 정렬 수정
  - **체크박스/슬라이더 선택 후 단축키 먹통 수정**: `Layer Info`에서 Job Deck/레이어 체크박스나 투명도 슬라이더를 클릭한 직후에도 모든 CAD 단축키(`F/Z/P/Q/R/C/E/M` 등)가 즉시 동작하도록 수정 (`M` 키가 `Pan`과 충돌하던 문제도 함께 해결)
- **PG Work 메인 플랫폼 확장 — M1 (6단계 프로젝트 워크벤치 · DB 입수 QA · 6인치 Reticle Map)**:
  - **PG Work 6단계 파이프라인 탭 (`PG Work (6단계)`)**: `DB 입수 QA → Reticle Map → Calibre OPC(M2) → Frame 합성(M3) → Fracturing → Job Deck & QA` 6단계 상태 보드 및 `pg_project.json` 영구 저장/불러오기/내보내기
  - **Stage 1 — DB 입수 QA (`PgWorkEngine::inspect_db`)**: GDSII/OASIS 입수 시 외부 의존성 없는 **FIPS 180-4 SHA-256 체크섬**, Top Cell, DB Unit, 1X 칩 크기, 레이어별 폴리곤/꼭짓점 수 및 **Off-grid 사전 검출**, `01_tapein_qa.txt` 리포트 출력
  - **Stage 2 — 6인치 Reticle Shot Map 엔진 (`PgWorkEngine::compute_reticle_map`)**: ASML 4X(`104×132 mm`) / 5X Stepper(`100×100 mm`) 프리셋 기반 `N×M` 자동 최대 배열 계산, **Exposure Field 및 Pellicle Keep-Out Zone(`110×138 mm`) 간섭 검사**, 인쇄 가능한 **SVG Map Sheet (`02_reticle_map.html`)** · Job Deck (`.jb`) 생성 및 Stage 5 Fracturing 원클릭 전달
- **Cadence K2 Viewer & MCD (Mask Composite Design) 핵심 기능 구현**:
  - **K2 Viewer — 레이어/DB XOR 비교 (`XOR 비교`)**: 두 레이어(예: 원본 GDS vs 변환 MEBES/Job Deck)를 선택해 512/1024/2048 해상도로 픽셀 XOR 검증, `Match %` 산출, 빨강(A만 존재)/마젠타(B만 존재) 차이 오버레이 표시 및 차이 위치 마커 자동 추출(최대 100개)
  - **K2 Viewer — 마커 / 북마크 / Defect 순회 (`마커 / XOR`)**: 캔버스 `Shift+클릭` 또는 `+ 마커`로 북마크 추가, `◀ / ▶` 이전·다음 마커 순회 점프, `CSV↑ / CSV↓` 마커 좌표 CSV 불러오기/내보내기 지원
  - **K2 Viewer — 대용량 캔버스 가속 & PNG 캡처**: 화면 밖 도형 **Frustum Culling** + 서브픽셀 LOD 가속 렌더링, 현재 뷰 고화질 **`PNG` 스크린샷** 원클릭 저장
  - **MCD — 6인치 레티클 프레임 & Step-and-Repeat 컴포저 (`MCD 프레임`)**: 6" 마스크 플레이트(152.4×152.4 mm), Pellicle Keep-Out Zone(110×138 mm), 노광 필드(ASML 4X 104×132 mm / 5X 100×100 mm), Alignment Crosses(±68 mm), `N×M` Die 배열을 캔버스에 오버레이 시각화하고 바로 **MEBES Job Deck(`.jb`)** 생성·다운로드
  - **MDP Sizing / Bias (`--bias <um>`) & Off-grid QA 사전 검증**: Fracturing 시 폴리곤 확장/축소(±µm) 바이어스(GUI·배치·CLI 모두 지원)와 정수 AU 스냅 전 **Off-grid 꼭짓점 개수 및 최대 오차(nm)** 자동 검출·결과 배지 표시
  - **RHEL 8 CI 빌드 수정**: `almalinux:8` 기본 리포지토리에 없는 `ninja-build` 대신 `make`로 전환해 Linux RHEL 8 아티팩트 빌드 안정화
- **Phase 2 — 전문 EDA/CAD 풀스크린 워크벤치 GUI 리디자인**:
  - **엔지니어링 다크 워크벤치 테마**: 전체 폭(`100%`) 고밀도 다크 EDA UI, 이모지 대신 **전용 벡터 SVG 아이콘 툴바** 적용
  - **정밀 CAD 캔버스 기능**: 상단/좌측 **실시간 X/Y 좌표 눈금자(Rulers + 커서 트래커)**, 우하단 **자동 축척 바(Scale Bar)**, **전체 십자선(`십자선[G]`)**
  - **도형 클릭 속성 인스펙터 (`선택[Q]` 또는 `Alt+클릭`)**: 클릭한 도형을 시안색으로 하이라이트하고 `Layer:DT · Type · Size · Area · Center · BBox · Vertices`를 HUD로 즉시 표시
  - **드래그 스플리터(`#viewerSplitter`)**: 캔버스와 우측 패널 사이 경계선을 마우스로 좌우 드래그해 폭 자유 조절 (`환경 저장`에 폭·눈금자·십자선 상태까지 영구 저장)
- **Phase 1 — 전 OS 무충돌 배포 완성 (Windows `/MT` · `.rc` 메타데이터 · 체크섬)**:
  - Windows MSVC 정적 런타임(`/MT`) 적용으로 `vcruntime140.dll` 등 외부 런타임 없이 사내 폐쇄망 PC에서도 단독 실행
  - `resources/mask_viewer.rc`, `resources/mask_fracture.rc` 버전·제작자(`DB HiTek Mask Team — Jung-Min Seo`) 메타데이터 내장
  - GitHub Actions 모든 플랫폼 아티팩트에 `SHA256SUMS.txt` 체크섬 자동 생성
- **Red Hat 8 (RHEL 8) 및 구형 리눅스 완벽 호환 지원**:
  - GitHub Actions Linux 빌드를 **`almalinux:8` (RHEL 8 동일 ABI, glibc 2.28)** 컨테이너 + `gcc-toolset-12` 환경으로 전환하고 `libstdc++`/`libgcc` **정적 링크(`-static-libstdc++ -static-libgcc`)** 적용 (아티팩트명 `MaskStudio-Linux-x64-RHEL8`)
  - CI 빌드 단계에서 `ldd` 및 `objdump`로 `libstdc++.so` 동적 의존성 0 및 `GLIBC <= 2.28` 자동 검증 추가 (RHEL 8 / RHEL 9 / Rocky 8·9 / Ubuntu 20.04+ 모두 호환)
  - RHEL 8 / SSH / VNC 환경 안정화: `DISPLAY` 미설정 시 SSH 포트포워딩 안내, `/opt/google/chrome/chrome` 경로 및 RHEL 8 기본 브라우저 `/usr/bin/firefox` 폴백 추가, GTK/Mesa 경고 로그 차단
- **Layer Info 패널 높이 확장 & 세로 크기 조절 (`resize: vertical`)**:
  - `Layer Info` 기본 높이를 `260px → 480px`(최대 `70vh`)로 대폭 확장해 많은 레이어를 한눈에 표시하고, 우하단 모서리를 드래그해 세로 높이를 자유 조절 가능 (조절한 높이도 `💾 환경 저장`에 함께 저장)
  - 다크 테마 슬림 스크롤바 적용 및 우측 사이드바 최대 높이 `85vh`로 확장
- **뷰어 배치 환경 영구 저장 & 사용자별 프로필 (`💾 환경 저장`)**:
  - 사용자 PC/리눅스 계정의 영구 설정 파일(Windows `%APPDATA%\MaskStudio\workspace_prefs.json`, Linux/macOS `~/.config/mask_studio/workspace_prefs.json`)에 **패널 배치(우측/하단 순서)·언어(한/영)·표시 옵션·덴시티 모드/µm 크기·기본 도구**를 저장해 재실행 시 자동 적용 (전용 앱 창의 임시 프로필 삭제와 무관하게 유지)
  - 여러 스타일을 이름으로 저장·전환하는 **사용자 프로필** 및 팀원 공유/PC↔서버 이동용 **`.json` 내보내기 / 불러오기** 지원
- **프로그램 2종 분리 (`mask_viewer` + `mask_fracture`)** (`c162c44`):
  - 공통 C++20 코어(`fracturing_lib`)를 공유하면서 용도별 전용 실행 파일 2종으로 분리 빌드 (GitHub Actions 아티팩트 `MaskStudio-Windows-x64` / `Linux-x64` / `macOS-arm64`에 두 실행 파일 함께 패키징)
  - **`mask_viewer` (`mask_viewer.exe`)**: 실행 즉시 **멀티 포맷 CAD 뷰어** 화면으로 바로 진입 (파일 드래그/인자 직접 열기 및 `--density --window` CLI 지원)
  - **`mask_fracture` (`mask_fracture.exe`)**: 실행 즉시 **GDS → MEBES Fracturing & Batch** 화면으로 바로 진입 (4X/5X 스케일, Mirror, 12.2 규칙, CLI 배치 자동화 전용)
- **툴 명칭 변경 (`Mask Studio`) & 영문 저작권 이름 업데이트 (`Jung-Min Seo`)**:
  - GUI 타이틀·헤더·하단 푸터·매뉴얼·덴시티 리포트·생성 Job Deck·CLI 배너·문서 전체 명칭을 **`Mask Studio`**로 통일
  - 영문 저작권 표기를 `Jung-Min Seo, Principal Engineer`로 반영
- **우측 ↔ 하단 패널 자유 드래그 도킹(Cross-Dock) 지원**:
  - 캔버스 아래에 상시 드롭 영역(**`⬇ 우측 패널을 여기로 드래그하면 하단 바둑판으로 배치됩니다`**)을 추가해 우측 패널을 드래그해서 바로 하단 바둑판(2열 타일)으로 끌어다 놓거나, 다시 우측으로 끌어올 수 있도록 개선
  - 우측 패널이 모두 하단으로 이동하면 캔버스가 자동으로 전체 폭으로 확장되며, 드래그 시작 시 우측·하단 드롭 영역이 파란 점선으로 하이라이트됨
- **뷰어 패널 바둑판 배열 & 드래그 배치 + 네비게이션 미니맵 추가** (`c5999cf`):
  - 뷰어 패널(`네비게이션`, `칩 면적 & 덴시티`, `Layer Info`, `측정 결과`)을 **`우측 1열` / `우측 바둑판 (2열)` / `하단 바둑판 (2×2)`** 모드로 전환 가능하며, 각 패널 상단 핸들(`⋮⋮`)을 **드래그 앤 드롭**해 원하는 순서로 자유 배치 (`localStorage` 자동 저장, `↺ 배치` 초기화 버튼 지원)
  - **`🧭 네비게이션 (Overview Minimap)`** 패널 추가: 전체 칩 미리보기 위에 현재 화면 영역(노란 사각형) 실시간 표시, 미니맵 클릭/드래그로 즉시 이동, `X, Y (µm)` **좌표 직접 이동**, `원점` / `전체` 빠른 이동 지원
- **글로벌 다국어 지원 (한국어 / English 2개 언어 버전)**:
  - 상단 헤더에 **`🇰🇷 한국어 / 🇺🇸 EN`** 언어 전환 스위치 추가 (`localStorage` 자동 저장)
  - 변환기, 멀티 포맷 CAD 뷰어, 툴바/사이드바, 모달, 매뉴얼 탭 등 전체 UI를 실시간으로 한국어/영어로 전환
- **저작권(Copyright) 표기 업데이트**:
  - GUI 헤더·하단 푸터·매뉴얼·CLI `--help`·`README.md`에 `© DB HiTek Mask팀 서정민 수석` / `© DB HiTek Mask Team — Jung-Min Seo, Principal Engineer (sejm21@gmail.com)` 반영
- **`종료 / Exit` 버튼 프로그램 완전 종료 개선**:
  - `종료` 클릭 시 `/api/shutdown`으로 백그라운드 서버를 종료하고 `window.close()` 및 전용 앱 창 프로세스까지 깔끔하게 자동 종료되도록 개선
- **사용 매뉴얼 그림 설명 보강 (`사용 매뉴얼` 탭)** (`1e4adaf`):
  - **인접 사다리꼴 병합** 원리(직교 패턴 Shot 절감, 사선 패턴 AU 격자 스냅 시 Off-grid 꺾임 방지) SVG 그림 비교 추가
  - **MEBES Stripe (수평 띠 분할)** 구조(`S0, S1, S2…` 경계 분할·로컬 Y 좌표·E-beam 스캔 방향) SVG 그림 설명 추가
  - Batch 테이블 **`규칙` 열 (`✓ 12.2`)** 및 덴시티 맵 **`8×8` 등분 vs `크기 (µm)` 고정 윈도우** 상세 설명 추가
- **덴시티 맵 / 리포트 `µm` 고정 윈도우 크기 모드 추가** (`4589585`):
  - 기존 `8×8 / 16×16 / 32×32 등분` 외에 `크기 (µm)` 모드 선택 시 원하는 `W × H µm` 윈도우(프리셋 `10 / 50 / 100 / 500 µm / 1mm` 및 직접 입력) 단위로 Local Density 히트맵 계산 및 `.txt` 리포트 출력 지원
  - 우측 덴시티 패널에 현재 타일 수(`cols×rows`) 및 실제 1칸 크기(`W×H µm`) 표시, 리포트 Min/Max 타일의 µm 좌표 범위(`X=[..], Y=[..]`) 출력, 가장자리 타일 면적 클리핑 적용
  - CLI `--density`에 `--window <um>` / `--window <W>x<H>` 옵션 추가

---

## [2026-12-25] — v1.1 (UX 개선, 코너·엣지 측정, 4X/5X 스케일링 & OASIS 출력 스케일)

- 히스토리 관리용 `CHANGELOG.md` 문서 최초 생성 (앞으로 모든 변경 사항 누적 기록)
- **측정 결과 패널 하단 배치**: 좁은 우측 사이드바에서 캔버스 하단 전체 너비 패널로 이동해 측정 결과를 한 줄로 넓게 표시
- **이동량 표시 강화**: DB 파일 개별 이동 시 누적 이동 배지(`누적 이동: ΔX, ΔY µm`) 및 하단 상태바 이동량 표시, 마우스 화면 이동(Pan) 시 실시간 이동량(`화면 이동: ΔX, ΔY µm`) 표시
- **뷰어 메뉴/패널 명칭 정리**: `파일 오픈`, `다른 이름으로 저장`, `Layer Info`로 간결하게 변경
- **사이드바 정리**: 불필요한 `Job Deck 원문 (.jb)` 패널 제거
- **원코너↔원엣지 측정 추가 (`🎯↔ 코너·엣지`, 단축키 `X`)**: 1번째 클릭 꼭짓점 스냅 → 2번째 클릭 대상 엣지 스냅으로 코너-엣지 수직 거리(`[C2E]`) 측정
- **4X/5X 마스크 스케일링 & 반전(Mirror) 지원**: Fracturing 파이프라인·`batch.txt`(`scale`, `mirror_x`, `mirror_y`)·CLI(`--scale`, `--mirror-x`, `--mirror-y`)·GUI에 1X/2X/4X(ASML Reticle)/5X 배율 및 X/Y 반전 옵션 추가
- **뷰어 DB 그룹별 `×4` / `×0.25` / `×5` / `×0.2` 배율 토글**: 1X GDS와 4X/5X MEBES·Job Deck 오버랩 비교 지원 (`↺ 원복` 시 이동·배율 일괄 복원)
- **OASIS (`.oas`) 출력 스케일 옵션**: `다른 이름으로 저장` 시 `0.25`(4X→1X), `0.2`(5X→1X), `4.0`, `5.0` 또는 사용자 지정 배율로 Job Deck·MEBES를 바로 1X Wafer 스케일 `.oas`로 변환 저장 가능
- **Stripe 오버레이 기본값 OFF**: 화면 가독성 향상을 위해 `Stripe[S]` 기본 꺼짐 설정 (필요 시 `S` 키로 즉시 토글)

---

## [2026-12-25]

### `6f4a21c` — 줄자 센터 좌표 & DB 파일별 개별 기준 좌표 이동/센터 정렬
- **줄자 센터 좌표 표시**: 모든 거리 측정(줄자 / 45° / 코너↔코너 / 엣지↔엣지)에 중점 십자(`+`) 마커 및 `C=(cx, cy)` µm 좌표 출력
- **DB 파일(그룹)별 개별 좌표 이동**: 각 파일 그룹(`GDS`, `Job Deck`, `MEBES`, `OASIS`)별로 `🎯 센터→(0,0)`, `⇄ 이동(dX, dY 또는 c:X,Y)`, `↺ 원복` 지원
- **OASIS 저장 연동**: 뷰어에서 이동/정렬한 DB 파일 오프셋이 `다른 이름으로 저장 (.oas)` 출력에도 그대로 반영

### `4e12fb0` — MEBES 원자적 파일 쓰기 & 내용 기반 포맷 자동 감지
- **MEBES 원자적 쓰기**: 메모리 버퍼에 인코딩 완료 후 디스크에 기록해 변환 실패 시 0바이트 잔여 파일 생성 방지
- **내용 기반 포맷 감지 (`detect_format_by_content`)**: 확장자가 `.ASML_02_x` 등 특수한 Job Deck 파일도 Magic Bytes 및 ASCII 텍스트 분석으로 GDS / OASIS / MEBES / Job Deck 자동 판별

### `8bc4964` — Linux 멀티유저 동시 실행 안전성 & 덴시티/OASIS 정확도 보강
- **멀티유저 포트/세션 격리**: 100개 포트 탐색 후 OS 커널 자동 빈 포트(`port=0`) 폴백, Windows `SO_EXCLUSIVEADDRUSE`, `/tmp/gds2mebes_u<UID>_p<PID>_<PORT>/` 격리 폴더(권한 `0700`) 및 종료 시 RAII 자동 삭제
- **로컬 덴시티 정확도 개선**: 비직사각형 도형에 `poly_area / bbox_area` 보정 계수 적용
- **OASIS 리더 호환성 강화**: 외부 툴 `.oas` 파일의 `TEXT`, `PROPERTY` 레코드 안전 처리

### `1f548be` — 독립 전용 앱 창(Standalone App Window) 모드
- 기존 브라우저 탭 대신 전용 프로필 + `--app` 모드로 주소창/탭 없는 독립 데스크톱 창 실행 (Windows Edge/Chrome, Linux/macOS Chromium/Chrome/Edge 지원)
- 전용 창 닫기(`X`) 시 백그라운드 서버 프로세스 자동 종료

### `b9df4ec` — CAD 단축키, 레이어 그룹화 & 방향별 드래그 줌
- **레이어 목록 그룹화**: 파일·포맷(`GDS`, `OASIS`, `MEBES`, `JOB DECK`)별 그룹 헤더(전체 ON/OFF, 접기/펼치기, 그룹 삭제) + `L1:0` 레이어 번호 배지 강조 표시
- **왼쪽 마우스 방향별 드래그 줌**: 위→아래 드래그 확대(Zoom In), 아래→위 드래그 축소(Zoom Out), 우클릭 드래그 이동(Pan)
- **CAD 단축키**: `Z`(줌), `P`(이동), `F`(전체맞춤), `R`(줄자), `4`(45°), `C`(코너), `E`(엣지), `A`(각도), `K`(측정 지우기), `D`(덴시티맵), `S`(Stripe), `O`(외곽선), `I`(채우기), `+/-`, 화살표, `ESC`

### `5c71b6a` — 툴 내장 사용 매뉴얼 & 제작자 정보
- GUI 상단 `📖 사용 매뉴얼` 탭 추가 (빠른 시작, Batch, 뷰어, 측정/단축키, 덴시티/OASIS, CLI 요약)
- GUI, CLI `--help`, `README.md`에 제작자 정보(`DBH 서정민 · sejm21@gmail.com`) 반영

### `4e85921` — 칩 면적 & 패턴 덴시티 텍스트(`.txt`) 리포트 출력
- `DensityAnalyzer` 백엔드 추가 (Chip BBox/Area, Pattern Area, Global Density, 레이어별 분석, `N×N` 로컬 덴시티 Min/Max/Avg/StdDev 및 매트릭스)
- GUI `리포트 (.txt)` 다운로드 버튼(8×8 / 16×16 / 32×32 선택) 및 CLI `--density <file> --density-out <report.txt> --grid <N>` 추가

### `5fab27d` — 멀티 포맷 오버랩 CAD 뷰어, 측정 도구, 덴시티 히트맵 & OASIS(`.oas`) 저장
- SEMI P39 **OASIS (`.oas`)** 바이너리 리더/라이터(`OasisIO`) 구현
- GDS / OASIS / MEBES / Job Deck 동시 오버랩 뷰어 (색상·투명도·ON/OFF 제어)
- 칩 면적·글로벌/로컬 덴시티 히트맵(16×16) 오버레이
- 측정 도구 6종 (이동, 박스줌, 자유 줄자, 45° 스냅, 코너↔코너 스냅, 엣지↔엣지 스냅, 3점 각도)
- 뷰어에 열린 레이어들을 표준 `.oas` 파일로 `다른 이름으로 저장` 기능 추가

### `7f4a44f` — MEBES 12.2 파일명 규칙, MEBES 뷰어 & Job Deck(`.jb`) 뷰어
- MEBES 표준 **12.2 파일명 규칙**(이름 최대 12자 + 확장자 2자) 검증 및 자동 맞춤 기능 추가
- `JobDeckParser` 구현 (`.jb`/`.job` 파싱 및 Batch 결과에서 `mask_job.jb` 자동 생성)
- HTML5 Canvas 2D MEBES / Job Deck 뷰어 및 CLI `--view`, `--view-job` 추가

### `0b87eca` — 내장 GUI 스튜디오, 다중 레이어 Batch 텍스트 모드 & GDS 스캐너
- `BatchRunner` 구현 (`batch.txt` 기반 다중 레이어 일괄 변환, 사용자 지정 출력 파일명, `1:0+2:0` 병합 지원)
- GDS 셀/레이어 자동 스캐너 (`--scan`, `--gen-batch`)
- 크로스 플랫폼 내장 로컬 HTTP GUI 서버 (`GuiServer`, 인자 없이 실행 시 자동 오픈)

### `4a61923` — 최초 구현: GDSII → MEBES (Mode 4 / Mode 5) Fracturing 엔진 & CI
- 순수 C++20 GDSII 바이너리 리더(`BOUNDARY`/`BOX`/`PATH`/`SREF`/`AREF`), 계층 Flattener
- Horizontal Scanline 사다리꼴 Fracturer + 인접 사다리꼴 병합 + Stripe Slicer
- MEBES Mode 4(16-bit) / Mode 5(32-bit) 2048-byte 섹터 바이너리 라이터 & 검증용 리더
- CMake 빌드, 단위·통합 테스트 스위트, GitHub Actions 멀티 OS(Windows/Linux/macOS) 자동 빌드 구성
