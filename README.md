# Fracturing (`gds2mebes`)

C++20 기반의 **GDSII → MEBES (Mode 4 / Mode 5)** 마스크 데이터 준비(Mask Data Preparation) Fracturing 도구입니다.

## 아키텍처 파이프라인

1. **GDSII Binary Reader** ([gds_reader.hpp](include/fracturing/gds_reader.hpp))
   - Big-Endian 레코드 파싱 및 IBM System/360 8-byte Real 디코딩
   - `BOUNDARY`, `BOX`, `PATH`, `SREF`, `AREF` 지원
2. **Hierarchy Flattener** ([gds_flattener.hpp](include/fracturing/gds_flattener.hpp))
   - `SREF`/`AREF` 재귀 전개 (반사·확대·회전·이동 아핀 변환)
   - `PATH` → 닫힌 `Polygon` 확장 (`pathtype` 0, 1, 2, 4 지원)
   - 레이어/데이터타입 필터링 및 GDS DBU → MEBES Address Unit 스케일링
3. **Polygon-to-Trapezoid Fracturer** ([fracturer.hpp](include/fracturing/fracturer.hpp))
   - Horizontal Scanline(Even-Odd parity) 기반 수평 사다리꼴 분할
   - 오목 다각형, 대각선, 임의 각도 다각형 지원 및 인접 동일 기울기 사다리꼴 병합(Coalescing)
4. **Stripe Slicer** ([stripe_slicer.hpp](include/fracturing/stripe_slicer.hpp))
   - 지정된 Stripe 높이(기본 1024 AU) 경계에서 수평 절단 및 Stripe 로컬 Y 좌표 정규화
   - E-beam writing 순서(X → Y) 정렬
5. **MEBES Mode 4/5 Binary Writer & Reader** ([mebes_writer.hpp](include/fracturing/mebes_writer.hpp), [mebes_reader.hpp](include/fracturing/mebes_reader.hpp))
   - 2048-byte 섹터 정렬, Pattern Header, Stripe Directory, 16-bit Big-Endian Word 스트림
   - 프리미티브 자동 분류: `Rectangle`, `Parallelogram`, `Trapezoid`
   - Mode 4 (16-bit 컴팩트 좌표) 및 Mode 5 (32-bit 확장 좌표) 지원

## 빌드 및 테스트

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## 사용법

### GDSII → MEBES 변환

```bash
./build/gds2mebes -i input.gds -o output.mebes \
  --mode 5 \
  --au 0.001 \
  --stripe 1024 \
  --layer 1:0
```

### MEBES 파일 검사(Inspect)

```bash
./build/gds2mebes --inspect output.mebes --dump-figures
```
