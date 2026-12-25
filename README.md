# Fracturing (`gds2mebes`)

C++20 기반의 **GDSII → MEBES (Mode 4 / Mode 5)** 마스크 데이터 준비(Mask Data Preparation) Fracturing 도구 및 **MEBES / Job Deck 통합 뷰어**입니다.
외부 라이브러리 의존성 없이 **Windows / Linux / macOS**에서 단일 실행 파일로 **GUI / Viewer / Batch / CLI** 모두 사용할 수 있습니다.

## 주요 기능

1. **MEBES & Job Deck 통합 뷰어 (`--view`, `--view-job` 또는 GUI 내 뷰어 탭)**
   - **단일 MEBES 뷰어**: `.00`/`.01` MEBES 파일을 HTML5 Canvas 2D 벡터로 렌더링 — 마우스 휠 줌/팬, **Rectangle·Parallelogram·Trapezoid 색상 구분**, **분할 외곽선**, **Stripe 경계선**, 실시간 **µm / AU 좌표** 표시
   - **Job Deck (`.jb` / `.job`) 뷰어**: 마스크 플레이트 위에 배치된 여러 MEBES 패턴과 배열(`COLS × ROWS`, `PITCH`)을 한 화면에 렌더링, 패턴별 ON/OFF 토글 및 Job Deck 소스 확인
2. **MEBES 12.2 표준 파일명 규칙 지원**
   - 파일명 **최대 12자 + 2자 확장자** (예: `MASK_M1_L01.01`, `MASK_POLY.05`) 자동 생성, 실시간 규칙 검증 및 원클릭 자동 맞춤
3. **초보자 친화적 내장 GUI (`gds2mebes` 더블클릭 또는 `--gui`)**
   - GDS 파일 드래그 앤 드롭 → 셀/레이어 자동 스캔 → 표 또는 `batch.txt`로 출력 파일명 편집 → 일괄 Fracturing + **Job Deck(`.jb`) 자동 생성** → 뷰어로 즉시 확인
4. **Batch 텍스트 일괄 변환 (`--batch`)**
   - 단일 레이어(`1:0`), 다중 레이어 병합(`1:0+2:0`), 전체 데이터타입(`10:*`) 일괄 처리

## 빌드 및 테스트

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## 사용법

### 1. GUI & 뷰어 실행

```bash
# GUI 스튜디오 실행 (Windows에서는 gds2mebes.exe 더블클릭)
./build/gds2mebes

# MEBES 파일을 바로 뷰어로 열기
./build/gds2mebes --view ./mebes_out/MASK_M1_L01.01

# Job Deck(.jb) 파일을 바로 뷰어로 열기
./build/gds2mebes --view-job ./mebes_out/mask_job.jb
```

### 2. Batch 텍스트 일괄 변환

```bash
# 1) GDS 스캔 및 12.2 규칙 batch.txt 자동 생성
./build/gds2mebes --scan design.gds --gen-batch batch.txt

# 2) batch.txt 일괄 변환 실행
./build/gds2mebes --batch batch.txt
```

`batch.txt` 예시 ([examples/sample_batch.txt](examples/sample_batch.txt)), Job Deck 예시 ([examples/sample_job.jb](examples/sample_job.jb))를 참고하세요.
