# Fracturing (`gds2mebes`)

C++20 기반의 **GDSII → MEBES (Mode 4 / Mode 5)** 마스크 데이터 준비(Mask Data Preparation) Fracturing 도구입니다.
외부 라이브러리 의존성 없이 **Windows / Linux / macOS**에서 단일 실행 파일로 **GUI / Batch / CLI** 모두 사용할 수 있습니다.

## 주요 기능

1. **초보자 친화적 내장 GUI (`--gui` 또는 더블클릭)**
   - 실행 파일을 인자 없이 실행(또는 `--gui`)하면 기본 브라우저에 **GDS2MEBES Studio**가 자동으로 열립니다.
   - GDS 파일을 드래그 앤 드롭하면 **셀과 레이어 목록이 자동 스캔**되어 표로 채워집니다.
   - 각 레이어별 **MEBES 출력 파일명**과 패턴 이름을 자유롭게 편집하고, `batch.txt` 불러오기/저장 및 일괄 변환·다운로드·검사를 할 수 있습니다.
2. **Batch 텍스트 일괄 변환 (`--batch`)**
   - `batch.txt` 파일에 여러 레이어와 사용자 지정 출력 파일명을 적어 한 번에 수십~수백 개 레이어를 일괄 Fracturing할 수 있습니다.
   - 단일 레이어(`1:0`)뿐 아니라 다중 레이어 병합(`1:0+2:0`), 전체 데이터타입(`10:*`)도 지원합니다.
3. **핵심 Fracturing 엔진**
   - **GDSII Reader & Flattener**: `BOUNDARY`, `BOX`, `PATH`, `SREF`, `AREF` 완전 지원
   - **Scanline Fracturer**: 오목 다각형, 대각선, 임의 각도 다각형을 수평 사다리꼴로 분할 + 인접 사다리꼴 병합
   - **Stripe Slicer**: 지정된 Stripe 높이(기본 1024 AU) 수평 절단 및 E-beam 순서 정렬
   - **MEBES Mode 4/5 Writer & Reader**: 2048-byte 섹터 정렬, Pattern Header, Stripe Directory, `Rectangle`/`Parallelogram`/`Trapezoid` 자동 분류

## 빌드 및 테스트

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## 사용법

### 1. GUI 모드 (초보자 추천)

```bash
# 인자 없이 실행하거나 --gui 옵션으로 실행 (Windows에서는 gds2mebes.exe 더블클릭)
./build/gds2mebes
# 또는
./build/gds2mebes --gui --port 8765
```

### 2. Batch 텍스트 모드 (다중 레이어 일괄 변환)

GDS 파일을 스캔해서 샘플 `batch.txt`를 자동 생성한 뒤, 원하는 출력 파일명으로 수정해서 실행할 수 있습니다:

```bash
# 1) GDS 레이어 스캔 및 batch.txt 자동 생성
./build/gds2mebes --scan design.gds --gen-batch batch.txt

# 2) batch.txt 편집 후 일괄 변환 실행
./build/gds2mebes --batch batch.txt
```

`batch.txt` 예시 ([examples/sample_batch.txt](examples/sample_batch.txt)):

```text
input = design.gds
output_dir = ./mebes_out
top = TOP_CELL
mode = 5
au = 0.001
stripe = 1024

# 레이어[:DT], 출력파일명 [, 패턴이름] [, Mode] [, AU] [, Stripe]
1:0,       mask_metal1.mebes,     METAL1
2:0,       mask_via1.mebes,       VIA1
1:0+2:0,   mask_m1_v1_merged.mebes, M1_V1
10:*,      mask_poly_fine.mebes,  POLY, 5, 0.0005, 512
```

### 3. 단일 레이어 CLI 변환 & MEBES 검사

```bash
# 단일 변환
./build/gds2mebes -i input.gds -o my_custom_mask.mebes -m 5 -a 0.001 -s 1024 -l 1:0

# MEBES 파일 검사
./build/gds2mebes --inspect my_custom_mask.mebes --dump-figures
```
