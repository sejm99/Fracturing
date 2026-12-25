# Mask Studio (`gds2mebes`)

C++20 기반의 **GDSII → MEBES (Mode 4 / Mode 5)** 마스크 데이터 준비(Mask Data Preparation) Fracturing 도구 및 **멀티 포맷 CAD 뷰어(GDS / OASIS / MEBES / Job Deck)**입니다.
외부 라이브러리 의존성 없이 **Windows / Linux / macOS**에서 단일 실행 파일로 **GUI / CAD Viewer / Batch / CLI** 모두 사용할 수 있습니다.

## 주요 기능

1. **멀티 포맷 오버랩 CAD 뷰어 (`멀티 포맷 CAD 뷰어` 탭 / `--view` / `--view-job`)**
   - **GDSII (`.gds`), OASIS (`.oas`), MEBES (`.00`/`.01`), Job Deck (`.jb`/`.job`)** 파일을 여러 개 동시에 열어 레이어별로 **오버랩(겹쳐 보기)** 가능
   - 레이어별 색상·투명도·ON/OFF 토글, MEBES 타입별 색상(Rect/Para/Trap), Stripe 경계선 표시
   - **칩 면적 & 패턴 덴시티 분석**: Chip Size/Area, Pattern Area, Global Density(%) 및 **16×16 로컬 덴시티 히트맵** 오버레이
   - **전문 측정 도구**:
     - `🖐 이동` / `🔍 박스 줌` / 휠 줌 / 전체 맞춤
     - `📏 자유 줄자` (`D`, `ΔX`, `ΔY`, 각도)
     - `📐 45°/90° 스냅 줄자` (0°/45°/90°/135° 자동 스냅)
     - `🎯 코너-투-코너 (Corner-to-Corner)` (도형 꼭짓점 자동 자석 스냅)
     - `↔ 엣지-투-엣지 (Edge-to-Edge)` (도형 변 자동 스냅 수직 거리)
     - `∠ 3점 각도 측정` (내각/보각 표시)
   - **다른 이름으로 저장 (`.oas`)**: 뷰어에 열린 GDS / MEBES / Job Deck / OASIS 레이어들을 **SEMI P39 OASIS (`.oas`)** 파일로 저장 (다운로드 또는 로컬 경로 직접 저장)
2. **MEBES 12.2 표준 파일명 규칙 지원**
   - 파일명 **최대 12자 + 2자 확장자** (예: `MASK_M1_L01.01`) 자동 생성, 실시간 규칙 검증 및 원클릭 자동 맞춤
3. **초보자 친화적 Batch 일괄 변환 (`--batch` & GUI)**
   - GDS 레이어 자동 스캔 → 표 또는 `batch.txt` 편집 → 다중 레이어 일괄 Fracturing + **Job Deck (`.jb`)** 자동 생성

## 빌드 및 테스트

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## 사용법

```bash
# 1) 멀티 포맷 CAD 뷰어 실행 (Windows: mask_viewer.exe 더블클릭)
./build/mask_viewer
./build/mask_viewer design.gds
./build/mask_viewer --view-job ./mebes_out/mask_job.jb

# 2) GDS → MEBES Fracturing 실행 (Windows: mask_fracture.exe 더블클릭)
./build/mask_fracture

# Batch 텍스트 일괄 변환 (CLI)
./build/mask_fracture --scan design.gds --gen-batch batch.txt
./build/mask_fracture --batch batch.txt

# 칩 면적 & 패턴 덴시티 텍스트 리포트 출력 (등분 또는 µm 고정 윈도우)
./build/mask_viewer --density design.gds --density-out density_report.txt --grid 16
./build/mask_viewer --density design.gds --density-out density_100um.txt --window 100
```

## 만든이 & 저작권 (Author & Copyright)

- **Copyright © DB HiTek Mask팀 서정민** (`jungmin.seo@dbhitek.com` / `sejm21@gmail.com`)
- **Copyright © DB HiTek Mask Team — Jung-Min Seo** (`jungmin.seo@dbhitek.com` / `sejm21@gmail.com`)

