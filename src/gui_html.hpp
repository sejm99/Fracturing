#pragma once

namespace fracturing {

// Embedded single-page GUI application (HTML + CSS + JS) for gds2mebes
// Includes:
//  1) GDS -> MEBES Batch Studio (12.2 naming + Job Deck auto-generation)
//  2) Multi-Format Overlay CAD Viewer (GDS / OASIS / MEBES / Job Deck)
//     with Chip Area & Density Heatmap, Full Measurement Tools, and Save As OASIS (.oas)
inline constexpr const char* kGuiIndexHtml = R"HTML(<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="UTF-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0" />
<title>Mask Studio — Fracturing &amp; Multi-Format CAD Viewer</title>
<style>
  :root {
    --bg: #0b0f17;
    --card: #121824;
    --card2: #1a2334;
    --border: #263248;
    --text: #e2e8f0;
    --muted: #8b9bb4;
    --accent: #38bdf8;
    --accent2: #0284c7;
    --ok: #22c55e;
    --err: #ef4444;
    --warn: #f59e0b;
    --right-dock-w: 365px;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0; font-family: "Segoe UI", -apple-system, BlinkMacSystemFont, Roboto, sans-serif;
    background: var(--bg); color: var(--text); line-height: 1.4; font-size: 12.5px;
    min-height: 100vh; display: flex; flex-direction: column;
  }
  header {
    position: sticky; top: 0; z-index: 60;
    display: flex; align-items: center; justify-content: space-between; flex-wrap: wrap; gap: 8px;
    padding: 6px 14px; background: #080c13; border-bottom: 1px solid var(--border);
    min-height: 40px; box-shadow: 0 2px 10px rgba(0,0,0,0.35);
  }
  .viewer-top-menu {
    position: sticky; top: var(--header-h, 40px); z-index: 50;
    box-shadow: 0 4px 14px rgba(0,0,0,0.45);
  }
  header h1 { margin: 0; font-size: 14.5px; font-weight: 700; display: flex; align-items: center; gap: 8px; letter-spacing: -0.01em; }
  .badge {
    font-size: 10.5px; padding: 2px 7px; border-radius: 3px;
    background: rgba(56,189,248,0.12); border: 1px solid rgba(56,189,248,0.28); color: var(--accent); font-weight: 600;
  }
  .nav-tabs { display: flex; gap: 4px; }
  .nav-tab {
    background: transparent; border: 1px solid transparent; color: var(--muted);
    padding: 4px 11px; border-radius: 4px; font-size: 12px; font-weight: 600; cursor: pointer;
    display: inline-flex; align-items: center; gap: 5px;
  }
  .nav-tab:hover { color: var(--text); background: rgba(255,255,255,0.04); }
  .nav-tab.active { background: var(--accent2); border-color: var(--accent); color: #fff; }
  main {
    width: 100%; max-width: none; margin: 0; padding: 8px 10px 12px;
    display: flex; flex-direction: column; gap: 10px; flex: 1;
  }
  .card {
    background: var(--card); border: 1px solid var(--border); border-radius: 5px;
    padding: 12px 14px;
  }
  .card-title {
    display: flex; align-items: center; justify-content: space-between; flex-wrap: wrap; gap: 8px;
    margin: 0 0 10px; font-size: 13.5px; font-weight: 700;
  }
  .step-num {
    display: inline-flex; align-items: center; justify-content: center;
    width: 20px; height: 20px; border-radius: 3px; background: var(--accent2);
    color: #fff; font-size: 11px; margin-right: 7px; font-weight: 700;
  }
  .dropzone {
    border: 1.5px dashed var(--border); border-radius: 5px; padding: 16px;
    text-align: center; cursor: pointer; transition: all .15s; background: rgba(11,15,23,0.55);
  }
  .dropzone:hover, .dropzone.dragover { border-color: var(--accent); background: rgba(56,189,248,0.08); }
  .row { display: flex; flex-wrap: wrap; gap: 6px; align-items: center; }
  .grid-4 { display: grid; grid-template-columns: repeat(auto-fit, minmax(165px, 1fr)); gap: 8px; }
  label.field { display: flex; flex-direction: column; gap: 3px; font-size: 11.5px; color: var(--muted); }
  input[type="text"], input[type="number"], select, textarea {
    background: #090d14; color: var(--text); border: 1px solid var(--border);
    border-radius: 4px; padding: 5px 8px; font-size: 12px; font-family: inherit;
  }
  input:focus, select:focus, textarea:focus { outline: none; border-color: var(--accent); }
  textarea { font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; width: 100%; min-height: 180px; resize: vertical; }
  button {
    background: var(--card2); color: var(--text); border: 1px solid var(--border);
    border-radius: 4px; padding: 5px 10px; font-size: 11.5px; font-weight: 600;
    cursor: pointer; transition: all .12s;
    display: inline-flex; align-items: center; gap: 5px;
  }
  button:hover { border-color: var(--accent); background: #202c40; }
  button.primary { background: var(--accent2); border-color: #0ea5e9; color: #fff; }
  button.primary:hover { background: #0369a1; }
  button.success { background: #15803d; border-color: #16a34a; color: #fff; }
  button.success:hover { background: #166534; }
  button.danger { background: rgba(239,68,68,0.14); border-color: rgba(239,68,68,0.45); color: #fca5a5; }
  button.danger:hover { background: rgba(239,68,68,0.25); }
  button.small { padding: 3px 7px; font-size: 11px; }
  button.tool-btn { background: #131b2b; padding: 4px 8px; font-size: 11.5px; border-color: #263248; }
  button.tool-btn:hover { border-color: var(--accent); color: #fff; }
  button.tool-btn.active { background: var(--accent2); border-color: var(--accent); color: #fff; box-shadow: inset 0 0 0 1px rgba(255,255,255,0.15); }
  button:disabled { opacity: 0.5; cursor: not-allowed; }
  .svg-ico { width: 13px; height: 13px; flex-shrink: 0; stroke: currentColor; fill: none; stroke-width: 1.8; stroke-linecap: round; stroke-linejoin: round; }
  .tabs { display: flex; gap: 4px; margin-bottom: 8px; border-bottom: 1px solid var(--border); padding-bottom: 6px; }
  .tab { background: transparent; border: 1px solid transparent; color: var(--muted); }
  .tab.active { background: rgba(56,189,248,0.14); border-color: rgba(56,189,248,0.35); color: var(--accent); }
  table { width: 100%; border-collapse: collapse; font-size: 12px; }
  th, td { padding: 6px 7px; border-bottom: 1px solid var(--border); text-align: left; }
  th { color: var(--muted); font-weight: 600; font-size: 11px; background: rgba(9,13,20,0.65); }
  td input[type="text"], td input[type="number"], td select { width: 100%; padding: 3px 6px; font-size: 11.5px; }
  .status-ok { color: var(--ok); font-weight: 700; }
  .status-err { color: var(--err); font-weight: 700; }
  .status-warn { color: var(--warn); font-weight: 600; font-size: 11px; }
  .info-bar {
    display: flex; flex-wrap: wrap; gap: 14px; margin-top: 8px; padding: 7px 11px;
    background: rgba(56,189,248,0.08); border: 1px solid rgba(56,189,248,0.25);
    border-radius: 4px; font-size: 12px;
  }
  .hidden { display: none !important; }
  .muted { color: var(--muted); font-size: 11.5px; }

  /* Pro EDA CAD Viewer Workbench Layout & Draggable Splitter */
  .viewer-grid { display: grid; grid-template-columns: 1fr 6px var(--right-dock-w); gap: 0; align-items: stretch; }
  .viewer-grid.layout-right-1 { grid-template-columns: 1fr 6px var(--right-dock-w); }
  .viewer-grid.layout-right-2 { grid-template-columns: 1fr 6px 640px; }
  .viewer-grid.layout-bottom-grid, .viewer-grid.right-empty { grid-template-columns: 1fr; }
  .viewer-grid.layout-bottom-grid .eda-splitter, .viewer-grid.right-empty .eda-splitter { display: none; }
  body.panel-dragging .viewer-grid.right-empty { grid-template-columns: 1fr 6px 220px; }
  @media (max-width: 1200px) { .viewer-grid.layout-right-2 { grid-template-columns: 1fr; } .viewer-grid.layout-right-2 .eda-splitter { display: none; } }
  @media (max-width: 1024px) { .viewer-grid, .viewer-grid.layout-right-1 { grid-template-columns: 1fr; } .eda-splitter { display: none; } }
  .eda-splitter {
    cursor: col-resize; background: transparent; position: relative; transition: background 0.15s;
  }
  .eda-splitter::after {
    content: ""; position: absolute; top: 50%; left: 2px; width: 2px; height: 36px;
    transform: translateY(-50%); background: var(--border); border-radius: 2px;
  }
  .eda-splitter:hover, .eda-splitter.active { background: rgba(56,189,248,0.22); }
  .eda-splitter:hover::after, .eda-splitter.active::after { background: var(--accent); }
  .canvas-box {
    display: flex; flex-direction: column; background: #06090f;
    border: 1px solid var(--border); border-radius: 4px; overflow: hidden; position: relative;
  }
  .viewer-toolbar {
    display: flex; flex-wrap: wrap; gap: 5px; align-items: center; justify-content: space-between;
    padding: 5px 8px; background: #0f1520; border-bottom: 1px solid var(--border); font-size: 11.5px;
  }
  .viewer-toolbar label { display: inline-flex; align-items: center; gap: 4px; cursor: pointer; color: #cbd5e1; font-size: 11px; }
  .canvas-stage { position: relative; flex: 1; display: flex; min-height: 0; }
  #viewerCanvas { width: 100%; height: calc(100vh - 215px); min-height: 520px; display: block; background: #05080f; }
  .inspect-hud {
    position: absolute; left: 30px; bottom: 10px; z-index: 15;
    background: rgba(11, 16, 26, 0.94); border: 1px solid rgba(56,189,248,0.55);
    border-radius: 4px; padding: 7px 10px; font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
    font-size: 11px; color: #e2e8f0; max-width: 520px; max-height: calc(100vh - 250px); overflow-y: auto;
    box-shadow: 0 4px 16px rgba(0,0,0,0.5);
  }
  .hud-prop-row {
    display: flex; align-items: center; gap: 3px; flex-wrap: wrap; margin-top: 3px; pointer-events: auto;
  }
  .hud-num {
    width: 64px; padding: 1px 4px; font-size: 10.5px; font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
    background: #0f172a; color: #f8fafc; border: 1px solid #334155; border-radius: 3px; text-align: right;
  }
  .hud-num:focus { outline: none; border-color: #38bdf8; background: #1e293b; }
  .hud-apply-btn {
    padding: 1px 5px; font-size: 9.5px; line-height: 1.3;
  }
  .hud-verts-box {
    margin-top: 5px; padding: 5px 6px; background: rgba(15, 23, 42, 0.85);
    border: 1px solid #263248; border-radius: 3px; pointer-events: auto;
  }
  .hud-verts-list {
    max-height: 136px; overflow-y: auto; display: flex; flex-direction: column; gap: 3px;
    scrollbar-color: #334155 #0b1120; scrollbar-width: thin;
  }
  .hud-vert-row {
    display: flex; align-items: center; gap: 4px; font-size: 10.5px;
  }
  .viewer-statusbar {
    display: flex; flex-wrap: wrap; justify-content: space-between; gap: 10px;
    padding: 4px 10px; background: #0b101a; border-top: 1px solid var(--border);
    font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; font-size: 11px; color: var(--muted);
  }
  .sidebar {
    background: #0f1521; border: 1px solid var(--border); border-radius: 4px;
    padding: 8px; display: flex; flex-direction: column; gap: 8px;
    max-height: calc(100vh - 130px); overflow-y: auto;
    scrollbar-color: #334155 #0b1120; scrollbar-width: thin;
    transition: border-color 0.15s, background 0.15s;
  }
  #overlayLayerList, #measurementsList {
    scrollbar-color: #334155 #0b1120; scrollbar-width: thin;
  }
  .sidebar.grid-tiles {
    display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 8px;
    align-content: start; max-height: none; overflow-y: visible;
  }
  .sidebar.dock-empty { display: none; }
  body.panel-dragging .sidebar.dock-empty {
    display: flex; align-items: center; justify-content: center; min-height: 200px;
    border: 2px dashed rgba(56,189,248,0.55); background: rgba(56,189,248,0.06);
  }
  .dock-bottom {
    background: #0f1521; border: 1px solid var(--border); border-radius: 4px; padding: 8px;
    display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 8px; align-content: start;
    transition: border-color 0.15s, background 0.15s, min-height 0.15s;
  }
  .dock-bottom.dock-empty {
    display: flex; align-items: center; justify-content: center;
    padding: 5px 12px; min-height: 30px;
    background: rgba(15,21,33,0.45); border: 1px dashed rgba(148,163,184,0.28);
  }
  body.panel-dragging .dock-bottom.dock-empty {
    min-height: 70px; border: 2px dashed rgba(56,189,248,0.75); background: rgba(56,189,248,0.09);
  }
  .dock-zone.dock-hover {
    border-color: var(--accent) !important;
    background: rgba(56,189,248,0.14) !important;
    box-shadow: 0 0 0 2px rgba(56,189,248,0.35);
  }
  .dock-placeholder { color: var(--muted); font-size: 11.5px; pointer-events: none; user-select: none; }
  .dock-zone:not(.dock-empty) .dock-placeholder { display: none; }
  @media (max-width: 720px) { .sidebar.grid-tiles, .dock-bottom { grid-template-columns: 1fr; } }
  .panel-sec {
    background: #131a28; border: 1px solid var(--border); border-radius: 4px; padding: 8px 9px;
    transition: border-color 0.15s, box-shadow 0.15s, opacity 0.15s;
  }
  .panel-sec.dragging { opacity: 0.45; border-style: dashed; }
  .panel-sec.drag-over { border-color: var(--accent); box-shadow: 0 0 0 2px rgba(56,189,248,0.35); }
  .panel-sec h3 {
    margin: 0 0 7px; padding-bottom: 5px; border-bottom: 1px solid rgba(38,50,72,0.85);
    font-size: 11.5px; font-weight: 700; color: var(--accent); display: flex; justify-content: space-between; align-items: center; gap: 6px; cursor: grab;
    text-transform: none;
  }
  .drag-handle {
    cursor: grab; color: var(--muted); padding: 0 4px 0 0; user-select: none; font-size: 12px; letter-spacing: -1px;
  }
  .drag-handle:active, .panel-sec h3:active { cursor: grabbing; }
  #navCanvas {
    width: 100%; height: 145px; display: block; background: #05080f;
    border: 1px solid var(--border); border-radius: 3px; cursor: crosshair;
  }
  .kv { display: flex; justify-content: space-between; font-size: 12px; padding: 3px 0; border-bottom: 1px solid rgba(51,65,85,0.4); }
  .kv span:first-child { color: var(--muted); }
  .layer-item {
    display: flex; flex-direction: column; gap: 5px; padding: 7px 8px;
    border: 1px solid var(--border); border-radius: 7px; background: rgba(15,23,42,0.7); font-size: 11.5px;
  }
  .meas-item {
    display: flex; justify-content: space-between; align-items: center; gap: 6px;
    padding: 5px 7px; border-radius: 6px; background: rgba(250,204,21,0.08);
    border: 1px solid rgba(250,204,21,0.25); font-size: 11.5px; font-family: monospace;
  }
  .modal-bg {
    position: fixed; inset: 0; background: rgba(0,0,0,0.65); display: flex;
    align-items: center; justify-content: center; z-index: 100; padding: 20px;
  }
  .modal {
    background: var(--card); border: 1px solid var(--border); border-radius: 12px;
    max-width: 520px; width: 100%; padding: 20px 24px;
  }
  pre {
    background: #0b1120; padding: 8px; border-radius: 6px; overflow: auto;
    font-size: 11px; border: 1px solid var(--border); max-height: 160px; margin: 0;
  }
</style>
</head>
<body>
<header>
  <h1>
    <span id="appTitleText">Mask Studio</span>
    <span id="appBadgeText" class="badge">GDS · OASIS · MEBES · Job Deck · CAD Viewer</span>
  </h1>
  <div class="nav-tabs">
    <button id="navConvert" class="nav-tab active" onclick="switchMainView('convert')">GDS → MEBES 변환</button>
    <button id="navViewer" class="nav-tab" onclick="switchMainView('viewer')">멀티 포맷 CAD 뷰어</button>
    <button id="navPgWork" class="nav-tab" onclick="switchMainView('pgwork')">PG Work (6단계)</button>
    <button id="navManual" class="nav-tab" onclick="switchMainView('manual')">📖 사용 매뉴얼</button>
  </div>
  <div class="row" style="gap:8px;">
    <div class="row" style="gap:2px;background:#0b1120;border:1px solid var(--border);border-radius:7px;padding:2px;" title="언어 전환 / Switch Language">
      <button id="langKoBtn" class="small" style="padding:2px 7px;font-size:11px;border:none;background:var(--accent);color:#0f172a;font-weight:700;" onclick="setLang('ko')">한국어</button>
      <button id="langEnBtn" class="small" style="padding:2px 7px;font-size:11px;border:none;background:transparent;color:var(--muted);" onclick="setLang('en')">EN</button>
    </div>
    <button id="btnExitApp" class="danger small" onclick="shutdownServer()">종료</button>
  </div>
</header>

<main>
  <!-- ==================== VIEW 1: CONVERTER ==================== -->
  <div id="viewConvert" style="display:flex;flex-direction:column;gap:16px;">
    <section class="card">
      <div class="card-title">
        <span><span class="step-num">1</span>GDSII 파일 불러오기</span>
        <span class="muted">파일을 올리면 셀과 레이어 목록이 자동으로 스캔됩니다</span>
      </div>
      <div id="gdsDrop" class="dropzone" onclick="document.getElementById('gdsFileInput').click()">
        <div style="font-size:14.5px;font-weight:600;">GDS 파일(.gds, .gds2)을 여기로 드래그하거나 클릭해서 선택하세요</div>
        <div class="muted" style="margin-top:4px;">또는 아래에 로컬 PC 경로를 직접 입력할 수도 있습니다</div>
        <input id="gdsFileInput" type="file" accept=".gds,.gds2,.gdsii" class="hidden" />
      </div>
      <div class="row" style="margin-top:10px;">
        <input id="localGdsPath" type="text" placeholder="로컬 GDS 파일 경로 (예: C:\data\chip.gds)" style="flex:1;min-width:250px;" />
        <button onclick="scanLocalPath()">경로 스캔</button>
        <button onclick="sendCurrentGdsToViewer()">원본 GDS 뷰어로 보내기</button>
      </div>
      <div id="gdsInfo" class="info-bar hidden"></div>
    </section>

    <section class="card">
      <div class="card-title">
        <span><span class="step-num">2</span>레이어별 MEBES 출력 설정 (12.2 파일명 &amp; Batch)</span>
        <div class="row">
          <button class="small" onclick="autoFormatAllNames()">12.2 이름 자동 맞춤</button>
          <button class="small" onclick="document.getElementById('batchFileInput').click()">batch.txt 불러오기</button>
          <input id="batchFileInput" type="file" accept=".txt,.csv,.cfg" class="hidden" />
          <button class="small" onclick="downloadBatchText()">batch.txt 저장</button>
        </div>
      </div>

      <div class="grid-4" style="margin-bottom:12px;">
        <label class="field">Top Cell
          <select id="topCell"><option value="">(자동 감지)</option></select>
        </label>
        <label class="field">출력 폴더 (Output Dir)
          <input id="outputDir" type="text" value="./mebes_out" />
        </label>
        <label class="field">기본 MEBES Mode
          <select id="defaultMode">
            <option value="5" selected>Mode 5 (32-bit 확장)</option>
            <option value="4">Mode 4 (16-bit 컴팩트)</option>
          </select>
        </label>
        <label class="field">기본 Address Unit (µm)
          <input id="defaultAu" type="number" step="0.0001" value="0.001" />
        </label>
        <label class="field">마스크 배율 (Scale)
          <select id="defaultScale">
            <option value="1" selected>1X (Wafer 원본)</option>
            <option value="4">4X (ASML Reticle)</option>
            <option value="5">5X (Stepper)</option>
            <option value="2">2X</option>
          </select>
        </label>
        <label class="field" title="각 엣지당 외곽(+)/내측(-) 바이어스 크기 (µm, 예: 0.005 = +5nm)">Sizing / Bias (µm)
          <input id="defaultBias" type="number" step="0.001" value="0" />
        </label>
        <label class="field">반전 (Mirror)
          <select id="defaultMirror">
            <option value="none" selected>없음</option>
            <option value="x">Mirror X (좌우 반전)</option>
            <option value="y">Mirror Y (상하 반전)</option>
            <option value="xy">Mirror XY (상하좌우)</option>
          </select>
        </label>
        <label class="field">기본 Stripe Height (AU)
          <input id="defaultStripe" type="number" step="64" value="1024" />
        </label>
        <label class="field">인접 사다리꼴 병합
          <select id="mergeAdjacent">
            <option value="true" selected>사용 (권장)</option>
            <option value="false">사용 안 함</option>
          </select>
        </label>
      </div>

      <div class="tabs">
        <button id="tabTableBtn" class="tab active" onclick="switchBatchTab('table')">표 편집기</button>
        <button id="tabTextBtn" class="tab" onclick="switchBatchTab('text')">Batch 텍스트 (batch.txt)</button>
      </div>

      <div id="tabTable">
        <div class="row" style="margin-bottom:8px;justify-content:space-between;">
          <div class="row">
            <button class="small" onclick="addJobRow()">+ 레이어 추가</button>
            <button class="small" onclick="toggleAllRows(true)">전체 선택</button>
            <button class="small" onclick="toggleAllRows(false)">전체 해제</button>
          </div>
          <span class="muted">MEBES 표준 12.2 규칙: <b>이름 최대 12자 + 확장자 2자</b> (예: <code>MASK_M1_L01.01</code>)</span>
        </div>
        <div style="overflow-x:auto;">
          <table>
            <thead>
              <tr>
                <th style="width:36px;">선택</th>
                <th style="width:110px;">레이어</th>
                <th>MEBES 출력 파일명 (12.2)</th>
                <th style="width:82px;">규칙</th>
                <th style="width:130px;">패턴 이름</th>
                <th style="width:80px;">Mode</th>
                <th style="width:85px;">AU (µm)</th>
                <th style="width:80px;">Stripe</th>
                <th style="width:52px;">삭제</th>
              </tr>
            </thead>
            <tbody id="jobsBody"></tbody>
          </table>
        </div>
      </div>

      <div id="tabText" class="hidden">
        <textarea id="batchTextarea" spellcheck="false"></textarea>
        <div class="row" style="margin-top:8px;">
          <button onclick="applyTextToTable()">텍스트 → 표에 반영</button>
          <button onclick="syncTableToText()">표 → 텍스트 새로고침</button>
        </div>
      </div>
    </section>

    <section class="card">
      <div class="card-title">
        <span><span class="step-num">3</span>일괄 Fracturing 실행 및 결과</span>
        <div class="row">
          <button id="openJobDeckBtn" class="hidden" onclick="openGeneratedJobDeckOverlay()">Job Deck(.jb) 오버랩 보기</button>
          <button id="dlJobDeckBtn" class="small hidden" onclick="downloadGeneratedJobDeck()">mask_job.jb 저장</button>
          <button id="runBtn" class="primary" onclick="runBatch()">일괄 Fracturing 실행</button>
        </div>
      </div>
      <div id="runStatus" class="muted">GDS 파일을 불러온 뒤 실행 버튼을 눌러주세요.</div>
      <div id="resultsWrap" class="hidden" style="margin-top:10px;overflow-x:auto;">
        <table>
          <thead>
            <tr>
              <th>상태</th>
              <th>레이어</th>
              <th>출력 파일</th>
              <th>Figures (R/P/T)</th>
              <th>Stripes</th>
              <th>크기</th>
              <th>작업</th>
            </tr>
          </thead>
          <tbody id="resultsBody"></tbody>
        </table>
      </div>
    </section>
  </div>

  <!-- ==================== VIEW 2: MULTI-FORMAT CAD VIEWER ==================== -->
  <div id="viewViewer" class="hidden" style="display:flex;flex-direction:column;gap:8px;">
    <!-- Top Command Bar: File, Save As, Panel Layout & Workspace -->
    <section class="card viewer-top-menu" style="padding:7px 10px;">
      <div class="row" style="justify-content:space-between;">
        <div class="row">
          <button class="primary" onclick="document.getElementById('overlayFileInput').click()" title="GDS / OASIS / MEBES / Job Deck 파일 열기 (다중 오버랩 지원)">
            <svg class="svg-ico" viewBox="0 0 24 24"><path d="M3 7v10a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2V9a2 2 0 0 0-2-2h-6l-2-2H5a2 2 0 0 0-2 2z"/></svg>
            <span>파일 오픈</span>
          </button>
          <input id="overlayFileInput" type="file" multiple class="hidden" />
          <button class="success" onclick="openExportOasModal()" title="열린 레이어를 OASIS (.oas) 파일로 저장">
            <svg class="svg-ico" viewBox="0 0 24 24"><path d="M19 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h11l5 5v11a2 2 0 0 1-2 2z"/><polyline points="17 21 17 13 7 13 7 21"/><polyline points="7 3 7 8 15 8"/></svg>
            <span>다른 이름으로 저장</span>
          </button>
          <button onclick="openXorModal()" title="두 레이어/DB 간 실시간 XOR 차이 비교 및 오류 마커 검출 (K2 Viewer)">
            <svg class="svg-ico" viewBox="0 0 24 24"><rect x="3" y="3" width="11" height="11" rx="1"/><rect x="10" y="10" width="11" height="11" rx="1"/></svg>
            <span>XOR 비교</span>
          </button>
          <button onclick="openMcdModal()" title="6인치 레티클 프레임 · Step-and-Repeat 배열 시각화 및 Job Deck(.jb) 생성 (MCD)">
            <svg class="svg-ico" viewBox="0 0 24 24"><rect x="3" y="3" width="18" height="18" rx="1"/><line x1="9" y1="3" x2="9" y2="21"/><line x1="15" y1="3" x2="15" y2="21"/><line x1="3" y1="9" x2="21" y2="9"/><line x1="3" y1="15" x2="21" y2="15"/></svg>
            <span>MCD 프레임</span>
          </button>
          <button onclick="openCdGuideModal()" title="마스크샵 전달용 CD 측정 좌표 가이드 (Job Deck / GDS 기준 · HTML 시트 & CSV)">
            <svg class="svg-ico" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><line x1="12" y1="3" x2="12" y2="7"/><line x1="12" y1="17" x2="12" y2="21"/><line x1="3" y1="12" x2="7" y2="12"/><line x1="17" y1="12" x2="21" y2="12"/><circle cx="12" cy="12" r="2"/></svg>
            <span>CD 가이드</span>
          </button>
          <button onclick="openCellDisplayModal()" title="셀 디스플레이 — 계층 구조(Hierarchy) 탐색 · 셀 내부 진입(Descend) · Top 위치 이동">
            <svg class="svg-ico" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="5" rx="1"/><rect x="14" y="10" width="7" height="5" rx="1"/><rect x="14" y="17" width="7" height="5" rx="1"/><path d="M6.5 8v11.5H14M6.5 12.5H14"/></svg>
            <span>셀 디스플레이</span>
          </button>
          <button class="small" onclick="captureCanvasPng()" title="현재 CAD 캔버스 화면을 PNG 이미지로 저장">
            <svg class="svg-ico" viewBox="0 0 24 24"><path d="M23 19a2 2 0 0 1-2 2H3a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h4l2-3h6l2 3h4a2 2 0 0 1 2 2z"/><circle cx="12" cy="13" r="4"/></svg>
            <span>PNG</span>
          </button>
          <button class="danger small" onclick="clearAllOverlayLayers()">전체 비우기</button>
          <div class="row" style="gap:4px;margin-left:4px;padding-left:8px;border-left:1px solid var(--border);">
            <span class="muted" style="font-size:11px;">패널 배치</span>
            <select id="panelLayoutMode" style="padding:3px 6px;font-size:11px;" onchange="setPanelLayout(this.value)" title="패널 배열 방식 변경 (패널을 우측↔하단으로 자유 드래그 가능)">
              <option value="right-1" selected>우측 1열</option>
              <option value="right-2">우측 바둑판 (2열)</option>
              <option value="bottom-grid">하단 바둑판 (2×2)</option>
              <option value="custom">사용자 드래그 배치</option>
            </select>
            <button class="small" style="padding:3px 6px;font-size:11px;" onclick="resetPanelLayout()" title="패널 배치 및 순서 초기화">↺ 배치</button>
            <button class="primary small" style="padding:3px 7px;font-size:11px;" onclick="openPrefsModal()" title="현재 패널 배치·언어·표시 옵션을 저장하거나 사용자 프로필을 불러옵니다">
              <svg class="svg-ico" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7"/><rect x="14" y="3" width="7" height="7"/><rect x="14" y="14" width="7" height="7"/><rect x="3" y="14" width="7" height="7"/></svg>
              <span>환경 저장</span>
            </button>
          </div>
        </div>
        <div class="row" style="flex:1;min-width:220px;max-width:420px;">
          <input id="overlayLocalPath" type="text" placeholder="로컬 파일 경로 (.gds, .oas, .00, .jb)" style="flex:1;" />
          <button class="small" onclick="addOverlayByPath()">경로 추가</button>
        </div>
      </div>
    </section>

    <div id="viewerGrid" class="viewer-grid layout-right-1">
      <!-- Left: Canvas + EDA Measurement Toolbars -->
      <div class="canvas-box" id="viewerDropArea">
        <!-- Row 1: Vector SVG Tool Selector -->
        <div class="viewer-toolbar">
          <div class="row" style="gap:4px;">
            <button id="tool_boxzoom" class="tool-btn active" onclick="setTool('boxzoom')" title="왼쪽 드래그 위→아래: 확대 / 아래→위: 축소 (단축키 Z)">
              <svg class="svg-ico" viewBox="0 0 24 24"><circle cx="11" cy="11" r="7"/><line x1="21" y1="21" x2="16.65" y2="16.65"/><line x1="11" y1="8" x2="11" y2="14"/><line x1="8" y1="11" x2="14" y2="11"/></svg>
              <span>줌 [Z]</span>
            </button>
            <button id="tool_pan" class="tool-btn" onclick="setTool('pan')" title="드래그 이동 / 우클릭 드래그로도 언제든 이동 (단축키 P)">
              <svg class="svg-ico" viewBox="0 0 24 24"><path d="M18 11V6a2 2 0 0 0-4 0v4"/><path d="M14 10V4a2 2 0 0 0-4 0v6"/><path d="M10 10.5V6a2 2 0 0 0-4 0v8"/><path d="M18 8a2 2 0 1 1 4 0v6a8 8 0 0 1-8 8h-2c-2.8 0-4.5-.86-5.99-2.34l-3.6-3.6a2 2 0 0 1 2.83-2.82L7 15"/></svg>
              <span>이동 [P]</span>
            </button>
            <button id="tool_inspect" class="tool-btn" onclick="setTool('inspect')" title="도형 클릭 속성 인스펙터 — Layer·크기·면적·좌표 확인 (단축키 Q)">
              <svg class="svg-ico" viewBox="0 0 24 24"><path d="M4 4l7.07 17 2.51-7.39L21 11.07z"/></svg>
              <span>선택 [Q]</span>
            </button>
            <button id="tool_ruler" class="tool-btn" onclick="setTool('ruler')" title="두 점 자유 거리 측정 (단축키 R)">
              <svg class="svg-ico" viewBox="0 0 24 24"><path d="M3 17l14-14 4 4L7 21H3v-4z"/><line x1="12" y1="8" x2="14" y2="10"/><line x1="9" y1="11" x2="11" y2="13"/></svg>
              <span>줄자 [R]</span>
            </button>
            <button id="tool_ruler45" class="tool-btn" onclick="setTool('ruler45')" title="0°/45°/90°/135° 스냅 측정 (단축키 4)">
              <svg class="svg-ico" viewBox="0 0 24 24"><polygon points="3 20 20 20 3 3 3 20"/></svg>
              <span>45° [4]</span>
            </button>
            <button id="tool_corner" class="tool-btn" onclick="setTool('corner')" title="원코너 — 꼭짓점 1개 클릭 시 좌표·내각·인접변 정보 표시 (단축키 C)">
              <svg class="svg-ico" viewBox="0 0 24 24"><polyline points="6 18 6 6 18 6"/><circle cx="6" cy="6" r="2.8"/></svg>
              <span>원코너 [C]</span>
            </button>
            <button id="tool_c2c" class="tool-btn" onclick="setTool('c2c')" title="코너 to 코너 — 꼭짓점 2개 클릭 거리 측정 (단축키 X)">
              <svg class="svg-ico" viewBox="0 0 24 24"><circle cx="6" cy="18" r="2.5"/><circle cx="18" cy="6" r="2.5"/><line x1="8" y1="16" x2="16" y2="8"/></svg>
              <span>코너↔코너 [X]</span>
            </button>
            <button id="tool_oneedge" class="tool-btn" onclick="setTool('oneedge')" title="원엣지 — 변(Edge) 1개 클릭 시 길이·방향·양끝/중심좌표 표시 (단축키 V)">
              <svg class="svg-ico" viewBox="0 0 24 24"><line x1="4" y1="12" x2="20" y2="12"/><line x1="4" y1="8" x2="4" y2="16"/><line x1="20" y1="8" x2="20" y2="16"/></svg>
              <span>원엣지 [V]</span>
            </button>
            <button id="tool_edge" class="tool-btn" onclick="setTool('edge')" title="엣지 to 엣지 — 변 2개 클릭 수직거리(CD/Space) 측정 (단축키 E)">
              <svg class="svg-ico" viewBox="0 0 24 24"><line x1="5" y1="4" x2="5" y2="20"/><line x1="19" y1="4" x2="19" y2="20"/><line x1="5" y1="12" x2="19" y2="12"/></svg>
              <span>엣지↔엣지 [E]</span>
            </button>
            <button id="tool_angle" class="tool-btn" onclick="setTool('angle')" title="3점 클릭 각도 측정 (단축키 A)">
              <svg class="svg-ico" viewBox="0 0 24 24"><polyline points="20 19 4 19 16 5"/><path d="M11 19a7 7 0 0 0-2-5"/></svg>
              <span>각도 [A]</span>
            </button>
            <button id="tool_marker" class="tool-btn" onclick="setTool('marker')" title="캔버스 클릭으로 원하는 위치에 마커 찍기 (단축키 M)">
              <svg class="svg-ico" viewBox="0 0 24 24"><path d="M12 21s-6-5.33-6-10a6 6 0 1 1 12 0c0 4.67-6 10-6 10z"/><circle cx="12" cy="11" r="2.2"/></svg>
              <span>마커 [M]</span>
            </button>
            <button id="btnLayerEditMode" class="tool-btn" onclick="toggleLayerEditMode()" title="레이어 편집 모드 ON/OFF — ON 시 마우스 도형 수정·사각형/다각형 그리기·일괄 편집 활성화">
              <svg class="svg-ico" viewBox="0 0 24 24"><path d="M12 20h9"/><path d="M16.5 3.5a2.1 2.1 0 0 1 3 3L7 19l-4 1 1-4Z"/></svg>
              <span id="btnLayerEditModeLabel">레이어 편집 OFF</span>
            </button>
            <button id="tool_drawrect" class="tool-btn" disabled style="opacity:0.4;cursor:not-allowed;" onclick="if(layerEditMode) setTool('drawrect')" title="드래그로 사각형(레탱글) 그리기 — 레이어 편집 ON 시 활성화 (단축키 B)">
              <svg class="svg-ico" viewBox="0 0 24 24"><rect x="4" y="4" width="16" height="16" rx="1"/></svg>
              <span>사각형 [B]</span>
            </button>
            <button id="tool_drawpoly" class="tool-btn" disabled style="opacity:0.4;cursor:not-allowed;" onclick="if(layerEditMode) setTool('drawpoly')" title="클릭으로 다각형 그리기 — 레이어 편집 ON 시 활성화 (단축키 N)">
              <svg class="svg-ico" viewBox="0 0 24 24"><polygon points="12 3 21 9 18 20 6 20 3 9"/></svg>
              <span>다각형 [N]</span>
            </button>
          </div>
          <div class="row" style="gap:4px;">
            <button class="small" onclick="undoLayerEdit()" title="실행 취소 (Ctrl+Z)">↶</button>
            <button class="small" onclick="redoLayerEdit()" title="다시 실행 (Ctrl+Y)">↷</button>
            <button class="small" onclick="zoomBy(1.3)" title="확대 (+)">+</button>
            <button class="small" onclick="zoomBy(1/1.3)" title="축소 (-)">-</button>
            <button class="small" onclick="fitView()" title="전체 맞춤 (F)">전체맞춤 [F]</button>
            <button class="small" onclick="clearMeasurements()" title="측정 지우기 (K)">지우기 [K]</button>
          </div>
        </div>
        <!-- Row 2: Display Overlays -->
        <div class="viewer-toolbar" style="background:#0b101a;padding:4px 8px;">
          <div class="row" style="gap:10px;">
            <label><input id="optOutline" type="checkbox" checked onchange="renderCanvas()" /> 외곽선[O]</label>
            <label><input id="optFill" type="checkbox" checked onchange="renderCanvas()" /> 채우기[I]</label>
            <label><input id="optMebesTypeColor" type="checkbox" onchange="renderCanvas()" /> MEBES색</label>
            <label><input id="optStripes" type="checkbox" onchange="renderCanvas()" /> Stripe[S]</label>
            <label><input id="optDensityMap" type="checkbox" onchange="toggleDensityMap()" /> 덴시티맵[D]</label>
            <label><input id="optAxis" type="checkbox" checked onchange="renderCanvas()" /> 원점/플레이트</label>
            <label><input id="optRulers" type="checkbox" checked onchange="renderCanvas()" /> 눈금자</label>
            <label><input id="optCrosshair" type="checkbox" onchange="renderCanvas()" /> 십자선[G]</label>
            <span style="display:inline-flex;align-items:center;gap:3px;padding-left:6px;border-left:1px solid var(--border);font-size:11px;" title="GDS/OASIS 셀 계층 표시 깊이 조절 (0=Top만+서브셀 박스, All=전체 전개)">
              <span class="muted">Depth</span>
              <button class="small" style="padding:0 5px;font-size:11px;" onclick="stepDisplayDepth(-1)">-</button>
              <select id="optDisplayDepth" style="padding:1px 4px;font-size:11px;" onchange="onDisplayDepthChange()">
                <option value="all" selected>All</option>
                <option value="0">0 (Top)</option>
                <option value="1">1</option>
                <option value="2">2</option>
                <option value="3">3</option>
                <option value="4">4</option>
                <option value="5">5</option>
              </select>
              <button class="small" style="padding:0 5px;font-size:11px;" onclick="stepDisplayDepth(1)">+</button>
            </span>
          </div>
          <span id="toolHint" class="muted">좌드래그 위→아래: 확대 / 아래→위: 축소 · 우드래그: 이동 · 휠: 줌</span>
        </div>
        <!-- Row 3: Interactive Layout Editor Bar (shown ONLY when Layer Edit Mode is ON) -->
        <div id="editQuickBar" class="viewer-toolbar hidden" style="background:rgba(15,23,42,0.96);border-top:1px solid rgba(52,211,153,0.45);padding:5px 8px;gap:8px;">
          <div class="row" style="gap:5px;align-items:center;flex-wrap:wrap;">
            <span style="color:#34d399;font-weight:700;font-size:11px;">✏ 편집 ON</span>
            <button id="eb_inspect" class="small" style="padding:2px 7px;font-size:10.5px;" onclick="setTool('inspect')" title="도형 선택·드래그 이동·변 스트레치·꼭짓점 수정 (Q)">선택/수정 [Q]</button>
            <span style="width:1px;height:14px;background:var(--border);margin:0 2px;"></span>
            <label style="display:flex;align-items:center;gap:4px;font-size:11px;">
              <span class="muted">레이어</span>
              <select id="editActiveLayer" style="padding:2px 5px;font-size:11px;max-width:165px;"></select>
            </label>
            <button class="small" style="padding:2px 6px;font-size:10.5px;" onclick="addNewLayerQuick()" title="새 Layer:DT 정의 및 추가 (셀 내부에서도 가능)">+ 새 레이어</button>
            <label style="display:flex;align-items:center;gap:4px;font-size:11px;">
              <span class="muted">그리드</span>
              <select id="editGridUm" style="padding:2px 5px;font-size:11px;">
                <option value="0">Off</option>
                <option value="0.001">1 nm</option>
                <option value="0.005">5 nm</option>
                <option value="0.01" selected>10 nm</option>
                <option value="0.05">50 nm</option>
                <option value="0.1">100 nm</option>
                <option value="0.5">0.5 µm</option>
                <option value="1">1 µm</option>
              </select>
            </label>
            <button class="small" style="padding:2px 6px;font-size:10.5px;" onclick="duplicateSelectedShapeQuick()" title="선택 도형 복제 (Ctrl+D)">복제</button>
            <button class="small" style="padding:2px 6px;font-size:10.5px;" onclick="rotateSelectedShape90()" title="90° 회전">↻ 90°</button>
            <button class="small" style="padding:2px 6px;font-size:10.5px;" onclick="flipSelectedShape('x')" title="좌우 반전">↔</button>
            <button class="small" style="padding:2px 6px;font-size:10.5px;" onclick="flipSelectedShape('y')" title="상하 반전">↕</button>
            <button class="danger small" style="padding:2px 6px;font-size:10.5px;" onclick="deleteSelectedShape()" title="선택 도형 삭제 (Delete)">삭제</button>
            <button class="success small" style="padding:2px 7px;font-size:10.5px;" onclick="openAddCellModal()" title="새 Cell 생성 및 Top 아래 배치 (SREF/배열)">+ 새 Cell</button>
            <button class="primary small" style="padding:2px 7px;font-size:10.5px;" onclick="openF3PropsModal()" title="도형/레이어/셀 속성 수정 &amp; 좌표로 폴리곤 그리기 (단축키 F3)">속성 [F3]</button>
            <button class="small" style="padding:2px 7px;font-size:10.5px;" onclick="openLayerEditModal()" title="Remap · Bias · Tone 반전 · Clip/Crop · Boolean">⚙ 일괄연산</button>
          </div>
          <span class="muted" style="font-size:10.5px;">도형 드래그=이동 · 꼭짓점(□)=수정 · 변(◇)=스트레치 · F3=속성/좌표 그리기</span>
        </div>
        <!-- Cell Descend Breadcrumb Banner (shown when viewing inside a subcell) -->
        <div id="cellViewBanner" class="viewer-toolbar hidden" style="background:rgba(30,58,138,0.45);border-top:1px solid #38bdf8;padding:4px 10px;justify-content:space-between;">
          <div class="row" style="gap:8px;align-items:center;">
            <span style="color:#7dd3fc;font-weight:700;font-size:11.5px;">📂 셀 내부 보기</span>
            <span id="cellViewBreadcrumb" style="font-family:monospace;font-size:11.5px;color:#f8fafc;">TOP</span>
          </div>
          <div class="row" style="gap:5px;">
            <button id="btnSaveCellEdits" class="success small" style="padding:2px 8px;font-size:10.5px;" onclick="saveDescendedCellEdits()" title="이 셀 내부의 변경사항을 원본 셀 정의 및 Top 모든 인스턴스에 반영">💾 셀 변경 적용</button>
            <button class="small" style="padding:2px 7px;font-size:10.5px;" onclick="locateCurrentCellInTop()">📍 Top에서 위치 보기</button>
            <button class="small" style="padding:2px 7px;font-size:10.5px;" onclick="ascendFromCell()">⬆ 상위 셀</button>
            <button class="primary small" style="padding:2px 7px;font-size:10.5px;" onclick="returnToTopCell()">🏠 Top 복귀</button>
          </div>
        </div>

        <div class="canvas-stage">
          <canvas id="viewerCanvas"></canvas>
          <div id="inspectHud" class="inspect-hud hidden"></div>
        </div>

        <div class="viewer-statusbar">
          <span id="statusLayers">레이어: 0개</span>
          <span id="statusCursor">X: 0.000 µm, Y: 0.000 µm</span>
          <span id="statusMove" style="color:var(--accent);">이동량: -</span>
          <span id="statusZoom">Scale: 1.00 px/µm</span>
        </div>
      </div>

      <!-- Draggable Vertical Splitter -->
      <div id="viewerSplitter" class="eda-splitter" title="드래그하여 우측 패널 폭 조절"></div>

      <!-- Right Dock (Draggable Panels) -->
      <aside id="viewerPanels" class="sidebar dock-zone" data-dock="right">
        <div class="dock-placeholder">➡ 여기에 놓으면 우측 패널에 배치됩니다</div>
        <!-- Panel 1: Navigation Minimap & Go-To Coordinate -->
        <div class="panel-sec draggable-panel" data-panel-id="nav" draggable="true">
          <h3>
            <span><span class="drag-handle" title="드래그하여 패널 순서 변경">⋮⋮</span>🧭 네비게이션</span>
            <div class="row" style="gap:4px;">
              <button class="small" style="padding:2px 6px;font-size:10.5px;" onclick="navJumpOrigin()" title="원점 (0, 0)으로 이동">원점</button>
              <button class="small" style="padding:2px 6px;font-size:10.5px;" onclick="fitView()" title="전체 영역 맞춤">전체</button>
            </div>
          </h3>
          <canvas id="navCanvas" title="클릭 또는 드래그하여 원하는 위치로 바로 이동"></canvas>
          <div class="row" style="gap:4px;margin-top:6px;align-items:center;font-size:11px;">
            <span class="muted">X</span>
            <input id="navGotoX" type="number" step="any" placeholder="0" style="width:70px;padding:2px 5px;font-size:11px;" onkeydown="if(event.key==='Enter') navGotoCoord();" />
            <span class="muted">Y</span>
            <input id="navGotoY" type="number" step="any" placeholder="0" style="width:70px;padding:2px 5px;font-size:11px;" onkeydown="if(event.key==='Enter') navGotoCoord();" />
            <span class="muted">µm</span>
            <button class="primary small" style="padding:2px 7px;font-size:10.5px;margin-left:auto;" onclick="navGotoCoord()">좌표 이동</button>
          </div>
          <!-- Bookmarks & XOR Diff Markers (K2 Viewer style) -->
          <div style="margin-top:8px;padding-top:7px;border-top:1px solid rgba(38,50,72,0.8);">
            <div class="row" style="justify-content:space-between;gap:4px;margin-bottom:5px;">
              <span style="font-size:11px;font-weight:700;color:var(--accent);">마커 / XOR (<span id="markerCountBadge">0</span>)</span>
              <div class="row" style="gap:3px;">
                <button id="btnMarkerMode" class="small" style="padding:1px 6px;font-size:10px;" onclick="toggleMarkerMode()" title="클릭 후 캔버스에서 원하는 위치를 좌클릭해 마커 찍기 (단축키 M)">+ 찍기[M]</button>
                <button class="small" style="padding:1px 5px;font-size:10px;" onclick="addMarkerAtInputCoord()" title="위 X, Y 입력 좌표에 바로 마커 찍기">좌표핀</button>
                <button class="small" style="padding:1px 5px;font-size:10px;" onclick="stepMarker(-1)" title="이전 마커로 이동">◀</button>
                <button class="small" style="padding:1px 5px;font-size:10px;" onclick="stepMarker(1)" title="다음 마커로 이동">▶</button>
                <button class="small" style="padding:1px 5px;font-size:10px;" onclick="document.getElementById('markerCsvInput').click()" title="CSV(X,Y,Label) 마커 불러오기">CSV↑</button>
                <input id="markerCsvInput" type="file" accept=".csv,.txt" class="hidden" onchange="importMarkersCsv(this)" />
                <button class="small" style="padding:1px 5px;font-size:10px;" onclick="exportMarkersCsv()" title="마커 목록 CSV 내보내기">CSV↓</button>
                <button class="danger small" style="padding:1px 5px;font-size:10px;" onclick="clearMarkers()" title="마커 및 XOR 초기화">×</button>
              </div>
            </div>
            <div id="markerList" style="display:flex;flex-direction:column;gap:3px;max-height:110px;overflow-y:auto;">
              <div class="muted" style="font-size:11px;">[+ 찍기[M]] 후 캔버스를 클릭하거나 좌표핀·Shift+클릭으로 마커를 찍으세요.</div>
            </div>
          </div>
        </div>

        <!-- Panel 2: Layer Info & Cell Hierarchy Tree -->
        <div class="panel-sec draggable-panel" data-panel-id="layers" draggable="true">
          <h3>
            <span style="display:inline-flex;align-items:center;gap:6px;">
              <span class="drag-handle" title="드래그하여 패널 순서 변경">⋮⋮</span>
              <button id="tabBtnLayers" class="small primary" style="padding:2px 7px;font-size:11px;" onclick="switchLayerCellTab('layers')">Layer Info (<span id="layerCountBadge">0</span>)</button>
              <button id="tabBtnCells" class="small" style="padding:2px 7px;font-size:11px;" onclick="switchLayerCellTab('cells')">Cell Tree (<span id="cellCountBadge">0</span>)</button>
            </span>
            <button id="btnClearCellHl" class="small hidden" style="padding:1px 6px;font-size:10px;" onclick="clearCellHighlight()" title="셀 하이라이트 해제">해제</button>
          </h3>
          <div id="overlayLayerList" style="display:flex;flex-direction:column;gap:6px;min-height:180px;height:480px;max-height:70vh;overflow-y:auto;resize:vertical;padding-right:2px;">
            <div class="muted">GDS, OASIS, MEBES, Job Deck 파일을 여러 개 추가해 겹쳐 볼 수 있습니다.</div>
          </div>
          <div id="cellHierarchyList" class="hidden" style="display:flex;flex-direction:column;gap:4px;min-height:180px;height:480px;max-height:70vh;overflow-y:auto;resize:vertical;padding-right:2px;font-size:11.5px;">
            <div class="muted">GDS 또는 OASIS 파일을 열면 Cell 계층 구조(트리)가 표시됩니다. 셀을 클릭하면 도면 위치가 하이라이트됩니다.</div>
          </div>
        </div>

        <!-- Panel 3: Chip Area & Pattern Density -->
        <div class="panel-sec draggable-panel" data-panel-id="density" draggable="true">
          <h3>
            <span><span class="drag-handle" title="드래그하여 패널 순서 변경">⋮⋮</span>칩 면적 &amp; 패턴 덴시티</span>
            <div class="row" style="gap:4px;">
              <select id="densityGridN" style="padding:2px 5px;font-size:11px;" onchange="onDensityModeChange()">
                <option value="8">8×8 등분</option>
                <option value="16" selected>16×16 등분</option>
                <option value="32">32×32 등분</option>
                <option value="um">크기 (µm)</option>
              </select>
              <button class="primary small" onclick="exportDensityReportTxt()">리포트 (.txt)</button>
            </div>
          </h3>
          <div id="densityUmRow" style="display:none;margin-bottom:8px;padding:6px 8px;background:#0d1322;border:1px solid var(--border);border-radius:6px;">
            <div class="row" style="gap:4px;align-items:center;font-size:11px;">
              <span class="muted">윈도우</span>
              <input id="densityWinW" type="number" step="any" min="0.01" value="100" style="width:58px;padding:2px 4px;font-size:11px;" onchange="recalcDensity(); renderCanvas();" title="윈도우 가로 크기 (µm)" />
              <span class="muted">×</span>
              <input id="densityWinH" type="number" step="any" min="0.01" value="100" style="width:58px;padding:2px 4px;font-size:11px;" onchange="recalcDensity(); renderCanvas();" title="윈도우 세로 크기 (µm)" />
              <span class="muted">µm</span>
              <button class="small" style="padding:2px 6px;font-size:10px;margin-left:auto;" onclick="recalcDensity(); renderCanvas();">적용</button>
            </div>
            <div class="row" style="gap:4px;margin-top:5px;">
              <button class="small" style="padding:1px 5px;font-size:10px;" onclick="setDensityWindowUm(10)">10µm</button>
              <button class="small" style="padding:1px 5px;font-size:10px;" onclick="setDensityWindowUm(50)">50µm</button>
              <button class="small" style="padding:1px 5px;font-size:10px;" onclick="setDensityWindowUm(100)">100µm</button>
              <button class="small" style="padding:1px 5px;font-size:10px;" onclick="setDensityWindowUm(500)">500µm</button>
              <button class="small" style="padding:1px 5px;font-size:10px;" onclick="setDensityWindowUm(1000)">1mm</button>
            </div>
          </div>
          <div id="densityStats" class="muted">열린 레이어가 없습니다.</div>
        </div>

        <!-- Panel 4: Measurements -->
        <div class="panel-sec draggable-panel" data-panel-id="measurements" draggable="true">
          <h3>
            <span><span class="drag-handle" title="드래그하여 패널 순서 변경">⋮⋮</span>📏 측정 결과 (<span id="measCountBadge">0</span>)</span>
            <button class="small" style="padding:2px 6px;font-size:10.5px;" onclick="clearMeasurements()">초기화 [K]</button>
          </h3>
          <div id="measurementsList" style="display:flex;flex-direction:column;gap:5px;min-height:80px;max-height:45vh;overflow-y:auto;resize:vertical;padding-right:2px;">
            <div class="muted">상단 측정 도구를 선택해 캔버스를 클릭하면 결과가 여기에 표시됩니다.</div>
          </div>
        </div>
      </aside>
    </div>

    <!-- Bottom Tile-Grid Dock (Drop panels here to arrange in a horizontal tile grid below the canvas) -->
    <section id="dockBottom" class="dock-bottom dock-zone dock-empty" data-dock="bottom">
      <div class="dock-placeholder">⬇ 우측 패널을 여기로 드래그하면 하단 바둑판으로 배치됩니다</div>
    </section>
  </div>

  <!-- ==================== VIEW 2.5: PG WORK 6-STAGE WORKBENCH (M1) ==================== -->
  <div id="viewPgWork" class="hidden" style="display:flex;flex-direction:column;gap:14px;">
    <!-- 6-Stage Pipeline Progress Bar -->
    <section class="card" style="padding:12px 14px;">
      <div class="card-title" style="margin-bottom:8px;">
        <span>PG Work 6단계 메인 파이프라인 (DB 입수 → Reticle Map → Calibre OPC → Frame → Fracturing → Job Deck)</span>
        <div class="row" style="gap:6px;">
          <button class="small success" onclick="savePgProjectToServer()">프로젝트 저장</button>
          <button class="small" onclick="exportPgProjectJson()">pg_project.json 내보내기</button>
          <button class="small" onclick="document.getElementById('pgProjImportInput').click()">불러오기</button>
          <input id="pgProjImportInput" type="file" accept=".json" class="hidden" onchange="importPgProjectJson(this)" />
        </div>
      </div>
      <div style="display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:8px;font-size:11.5px;">
        <div style="background:#0d1322;border:1px solid var(--accent);border-radius:6px;padding:8px;">
          <div style="display:flex;justify-content:space-between;align-items:center;">
            <b>1. DB 입수 QA</b>
            <span id="pgBadgeS1" class="badge">대기</span>
          </div>
          <div class="muted" style="font-size:10.5px;margin-top:3px;">SHA-256 · Layer · Off-grid</div>
        </div>
        <div style="background:#0d1322;border:1px solid var(--accent);border-radius:6px;padding:8px;">
          <div style="display:flex;justify-content:space-between;align-items:center;">
            <b>2. Reticle Map</b>
            <span id="pgBadgeS2" class="badge">대기</span>
          </div>
          <div class="muted" style="font-size:10.5px;margin-top:3px;">6" Field · Pellicle · Map Sheet</div>
        </div>
        <div style="background:#0b101c;border:1px dashed var(--border);border-radius:6px;padding:8px;opacity:0.75;">
          <div style="display:flex;justify-content:space-between;align-items:center;">
            <b>3. Calibre OPC</b>
            <span class="badge">M2 예정</span>
          </div>
          <div class="muted" style="font-size:10.5px;margin-top:3px;">SVRF · LSF/서버 실행</div>
        </div>
        <div style="background:#0b101c;border:1px dashed var(--border);border-radius:6px;padding:8px;opacity:0.75;">
          <div style="display:flex;justify-content:space-between;align-items:center;">
            <b>4. Frame 합성</b>
            <span class="badge">M3 예정</span>
          </div>
          <div class="muted" style="font-size:10.5px;margin-top:3px;">2D Boolean · Tone · Mark</div>
        </div>
        <div style="background:#0d1322;border:1px solid var(--border);border-radius:6px;padding:8px;cursor:pointer;" onclick="sendPgMapToFracture()" title="클릭 시 Stage 5 Fracturing 탭으로 배율/경로 전달">
          <div style="display:flex;justify-content:space-between;align-items:center;">
            <b>5. Fracturing</b>
            <span class="badge ok">연동 가능</span>
          </div>
          <div class="muted" style="font-size:10.5px;margin-top:3px;">4X/5X · Bias · 12.2 MEBES</div>
        </div>
        <div style="background:#0d1322;border:1px solid var(--border);border-radius:6px;padding:8px;">
          <div style="display:flex;justify-content:space-between;align-items:center;">
            <b>6. Job Deck &amp; QA</b>
            <span id="pgBadgeS6" class="badge">연동</span>
          </div>
          <div class="muted" style="font-size:10.5px;margin-top:3px;">.jb 생성 · XOR · Density</div>
        </div>
      </div>
      <div class="grid-4" style="margin-top:10px;">
        <label class="field">제품명 (Product Name)
          <input id="pgProduct" type="text" value="DBH_PRODUCT_A" />
        </label>
        <label class="field">리비전 (Revision)
          <input id="pgRevision" type="text" value="R01" />
        </label>
        <label class="field">담당 엔지니어 (Engineer)
          <input id="pgEngineer" type="text" value="Jung-Min Seo" />
        </label>
        <label class="field">프로젝트 저장 경로
          <input id="pgProjectPathLabel" type="text" readonly value="(자동 저장 대기)" style="color:var(--muted);" />
        </label>
      </div>
    </section>

    <!-- Stage 1: Incoming DB Tape-in QA -->
    <section class="card">
      <div class="card-title">
        <span><span class="step-num">1</span>Stage 1 — DB 입수 QA (Tape-in Check &amp; SHA-256)</span>
        <div class="row" style="gap:6px;">
          <button class="small" onclick="downloadTapeInReport()">01_tapein_qa.txt 저장</button>
          <button class="small primary" onclick="applyTapeInToReticleMap()">칩 크기 → Stage 2 Map 반영</button>
        </div>
      </div>
      <div class="row" style="gap:8px;flex-wrap:wrap;margin-bottom:10px;">
        <button class="primary small" onclick="document.getElementById('pgDbFileInput').click()">GDS / OASIS 파일 선택</button>
        <input id="pgDbFileInput" type="file" accept=".gds,.gds2,.gdsii,.oas,.oasis" class="hidden" onchange="runPgTapeInUpload(this)" />
        <input id="pgDbPathInput" type="text" placeholder="또는 로컬 서버 DB 경로 입력 (예: /data/chip.gds 또는 chip.oas)" style="flex:1;min-width:260px;" />
        <label style="display:inline-flex;align-items:center;gap:4px;font-size:11.5px;">
          <span class="muted">검사 격자(µm)</span>
          <input id="pgCheckGrid" type="number" step="0.0005" value="0.001" style="width:76px;" />
        </label>
        <button class="success small" onclick="runPgTapeInPath()">입수 QA 실행</button>
      </div>
      <div id="pgTapeInSummary" class="info-bar hidden" style="margin-bottom:8px;"></div>
      <div id="pgTapeInTableWrap" class="hidden" style="overflow-x:auto;max-height:220px;overflow-y:auto;">
        <table>
          <thead>
            <tr>
              <th>Layer:DT</th>
              <th>Polygons</th>
              <th>Vertices</th>
              <th>Off-grid (pts)</th>
              <th>Max Error (nm)</th>
              <th>Size (W × H µm)</th>
            </tr>
          </thead>
          <tbody id="pgTapeInLayersBody"></tbody>
        </table>
      </div>
    </section>

    <!-- Stage 2: 6-inch Reticle Shot Map Engine -->
    <section class="card">
      <div class="card-title">
        <span><span class="step-num">2</span>Stage 2 — 6인치 Reticle Shot Map 자동 계산 &amp; Map Sheet</span>
        <div class="row" style="gap:6px;">
          <button class="small" onclick="downloadPgMapSheet()">02_reticle_map.html 저장</button>
          <button class="small" onclick="downloadPgJobDeck()">Job Deck (.jb) 저장</button>
          <button class="small primary" onclick="sendPgMapToFracture()">Stage 5 Fracturing 전달</button>
        </div>
      </div>
      <div class="grid-4" style="margin-bottom:10px;">
        <label class="field">노광기 프리셋 (Scanner)
          <select id="pgMapPreset" onchange="onPgPresetChange()">
            <option value="asml4x" selected>6" Mask — ASML 4X (104×132 mm)</option>
            <option value="step5x">6" Mask — 5X Stepper (100×100 mm)</option>
          </select>
        </label>
        <label class="field">Chip 폭 1X (µm)
          <input id="pgChipW" type="number" step="any" value="5000" />
        </label>
        <label class="field">Chip 높이 1X (µm)
          <input id="pgChipH" type="number" step="any" value="6000" />
        </label>
        <label class="field">Scribe Lane X / Y 1X (µm)
          <div class="row" style="gap:4px;">
            <input id="pgScribeX" type="number" step="any" value="80" style="width:50%;" />
            <input id="pgScribeY" type="number" step="any" value="80" style="width:50%;" />
          </div>
        </label>
        <label class="field">배열 Cols (0=자동 최대)
          <input id="pgMapCols" type="number" min="0" max="100" value="0" />
        </label>
        <label class="field">배열 Rows (0=자동 최대)
          <input id="pgMapRows" type="number" min="0" max="100" value="0" />
        </label>
        <label class="field">배열 오프셋 X / Y (µm)
          <div class="row" style="gap:4px;">
            <input id="pgOffX" type="number" step="any" value="0" style="width:50%;" />
            <input id="pgOffY" type="number" step="any" value="0" style="width:50%;" />
          </div>
        </label>
        <label class="field">패턴 파일명 (12.2 MEBES)
          <div class="row" style="gap:4px;">
            <input id="pgPatternFile" type="text" value="MASK_CHIP_01.01" style="flex:1;" />
            <button class="primary small" onclick="runPgReticleMap()">Map 계산</button>
          </div>
        </label>
      </div>
      <div id="pgMapResultGrid" class="hidden" style="display:grid;grid-template-columns:360px 1fr;gap:14px;align-items:start;">
        <div id="pgMapSvgHost" style="background:#060a12;border:1px solid var(--border);border-radius:8px;padding:6px;"></div>
        <div style="display:flex;flex-direction:column;gap:8px;">
          <div id="pgMapBadges" class="info-bar"></div>
          <div id="pgMapSpecTable"></div>
          <pre id="pgMapJobDeckPreview" style="max-height:130px;"></pre>
        </div>
      </div>
    </section>
  </div>

  <!-- ==================== VIEW 3: BUILT-IN MANUAL ==================== -->
  <div id="viewManual" class="hidden" style="display:flex;flex-direction:column;gap:16px;">
    <div id="manualKo" style="display:flex;flex-direction:column;gap:16px;">
    <section class="card" style="border-color:rgba(56,189,248,0.4);background:linear-gradient(135deg,#1e293b,#132238);">
      <div class="card-title" style="margin-bottom:8px;">
        <span style="font-size:18px;">📖 Mask Studio 사용 매뉴얼</span>
        <span class="badge">v1.2 · Cross-Platform (Windows / Linux / macOS)</span>
      </div>
      <div class="row" style="gap:20px;font-size:13.5px;margin-top:6px;">
        <div><b>저작권 / 만든이 (Copyright):</b> © DB HiTek Mask팀 서정민</div>
        <div><b>문의 / 이메일:</b> <a href="mailto:jungmin.seo@dbhitek.com" style="color:var(--accent);text-decoration:none;">jungmin.seo@dbhitek.com</a> / <a href="mailto:sejm21@gmail.com" style="color:var(--accent);text-decoration:none;">sejm21@gmail.com</a></div>
      </div>
      <div class="muted" style="margin-top:8px;">
        GDSII 레이아웃을 MEBES (Mode 4 / Mode 5) 포맷으로 Fracturing하고, GDS / OASIS / MEBES / Job Deck을 한 화면에서 오버랩·측정·덴시티 분석·OASIS 저장할 수 있는 올인원 마스크 데이터 준비(MDP) 툴입니다.
      </div>
    </section>

    <section class="card">
      <div class="card-title"><span>1. GDS → MEBES 일괄 변환 (Batch 모드)</span></div>
      <ol style="margin:0;padding-left:20px;display:flex;flex-direction:column;gap:6px;font-size:13px;">
        <li><b>1단계 — GDS 불러오기:</b> <code>.gds</code> 파일을 드래그 앤 드롭하거나 로컬 경로를 입력해 스캔하면 Top Cell과 모든 <code>Layer:Datatype</code> 목록이 자동으로 표에 채워집니다.</li>
        <li><b>2단계 — MEBES 12.2 파일명 및 옵션 설정:</b>
          MEBES 표준 파일명 규칙인 <b>이름 최대 12자 + 확장자 2자</b>(예: <code>MASK_M1_L01.01</code>)를 실시간으로 검증하며, <b>"12.2 이름 자동 맞춤"</b> 버튼으로 한 번에 맞출 수 있습니다.
          단일 레이어(<code>1:0</code>), 다중 레이어 병합(<code>1:0+2:0</code>), 전체 데이터타입(<code>10:*</code>)을 모두 지원합니다.
        </li>
        <li><b>Batch 텍스트(<code>batch.txt</code>):</b> <b>"Batch 텍스트"</b> 탭에서 메모장/엑셀처럼 여러 레이어 작업을 텍스트로 편집·저장·불러오기할 수 있습니다.</li>
        <li><b>3단계 — 일괄 실행:</b> <b>"일괄 Fracturing 실행"</b>을 누르면 지정된 출력 폴더에 모든 MEBES 파일과 <code>mask_job.jb</code>(Job Deck)가 자동 생성됩니다.</li>
      </ol>
      <pre style="margin-top:10px;"># batch.txt 작성 예시
input = design.gds
output_dir = ./mebes_out
top = TOP_CELL
mode = 5
au = 0.001
stripe = 1024

# 레이어[:DT], 출력파일명(12.2) [, 패턴이름] [, Mode] [, AU] [, Stripe]
1:0,       MASK_M1_L01.01,  MASK_M1_L01
2:0,       MASK_V1_L02.02,  MASK_V1_L02
1:0+2:0,   MASK_M1V1.03,    MASK_M1V1</pre>
    </section>

    <section class="card">
      <div class="card-title"><span>2. 멀티 포맷 오버랩 CAD 뷰어</span></div>
      <ul style="margin:0;padding-left:20px;display:flex;flex-direction:column;gap:6px;font-size:13px;">
        <li><b>지원 포맷:</b> <code>GDSII (.gds)</code>, <code>OASIS (.oas)</code>, <code>MEBES (.00 / .01)</code>, <code>Job Deck (.jb / .job)</code></li>
        <li><b>오버랩 비교:</b> <b>"+ 파일 오버랩 추가"</b> 버튼이나 캔버스 드래그 앤 드롭으로 여러 파일을 동시에 열어 같은 µm 좌표계 위에서 겹쳐 비교할 수 있습니다. (예: 원본 GDS 위에 Fracturing된 MEBES를 겹쳐서 검증)</li>
        <li><b>레이어 제어:</b> 우측 레이어 목록에서 체크박스(ON/OFF), 색상 변경, 투명도 조절, 개별 삭제가 가능합니다.</li>
        <li><b>시각화 옵션:</b> 도형 외곽선, 채우기, MEBES 타입별 색상(🟦 Rectangle / 🟩 Parallelogram / 🟧 Trapezoid), Stripe 경계선, 원점/마스크 플레이트 표시를 토글할 수 있습니다.</li>
      </ul>
    </section>

    <section class="card">
      <div class="card-title"><span>3. 측정 도구 · 마우스 조작 · 단축키</span></div>
      <table>
        <thead><tr><th style="width:165px;">도구 / 단축키</th><th>사용 방법 및 기능</th></tr></thead>
        <tbody>
          <tr><td><b>🔍 드래그 줌 [Z]</b></td><td><b>왼쪽 마우스 위 → 아래 드래그: 확대(Zoom In)</b> / <b>아래 → 위 드래그: 축소(Zoom Out)</b></td></tr>
          <tr><td><b>🖐 이동(Pan) [P]</b></td><td><b>오른쪽 마우스 드래그</b> 또는 휠 버튼 드래그, <code>P</code> 모드 좌드래그, 화살표 키(↑↓←→)로 화면 이동</td></tr>
          <tr><td><b>전체 맞춤 [F] / [+][-]</b></td><td><code>F</code>(또는 <code>Home</code>): 전체 영역 맞춤 · <code>+</code>/<code>-</code> 또는 마우스 휠: 확대/축소</td></tr>
          <tr><td><b>📏 자유 줄자 [R]</b></td><td>두 점을 클릭해 유클리드 거리(<code>D</code>), <code>ΔX</code>, <code>ΔY</code>, 각도 측정 (1 µm 미만은 nm 자동 표시)</td></tr>
          <tr><td><b>📐 45° 측정 [4]</b></td><td>시작점 클릭 후 0° / 45° / 90° / 135° 방향으로 자동 스냅하여 대각선 및 직교 거리 측정</td></tr>
          <tr><td><b>🎯 원코너 [C]</b></td><td>도형 꼭짓점 1개를 클릭하면 해당 코너의 정확한 좌표(µm), 내각(°), 인접 두 변의 길이 및 레이어를 즉시 표시</td></tr>
          <tr><td><b>🎯↔ 코너↔코너 [X]</b></td><td>첫 번째 꼭짓점 → 두 번째 꼭짓점을 자동 스냅 클릭하여 두 코너 간 정밀 거리(<code>D, ΔX, ΔY, Center</code>) 측정</td></tr>
          <tr><td><b>📏 원엣지 [V]</b></td><td>도형 변(Edge) 1개를 클릭하면 해당 변의 길이(µm/nm), 방향(H/V/°), 양끝 좌표 및 중심 좌표를 즉시 표시</td></tr>
          <tr><td><b>↔ 엣지↔엣지 [E]</b></td><td>첫 번째 엣지 클릭 → 두 번째 엣지 클릭(초록 하이라이트) → 두 변 사이 수직 거리(CD / Space) 측정</td></tr>
          <tr><td><b>∠ 각도 측정 [A]</b></td><td>첫 번째 점 → 꼭짓점(중심) → 세 번째 점 순서로 3점 클릭 → 끼인각 및 보각(°) 측정</td></tr>
          <tr><td><b>표시 토글 / 초기화</b></td><td><code>D</code>: 덴시티맵 · <code>S</code>: Stripe · <code>O</code>: 외곽선 · <code>I</code>: 채우기 · <code>K</code>: 측정 지우기 · <code>ESC</code>: 취소</td></tr>
        </tbody>
      </table>
    </section>

    <section class="card">
      <div class="card-title"><span>4. 칩 면적 · 덴시티 리포트(.txt) 및 OASIS(.oas) 저장</span></div>
      <ul style="margin:0;padding-left:20px;display:flex;flex-direction:column;gap:6px;font-size:13px;">
        <li><b>칩 면적 &amp; 덴시티:</b> 활성 레이어 기준으로 Chip Size, Chip Area(µm²/mm²), Pattern Area, Global Density(%)를 자동 계산하며, <b>덴시티 히트맵</b> 체크 시 <code>8×8 / 16×16 / 32×32 등분</code> 또는 <b><code>크기 (µm)</code> 고정 윈도우</b>(예: 10×10, 50×50, 100×100 µm) 단위로 로컬 덴시티를 색상으로 표시합니다.</li>
        <li><b><code>8×8</code>의 의미:</b> <code>µm</code> 단위가 아니라 <b>전체 칩을 가로×세로 몇 칸으로 나눌지(분할 개수)</b>를 뜻합니다. (예: <code>8×8</code> = 총 64칸, <code>16×16</code> = 총 256칸). 실제 1칸 크기(<code>W×H µm</code>)는 <code>Tile</code> 항목에 표시되며, <b><code>크기 (µm)</code></b> 모드를 선택하면 원하는 고정 윈도우 크기(<code>10/50/100/500 µm, 1mm</code> 또는 직접 입력)로 계산할 수 있습니다.</li>
        <li><b>덴시티 텍스트 리포트 출력:</b> 우측 패널의 <b>"리포트 (.txt)"</b> 버튼을 클릭하면 선택한 등분 또는 µm 윈도우 기준으로 전체 요약, 레이어별 면적/밀도, Min/Max/Avg/StdDev(좌표 포함) 및 타일 매트릭스가 담긴 <code>density_report.txt</code>를 다운로드합니다.</li>
        <li><b>다른 이름으로 저장 (<code>.oas</code>):</b> 뷰어 상단의 <b>"다른 이름으로 저장 (.oas)"</b> 버튼을 누르면 현재 뷰어에 열린 GDS / MEBES / Job Deck / OASIS 레이어들을 표준 SEMI P39 <code>.oas</code> 파일로 다운로드하거나 로컬 PC 경로에 직접 저장할 수 있습니다. (4X→1X <code>0.25</code>, 5X→1X <code>0.2</code> 배율 변환 지원)</li>
      </ul>
    </section>

    <section class="card">
      <div class="card-title"><span>5. 주요 옵션 · 용어 상세 가이드 (그림 설명)</span></div>

      <div style="display:flex;flex-direction:column;gap:14px;font-size:13px;">
        <!-- 5-1: MEBES 12.2 Rule -->
        <div style="background:#0d1322;border:1px solid var(--border);border-radius:8px;padding:12px;">
          <div style="font-weight:700;color:var(--accent);margin-bottom:6px;">① Batch 테이블 <code>규칙</code> 열 (<span style="color:#4ade80;">✓ 12.2</span>)의 의미</div>
          <ul style="margin:0;padding-left:18px;display:flex;flex-direction:column;gap:4px;">
            <li>입력한 <b>MEBES 출력 파일명</b>이 표준 <b>12.2 명명 규칙</b>에 맞는지 실시간으로 검증합니다.</li>
            <li><b>이름(Base):</b> 최대 <b>12자</b> (<code>A–Z</code>, <code>0–9</code>, <code>_</code>, <code>-</code>) · <b>확장자(Ext):</b> 정확히 <b>2자</b> (예: <code>MASK_M1_L01.01</code> → <span style="color:#4ade80;font-weight:700;">✓ 12.2</span>)</li>
            <li>규칙에 맞지 않으면 경고가 표시되어 Fracturing 실행 전에 잘못된 파일명을 바로 수정할 수 있습니다.</li>
          </ul>
        </div>

        <!-- 5-2: Vertical Trapezoid Coalescing -->
        <div style="background:#0d1322;border:1px solid var(--border);border-radius:8px;padding:12px;">
          <div style="font-weight:700;color:var(--accent);margin-bottom:6px;">② 인접 사다리꼴 병합 (Vertical Trapezoid Coalescing) — <code>사용 (권장)</code></div>
          <p style="margin:0 0 10px 0;color:var(--muted);line-height:1.55;">
            Horizontal Scanline 분할은 다각형의 <b>모든 꼭짓점 Y좌표</b>마다 수평선으로 자르기 때문에, 기울기가 같은 인접 사다리꼴이 불필요하게 여러 조각으로 나뉩니다.
            <b>인접 사다리꼴 병합</b>을 켜면 <b>MEBES 정수 AU 격자 스냅(<code>snap_to_int</code>) 이전</b>에 <code>double</code> 정밀도 상태에서 위아래 조각을 다시 하나로 합쳐
            <b>(A) Shot 수·파일 크기 절감</b>과 <b>(B) 사선 중간의 반올림(Off-grid) 꺾임 방지</b> 효과를 얻습니다.
          </p>

          <!-- Diagram A: Orthogonal Shot Reduction -->
          <div style="font-size:12px;font-weight:600;color:#e2e8f0;margin-bottom:6px;">[그림 A] 직교 패턴 — 불필요한 수평 절단 제거 (Shot 수 · 용량 절감)</div>
          <div style="display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:10px;margin-bottom:12px;">
            <div style="background:#0a0f1c;border:1px solid var(--border);border-radius:6px;padding:8px;">
              <div style="display:flex;justify-content:space-between;font-size:11px;margin-bottom:4px;">
                <b style="color:#fbbf24;">병합 OFF (사용 안 함)</b>
                <span class="muted">총 4개 사다리꼴</span>
              </div>
              <svg viewBox="0 0 300 165" style="width:100%;height:auto;display:block;">
                <line x1="20" y1="54" x2="280" y2="54" stroke="#fbbf24" stroke-width="1.2" stroke-dasharray="4 3" opacity="0.85"/>
                <line x1="20" y1="108" x2="280" y2="108" stroke="#fbbf24" stroke-width="1.2" stroke-dasharray="4 3" opacity="0.85"/>
                <rect x="50" y="14" width="75" height="40" fill="#38bdf8" fill-opacity="0.28" stroke="#38bdf8" stroke-width="1.6"/>
                <rect x="50" y="54" width="75" height="54" fill="#a78bfa" fill-opacity="0.28" stroke="#a78bfa" stroke-width="1.6"/>
                <rect x="50" y="108" width="75" height="40" fill="#38bdf8" fill-opacity="0.28" stroke="#38bdf8" stroke-width="1.6"/>
                <rect x="125" y="54" width="95" height="54" fill="#34d399" fill-opacity="0.26" stroke="#34d399" stroke-width="1.6"/>
                <text x="87" y="38" text-anchor="middle" font-size="12" font-weight="600" fill="#e2e8f0">#1</text>
                <text x="87" y="85" text-anchor="middle" font-size="12" font-weight="600" fill="#e2e8f0">#2</text>
                <text x="87" y="132" text-anchor="middle" font-size="12" font-weight="600" fill="#e2e8f0">#3</text>
                <text x="172" y="85" text-anchor="middle" font-size="12" font-weight="600" fill="#e2e8f0">#4</text>
                <text x="276" y="49" text-anchor="end" font-size="11" fill="#fbbf24">Y2 절단선</text>
                <text x="276" y="122" text-anchor="end" font-size="11" fill="#fbbf24">Y1 절단선</text>
              </svg>
              <div style="font-size:11px;color:var(--muted);margin-top:4px;">오른쪽 돌출부(#4)의 Y선 때문에 왼쪽 기둥까지 #1·#2·#3으로 3등분됨</div>
            </div>

            <div style="background:#0a0f1c;border:1px solid var(--border);border-radius:6px;padding:8px;">
              <div style="display:flex;justify-content:space-between;font-size:11px;margin-bottom:4px;">
                <b style="color:#4ade80;">병합 ON (사용 권장)</b>
                <span style="color:#4ade80;">총 2개 (-50% 절감)</span>
              </div>
              <svg viewBox="0 0 300 165" style="width:100%;height:auto;display:block;">
                <rect x="50" y="14" width="75" height="134" fill="#4ade80" fill-opacity="0.22" stroke="#4ade80" stroke-width="2"/>
                <rect x="125" y="54" width="95" height="54" fill="#34d399" fill-opacity="0.26" stroke="#34d399" stroke-width="1.6"/>
                <line x1="87" y1="46" x2="87" y2="66" stroke="#4ade80" stroke-width="1.4" stroke-dasharray="2 2"/>
                <line x1="87" y1="98" x2="87" y2="118" stroke="#4ade80" stroke-width="1.4" stroke-dasharray="2 2"/>
                <text x="87" y="85" text-anchor="middle" font-size="12" font-weight="700" fill="#e2e8f0">#1 (병합)</text>
                <text x="172" y="85" text-anchor="middle" font-size="12" font-weight="600" fill="#e2e8f0">#2</text>
                <text x="180" y="142" text-anchor="middle" font-size="11" fill="#4ade80">형상 100% 동일 · Shot 절감</text>
              </svg>
              <div style="font-size:11px;color:var(--muted);margin-top:4px;">기울기가 같은 #1·#2·#3을 1개로 합쳐 파일 크기 및 묘화 시간 단축</div>
            </div>
          </div>

          <!-- Diagram B: Slanted Edge Off-grid Step Prevention -->
          <div style="font-size:12px;font-weight:600;color:#e2e8f0;margin-bottom:6px;">[그림 B] 사선 패턴 — MEBES 정수 AU 격자(점) 스냅 시 중간 꺾임(Off-grid 오차) 방지</div>
          <div style="display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:10px;">
            <div style="background:#0a0f1c;border:1px solid var(--border);border-radius:6px;padding:8px;">
              <div style="display:flex;justify-content:space-between;font-size:11px;margin-bottom:4px;">
                <b style="color:#fbbf24;">병합 OFF</b>
                <span style="color:#f87171;">중간 절단 + ±0.5 AU 꺾임</span>
              </div>
              <svg viewBox="0 0 300 165" style="width:100%;height:auto;display:block;">
                <g stroke="#334155" stroke-width="0.8" opacity="0.6">
                  <line x1="40" y1="14" x2="40" y2="148"/><line x1="84" y1="14" x2="84" y2="148"/><line x1="128" y1="14" x2="128" y2="148"/>
                  <line x1="172" y1="14" x2="172" y2="148"/><line x1="216" y1="14" x2="216" y2="148"/><line x1="260" y1="14" x2="260" y2="148"/>
                  <line x1="30" y1="20" x2="270" y2="20"/><line x1="30" y1="51" x2="270" y2="51"/><line x1="30" y1="82" x2="270" y2="82"/>
                  <line x1="30" y1="113" x2="270" y2="113"/><line x1="30" y1="144" x2="270" y2="144"/>
                </g>
                <line x1="25" y1="113" x2="275" y2="113" stroke="#fbbf24" stroke-width="1.2" stroke-dasharray="4 3"/>
                <polygon points="84,20 128,20 216,113 84,113" fill="#38bdf8" fill-opacity="0.26" stroke="#38bdf8" stroke-width="1.6"/>
                <polygon points="84,113 216,113 260,144 84,144" fill="#a78bfa" fill-opacity="0.26" stroke="#a78bfa" stroke-width="1.6"/>
                <line x1="128" y1="20" x2="260" y2="144" stroke="#e2e8f0" stroke-width="1.2" stroke-dasharray="3 2" opacity="0.7"/>
                <circle cx="216" cy="113" r="8" fill="none" stroke="#f87171" stroke-width="2"/>
                <circle cx="216" cy="113" r="2.8" fill="#f87171"/>
                <text x="200" y="102" text-anchor="end" font-size="11" font-weight="600" fill="#f87171">반올림 꺾임!</text>
                <text x="40" y="160" font-size="11" fill="#94a3b8">점선 = 원래 GDS 사선</text>
              </svg>
              <div style="font-size:11px;color:var(--muted);margin-top:4px;">사선 중간이 잘린 뒤 정수 AU 격자로 반올림되면서 경계에 미세 단차 발생</div>
            </div>

            <div style="background:#0a0f1c;border:1px solid var(--border);border-radius:6px;padding:8px;">
              <div style="display:flex;justify-content:space-between;font-size:11px;margin-bottom:4px;">
                <b style="color:#4ade80;">병합 ON (사용 권장)</b>
                <span style="color:#4ade80;">정수 격자 직선 유지</span>
              </div>
              <svg viewBox="0 0 300 165" style="width:100%;height:auto;display:block;">
                <g stroke="#334155" stroke-width="0.8" opacity="0.6">
                  <line x1="40" y1="14" x2="40" y2="148"/><line x1="84" y1="14" x2="84" y2="148"/><line x1="128" y1="14" x2="128" y2="148"/>
                  <line x1="172" y1="14" x2="172" y2="148"/><line x1="216" y1="14" x2="216" y2="148"/><line x1="260" y1="14" x2="260" y2="148"/>
                  <line x1="30" y1="20" x2="270" y2="20"/><line x1="30" y1="51" x2="270" y2="51"/><line x1="30" y1="82" x2="270" y2="82"/>
                  <line x1="30" y1="113" x2="270" y2="113"/><line x1="30" y1="144" x2="270" y2="144"/>
                </g>
                <polygon points="84,20 128,20 260,144 84,144" fill="#4ade80" fill-opacity="0.22" stroke="#4ade80" stroke-width="2"/>
                <circle cx="128" cy="20" r="3.5" fill="#4ade80"/>
                <circle cx="260" cy="144" r="3.5" fill="#4ade80"/>
                <text x="132" y="92" text-anchor="middle" font-size="12" font-weight="700" fill="#e2e8f0">1개 사다리꼴</text>
                <text x="196" y="64" font-size="11" font-weight="600" fill="#4ade80">중간 꺾임 없음</text>
                <text x="40" y="160" font-size="11" fill="#94a3b8">양 끝점이 AU 격자에 정확히 일치</text>
              </svg>
              <div style="font-size:11px;color:var(--muted);margin-top:4px;">스냅 전 double 정밀도로 먼저 병합해 원래 사선 기울기를 그대로 유지</div>
            </div>
          </div>

          <div style="margin-top:8px;font-size:12px;color:var(--muted);">
            ※ 참고: 원본 GDS 좌표 자체가 Address Unit(예: 0.001 µm = 1 nm) 배수가 아닌 경우의 Off-grid는 가장 가까운 AU 정수로 자동 반올림(<code>llround</code>)됩니다.
          </div>
        </div>

        <!-- 5-3: MEBES Stripes -->
        <div style="background:#0d1322;border:1px solid var(--border);border-radius:8px;padding:12px;">
          <div style="font-weight:700;color:var(--accent);margin-bottom:6px;">③ Stripe (MEBES 수평 띠 분할) — <code>Stripe Height (AU)</code> &amp; 뷰어 <code>Stripe [S]</code></div>
          <p style="margin:0 0 10px 0;color:var(--muted);line-height:1.55;">
            E-beam 노광 장비는 빔이 Y축으로 한 번에 편향할 수 있는 폭이 정해져 있어, 전체 마스크 패턴을 <b>일정한 높이(<code>Stripe Height</code>, 기본 <code>1024 AU</code>)의 수평 띠(<code>S0, S1, S2…</code>)</b>로 나누어 X방향으로 한 줄씩 스캔하며 묘화합니다.
            Stripe 경계를 걸치는 도형은 경계선에서 자동으로 위·아래 조각으로 나뉘며, 각 Stripe 내부에서는 로컬 Y좌표(<code>0 ~ Stripe Height</code>)로 압축 저장됩니다.
          </p>

          <div style="display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:10px;">
            <div style="background:#0a0f1c;border:1px solid var(--border);border-radius:6px;padding:8px;">
              <div style="display:flex;justify-content:space-between;font-size:11px;margin-bottom:4px;">
                <b style="color:#38bdf8;">분할 전 (GDS / 사다리꼴)</b>
                <span class="muted">전체 Y 좌표</span>
              </div>
              <svg viewBox="0 0 300 175" style="width:100%;height:auto;display:block;">
                <rect x="28" y="14" width="244" height="142" fill="none" stroke="#334155" stroke-width="1.2" stroke-dasharray="3 3"/>
                <rect x="52" y="24" width="46" height="122" fill="#38bdf8" fill-opacity="0.28" stroke="#38bdf8" stroke-width="1.6"/>
                <polygon points="122,70 176,70 206,146 122,146" fill="#a78bfa" fill-opacity="0.28" stroke="#a78bfa" stroke-width="1.6"/>
                <rect x="196" y="24" width="54" height="28" fill="#34d399" fill-opacity="0.28" stroke="#34d399" stroke-width="1.6"/>
                <text x="75" y="90" text-anchor="middle" font-size="12" font-weight="600" fill="#e2e8f0">도형 A</text>
                <text x="155" y="116" text-anchor="middle" font-size="12" font-weight="600" fill="#e2e8f0">도형 B</text>
                <text x="223" y="42" text-anchor="middle" font-size="12" font-weight="600" fill="#e2e8f0">C</text>
                <text x="150" y="170" text-anchor="middle" font-size="11" fill="#94a3b8">Stripe 경계 없이 전체 칩에 배치</text>
              </svg>
            </div>

            <div style="background:#0a0f1c;border:1px solid var(--border);border-radius:6px;padding:8px;">
              <div style="display:flex;justify-content:space-between;font-size:11px;margin-bottom:4px;">
                <b style="color:#4ade80;">MEBES Stripe 분할 후</b>
                <span style="color:#4ade80;">S0 · S1 · S2 (높이 H)</span>
              </div>
              <svg viewBox="0 0 300 175" style="width:100%;height:auto;display:block;">
                <rect x="28" y="14" width="244" height="47" fill="#4ade80" fill-opacity="0.06"/>
                <rect x="28" y="61" width="244" height="47" fill="#38bdf8" fill-opacity="0.06"/>
                <rect x="28" y="108" width="244" height="48" fill="#4ade80" fill-opacity="0.06"/>
                <line x1="22" y1="14" x2="276" y2="14" stroke="#fbbf24" stroke-width="1.1" stroke-dasharray="4 3"/>
                <line x1="22" y1="61" x2="276" y2="61" stroke="#fbbf24" stroke-width="1.3" stroke-dasharray="4 3"/>
                <line x1="22" y1="108" x2="276" y2="108" stroke="#fbbf24" stroke-width="1.3" stroke-dasharray="4 3"/>
                <line x1="22" y1="156" x2="276" y2="156" stroke="#fbbf24" stroke-width="1.1" stroke-dasharray="4 3"/>
                <rect x="52" y="24" width="46" height="37" fill="#38bdf8" fill-opacity="0.28" stroke="#38bdf8" stroke-width="1.5"/>
                <rect x="52" y="61" width="46" height="47" fill="#38bdf8" fill-opacity="0.28" stroke="#38bdf8" stroke-width="1.5"/>
                <rect x="52" y="108" width="46" height="38" fill="#38bdf8" fill-opacity="0.28" stroke="#38bdf8" stroke-width="1.5"/>
                <polygon points="122,70 176,70 191,108 122,108" fill="#a78bfa" fill-opacity="0.28" stroke="#a78bfa" stroke-width="1.5"/>
                <polygon points="122,108 191,108 206,146 122,146" fill="#a78bfa" fill-opacity="0.28" stroke="#a78bfa" stroke-width="1.5"/>
                <rect x="196" y="24" width="54" height="28" fill="#34d399" fill-opacity="0.28" stroke="#34d399" stroke-width="1.5"/>
                <text x="19" y="42" text-anchor="end" font-size="11" font-weight="700" fill="#fbbf24">S2</text>
                <text x="19" y="89" text-anchor="end" font-size="11" font-weight="700" fill="#fbbf24">S1</text>
                <text x="19" y="136" text-anchor="end" font-size="11" font-weight="700" fill="#fbbf24">S0</text>
                <line x1="278" y1="61" x2="278" y2="108" stroke="#4ade80" stroke-width="1.4"/>
                <text x="282" y="88" font-size="11" font-weight="600" fill="#4ade80">H</text>
                <line x1="215" y1="138" x2="262" y2="138" stroke="#4ade80" stroke-width="1.5"/>
                <polygon points="262,138 255,134 255,142" fill="#4ade80"/>
                <text x="238" y="131" text-anchor="middle" font-size="11" fill="#4ade80">스캔</text>
                <text x="150" y="170" text-anchor="middle" font-size="11" fill="#94a3b8">경계에서 분할 → 각 Stripe 내 X순 정렬</text>
              </svg>
            </div>
          </div>

          <ul style="margin:8px 0 0 0;padding-left:18px;display:flex;flex-direction:column;gap:3px;font-size:12px;color:var(--muted);">
            <li><b>Stripe Height 설정:</b> 보통 <code>1024 AU</code>(AU=0.001 µm일 때 <code>1.024 µm</code>) 또는 장비 사양(<code>256 / 512 / 1024 / 2048 AU</code>)에 맞춰 지정합니다.</li>
            <li><b>뷰어 표시:</b> 뷰어 상단 <b><code>Stripe [S]</code></b>를 켜면 노란 점선으로 각 Stripe(<code>S0, S1, S2…</code>) 경계를 확인할 수 있습니다. (기본 OFF)</li>
          </ul>
        </div>
      </div>
    </section>

    <section class="card">
      <div class="card-title"><span>6. CLI (터미널 / 배치 자동화) 명령어 요약</span></div>
      <pre># GUI &amp; CAD 뷰어 실행 (Windows에서는 gds2mebes.exe 더블클릭)
gds2mebes

# GDS 스캔 및 12.2 규칙 batch.txt 자동 생성
gds2mebes --scan design.gds --gen-batch batch.txt

# Batch 일괄 Fracturing 실행
gds2mebes --batch batch.txt

# MEBES 또는 Job Deck을 바로 뷰어로 열기
gds2mebes --view ./mebes_out/MASK_M1_L01.01
gds2mebes --view-job ./mebes_out/mask_job.jb

# 덴시티 텍스트 리포트 CLI 출력 (등분 또는 µm 고정 윈도우)
gds2mebes --density design.gds --density-out density_report.txt --grid 16
gds2mebes --density design.gds --density-out density_100um.txt --window 100</pre>
    </section>
    </div>

    <!-- English User Manual -->
    <div id="manualEn" class="hidden" style="display:flex;flex-direction:column;gap:16px;">
      <section class="card" style="border-color:rgba(56,189,248,0.4);background:linear-gradient(135deg,#1e293b,#132238);">
        <div class="card-title" style="margin-bottom:8px;">
          <span style="font-size:18px;">📖 Mask Studio User Manual</span>
          <span class="badge">v1.2 · Cross-Platform (Windows / Linux / macOS)</span>
        </div>
        <div class="row" style="gap:20px;font-size:13.5px;margin-top:6px;">
          <div><b>Copyright / Author:</b> © DB HiTek Mask Team — Jung-Min Seo</div>
          <div><b>Contact / Email:</b> <a href="mailto:jungmin.seo@dbhitek.com" style="color:var(--accent);text-decoration:none;">jungmin.seo@dbhitek.com</a> / <a href="mailto:sejm21@gmail.com" style="color:var(--accent);text-decoration:none;">sejm21@gmail.com</a></div>
        </div>
        <div class="muted" style="margin-top:8px;">
          All-in-one Mask Data Preparation (MDP) tool for fracturing GDSII layouts into MEBES (Mode 4 / Mode 5) and overlaying, measuring, analyzing pattern density, and exporting GDS / OASIS / MEBES / Job Deck files in a single CAD viewer.
        </div>
      </section>

      <section class="card">
        <div class="card-title"><span>1. GDS → MEBES Batch Fracturing</span></div>
        <ol style="margin:0;padding-left:20px;display:flex;flex-direction:column;gap:6px;font-size:13px;">
          <li><b>Step 1 — Load GDSII:</b> Drag &amp; drop a <code>.gds</code> file or enter a local path to automatically scan Top Cell and all <code>Layer:Datatype</code> entries.</li>
          <li><b>Step 2 — Configure MEBES 12.2 Naming &amp; Options:</b> Validates the standard MEBES <b>12.2 filename rule</b> (max 12-char base + 2-char extension, e.g. <code>MASK_M1_L01.01</code>) in real time. Supports <code>1X / 2X / 4X (ASML Reticle) / 5X (Stepper)</code> scaling, <code>Mirror X/Y</code>, single/merged layers (<code>1:0+2:0</code>), and wildcard datatypes (<code>10:*</code>).</li>
          <li><b>Batch Text (<code>batch.txt</code>):</b> Edit, save, or import multi-layer batch jobs in plain text.</li>
          <li><b>Step 3 — Run Batch:</b> Generates all MEBES files plus an auto-generated <code>mask_job.jb</code> Job Deck in the output folder.</li>
        </ol>
      </section>

      <section class="card">
        <div class="card-title"><span>2. Multi-Format Overlay CAD Viewer</span></div>
        <ul style="margin:0;padding-left:20px;display:flex;flex-direction:column;gap:6px;font-size:13px;">
          <li><b>Supported Formats:</b> <code>GDSII (.gds)</code>, <code>OASIS (.oas)</code>, <code>MEBES (.00 / .01)</code>, <code>Job Deck (.jb / .job / custom)</code></li>
          <li><b>Overlay Comparison:</b> Open multiple files simultaneously in the same µm coordinate space (e.g. overlay fractured MEBES or 4X Job Deck onto original 1X GDS).</li>
          <li><b>Per-DB Transform:</b> In <b>Layer Info</b>, shift coordinates, align center to <code>(0,0)</code>, or toggle <code>×4 / ×0.25 / ×5 / ×0.2</code> scale independently per file group.</li>
        </ul>
      </section>

      <section class="card">
        <div class="card-title"><span>3. Measurement Tools · Mouse Controls · Shortcuts</span></div>
        <table>
          <thead><tr><th style="width:175px;">Tool / Shortcut</th><th>Usage</th></tr></thead>
          <tbody>
            <tr><td><b>🔍 Drag Zoom [Z]</b></td><td><b>Left-drag Down: Zoom In</b> / <b>Left-drag Up: Zoom Out</b></td></tr>
            <tr><td><b>🖐 Pan [P]</b></td><td><b>Right-drag</b> anywhere, middle-drag, left-drag in <code>P</code> mode, or Arrow keys</td></tr>
            <tr><td><b>Fit [F] / [+][-]</b></td><td><code>F</code> (or <code>Home</code>): Fit all · <code>+</code>/<code>-</code> or mouse wheel: Zoom</td></tr>
            <tr><td><b>📏 Free Ruler [R]</b></td><td>Click two points for distance (<code>D</code>), <code>ΔX</code>, <code>ΔY</code>, angle, and center <code>C=(cx, cy)</code></td></tr>
            <tr><td><b>📐 45° Snap [4]</b></td><td>Snaps to 0° / 45° / 90° / 135° directions</td></tr>
            <tr><td><b>🎯 Corner-to-Corner [C]</b></td><td>Auto-snaps to nearest polygon vertices for exact vertex distance</td></tr>
            <tr><td><b>🎯↔ Corner-to-Edge [X]</b></td><td>1) Click vertex (corner) → 2) Click target edge for perpendicular distance</td></tr>
            <tr><td><b>↔ Edge-to-Edge [E]</b></td><td>Click two edges for perpendicular CD / Space measurement</td></tr>
            <tr><td><b>∠ 3-Point Angle [A]</b></td><td>Click Point 1 → Vertex → Point 3 for interior &amp; supplementary angle (°)</td></tr>
            <tr><td><b>Toggles / Clear</b></td><td><code>D</code>: Density Map · <code>S</code>: Stripes · <code>O</code>: Outline · <code>I</code>: Fill · <code>K</code>: Clear · <code>ESC</code>: Cancel</td></tr>
          </tbody>
        </table>
      </section>

      <section class="card">
        <div class="card-title"><span>4. Chip Area, Pattern Density (.txt) &amp; Save As OASIS (.oas)</span></div>
        <ul style="margin:0;padding-left:20px;display:flex;flex-direction:column;gap:6px;font-size:13px;">
          <li><b>Grid Division vs Fixed Window (µm):</b> <code>8×8 / 16×16 / 32×32</code> divides the chip into N×N equal tiles (not µm). Select <b>Size (µm)</b> to compute Local Density with fixed <code>W × H µm</code> windows (presets: <code>10 / 50 / 100 / 500 µm / 1mm</code> or custom).</li>
          <li><b>Density Text Report:</b> Click <b>Report (.txt)</b> to download chip summary, per-layer breakdown, Min/Max/Avg/StdDev (with tile µm coordinates), and the density matrix.</li>
          <li><b>Save As OASIS (<code>.oas</code>):</b> Export visible or all viewer layers to SEMI P39 <code>.oas</code> with optional scale (<code>0.25</code> for 4X→1X Wafer, <code>0.2</code> for 5X→1X Wafer, <code>4.0</code>, <code>5.0</code>, or custom).</li>
        </ul>
      </section>

      <section class="card">
        <div class="card-title"><span>5. Key Options &amp; Glossary (Illustrated Guide)</span></div>
        <div style="display:flex;flex-direction:column;gap:14px;font-size:13px;">
          <div style="background:#0d1322;border:1px solid var(--border);border-radius:8px;padding:12px;">
            <div style="font-weight:700;color:var(--accent);margin-bottom:6px;">① Batch Table <code>Rule</code> Column (<span style="color:#4ade80;">✓ 12.2</span>)</div>
            <ul style="margin:0;padding-left:18px;display:flex;flex-direction:column;gap:4px;">
              <li>Real-time validator for standard <b>MEBES 12.2 filenames</b>.</li>
              <li><b>Base name:</b> max <b>12 chars</b> (<code>A–Z</code>, <code>0–9</code>, <code>_</code>, <code>-</code>) · <b>Extension:</b> exactly <b>2 chars</b> (e.g. <code>MASK_M1_L01.01</code> → <span style="color:#4ade80;font-weight:700;">✓ 12.2</span>).</li>
            </ul>
          </div>

          <div style="background:#0d1322;border:1px solid var(--border);border-radius:8px;padding:12px;">
            <div style="font-weight:700;color:var(--accent);margin-bottom:6px;">② Vertical Trapezoid Coalescing — <code>Enabled (Recommended)</code></div>
            <p style="margin:0 0 10px 0;color:var(--muted);line-height:1.55;">
              Horizontal scanline fracturing cuts at every polygon vertex Y-coordinate, creating redundant stacked trapezoids with identical slopes.
              Enabling <b>Vertical Coalescing</b> merges contiguous trapezoids in <code>double</code> precision <b>before</b> integer AU grid snapping,
              <b>(A) reducing shot count &amp; file size</b> and <b>(B) preventing mid-edge ±0.5 AU rounding kinks on slanted edges</b>.
            </p>
            <div style="display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:10px;">
              <div style="background:#0a0f1c;border:1px solid var(--border);border-radius:6px;padding:8px;">
                <div style="display:flex;justify-content:space-between;font-size:11px;margin-bottom:4px;">
                  <b style="color:#fbbf24;">Merge OFF (4 Shots)</b>
                  <span style="color:#4ade80;">→ Merge ON (2 Shots, -50%)</span>
                </div>
                <svg viewBox="0 0 300 140" style="width:100%;height:auto;display:block;">
                  <line x1="8" y1="46" x2="132" y2="46" stroke="#fbbf24" stroke-width="1" stroke-dasharray="3 2"/>
                  <line x1="8" y1="92" x2="132" y2="92" stroke="#fbbf24" stroke-width="1" stroke-dasharray="3 2"/>
                  <rect x="20" y="12" width="44" height="34" fill="#38bdf8" fill-opacity="0.28" stroke="#38bdf8" stroke-width="1.4"/>
                  <rect x="20" y="46" width="44" height="46" fill="#a78bfa" fill-opacity="0.28" stroke="#a78bfa" stroke-width="1.4"/>
                  <rect x="20" y="92" width="44" height="34" fill="#38bdf8" fill-opacity="0.28" stroke="#38bdf8" stroke-width="1.4"/>
                  <rect x="64" y="46" width="54" height="46" fill="#34d399" fill-opacity="0.26" stroke="#34d399" stroke-width="1.4"/>
                  <text x="42" y="33" text-anchor="middle" font-size="11" fill="#e2e8f0">#1</text>
                  <text x="42" y="73" text-anchor="middle" font-size="11" fill="#e2e8f0">#2</text>
                  <text x="42" y="113" text-anchor="middle" font-size="11" fill="#e2e8f0">#3</text>
                  <text x="91" y="73" text-anchor="middle" font-size="11" fill="#e2e8f0">#4</text>
                  <text x="150" y="74" text-anchor="middle" font-size="16" fill="#4ade80">→</text>
                  <rect x="172" y="12" width="44" height="114" fill="#4ade80" fill-opacity="0.22" stroke="#4ade80" stroke-width="1.8"/>
                  <rect x="216" y="46" width="54" height="46" fill="#34d399" fill-opacity="0.26" stroke="#34d399" stroke-width="1.4"/>
                  <text x="194" y="73" text-anchor="middle" font-size="11" font-weight="700" fill="#e2e8f0">#1</text>
                  <text x="243" y="73" text-anchor="middle" font-size="11" fill="#e2e8f0">#2</text>
                </svg>
              </div>
              <div style="background:#0a0f1c;border:1px solid var(--border);border-radius:6px;padding:8px;">
                <div style="display:flex;justify-content:space-between;font-size:11px;margin-bottom:4px;">
                  <b style="color:#f87171;">Slanted OFF (±0.5 AU kink)</b>
                  <span style="color:#4ade80;">→ ON (Clean straight edge)</span>
                </div>
                <svg viewBox="0 0 300 140" style="width:100%;height:auto;display:block;">
                  <line x1="10" y1="94" x2="132" y2="94" stroke="#fbbf24" stroke-width="1" stroke-dasharray="3 2"/>
                  <polygon points="24,16 56,16 102,94 24,94" fill="#38bdf8" fill-opacity="0.26" stroke="#38bdf8" stroke-width="1.4"/>
                  <polygon points="24,94 102,94 126,124 24,124" fill="#a78bfa" fill-opacity="0.26" stroke="#a78bfa" stroke-width="1.4"/>
                  <line x1="56" y1="16" x2="126" y2="124" stroke="#e2e8f0" stroke-width="1" stroke-dasharray="3 2" opacity="0.65"/>
                  <circle cx="102" cy="94" r="7" fill="none" stroke="#f87171" stroke-width="1.8"/>
                  <text x="150" y="74" text-anchor="middle" font-size="16" fill="#4ade80">→</text>
                  <polygon points="174,16 206,16 276,124 174,124" fill="#4ade80" fill-opacity="0.22" stroke="#4ade80" stroke-width="1.8"/>
                  <text x="218" y="84" text-anchor="middle" font-size="11" font-weight="700" fill="#e2e8f0">1 Trapezoid</text>
                </svg>
              </div>
            </div>
          </div>

          <div style="background:#0d1322;border:1px solid var(--border);border-radius:8px;padding:12px;">
            <div style="font-weight:700;color:var(--accent);margin-bottom:6px;">③ MEBES Stripes (Horizontal Y-Band Slicing) — <code>Stripe Height (AU)</code></div>
            <p style="margin:0 0 8px 0;color:var(--muted);line-height:1.55;">
              E-beam mask writers scan horizontally across fixed-height bands called <b>Stripes</b> (<code>S0, S1, S2…</code>, default <code>1024 AU</code>).
              Trapezoids crossing a stripe boundary are clipped cleanly into upper/lower stripes with local Y coordinates (<code>0 .. Stripe Height</code>) sorted by X.
              Press <b><code>S</code></b> in the viewer to toggle yellow Stripe boundary overlays.
            </p>
          </div>
        </div>
      </section>

      <section class="card">
        <div class="card-title"><span>6. CLI Commands Summary</span></div>
        <pre># Launch GUI &amp; CAD Viewer
gds2mebes

# Scan GDS &amp; generate 12.2 batch.txt
gds2mebes --scan design.gds --gen-batch batch.txt

# Run Batch Fracturing (4X / 5X supported via --scale or batch.txt)
gds2mebes --batch batch.txt

# Open MEBES or Job Deck directly in Viewer
gds2mebes --view ./mebes_out/MASK_M1_L01.01
gds2mebes --view-job ./mebes_out/mask_job.jb

# Export Density Report (grid division or fixed µm window)
gds2mebes --density design.gds --density-out density_report.txt --grid 16
gds2mebes --density design.gds --density-out density_100um.txt --window 100</pre>
      </section>
    </div>
  </div>
</main>

<footer id="appFooter" style="text-align:center;padding:8px 16px 14px;font-size:11.5px;color:var(--muted);border-top:1px solid rgba(51,65,85,0.45);">
  Copyright © 2026 DB HiTek Mask팀 서정민 (jungmin.seo@dbhitek.com / sejm21@gmail.com) · Mask Studio
</footer>

<!-- Save As OASIS (.oas) / GDSII (.gds) Modal -->
<div id="oasModal" class="modal-bg hidden" onclick="if(event.target===this) closeOasModal()">
  <div class="modal">
    <div class="card-title">
      <span>다른 이름으로 저장 — OASIS (.oas) / GDSII (.gds)</span>
      <button class="small" onclick="closeOasModal()">닫기</button>
    </div>
    <div style="display:flex;flex-direction:column;gap:12px;">
      <label class="field">저장 포맷 (Output Format)
        <select id="oasExportFormat" onchange="onExportFmtChange()">
          <option value="oas" selected>OASIS (.oas — SEMI P39)</option>
          <option value="gds">GDSII (.gds — Stream v600)</option>
        </select>
      </label>
      <label class="field">저장 대상 레이어
        <select id="oasScope">
          <option value="visible" selected>현재 체크된(표시 중인) 레이어만</option>
          <option value="all">뷰어에 열린 전체 레이어</option>
        </select>
      </label>
      <label class="field">출력 파일명 (다운로드용)
        <input id="oasFileName" type="text" value="merged_layout.oas" />
      </label>
      <label class="field">Top Cell 이름
        <input id="oasCellName" type="text" value="TOP" />
      </label>
      <label class="field">출력 스케일 (Export Scale — Job Deck/MEBES → Wafer 1X 변환 시 0.25 또는 0.2 선택)
        <div class="row" style="gap:6px;">
          <select id="oasExportScalePreset" style="flex:1;" onchange="if(this.value!=='custom') document.getElementById('oasExportScale').value=this.value;">
            <option value="1" selected>1.0 (현재 뷰어 상태 그대로)</option>
            <option value="0.25">0.25 (4X Job Deck / MEBES → 1X Wafer)</option>
            <option value="0.2">0.2 (5X Job Deck / MEBES → 1X Wafer)</option>
            <option value="4">4.0 (1X Wafer → 4X Mask)</option>
            <option value="5">5.0 (1X Wafer → 5X Mask)</option>
            <option value="custom">직접 입력</option>
          </select>
          <input id="oasExportScale" type="number" step="0.01" value="1" style="width:90px;" oninput="document.getElementById('oasExportScalePreset').value='custom';" />
        </div>
      </label>
      <label class="field">로컬 PC 경로에 직접 저장 (선택 — 비워두면 브라우저 다운로드)
        <input id="oasSavePath" type="text" placeholder="예: ./mebes_out/merged_layout.oas" />
      </label>
      <div class="row" style="justify-content:flex-end;margin-top:6px;">
        <button onclick="closeOasModal()">취소</button>
        <button class="success" onclick="executeExportOas()">파일 저장</button>
      </div>
    </div>
  </div>
</div>

<!-- Workspace Preferences & Profiles Modal -->
<div id="prefsModal" class="modal-bg hidden" onclick="if(event.target===this) closePrefsModal()">
  <div class="modal" style="max-width:560px;">
    <div class="card-title">
      <span>💾 배치 환경 저장 / 사용자 프로필</span>
      <button class="small" onclick="closePrefsModal()">닫기</button>
    </div>
    <div style="display:flex;flex-direction:column;gap:12px;font-size:12.5px;">
      <div class="muted" style="line-height:1.5;">
        현재 <b>패널 배치(우측/하단 순서)</b>, <b>언어(한국어/EN)</b>, <b>표시 옵션</b>(외곽선·채우기·Stripe·덴시티), <b>덴시티 단위(등분/µm)</b>를 사용자 PC에 영구 저장해 다음 실행 시 자동으로 불러옵니다.
      </div>

      <div style="background:#0d1322;border:1px solid var(--border);border-radius:8px;padding:10px;display:flex;flex-direction:column;gap:8px;">
        <div class="row" style="justify-content:space-between;">
          <b style="color:var(--accent);">기본 실행 환경 (자동 로드)</b>
          <button class="success small" onclick="saveCurrentAsDefaultPrefs()">💾 현재 환경을 기본값으로 저장</button>
        </div>
        <div id="prefsFilePathLabel" class="muted" style="font-family:monospace;font-size:11px;word-break:break-all;"></div>
      </div>

      <div style="background:#0d1322;border:1px solid var(--border);border-radius:8px;padding:10px;display:flex;flex-direction:column;gap:8px;">
        <b style="color:var(--accent);">사용자별 프로필 저장 / 전환</b>
        <div class="row" style="gap:6px;">
          <input id="profileNameInput" type="text" placeholder="프로필 이름 (예: 하단바둑판, QA_덴시티, 내스타일)" style="flex:1;" onkeydown="if(event.key==='Enter') saveNamedProfile();" />
          <button class="primary small" onclick="saveNamedProfile()">+ 프로필 저장</button>
        </div>
        <div id="savedProfilesList" style="display:flex;flex-direction:column;gap:5px;max-height:160px;overflow-y:auto;">
          <div class="muted">저장된 프로필이 없습니다.</div>
        </div>
      </div>

      <div class="row" style="justify-content:space-between;padding-top:4px;border-top:1px solid var(--border);">
        <div class="row" style="gap:6px;">
          <button class="small" onclick="exportPrefsJsonFile()">⬇ .json 파일 내보내기</button>
          <button class="small" onclick="document.getElementById('prefsImportFile').click()">⬆ .json 파일 불러오기</button>
          <input id="prefsImportFile" type="file" accept=".json" class="hidden" onchange="importPrefsJsonFile(this)" />
        </div>
        <button class="small" onclick="closePrefsModal()">닫기</button>
      </div>
    </div>
  </div>
</div>

<!-- Real Geometric 2D Boolean XOR Modal -->
<div id="xorModal" class="modal-bg hidden" onclick="if(event.target===this) closeXorModal()">
  <div class="modal" style="max-width:560px;">
    <div class="card-title">
      <span>도형 XOR 연산 — 실제 벡터 Boolean XOR &amp; OAS / GDS 저장</span>
      <button class="small" onclick="closeXorModal()">닫기</button>
    </div>
    <div style="display:flex;flex-direction:column;gap:10px;font-size:12.5px;">
      <div class="muted">두 레이어의 실제 도형(폴리곤)끼리 정밀 2D Boolean XOR(<code>A ⊕ B</code>) 연산을 수행하여 <b>차이 도형을 새 벡터 레이어로 생성</b>하고, 바로 <b>OASIS (.oas)</b> 또는 <b>GDSII (.gds)</b> 파일로 저장할 수 있습니다.</div>
      <label class="field">기준 레이어 A (Reference)
        <select id="xorLayerA"></select>
      </label>
      <label class="field">비교 레이어 B (Target)
        <select id="xorLayerB"></select>
      </label>
      <div class="grid-4" style="grid-template-columns:1fr 1fr 2fr;">
        <label class="field">출력 Layer 번호
          <input id="xorOutLayer" type="number" min="0" max="65535" value="999" />
        </label>
        <label class="field">Datatype
          <input id="xorOutDt" type="number" min="0" max="65535" value="0" />
        </label>
        <label class="field">출력 레이어 구성
          <select id="xorSplitMode">
            <option value="0" selected>단일 XOR 레이어 (A⊕B → L:DT)</option>
            <option value="1">A-only / B-only 분리 (L / L+1)</option>
          </select>
        </label>
      </div>
      <div class="row" style="gap:8px;align-items:center;padding:6px 8px;background:#0d1322;border:1px solid var(--border);border-radius:7px;flex-wrap:wrap;">
        <span style="font-size:11.5px;color:#93c5fd;font-weight:600;">CPU 코어 (병렬 스레드):</span>
        <select id="xorCpuThreads" style="min-width:190px;padding:3px 6px;font-size:11.5px;">
          <option value="0">자동 (호스트 CPU 감지 중...)</option>
        </select>
        <span id="xorCpuInfoBadge" class="muted" style="font-size:11px;margin-left:auto;"></span>
      </div>
      <div id="xorProgressBox" class="hidden" style="display:flex;flex-direction:column;gap:5px;padding:8px;background:#090d16;border:1px solid #1e3a5f;border-radius:7px;">
        <div class="row" style="justify-content:space-between;align-items:center;font-size:11.5px;">
          <span id="xorProgStage" style="color:#38bdf8;font-weight:600;">준비 중...</span>
          <div class="row" style="gap:8px;align-items:center;">
            <span id="xorProgTime" class="muted" style="font-family:monospace;font-size:11px;">0.00s</span>
            <span id="xorProgPct" style="font-family:monospace;font-weight:700;color:#e2e8f0;">0%</span>
            <button id="xorCancelBtn" class="danger small" style="padding:1px 7px;font-size:10.5px;" onclick="cancelActiveXorJob()">중단</button>
          </div>
        </div>
        <div style="width:100%;height:7px;background:#1e293b;border-radius:4px;overflow:hidden;">
          <div id="xorProgBar" style="width:0%;height:100%;background:linear-gradient(90deg,#0284c7,#38bdf8);transition:width 0.18s ease;"></div>
        </div>
        <pre id="xorLogPre" style="margin:0;max-height:130px;overflow-y:auto;padding:6px 8px;background:#05080f;border:1px solid #1e293b;border-radius:4px;font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;font-size:10.5px;line-height:1.45;color:#cbd5e1;white-space:pre-wrap;"></pre>
      </div>
      <div id="xorSummaryBox" class="info-bar hidden" style="margin-top:2px;"></div>
      <div id="xorExportRow" class="row hidden" style="gap:6px;padding:8px;background:#0d1322;border:1px solid var(--border);border-radius:7px;justify-content:space-between;">
        <span class="muted" style="font-size:11.5px;">생성된 XOR 레이어 저장:</span>
        <div class="row" style="gap:6px;">
          <button class="success small" onclick="exportXorResult('oas')">OASIS (.oas) 저장</button>
          <button class="primary small" onclick="exportXorResult('gds')">GDSII (.gds) 저장</button>
        </div>
      </div>
      <div class="row" style="justify-content:space-between;margin-top:4px;">
        <button class="danger small" onclick="clearXorOverlay()">XOR 레이어 지우기</button>
        <div class="row" style="gap:6px;">
          <button onclick="closeXorModal()">닫기</button>
          <button id="xorRunBtn" class="primary" onclick="runLayerXor()">실제 도형 XOR 실행</button>
        </div>
      </div>
    </div>
  </div>
</div>

<!-- MCD Style: 6-inch Reticle Frame & Step-and-Repeat Job Deck Composer Modal -->
<div id="mcdModal" class="modal-bg hidden" onclick="if(event.target===this) closeMcdModal()">
  <div class="modal" style="max-width:620px;">
    <div class="card-title">
      <span>MCD 레티클 프레임 &amp; Step-and-Repeat 컴포저</span>
      <button class="small" onclick="closeMcdModal()">닫기</button>
    </div>
    <div style="display:flex;flex-direction:column;gap:10px;font-size:12.5px;">
      <div class="muted">6인치 마스크 플레이트(152.4×152.4 mm), Pellicle Keep-Out Zone, 노광 필드 위에 <b>Main Chip + Scribe Lane</b> 기준의 정확한 <b>Step-and-Repeat Pitch</b>와 <code>N×M</code> 배열을 시각화하고 MEBES Job Deck(<code>.jb</code>)을 생성합니다.</div>
      <div class="grid-4" style="grid-template-columns:1fr 1fr;">
        <label class="field">마스크 / 노광기 프리셋
          <select id="mcdPreset" onchange="applyMcdPreset(); updateMcdCalcPreview();">
            <option value="asml4x" selected>6" Mask — ASML 4X (104×132 mm)</option>
            <option value="step5x">6" Mask — 5X Stepper (100×100 mm)</option>
          </select>
        </label>
        <label class="field">입력 치수 기준 (Input Unit)
          <select id="mcdUnitMode" onchange="updateMcdCalcPreview()">
            <option value="wafer1x" selected>1X Wafer 기준 (자동 4X/5X 환산)</option>
            <option value="mask">Mask (Reticle) 치수 그대로</option>
          </select>
        </label>
        <label class="field">Main Chip 폭 W (µm)
          <input id="mcdChipW" type="number" step="any" value="5000" oninput="updateMcdCalcPreview()" />
        </label>
        <label class="field">Main Chip 높이 H (µm)
          <input id="mcdChipH" type="number" step="any" value="6000" oninput="updateMcdCalcPreview()" />
        </label>
        <label class="field">Scribe Lane 폭 X (µm)
          <input id="mcdScribeX" type="number" step="any" value="80" oninput="updateMcdCalcPreview()" />
        </label>
        <label class="field">Scribe Lane 폭 Y (µm)
          <input id="mcdScribeY" type="number" step="any" value="80" oninput="updateMcdCalcPreview()" />
        </label>
        <label class="field">배열 열 수 (Cols N)
          <input id="mcdCols" type="number" min="1" max="100" value="4" oninput="updateMcdCalcPreview()" />
        </label>
        <label class="field">배열 행 수 (Rows M)
          <input id="mcdRows" type="number" min="1" max="100" value="5" oninput="updateMcdCalcPreview()" />
        </label>
        <label class="field">배열 중심 오프셋 X / Y (µm)
          <div class="row" style="gap:4px;">
            <input id="mcdOffsetX" type="number" step="any" value="0" style="width:50%;" oninput="updateMcdCalcPreview()" />
            <input id="mcdOffsetY" type="number" step="any" value="0" style="width:50%;" oninput="updateMcdCalcPreview()" />
          </div>
        </label>
        <label class="field">패턴 파일명 (12.2 MEBES)
          <input id="mcdPatternFile" type="text" value="MASK_CHIP_01.01" />
        </label>
      </div>
      <div id="mcdCalcSummary" class="info-bar" style="font-size:11.5px;line-height:1.5;"></div>
      <label style="display:inline-flex;align-items:center;gap:6px;cursor:pointer;">
        <input id="mcdShowFrame" type="checkbox" checked />
        <span>캔버스에 6인치 레티클 · Pellicle · 노광필드 · Main Chip &amp; Scribe Lane 배열 표시</span>
      </label>
      <div class="row" style="justify-content:space-between;flex-wrap:wrap;gap:6px;margin-top:4px;">
        <div class="row" style="gap:6px;">
          <button class="small" onclick="autoFillMcdPitchFromViewer()">열린 칩 크기 가져오기</button>
          <button class="small" onclick="autoMaxMcdArray()">노광 필드 최대 배열</button>
        </div>
        <div class="row" style="gap:6px;">
          <button class="primary" onclick="applyMcdOverlay()">캔버스에 적용</button>
          <button class="success" onclick="exportMcdJobDeck()">Job Deck (.jb) 생성</button>
        </div>
      </div>
    </div>
  </div>
</div>

<!-- Maskshop Delivery: CD Map Guide Modal (Job Deck / GDS Reference) -->
<div id="cdGuideModal" class="modal-bg hidden" onclick="if(event.target===this) closeCdGuideModal()">
  <div class="modal" style="max-width:920px;max-height:90vh;overflow-y:auto;">
    <div class="card-title">
      <span>CD Map Guide — 마스크샵 전달용 CD 측정 좌표 &amp; 확대 위치 가이드</span>
      <button class="small" onclick="closeCdGuideModal()">닫기</button>
    </div>
    <div style="display:flex;flex-direction:column;gap:10px;font-size:12px;">
      <div class="muted">열린 <b>Job Deck (.jb)</b> 또는 <b>GDS / OASIS</b>를 기준으로 마스크샵에 전달할 CD 측정 좌표와 포인트별 확대 레이아웃 스냅샷 가이드(HTML/PDF 인쇄용) 및 CSV를 생성합니다.</div>
      <div class="grid-4">
        <label class="field">제품명 (Product)
          <input id="cdProduct" type="text" value="DBH_PRODUCT_A" />
        </label>
        <label class="field">Layer / Mask Name
          <input id="cdLayerName" type="text" value="L1:0" />
        </label>
        <label class="field">기준 DB 모드 (Reference)
          <select id="cdRefMode" onchange="renderCdSitesTable()">
            <option value="jobdeck">Job Deck 기준 (Mask 4X/5X)</option>
            <option value="gds" selected>GDS / OASIS 기준 (Wafer 1X)</option>
          </select>
        </label>
        <label class="field">원점 기준 (Origin)
          <select id="cdOriginMode" onchange="renderCdSitesTable()">
            <option value="asis" selected>원본 좌표 그대로 (As-Is)</option>
            <option value="center">Center (0, 0) 기준</option>
            <option value="ll">Lower-Left (0, 0) 기준</option>
          </select>
        </label>
        <label class="field">마스크 배율 (Scale)
          <select id="cdScale" onchange="renderCdSitesTable()">
            <option value="4" selected>4X (ASML Reticle)</option>
            <option value="5">5X (Stepper)</option>
            <option value="1">1X (변환 없음)</option>
          </select>
        </label>
        <label class="field">반전 (Mirror)
          <select id="cdMirror" onchange="renderCdSitesTable()">
            <option value="none" selected>None</option>
            <option value="x">Mirror X</option>
            <option value="y">Mirror Y</option>
            <option value="xy">Mirror XY</option>
          </select>
        </label>
        <label class="field">기본 스냅샷 FOV (µm)
          <input id="cdDefaultFov" type="number" step="1" min="1" value="10" />
        </label>
        <label class="field">기본 Tolerance (±nm)
          <input id="cdDefaultTol" type="number" step="0.5" min="0" value="5" />
        </label>
      </div>

      <div class="row" style="justify-content:space-between;flex-wrap:wrap;gap:6px;padding:7px 9px;background:#0d1322;border:1px solid var(--border);border-radius:7px;">
        <div class="row" style="gap:5px;flex-wrap:wrap;">
          <span class="muted" style="font-size:11px;">자동 균일 배치:</span>
          <button class="small" onclick="autoSampleCdSites(5)">5-Pt</button>
          <button class="small" onclick="autoSampleCdSites(9)">9-Pt (3×3)</button>
          <button class="small" onclick="autoSampleCdSites(13)">13-Pt</button>
          <button class="small" onclick="autoSampleCdSites(25)">25-Pt (5×5)</button>
          <button class="small primary" onclick="importCdSitesFromMarkers()">마커 → CD 변환</button>
          <button class="small" onclick="addManualCdSite()">+ 수동 행 추가</button>
        </div>
        <button class="danger small" onclick="clearCdSites()">목록 비우기</button>
      </div>

      <div style="overflow-x:auto;max-height:290px;overflow-y:auto;border:1px solid var(--border);border-radius:7px;">
        <table>
          <thead>
            <tr>
              <th>Site</th>
              <th>Category</th>
              <th>DB X (µm)</th>
              <th>DB Y (µm)</th>
              <th>출고 좌표 (µm)</th>
              <th>Dir</th>
              <th>Tone</th>
              <th>Target (nm)</th>
              <th>±Tol</th>
              <th>FOV</th>
              <th>Note</th>
              <th>작업</th>
            </tr>
          </thead>
          <tbody id="cdSitesBody">
            <tr><td colspan="12" class="muted" style="text-align:center;padding:14px;">측정 결과에서 [+ CD]를 누르거나 위 자동 배치(5/9/13/25-Pt) · 마커 변환을 클릭하세요.</td></tr>
          </tbody>
        </table>
      </div>

      <div class="row" style="justify-content:space-between;flex-wrap:wrap;gap:6px;margin-top:4px;">
        <span class="muted" style="font-size:11px;">* <code>PDF 저장</code>은 전체 맵과 포인트별 확대 그림을 포함한 인쇄 창을 열어 바로 PDF로 저장할 수 있습니다.</span>
        <div class="row" style="gap:6px;">
          <button class="primary" onclick="exportCdGuideCsv()">CSV 저장</button>
          <button onclick="exportCdGuideHtml()">HTML 저장</button>
          <button class="success" onclick="printCdGuidePdf()">PDF 저장 (그림 포함)</button>
        </div>
      </div>
    </div>
  </div>
</div>

<!-- Layer Edit Modal: Remap, Bias/Sizing, Tone Inversion, Clip/Crop, Boolean, Exact Rect -->
<div id="layerEditModal" class="modal-bg hidden" onclick="if(event.target===this) closeLayerEditModal()">
  <div class="modal" style="max-width:640px;max-height:90vh;overflow-y:auto;">
    <div class="card-title">
      <span>레이어 편집 — Remap · Bias · Tone 반전 · Clip/Crop · Boolean · 사각형 추가</span>
      <button class="small" onclick="closeLayerEditModal()">닫기</button>
    </div>
    <div style="display:flex;flex-direction:column;gap:10px;font-size:12px;">
      <label class="field">대상 레이어 A (Target Layer)
        <select id="leTargetLayer" onchange="onLeTargetChange()"></select>
      </label>

      <!-- 1. Remap Layer:DT -->
      <div style="background:#0d1322;border:1px solid var(--border);border-radius:7px;padding:9px;">
        <b style="color:var(--accent);">1. Layer:DT 번호 변경 (Remap) &amp; 복제</b>
        <div class="row" style="gap:6px;margin-top:6px;">
          <span class="muted">새 Layer</span>
          <input id="leNewLayer" type="number" min="0" max="65535" value="1" style="width:72px;" />
          <span class="muted">Datatype</span>
          <input id="leNewDt" type="number" min="0" max="65535" value="0" style="width:64px;" />
          <button class="primary small" onclick="runLayerRemap()">번호 변경 적용</button>
          <button class="small" onclick="runLayerDuplicate()">레이어 복제</button>
        </div>
      </div>

      <!-- 2. Bias / Sizing & Tone Inversion -->
      <div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;">
        <div style="background:#0d1322;border:1px solid var(--border);border-radius:7px;padding:9px;">
          <b style="color:var(--accent);">2. 일괄 Bias / Sizing (±µm)</b>
          <div class="row" style="gap:6px;margin-top:6px;">
            <input id="leBiasUm" type="number" step="0.005" value="0.05" style="flex:1;" />
            <button class="primary small" onclick="runLayerOp('bias')">Bias 적용</button>
          </div>
        </div>
        <div style="background:#0d1322;border:1px solid var(--border);border-radius:7px;padding:9px;">
          <b style="color:var(--accent);">3. Tone 반전 (Clear ↔ Dark)</b>
          <div class="row" style="gap:6px;margin-top:6px;">
            <span class="muted">여백(µm)</span>
            <input id="leInvertMargin" type="number" step="0.5" value="2" style="width:65px;" />
            <button class="primary small" onclick="runLayerOp('invert')">Tone 반전</button>
          </div>
        </div>
      </div>

      <!-- 4. Clip / Crop -->
      <div style="background:#0d1322;border:1px solid var(--border);border-radius:7px;padding:9px;">
        <b style="color:var(--accent);">4. 영역 잘라내기 (Clip / Crop — µm)</b>
        <div class="row" style="gap:5px;margin-top:6px;flex-wrap:wrap;">
          <span class="muted">X1</span><input id="leClipX0" type="number" step="any" value="0" style="width:74px;" />
          <span class="muted">Y1</span><input id="leClipY0" type="number" step="any" value="0" style="width:74px;" />
          <span class="muted">X2</span><input id="leClipX1" type="number" step="any" value="10" style="width:74px;" />
          <span class="muted">Y2</span><input id="leClipY1" type="number" step="any" value="10" style="width:74px;" />
          <button class="primary small" onclick="runLayerOp('clip')">Clip 실행</button>
        </div>
      </div>

      <!-- 5. 2D Boolean -->
      <div style="background:#0d1322;border:1px solid var(--border);border-radius:7px;padding:9px;">
        <b style="color:var(--accent);">5. 2D Boolean 연산 (A op B → 새 레이어)</b>
        <div class="row" style="gap:6px;margin-top:6px;flex-wrap:wrap;">
          <select id="leBoolOp" style="width:130px;">
            <option value="union">Union (A ∪ B)</option>
            <option value="diff">Diff (A − B)</option>
            <option value="b-a">Diff (B − A)</option>
            <option value="intersect">Intersect (A ∩ B)</option>
            <option value="xor">XOR (A ⊕ B)</option>
          </select>
          <select id="leLayerB" style="flex:1;min-width:160px;"></select>
          <button id="leBoolRunBtn" class="success small" onclick="runLayerOp('boolean')">Boolean 실행</button>
        </div>
        <div class="row" style="gap:6px;margin-top:6px;align-items:center;flex-wrap:wrap;font-size:11px;">
          <span class="muted">CPU 코어:</span>
          <select id="leBoolCpuThreads" style="min-width:170px;padding:2px 5px;font-size:11px;">
            <option value="0">자동 (호스트 CPU 감지 중...)</option>
          </select>
          <span id="leBoolCpuBadge" class="muted" style="font-size:10.5px;"></span>
        </div>
        <div id="leBoolProgressBox" class="hidden" style="margin-top:6px;display:flex;flex-direction:column;gap:4px;padding:6px;background:#090d16;border:1px solid #1e3a5f;border-radius:6px;">
          <div class="row" style="justify-content:space-between;align-items:center;font-size:11px;">
            <span id="leBoolProgStage" style="color:#38bdf8;font-weight:600;">준비 중...</span>
            <div class="row" style="gap:6px;align-items:center;">
              <span id="leBoolProgTime" class="muted" style="font-family:monospace;font-size:10.5px;">0.00s</span>
              <span id="leBoolProgPct" style="font-family:monospace;font-weight:700;">0%</span>
              <button id="leBoolCancelBtn" class="danger small" style="padding:1px 6px;font-size:10px;" onclick="cancelActiveBoolJob()">중단</button>
            </div>
          </div>
          <div style="width:100%;height:6px;background:#1e293b;border-radius:4px;overflow:hidden;">
            <div id="leBoolProgBar" style="width:0%;height:100%;background:linear-gradient(90deg,#16a34a,#4ade80);transition:width 0.18s ease;"></div>
          </div>
          <pre id="leBoolLogPre" style="margin:0;max-height:110px;overflow-y:auto;padding:5px 7px;background:#05080f;border:1px solid #1e293b;border-radius:4px;font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;font-size:10px;line-height:1.4;color:#cbd5e1;white-space:pre-wrap;"></pre>
        </div>
      </div>

      <!-- 6. Add Exact Rectangle -->
      <div style="background:#0d1322;border:1px solid var(--border);border-radius:7px;padding:9px;">
        <b style="color:var(--accent);">6. 정밀 좌표 사각형 추가 (Box Add — µm)</b>
        <div class="row" style="gap:5px;margin-top:6px;flex-wrap:wrap;">
          <span class="muted">X1</span><input id="leRectX0" type="number" step="any" value="0" style="width:74px;" />
          <span class="muted">Y1</span><input id="leRectY0" type="number" step="any" value="0" style="width:74px;" />
          <span class="muted">X2</span><input id="leRectX1" type="number" step="any" value="5" style="width:74px;" />
          <span class="muted">Y2</span><input id="leRectY1" type="number" step="any" value="5" style="width:74px;" />
          <button class="success small" onclick="addExactRectToLayer()">사각형 추가</button>
        </div>
      </div>
    </div>
  </div>
</div>

<!-- Cell Display Modal (Hierarchy Tree · Descend into Cell · Top-Level Locate) -->
<div id="cellDisplayModal" class="modal-bg hidden" onclick="if(event.target===this) closeCellDisplayModal()">
  <div class="modal" style="max-width:700px;max-height:86vh;display:flex;flex-direction:column;gap:8px;">
    <div class="card-title">
      <span>셀 디스플레이 (Cell Hierarchy Display · 진입 / Top 위치 이동)</span>
      <div class="row" style="gap:5px;">
        <button class="small" onclick="returnToTopCell(); closeCellDisplayModal();">🏠 Top 복귀</button>
        <button class="small" onclick="closeCellDisplayModal()">닫기</button>
      </div>
    </div>
    <div class="row" style="gap:6px;align-items:center;">
      <input id="cellDisplaySearch" type="text" placeholder="셀 이름 검색 (예: SRAM, PAD, MARK)..." style="flex:1;padding:5px 8px;font-size:12px;" oninput="renderCellDisplayModalTree()" />
      <span id="cellDisplaySummary" class="muted" style="font-size:11px;"></span>
    </div>
    <div id="cellDisplayModalBody" style="flex:1;min-height:280px;max-height:54vh;overflow-y:auto;background:#090d16;border:1px solid var(--border);border-radius:7px;padding:8px;font-size:12px;"></div>
    <div class="row" style="justify-content:space-between;font-size:11px;">
      <span class="muted"><b>📍 위치</b>: Top 레벨에서 셀 위치 하이라이트 &amp; 이동 · <b>🔍 진입</b>: 해당 셀 내부 로컬 도면으로 들어가기</span>
      <div id="cellInstNav" class="row hidden" style="gap:4px;">
        <button class="small" onclick="cycleCellInstance(-1)">◀ 이전</button>
        <span id="cellInstIdxLbl" class="muted" style="font-family:monospace;">1/1</span>
        <button class="small" onclick="cycleCellInstance(1)">다음 ▶</button>
      </div>
    </div>
  </div>
</div>

<!-- Add New Cell & Placement Modal -->
<div id="addCellModal" class="modal-bg hidden" onclick="if(event.target===this) closeAddCellModal()">
  <div class="modal" style="max-width:480px;">
    <div class="card-title">
      <span>+ 새 Cell 추가 및 배치 (SREF / Array)</span>
      <button class="small" onclick="closeAddCellModal()">닫기</button>
    </div>
    <div style="display:flex;flex-direction:column;gap:8px;font-size:12px;">
      <label class="field">새 Cell 이름
        <input id="acName" type="text" value="CUSTOM_CELL_1" />
      </label>
      <div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;">
        <label class="field">생성 방식
          <select id="acSource" onchange="onAcSourceChange()">
            <option value="rect" selected>사각형 (W × H µm)</option>
            <option value="selected">현재 선택된 도형으로 만들기</option>
          </select>
        </label>
        <div class="row" style="gap:5px;">
          <label class="field" style="flex:1;">Layer
            <input id="acLayer" type="number" value="1" />
          </label>
          <label class="field" style="flex:1;">DT
            <input id="acDt" type="number" value="0" />
          </label>
        </div>
      </div>
      <div id="acRectRow" style="display:grid;grid-template-columns:1fr 1fr;gap:8px;">
        <label class="field">셀 폭 W (µm)
          <input id="acW" type="number" step="any" value="10" />
        </label>
        <label class="field">셀 높이 H (µm)
          <input id="acH" type="number" step="any" value="10" />
        </label>
      </div>
      <div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;">
        <label class="field">배치 원점 X (µm)
          <input id="acX" type="number" step="any" value="0" />
        </label>
        <label class="field">배치 원점 Y (µm)
          <input id="acY" type="number" step="any" value="0" />
        </label>
      </div>
      <div style="display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:6px;">
        <label class="field">배열 Cols
          <input id="acCols" type="number" min="1" max="50" value="1" />
        </label>
        <label class="field">배열 Rows
          <input id="acRows" type="number" min="1" max="50" value="1" />
        </label>
        <label class="field">Pitch X (µm)
          <input id="acPx" type="number" step="any" value="20" />
        </label>
        <label class="field">Pitch Y (µm)
          <input id="acPy" type="number" step="any" value="20" />
        </label>
      </div>
      <div class="row" style="justify-content:flex-end;gap:6px;margin-top:4px;">
        <button onclick="closeAddCellModal()">취소</button>
        <button class="success" onclick="executeAddCell()">Cell 생성 및 배치</button>
      </div>
    </div>
  </div>
</div>

<!-- F3 Properties & Coordinate Polygon Draw Modal -->
<div id="f3PropsModal" class="modal-bg hidden" onclick="if(event.target===this) closeF3PropsModal()">
  <div class="modal" style="max-width:600px;max-height:88vh;overflow-y:auto;">
    <div class="card-title">
      <span>⚙ 속성 편집 &amp; 좌표 그리기 [F3]</span>
      <button class="small" onclick="closeF3PropsModal()">닫기</button>
    </div>
    <div class="row" style="gap:5px;margin-bottom:10px;border-bottom:1px solid var(--border);padding-bottom:7px;">
      <button id="f3BtnTabShape" class="small primary" onclick="switchF3Tab('shape')">선택 도형 속성</button>
      <button id="f3BtnTabLayer" class="small" onclick="switchF3Tab('layer')">레이어 / 셀 속성</button>
      <button id="f3BtnTabDraw" class="small" onclick="switchF3Tab('draw')">좌표로 폴리곤 그리기</button>
    </div>

    <!-- Tab 1: Selected Shape Properties -->
    <div id="f3TabShape" style="display:flex;flex-direction:column;gap:8px;font-size:12px;">
      <div id="f3NoShapeMsg" class="muted hidden" style="padding:12px;background:#0d1322;border:1px solid var(--border);border-radius:6px;">
        선택된 도형이 없습니다. 캔버스에서 도형을 클릭하거나 <b>'레이어 / 셀 속성'</b> 또는 <b>'좌표로 폴리곤 그리기'</b> 탭을 사용하세요.
      </div>
      <div id="f3ShapeForm" style="display:flex;flex-direction:column;gap:8px;">
        <div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;">
          <label class="field">Layer 번호
            <input id="f3ShLayer" type="number" value="1" />
          </label>
          <label class="field">Datatype (DT)
            <input id="f3ShDt" type="number" value="0" />
          </label>
        </div>
        <div style="background:#0d1322;border:1px solid var(--border);border-radius:6px;padding:8px;">
          <b style="color:var(--accent);font-size:11.5px;">좌표 이동 / 크기 조정 (µm)</b>
          <div style="display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:6px;margin-top:6px;">
            <label class="field">센터 X
              <input id="f3ShCx" type="number" step="any" />
            </label>
            <label class="field">센터 Y
              <input id="f3ShCy" type="number" step="any" />
            </label>
            <label class="field">폭 W
              <input id="f3ShW" type="number" step="any" />
            </label>
            <label class="field">높이 H
              <input id="f3ShH" type="number" step="any" />
            </label>
          </div>
          <div class="row" style="gap:6px;margin-top:6px;align-items:center;">
            <span class="muted">상대 이동:</span>
            <span class="muted">ΔX</span><input id="f3ShDx" type="number" step="any" value="0" style="width:72px;" />
            <span class="muted">ΔY</span><input id="f3ShDy" type="number" step="any" value="0" style="width:72px;" />
            <button class="small" onclick="applyF3ShapeDelta()">Δ 이동 적용</button>
          </div>
        </div>
        <label class="field">꼭짓점 좌표 직접 편집 (한 줄에 x, y µm)
          <textarea id="f3ShVerts" rows="5" style="font-family:ui-monospace,monospace;font-size:11.5px;"></textarea>
        </label>
        <div class="row" style="justify-content:flex-end;gap:6px;">
          <button onclick="closeF3PropsModal()">닫기</button>
          <button class="primary" onclick="applyF3ShapeProps()">도형 속성 적용</button>
        </div>
      </div>
    </div>

    <!-- Tab 2: Layer / Cell Properties -->
    <div id="f3TabLayer" class="hidden" style="display:flex;flex-direction:column;gap:8px;font-size:12px;">
      <label class="field">대상 레이어 선택
        <select id="f3LayerSel" onchange="onF3LayerSelectChange()"></select>
      </label>
      <div style="display:grid;grid-template-columns:1fr 1fr 2fr;gap:6px;">
        <label class="field">Layer
          <input id="f3LayNum" type="number" value="1" />
        </label>
        <label class="field">DT
          <input id="f3LayDt" type="number" value="0" />
        </label>
        <label class="field">레이어 이름
          <input id="f3LayName" type="text" />
        </label>
      </div>
      <div style="background:#0d1322;border:1px solid var(--border);border-radius:6px;padding:8px;">
        <b style="color:var(--accent);font-size:11.5px;">레이어 / DB 좌표 이동 (µm)</b>
        <div class="row" style="gap:6px;margin-top:6px;flex-wrap:wrap;">
          <span class="muted">ΔX</span><input id="f3LayDx" type="number" step="any" value="0" style="width:78px;" />
          <span class="muted">ΔY</span><input id="f3LayDy" type="number" step="any" value="0" style="width:78px;" />
          <button class="primary small" onclick="applyF3LayerProps(false)">레이어 속성·이동 적용</button>
          <button class="small" onclick="applyF3LayerProps(true)">DB 전체 그룹 이동</button>
        </div>
      </div>
      <div id="f3CellContextBox" style="background:#0d1322;border:1px solid var(--border);border-radius:6px;padding:8px;font-size:11.5px;"></div>
    </div>

    <!-- Tab 3: Draw Polygon / Rectangle by Exact Coordinates -->
    <div id="f3TabDraw" class="hidden" style="display:flex;flex-direction:column;gap:8px;font-size:12px;">
      <div style="display:grid;grid-template-columns:1fr 1fr 2fr;gap:6px;">
        <label class="field">대상 Layer
          <input id="f3DrawLayer" type="number" value="1" />
        </label>
        <label class="field">DT
          <input id="f3DrawDt" type="number" value="0" />
        </label>
        <label class="field">그리기 모드
          <select id="f3DrawMode" onchange="onF3DrawModeChange()">
            <option value="poly" selected>폴리곤 꼭짓점 좌표 (x, y 목록)</option>
            <option value="rect">사각형 (X1, Y1, X2, Y2)</option>
            <option value="rect_wh">사각형 (센터 Cx, Cy + 폭 W, 높이 H)</option>
          </select>
        </label>
      </div>
      <div id="f3DrawPolyBox">
        <label class="field">꼭짓점 좌표 입력 (한 줄에 x, y 또는 쉼표/공백 구분 µm — 최소 3점)
          <textarea id="f3DrawPolyCoords" rows="6" style="font-family:ui-monospace,monospace;font-size:11.5px;" placeholder="0, 0&#10;10, 0&#10;10, 5&#10;5, 5&#10;5, 10&#10;0, 10"></textarea>
        </label>
      </div>
      <div id="f3DrawRectBox" class="hidden" style="display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:6px;">
        <label class="field"><span id="f3DrLbl1">X1 (µm)</span><input id="f3DrV1" type="number" step="any" value="0" /></label>
        <label class="field"><span id="f3DrLbl2">Y1 (µm)</span><input id="f3DrV2" type="number" step="any" value="0" /></label>
        <label class="field"><span id="f3DrLbl3">X2 (µm)</span><input id="f3DrV3" type="number" step="any" value="10" /></label>
        <label class="field"><span id="f3DrLbl4">Y2 (µm)</span><input id="f3DrV4" type="number" step="any" value="10" /></label>
      </div>
      <div class="row" style="justify-content:space-between;align-items:center;margin-top:4px;">
        <span class="muted" style="font-size:11px;">존재하지 않는 Layer:DT 입력 시 새 레이어를 자동 생성합니다.</span>
        <button class="success" onclick="createF3CoordShape()">좌표로 도형 생성</button>
      </div>
    </div>
  </div>
</div>

<!-- Layer Color & Stipple Pattern Popover -->
<div id="layerStylePopover" class="hidden" style="position:fixed;z-index:2500;width:276px;background:#0f172a;border:1px solid #38bdf8;border-radius:10px;padding:10px;box-shadow:0 14px 36px rgba(0,0,0,0.65);font-size:11.5px;" onclick="event.stopPropagation()">
  <div class="row" style="justify-content:space-between;margin-bottom:8px;">
    <b id="lspTitle" style="color:#38bdf8;font-size:12px;">레이어 색상 · 무늬 패턴</b>
    <button class="small" style="padding:1px 6px;" onclick="closeLayerStylePopover()">×</button>
  </div>
  <div class="muted" style="font-size:10.5px;margin-bottom:4px;">색상 선택 (Color)</div>
  <div id="lspColors" style="display:grid;grid-template-columns:repeat(6,1fr);gap:4px;margin-bottom:6px;"></div>
  <div class="row" style="gap:6px;margin-bottom:8px;align-items:center;">
    <span class="muted" style="font-size:10.5px;">직접 색상:</span>
    <input id="lspCustomColor" type="color" style="width:28px;height:20px;border:1px solid var(--border);background:none;padding:0;cursor:pointer;" oninput="setLayerStyleColor(this.value)" />
    <span class="muted" style="font-size:10.5px;margin-left:auto;">투명도</span>
    <input id="lspOpacity" type="range" min="0.1" max="1" step="0.05" style="width:68px;" oninput="setLayerStyleOpacity(parseFloat(this.value))" />
  </div>
  <div class="muted" style="font-size:10.5px;margin-bottom:4px;">패턴 무늬 (Stipple / Hatch)</div>
  <div id="lspPatterns" style="display:grid;grid-template-columns:repeat(2,1fr);gap:4px;margin-bottom:8px;"></div>
  <div class="row" style="justify-content:space-between;gap:4px;">
    <button class="small" style="flex:1;font-size:10.5px;" onclick="applyStylePatternToGroup()">이 DB 전체에 무늬 적용</button>
    <button class="primary small" style="font-size:10.5px;" onclick="closeLayerStylePopover()">완료</button>
  </div>
</div>

<script>
// ==================== COMMON & CONVERTER ====================
let currentGdsPath = "";
let jobs = [];
let lastJobDeckPath = "";
let lastJobDeckText = "";

const LAYER_COLORS = [
  "#38bdf8", "#4ade80", "#fb923c", "#f472b6", "#a78bfa",
  "#facc15", "#2dd4bf", "#f87171", "#60a5fa", "#c084fc",
  "#a3e635", "#f43f5e"
];

const LAYER_PATTERNS = [
  { id: "solid",   name: "단색 (Solid)" },
  { id: "diag_r",  name: "사선 ///" },
  { id: "diag_l",  name: "역사선 \\\\\\" },
  { id: "cross",   name: "교차해치 ✕" },
  { id: "grid",    name: "격자 #" },
  { id: "checker", name: "바둑판 ▦" },
  { id: "hstripe", name: "가로줄 ≡" },
  { id: "vstripe", name: "세로줄 |||" },
  { id: "dots",    name: "점무늬 ⋮⋮" },
  { id: "hollow",  name: "외곽선만 □" }
];

const _patternFillCache = new Map();
const _patternSwatchCache = new Map();
let _lspActiveLayerIdx = -1;

function buildPatternTileCanvas(hex, alpha, patId, tileSize) {
  const sz = tileSize || 12;
  const c = document.createElement("canvas");
  c.width = sz; c.height = sz;
  const g = c.getContext("2d");
  const fg = hexToRgba(hex, Math.min(1.0, Math.max(0.2, alpha)));
  const bgSoft = hexToRgba(hex, Math.max(0.06, alpha * 0.16));
  g.strokeStyle = fg;
  g.fillStyle = fg;
  g.lineWidth = 1.4;

  if (patId === "solid") {
    g.fillStyle = fg;
    g.fillRect(0, 0, sz, sz);
  } else if (patId === "diag_r") {
    g.fillStyle = bgSoft; g.fillRect(0, 0, sz, sz);
    g.beginPath();
    g.moveTo(-2, sz + 2); g.lineTo(sz + 2, -2);
    g.moveTo(-2, 2); g.lineTo(2, -2);
    g.moveTo(sz - 2, sz + 2); g.lineTo(sz + 2, sz - 2);
    g.stroke();
  } else if (patId === "diag_l") {
    g.fillStyle = bgSoft; g.fillRect(0, 0, sz, sz);
    g.beginPath();
    g.moveTo(-2, -2); g.lineTo(sz + 2, sz + 2);
    g.moveTo(sz - 2, -2); g.lineTo(sz + 2, 2);
    g.moveTo(-2, sz - 2); g.lineTo(2, sz + 2);
    g.stroke();
  } else if (patId === "cross") {
    g.fillStyle = bgSoft; g.fillRect(0, 0, sz, sz);
    g.beginPath();
    g.moveTo(-2, sz + 2); g.lineTo(sz + 2, -2);
    g.moveTo(-2, -2); g.lineTo(sz + 2, sz + 2);
    g.stroke();
  } else if (patId === "grid") {
    g.fillStyle = bgSoft; g.fillRect(0, 0, sz, sz);
    g.beginPath();
    g.moveTo(0.5, 0); g.lineTo(0.5, sz);
    g.moveTo(0, 0.5); g.lineTo(sz, 0.5);
    g.stroke();
  } else if (patId === "checker") {
    const h = sz / 2;
    g.fillStyle = fg;
    g.fillRect(0, 0, h, h);
    g.fillRect(h, h, h, h);
  } else if (patId === "hstripe") {
    g.fillStyle = bgSoft; g.fillRect(0, 0, sz, sz);
    g.fillStyle = fg;
    g.fillRect(0, 0, sz, Math.max(2, Math.round(sz * 0.35)));
  } else if (patId === "vstripe") {
    g.fillStyle = bgSoft; g.fillRect(0, 0, sz, sz);
    g.fillStyle = fg;
    g.fillRect(0, 0, Math.max(2, Math.round(sz * 0.35)), sz);
  } else if (patId === "dots") {
    g.fillStyle = bgSoft; g.fillRect(0, 0, sz, sz);
    g.fillStyle = fg;
    const r = Math.max(1.3, sz * 0.14);
    g.beginPath(); g.arc(sz * 0.25, sz * 0.25, r, 0, Math.PI * 2); g.fill();
    g.beginPath(); g.arc(sz * 0.75, sz * 0.75, r, 0, Math.PI * 2); g.fill();
  }
  return c;
}

function getLayerFillStyle(targetCtx, hex, opacity, patId) {
  const pid = patId || "solid";
  if (pid === "hollow") return null;
  if (pid === "solid") return hexToRgba(hex, opacity);
  const key = `${hex}|${Number(opacity || 0.45).toFixed(2)}|${pid}`;
  let tile = _patternFillCache.get(key);
  if (!tile) {
    if (_patternFillCache.size > 160) _patternFillCache.clear();
    tile = buildPatternTileCanvas(hex, Math.min(0.95, (opacity || 0.45) * 1.45), pid, 10);
    _patternFillCache.set(key, tile);
  }
  return targetCtx.createPattern(tile, "repeat");
}

function getPatternSwatchDataUrl(hex, patId) {
  const pid = patId || "solid";
  const key = `${hex}|${pid}`;
  let url = _patternSwatchCache.get(key);
  if (!url) {
    if (_patternSwatchCache.size > 200) _patternSwatchCache.clear();
    const c = document.createElement("canvas");
    c.width = 20; c.height = 16;
    const g = c.getContext("2d");
    g.fillStyle = "#0b1120";
    g.fillRect(0, 0, 20, 16);
    if (pid !== "hollow") {
      const tile = buildPatternTileCanvas(hex, 0.85, pid, 8);
      g.fillStyle = g.createPattern(tile, "repeat");
      g.fillRect(1, 1, 18, 14);
    }
    g.strokeStyle = hex;
    g.lineWidth = 1.5;
    g.strokeRect(0.75, 0.75, 18.5, 14.5);
    url = c.toDataURL("image/png");
    _patternSwatchCache.set(key, url);
  }
  return url;
}

function openLayerStylePopover(idx, anchorEl, ev) {
  if (ev) ev.stopPropagation();
  const L = overlayLayers[idx];
  if (!L) return;
  _lspActiveLayerIdx = idx;
  const pop = document.getElementById("layerStylePopover");
  if (!pop) return;
  renderLayerStylePopoverContents();
  pop.classList.remove("hidden");
  const r = anchorEl.getBoundingClientRect();
  const pw = 280, ph = 310;
  let left = r.left - pw - 8;
  if (left < 8) left = Math.min(window.innerWidth - pw - 8, r.right + 8);
  let top = Math.min(window.innerHeight - ph - 8, Math.max(8, r.top - 40));
  pop.style.left = left + "px";
  pop.style.top = top + "px";
}

function closeLayerStylePopover() {
  const pop = document.getElementById("layerStylePopover");
  if (pop) pop.classList.add("hidden");
  _lspActiveLayerIdx = -1;
}

function renderLayerStylePopoverContents() {
  const L = overlayLayers[_lspActiveLayerIdx];
  if (!L) return;
  const curCol = L.color || "#38bdf8";
  const curPat = L.pattern || "solid";
  const titleEl = document.getElementById("lspTitle");
  if (titleEl) titleEl.textContent = `스타일 — L${L.layer}:${L.datatype} (${L.displaySourceFile || L.source_file || L.name})`;
  const cc = document.getElementById("lspCustomColor");
  if (cc) cc.value = curCol;
  const op = document.getElementById("lspOpacity");
  if (op) op.value = String(L.opacity ?? 0.45);

  const colBox = document.getElementById("lspColors");
  if (colBox) {
    colBox.innerHTML = LAYER_COLORS.map(c => `
      <button type="button" onclick="setLayerStyleColor('${c}')" style="height:20px;border-radius:4px;background:${c};border:${c.toLowerCase()===curCol.toLowerCase() ? '2px solid #fff' : '1px solid rgba(255,255,255,0.2)'};cursor:pointer;padding:0;" title="${c}"></button>`).join("");
  }
  const patBox = document.getElementById("lspPatterns");
  if (patBox) {
    patBox.innerHTML = LAYER_PATTERNS.map(p => {
      const sw = getPatternSwatchDataUrl(curCol, p.id);
      const act = (p.id === curPat);
      return `
        <button type="button" onclick="setLayerStylePattern('${p.id}')" style="display:flex;align-items:center;gap:6px;padding:4px 6px;border-radius:5px;background:${act ? 'rgba(56,189,248,0.22)' : '#1e293b'};border:1px solid ${act ? '#38bdf8' : '#334155'};color:#e2e8f0;font-size:10.5px;cursor:pointer;text-align:left;">
          <img src="${sw}" width="20" height="16" style="border-radius:2px;flex-shrink:0;" />
          <span style="white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">${p.name}</span>
        </button>`;
    }).join("");
  }
}

function setLayerStyleColor(hex) {
  const L = overlayLayers[_lspActiveLayerIdx];
  if (!L) return;
  L.color = hex;
  renderLayerStylePopoverContents();
  renderLayerSidebar();
  renderCanvas();
}

function setLayerStyleOpacity(val) {
  const L = overlayLayers[_lspActiveLayerIdx];
  if (!L || !isFinite(val)) return;
  L.opacity = val;
  renderLayerSidebar();
  renderCanvas();
}

function setLayerStylePattern(patId) {
  const L = overlayLayers[_lspActiveLayerIdx];
  if (!L) return;
  L.pattern = patId;
  renderLayerStylePopoverContents();
  renderLayerSidebar();
  renderCanvas();
}

function applyStylePatternToGroup() {
  const L = overlayLayers[_lspActiveLayerIdx];
  if (!L) return;
  const gKey = getGroupKey(L);
  const pat = L.pattern || "solid";
  for (const item of overlayLayers) {
    if (getGroupKey(item) === gKey) item.pattern = pat;
  }
  renderLayerSidebar();
  renderCanvas();
}

window.addEventListener("click", () => { closeLayerStylePopover(); });

function esc(s) {
  return String(s ?? "").replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}

function isValidMebes12_2(name) {
  const base = String(name || "").split(/[\\/]/).pop();
  const dot = base.lastIndexOf(".");
  if (dot <= 0) return false;
  const stem = base.slice(0, dot), ext = base.slice(dot + 1);
  return stem.length >= 1 && stem.length <= 12 && ext.length === 2 &&
         /^[A-Za-z0-9_-]+$/.test(stem) && /^[A-Za-z0-9]+$/.test(ext);
}

function formatMebes12_2(raw, idx) {
  const base = String(raw || "").split(/[\\/]/).pop();
  const dot = base.lastIndexOf(".");
  let stem = (dot > 0 ? base.slice(0, dot) : base).replace(/[^A-Za-z0-9_-]/g, "").toUpperCase().slice(0, 12);
  if (!stem) stem = "PATTERN";
  let ext = (dot > 0 ? base.slice(dot + 1) : "").replace(/[^A-Za-z0-9]/g, "").toUpperCase();
  if (ext.length !== 2) ext = String((idx + 1) % 100).padStart(2, "0");
  return `${stem}.${ext}`;
}

function switchMainView(v) {
  document.getElementById("viewConvert").classList.toggle("hidden", v !== "convert");
  document.getElementById("viewViewer").classList.toggle("hidden", v !== "viewer");
  document.getElementById("viewPgWork").classList.toggle("hidden", v !== "pgwork");
  document.getElementById("viewManual").classList.toggle("hidden", v !== "manual");
  document.getElementById("navConvert").classList.toggle("active", v === "convert");
  document.getElementById("navViewer").classList.toggle("active", v === "viewer");
  document.getElementById("navPgWork").classList.toggle("active", v === "pgwork");
  document.getElementById("navManual").classList.toggle("active", v === "manual");
  if (v === "viewer") { resizeCanvas(); renderCanvas(); }
}

function renderJobs() {
  const tb = document.getElementById("jobsBody");
  if (!jobs.length) {
    tb.innerHTML = '<tr><td colspan="9" class="muted" style="text-align:center;padding:16px;">GDS 파일을 불러오거나 "+ 레이어 추가"를 클릭하세요.</td></tr>';
    return;
  }
  tb.innerHTML = jobs.map((j, idx) => {
    const ok = isValidMebes12_2(j.output_filename);
    const badge = ok ? '<span class="status-ok" style="font-size:11px;">✓ 12.2</span>'
                     : '<span class="status-warn">⚠ 비표준</span>';
    return `<tr>
      <td><input type="checkbox" ${j.enabled !== false ? 'checked' : ''} onchange="jobs[${idx}].enabled=this.checked" /></td>
      <td><input type="text" value="${esc(j.layer_spec)}" onchange="jobs[${idx}].layer_spec=this.value" /></td>
      <td><input type="text" value="${esc(j.output_filename)}" onchange="jobs[${idx}].output_filename=this.value; renderJobs();" /></td>
      <td>${badge}</td>
      <td><input type="text" value="${esc(j.pattern_name)}" onchange="jobs[${idx}].pattern_name=this.value" /></td>
      <td><select onchange="jobs[${idx}].mode=this.value">
        <option value="" ${!j.mode ? 'selected' : ''}>기본</option>
        <option value="5" ${j.mode==='5' ? 'selected' : ''}>Mode 5</option>
        <option value="4" ${j.mode==='4' ? 'selected' : ''}>Mode 4</option>
      </select></td>
      <td><input type="text" value="${esc(j.au)}" onchange="jobs[${idx}].au=this.value" placeholder="기본" /></td>
      <td><input type="text" value="${esc(j.stripe)}" onchange="jobs[${idx}].stripe=this.value" placeholder="기본" /></td>
      <td><button class="danger small" onclick="removeJob(${idx})">삭제</button></td>
    </tr>`;
  }).join("");
}

function autoFormatAllNames() {
  jobs.forEach((j, idx) => {
    j.output_filename = formatMebes12_2(j.output_filename || `LAYER_${idx+1}`, idx);
    j.pattern_name = j.output_filename.slice(0, j.output_filename.lastIndexOf("."));
  });
  renderJobs(); syncTableToText();
}
function addJobRow() {
  const idx = jobs.length, fname = formatMebes12_2(`MASK_L${idx+1}`, idx);
  jobs.push({ enabled: true, layer_spec: "1:0", output_filename: fname, pattern_name: fname.split(".")[0], mode: "", au: "", stripe: "" });
  renderJobs();
}
function removeJob(idx) { jobs.splice(idx, 1); renderJobs(); }
function toggleAllRows(v) { jobs.forEach(j => j.enabled = v); renderJobs(); }

function buildBatchTextFromUI() {
  const lines = [
    "# GDSII to MEBES Batch Configuration (12.2 Naming)",
    `input = ${currentGdsPath}`,
    `output_dir = ${document.getElementById("outputDir").value.trim() || "./mebes_out"}`,
  ];
  const top = document.getElementById("topCell").value.trim();
  if (top) lines.push(`top = ${top}`);
  lines.push(`mode = ${document.getElementById("defaultMode").value}`);
  lines.push(`au = ${document.getElementById("defaultAu").value}`);
  lines.push(`scale = ${document.getElementById("defaultScale").value}`);
  lines.push(`bias_um = ${document.getElementById("defaultBias").value || "0"}`);
  const mir = document.getElementById("defaultMirror").value;
  lines.push(`mirror_x = ${mir === "x" || mir === "xy" ? "true" : "false"}`);
  lines.push(`mirror_y = ${mir === "y" || mir === "xy" ? "true" : "false"}`);
  lines.push(`stripe = ${document.getElementById("defaultStripe").value}`);
  lines.push(`merge = ${document.getElementById("mergeAdjacent").value}`);
  lines.push("");
  for (const j of jobs) {
    if (j.enabled === false) continue;
    let row = `${j.layer_spec}, ${j.output_filename}`;
    if (j.pattern_name || j.mode || j.au || j.stripe) row += `, ${j.pattern_name || ""}`;
    if (j.mode || j.au || j.stripe) row += `, ${j.mode || ""}`;
    if (j.au || j.stripe) row += `, ${j.au || ""}`;
    if (j.stripe) row += `, ${j.stripe}`;
    lines.push(row);
  }
  return lines.join("\n") + "\n";
}
function syncTableToText() { document.getElementById("batchTextarea").value = buildBatchTextFromUI(); }

async function applyTextToTable() {
  const resp = await fetch("/api/parse-batch", { method: "POST", body: document.getElementById("batchTextarea").value });
  const data = await resp.json();
  if (!resp.ok) { alert("파싱 오류: " + data.error); return; }
  if (data.input_gds_path) { currentGdsPath = data.input_gds_path; document.getElementById("localGdsPath").value = currentGdsPath; }
  if (data.output_dir) document.getElementById("outputDir").value = data.output_dir;
  document.getElementById("defaultMode").value = String(data.default_mode || 5);
  document.getElementById("defaultAu").value = String(data.default_au || 0.001);
  if (data.default_scale) document.getElementById("defaultScale").value = String(data.default_scale);
  if (data.default_bias_um !== undefined) document.getElementById("defaultBias").value = String(data.default_bias_um);
  document.getElementById("defaultMirror").value =
    (data.mirror_x && data.mirror_y) ? "xy" : (data.mirror_x ? "x" : (data.mirror_y ? "y" : "none"));
  document.getElementById("defaultStripe").value = String(data.default_stripe || 1024);
  document.getElementById("mergeAdjacent").value = data.merge_adjacent ? "true" : "false";
  jobs = (data.jobs || []).map(j => ({
    enabled: true, layer_spec: j.layer_spec || "", output_filename: j.output_filename || "",
    pattern_name: j.pattern_name || "", mode: j.mode ? String(j.mode) : "",
    au: j.au ? String(j.au) : "", stripe: j.stripe ? String(j.stripe) : ""
  }));
  renderJobs(); switchBatchTab("table");
}

function switchBatchTab(name) {
  const isTable = name === "table";
  document.getElementById("tabTable").classList.toggle("hidden", !isTable);
  document.getElementById("tabText").classList.toggle("hidden", isTable);
  document.getElementById("tabTableBtn").classList.toggle("active", isTable);
  document.getElementById("tabTextBtn").classList.toggle("active", !isTable);
  if (!isTable) syncTableToText();
}

function applyScanResult(data) {
  currentGdsPath = data.gds_path;
  document.getElementById("localGdsPath").value = currentGdsPath;
  document.getElementById("defaultAu").value = data.dbu_um;

  const sel = document.getElementById("topCell");
  sel.innerHTML = '<option value="">(자동 감지)</option>';
  const seen = new Set();
  for (const c of [...(data.top_cells || []), ...(data.all_cells || [])]) {
    if (seen.has(c)) continue; seen.add(c);
    const opt = document.createElement("option");
    opt.value = c; opt.textContent = (data.top_cells || []).includes(c) ? `${c} (Top)` : c;
    sel.appendChild(opt);
  }
  if (data.top_cells && data.top_cells.length > 0) sel.value = data.top_cells[0];

  const info = document.getElementById("gdsInfo");
  info.classList.remove("hidden");
  info.innerHTML = `<div><b>라이브러리:</b> ${esc(data.library_name || "(없음)")}</div>
    <div><b>DBU:</b> ${data.dbu_um} µm</div>
    <div><b>셀:</b> ${(data.all_cells || []).length}개</div>
    <div><b>레이어:</b> ${(data.layers || []).length}개</div>`;

  const prefix = (data.display_name || "MASK").replace(/\.[^.]+$/, "").replace(/[^A-Za-z0-9]/g, "").toUpperCase().slice(0, 5) || "MASK";
  jobs = (data.layers || []).map((l, idx) => {
    let base = `${prefix}_L${l.layer}_${l.datatype}`;
    if (base.length > 12) base = `L${l.layer}_D${l.datatype}`;
    const fname = formatMebes12_2(base, idx);
    return { enabled: true, layer_spec: `${l.layer}:${l.datatype}`, output_filename: fname, pattern_name: fname.split(".")[0], mode: "", au: "", stripe: "" };
  });
  renderJobs(); syncTableToText();
  document.getElementById("runStatus").textContent = `${jobs.length}개 레이어가 12.2 파일명 규칙으로 로드되었습니다.`;
}

async function uploadGdsFile(file) {
  document.getElementById("runStatus").textContent = "GDS 업로드 및 스캔 중...";
  const resp = await fetch("/api/upload-gds?name=" + encodeURIComponent(file.name), { method: "POST", body: file });
  const data = await resp.json();
  if (!resp.ok) { alert("GDS 오류: " + data.error); return; }
  applyScanResult(data);
}
async function scanLocalPath() {
  const p = document.getElementById("localGdsPath").value.trim();
  if (!p) { alert("경로를 입력하세요."); return; }
  const resp = await fetch("/api/scan-path", { method: "POST", body: p });
  const data = await resp.json();
  if (!resp.ok) { alert("경로 스캔 오류: " + data.error); return; }
  applyScanResult(data);
}
async function sendCurrentGdsToViewer() {
  if (!currentGdsPath) { alert("먼저 GDS 파일을 불러오세요."); return; }
  const resp = await fetch("/api/overlay-path?fmt=gds", { method: "POST", body: currentGdsPath });
  const data = await resp.json();
  if (!resp.ok) { alert("로드 오류: " + data.error); return; }
  appendOverlayLayers(data.layers, true);
}

async function runBatch() {
  const inText = !document.getElementById("tabText").classList.contains("hidden");
  const batchText = inText ? document.getElementById("batchTextarea").value : buildBatchTextFromUI();
  if (!currentGdsPath && !batchText.includes("input =")) { alert("먼저 GDS 파일을 불러오세요."); return; }
  const btn = document.getElementById("runBtn");
  btn.disabled = true;
  document.getElementById("runStatus").textContent = "Fracturing 실행 중...";
  try {
    const resp = await fetch("/api/run-batch", { method: "POST", body: batchText });
    const data = await resp.json();
    if (!resp.ok) { alert("실행 오류: " + data.error); return; }

    lastJobDeckPath = data.job_deck_path || "";
    lastJobDeckText = data.job_deck_text || "";
    document.getElementById("openJobDeckBtn").classList.toggle("hidden", !lastJobDeckPath);
    document.getElementById("dlJobDeckBtn").classList.toggle("hidden", !lastJobDeckText);

    const okCount = data.results.filter(r => r.success).length;
    document.getElementById("runStatus").textContent = `완료: ${okCount}/${data.results.length} 성공 (Job Deck: ${lastJobDeckPath})`;
    document.getElementById("resultsWrap").classList.remove("hidden");
    const isFracOnly = (window.MASK_APP_MODE === "fracture");
    document.getElementById("resultsBody").innerHTML = data.results.map(r => {
      const ogBadge = !r.success ? '' : (r.offgrid_vertices > 0
        ? `<span class="status-warn" title="AU 정수 격자 외 꼭짓점 검출 (자동 반올림 처리)">[Off-grid: ${r.offgrid_vertices}pts / max ${Number(r.max_offgrid_nm || 0).toFixed(2)}nm]</span>`
        : `<span class="status-ok" style="font-size:10.5px;">[On-grid]</span>`);
      return `
      <tr>
        <td>${r.success ? '<span class="status-ok">성공</span>' : '<span class="status-err">실패</span>'}</td>
        <td><code>${esc(r.layer_spec)}</code></td>
        <td>${esc(r.output_path)} ${r.valid_mebes_name ? '<span class="status-ok" style="font-size:11px;">[12.2]</span>' : ''} ${ogBadge}</td>
        <td>${r.success ? `${r.total_figures} (${r.rectangles}/${r.parallelograms}/${r.trapezoids})` : esc(r.error)}</td>
        <td>${r.success ? r.stripes : '-'}</td>
        <td>${r.success ? (r.bytes.toLocaleString() + ' B') : '-'}</td>
        <td>${r.success ? `
          ${isFracOnly ? '' : `<button class="primary small" onclick="addResultToViewer(${r.download_id})">+ 뷰어 오버랩</button>`}
          <a href="/api/download?id=${r.download_id}" style="margin-left:4px;"><button class="small">다운로드</button></a>
        ` : '-'}</td>
      </tr>`;
    }).join("");
  } finally { btn.disabled = false; }
}

function downloadBatchText() {
  const inText = !document.getElementById("tabText").classList.contains("hidden");
  const blob = new Blob([inText ? document.getElementById("batchTextarea").value : buildBatchTextFromUI()], { type: "text/plain;charset=utf-8" });
  const a = document.createElement("a"); a.href = URL.createObjectURL(blob); a.download = "batch.txt"; a.click();
}
function downloadGeneratedJobDeck() {
  if (!lastJobDeckText) return;
  const blob = new Blob([lastJobDeckText], { type: "text/plain;charset=utf-8" });
  const a = document.createElement("a"); a.href = URL.createObjectURL(blob); a.download = "mask_job.jb"; a.click();
}
async function openGeneratedJobDeckOverlay() {
  if (!lastJobDeckPath) return;
  const resp = await fetch("/api/overlay-path?fmt=job", { method: "POST", body: lastJobDeckPath });
  const data = await resp.json();
  if (!resp.ok) { alert("Job Deck 열기 오류: " + data.error); return; }
  appendOverlayLayers(data.layers, true);
}
async function addResultToViewer(dlId) {
  const resp = await fetch("/api/overlay-result?id=" + dlId);
  const data = await resp.json();
  if (!resp.ok) { alert("로드 오류: " + data.error); return; }
  appendOverlayLayers(data.layers, true);
}

// ==================== MULTI-FORMAT CAD VIEWER ====================
const canvas = document.getElementById("viewerCanvas");
const ctx = canvas.getContext("2d");

let overlayLayers = []; // [{ id, name, source_file, source_format, layer, datatype, color, opacity, visible, ... }]
let collapsedGroups = {}; // groupKey -> bool
let measurements = [];  // [{ type: 'ruler'|'angle', p1, p2, p3?, label }]
let activeTool = "boxzoom";
let pendingPts = [];    // Points clicked so far for current measurement
let snapPreview = null; // { x, y, kind: 'vertex'|'edge', edge?: [x1,y1,x2,y2] }
let boxZoomStart = null;
let boxZoomCur = null;
let densityGrid = null; // { cols, rows, minX, minY, cellW, cellH, cells: [0..1], minPct, maxPct, avgPct }

let cam = { x: 0, y: 0, scale: 1.0, dragging: false, lastMx: 0, lastMy: 0, mouseWx: 0, mouseWy: 0 };

function resizeCanvas() {
  const rect = canvas.getBoundingClientRect();
  if (rect.width <= 0 || rect.height <= 0) return;
  const dpr = window.devicePixelRatio || 1;
  canvas.width = Math.round(rect.width * dpr);
  canvas.height = Math.round(rect.height * dpr);
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
}
window.addEventListener("resize", () => { resizeCanvas(); renderCanvas(); });

function worldToScreen(wx, wy) {
  const w = canvas.clientWidth, h = canvas.clientHeight;
  return [(wx - cam.x) * cam.scale + w * 0.5, h * 0.5 - (wy - cam.y) * cam.scale];
}
function screenToWorld(sx, sy) {
  const w = canvas.clientWidth, h = canvas.clientHeight;
  return [(sx - w * 0.5) / cam.scale + cam.x, (h * 0.5 - sy) / cam.scale + cam.y];
}

function getCombinedBBox() {
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const L of overlayLayers) {
    if (!L.visible || !L.shapes.length) continue;
    const b = L.bbox_um;
    if (b[2] > b[0] || b[3] > b[1]) {
      minX = Math.min(minX, b[0]); minY = Math.min(minY, b[1]);
      maxX = Math.max(maxX, b[2]); maxY = Math.max(maxY, b[3]);
    }
  }
  if (!isFinite(minX)) return null;
  return { minX, minY, maxX, maxY };
}

function fitView() {
  const b = getCombinedBBox();
  if (!b) { renderCanvas(); return; }
  const w = canvas.clientWidth || 800, h = canvas.clientHeight || 600;
  const bw = Math.max(1e-6, b.maxX - b.minX), bh = Math.max(1e-6, b.maxY - b.minY);
  cam.x = 0.5 * (b.minX + b.maxX);
  cam.y = 0.5 * (b.minY + b.maxY);
  cam.scale = Math.min((w * 0.86) / bw, (h * 0.86) / bh);
  renderCanvas();
}

function zoomBy(factor, cx, cy) {
  const w = canvas.clientWidth, h = canvas.clientHeight;
  const sx = (cx !== undefined) ? cx : w * 0.5, sy = (cy !== undefined) ? cy : h * 0.5;
  const [wx, wy] = screenToWorld(sx, sy);
  cam.scale = Math.max(1e-6, Math.min(1e7, cam.scale * factor));
  cam.x = wx - (sx - w * 0.5) / cam.scale;
  cam.y = wy - (h * 0.5 - sy) / cam.scale;
  renderCanvas();
}

let layerEditMode = false;

function toggleLayerEditMode(forceState) {
  layerEditMode = (typeof forceState === "boolean") ? forceState : !layerEditMode;
  const btn = document.getElementById("btnLayerEditMode");
  const lbl = document.getElementById("btnLayerEditModeLabel");
  if (btn) {
    btn.classList.toggle("active", layerEditMode);
    btn.style.borderColor = layerEditMode ? "#34d399" : "";
    btn.style.background = layerEditMode ? "rgba(52,211,153,0.18)" : "";
    btn.style.color = layerEditMode ? "#6ee7b7" : "";
  }
  if (lbl) lbl.textContent = layerEditMode ? "레이어 편집 ON" : "레이어 편집 OFF";
  for (const did of ["tool_drawrect", "tool_drawpoly"]) {
    const db = document.getElementById(did);
    if (db) {
      db.disabled = !layerEditMode;
      db.style.opacity = layerEditMode ? "1" : "0.4";
      db.style.cursor = layerEditMode ? "pointer" : "not-allowed";
      if (!layerEditMode) db.classList.remove("active");
    }
  }
  const eqb = document.getElementById("editQuickBar");
  if (eqb) eqb.classList.toggle("hidden", !layerEditMode);
  if (layerEditMode) {
    if (typeof syncEditActiveLayerDropdown === "function") syncEditActiveLayerDropdown();
    setTool("inspect");
  } else {
    editDrag = null;
    editHoverHandle = null;
    drawRectStart = null; drawRectCur = null; drawPolyPts = [];
    if (activeTool === "drawrect" || activeTool === "drawpoly") setTool("boxzoom");
    else {
      if (typeof renderInspectHud === "function") renderInspectHud();
      renderCanvas();
    }
  }
}

function setTool(t) {
  if ((t === "drawrect" || t === "drawpoly") && !layerEditMode) return;
  activeTool = t;
  pendingPts = [];
  snapPreview = null;
  boxZoomStart = null;
  boxZoomCur = null;
  if (typeof drawRectStart !== "undefined") { drawRectStart = null; drawRectCur = null; }
  if (typeof drawPolyPts !== "undefined") { drawPolyPts = []; }
  for (const id of ["pan", "boxzoom", "inspect", "ruler", "ruler45", "corner", "c2c", "oneedge", "edge", "angle", "marker", "drawrect", "drawpoly"]) {
    const el = document.getElementById("tool_" + id);
    if (el) el.classList.toggle("active", id === t);
  }
  const ebIns = document.getElementById("eb_inspect");
  if (ebIns) ebIns.classList.toggle("primary", t === "inspect");
  const mBtn = document.getElementById("btnMarkerMode");
  if (mBtn) mBtn.classList.toggle("primary", t === "marker");
  const hints = {
    boxzoom: "좌드래그 위→아래: 확대 / 아래→위: 축소 · 우드래그: 이동 · 휠: 줌",
    pan: "좌/우드래그: 이동 · 휠: 줌 · [Z] 줌 모드 · [F] 전체맞춤",
    inspect: layerEditMode
      ? "편집 ON: 도형 드래그=이동 · 꼭짓점(□)=수정 · 변(◇)=스트레치 · Del=삭제 · Ctrl+Z=취소"
      : "읽기 전용 선택: 도형을 클릭해 속성을 확인하세요 (수정하려면 '레이어 편집'을 ON 하세요)",
    ruler: "시작점과 끝점을 차례로 클릭하세요 (ESC: 취소)",
    ruler45: "시작점 클릭 후 0°/45°/90°/135° 방향으로 스냅됩니다",
    corner: "원코너: 도형 꼭짓점 1개 클릭 → 좌표·내각·인접변 표시 (좌드래그: 확대/축소 · 우드래그: 이동)",
    c2c: "코너 to 코너: 첫 꼭짓점 → 두 번째 꼭짓점 클릭 (측정 중에도 좌드래그 확대/축소 · 우드래그 이동 가능)",
    oneedge: "원엣지: 도형 변 1개 클릭 → 길이·방향·중심좌표 표시 (좌드래그: 확대/축소 · 우드래그: 이동)",
    edge: "엣지 to 엣지: 첫 변 → 두 번째 변 클릭 (측정 중에도 좌드래그 확대/축소 · 우드래그 이동 가능)",
    angle: "첫 번째 점 → 꼭짓점(중심) → 세 번째 점 클릭 (3점 각도)",
    marker: "캔버스에서 원하는 위치를 좌클릭해 마커를 찍으세요 (꼭짓점 자동 스냅 · ESC: 해제)",
    drawrect: "레탱글 그리기: 캔버스에서 좌드래그로 사각형을 그리세요 (그리드 스냅 적용 · Ctrl+Z: 되돌리기)",
    drawpoly: "다각형 그리기: 꼭짓점을 차례로 클릭하고 더블클릭 또는 Enter로 완성하세요 (ESC: 취소)"
  };
  document.getElementById("toolHint").textContent = hints[t] || "";
  if (typeof syncEditActiveLayerDropdown === "function") syncEditActiveLayerDropdown();
  if (typeof renderInspectHud === "function") renderInspectHud();
  canvas.style.cursor = (t === "pan") ? "grab" : "crosshair";
  renderCanvas();
}

let nextDbInstanceId = 1;

function clearAllOverlayArtifacts() {
  densityGrid = null;
  if (typeof viewerMarkers !== "undefined") {
    viewerMarkers = [];
    activeMarkerIdx = -1;
    if (typeof renderMarkerList === "function") renderMarkerList();
  }
  if (typeof cdGuideSites !== "undefined") {
    cdGuideSites = [];
    if (typeof renderCdSitesTable === "function") renderCdSitesTable();
  }
  if (typeof measurements !== "undefined") {
    measurements = [];
    pendingPts = [];
    if (typeof renderMeasurementsList === "function") renderMeasurementsList();
  }
  if (typeof navGotoPin !== "undefined") navGotoPin = null;
  if (typeof selectedShape !== "undefined") {
    selectedShape = null;
    if (typeof renderInspectHud === "function") renderInspectHud();
  }
  if (typeof cellHierarchies !== "undefined") {
    cellHierarchies = [];
    selectedCellHighlight = null;
    if (typeof renderCellHierarchyTree === "function") renderCellHierarchyTree();
  }
  if (typeof mcdOverlay !== "undefined") mcdOverlay = null;
}

function appendOverlayLayers(newLayers, switchToViewer) {
  if (!newLayers || !newLayers.length) return;
  const hadLayers = overlayLayers.length > 0;

  // Separate repeated loads of the same DB filename into independent groups
  const batchGroups = new Map();
  for (const L of newLayers) {
    const fmt = (L.source_format || "mebes").toLowerCase();
    const rawFile = L.source_file || L.name || "DB";
    const batchKey = `${fmt}::${rawFile}`;
    if (!batchGroups.has(batchKey)) {
      const gid = nextDbInstanceId++;
      // Count existing groups with the same (fmt, rawFile)
      const existingGids = new Set();
      for (const ex of overlayLayers) {
        if ((ex.source_format || "mebes").toLowerCase() === fmt && (ex.source_file || ex.name || "DB") === rawFile) {
          existingGids.add(ex.dbGroupId || 0);
        }
      }
      const dupNum = existingGids.size + 1;
      const dispFile = dupNum > 1 ? `${rawFile} (#${dupNum})` : rawFile;
      batchGroups.set(batchKey, { gid, dispFile });
    }
    const gInfo = batchGroups.get(batchKey);
    const col = LAYER_COLORS[overlayLayers.length % LAYER_COLORS.length];
    L.color = col;
    L.pattern = "solid";
    L.opacity = 0.45;
    L.visible = true;
    L.shiftX = 0.0;
    L.shiftY = 0.0;
    L.scaleFactor = 1.0;
    L.mirrorX = false;
    L.mirrorY = false;
    L.dbGroupId = gInfo.gid;
    L.displaySourceFile = gInfo.dispFile;
    overlayLayers.push(L);
  }
  renderLayerSidebar();
  recalcDensity();
  if (switchToViewer) switchMainView("viewer");
  if (!hadLayers) fitView();
  else renderCanvas();
}

function clearAllOverlayLayers() {
  overlayLayers = [];
  collapsedGroups = {};
  clearAllOverlayArtifacts();
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

function removeOverlayLayer(idx) {
  overlayLayers.splice(idx, 1);
  if (!overlayLayers.length) {
    collapsedGroups = {};
    clearAllOverlayArtifacts();
  }
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

function getGroupKey(L) {
  return `${(L.source_format || "mebes").toLowerCase()}::${L.dbGroupId || 0}::${L.displaySourceFile || L.source_file || L.name}`;
}

function getGroupDisplayName(groupKey) {
  const parts = groupKey.split("::");
  return parts.length >= 3 ? parts.slice(2).join("::") : parts.slice(1).join("::");
}

function fmtSigned(v) {
  return (v >= 0 ? "+" : "") + v.toFixed(3);
}

function scaleGroup(groupKey, factor) {
  if (!isFinite(factor) || factor <= 0 || factor === 1) return;
  let newScale = 1.0;
  const fname = getGroupDisplayName(groupKey);
  for (const L of overlayLayers) {
    if (getGroupKey(L) !== groupKey) continue;
    L.scaleFactor = (L.scaleFactor || 1.0) * factor;
    newScale = L.scaleFactor;
    L.shiftX = (L.shiftX || 0) * factor;
    L.shiftY = (L.shiftY || 0) * factor;
    L.bbox_um[0] *= factor; L.bbox_um[2] *= factor;
    L.bbox_um[1] *= factor; L.bbox_um[3] *= factor;
    L.pattern_area_um2 *= (factor * factor);
    if (L.stripe_height_um) L.stripe_height_um *= factor;
    if (L.origin_um && L.origin_um.length >= 2) {
      L.origin_um[0] *= factor; L.origin_um[1] *= factor;
    }
    for (const s of L.shapes) {
      for (let i = 1; i + 1 < s.length; i += 2) {
        s[i] *= factor;
        s[i + 1] *= factor;
      }
    }
  }
  const stEl = document.getElementById("statusMove");
  if (stEl) stEl.textContent = `DB 배율 [${fname}]: ×${factor} (누적 배율: ${newScale}X)`;
  renderLayerSidebar();
  recalcDensity();
  fitView();
}

function applyGroupDelta(groupKey, dx, dy) {
  if (!isFinite(dx) || !isFinite(dy) || (dx === 0 && dy === 0)) return;
  let totalSx = 0, totalSy = 0;
  const fname = getGroupDisplayName(groupKey);
  for (const L of overlayLayers) {
    if (getGroupKey(L) !== groupKey) continue;
    L.shiftX = (L.shiftX || 0) + dx;
    L.shiftY = (L.shiftY || 0) + dy;
    totalSx = L.shiftX; totalSy = L.shiftY;
    L.bbox_um[0] += dx; L.bbox_um[2] += dx;
    L.bbox_um[1] += dy; L.bbox_um[3] += dy;
    if (L.origin_um && L.origin_um.length >= 2) {
      L.origin_um[0] += dx; L.origin_um[1] += dy;
    }
    for (const s of L.shapes) {
      for (let i = 1; i + 1 < s.length; i += 2) {
        s[i] += dx;
        s[i + 1] += dy;
      }
    }
  }
  const stEl = document.getElementById("statusMove");
  if (stEl) {
    stEl.textContent = `DB 이동 [${fname}]: ΔX=${fmtSigned(dx)}, ΔY=${fmtSigned(dy)} µm (누적: ${fmtSigned(totalSx)}, ${fmtSigned(totalSy)} µm)`;
  }
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

async function mirrorGroup(groupKey, axis) {
  const b = getGroupBBox(groupKey);
  if (!b) return;
  const cx = 0.5 * (b.minX + b.maxX);
  const cy = 0.5 * (b.minY + b.maxY);
  const fname = getGroupDisplayName(groupKey);
  const affected = [];
  for (const L of overlayLayers) {
    if (getGroupKey(L) !== groupKey) continue;
    if (axis === "x") L.mirrorX = !L.mirrorX;
    if (axis === "y") L.mirrorY = !L.mirrorY;
    for (const s of L.shapes) {
      for (let i = 1; i + 1 < s.length; i += 2) {
        if (axis === "x") s[i] = 2 * cx - s[i];
        if (axis === "y") s[i + 1] = 2 * cy - s[i + 1];
      }
    }
    if (axis === "x") {
      const nb0 = 2 * cx - L.bbox_um[2], nb2 = 2 * cx - L.bbox_um[0];
      L.bbox_um[0] = Math.min(nb0, nb2); L.bbox_um[2] = Math.max(nb0, nb2);
      if (L.origin_um && L.origin_um.length >= 2) L.origin_um[0] = 2 * cx - L.origin_um[0];
    }
    if (axis === "y") {
      const nb1 = 2 * cy - L.bbox_um[3], nb3 = 2 * cy - L.bbox_um[1];
      L.bbox_um[1] = Math.min(nb1, nb3); L.bbox_um[3] = Math.max(nb1, nb3);
      if (L.origin_um && L.origin_um.length >= 2) L.origin_um[1] = 2 * cy - L.origin_um[1];
    }
    affected.push(L);
  }
  const stEl = document.getElementById("statusMove");
  if (stEl) stEl.textContent = `DB 미러 반전 [${fname}]: ${axis === "x" ? "좌우(Mirror X)" : "상하(Mirror Y)"}`;
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
  if (typeof syncLayerToServer === "function") {
    for (const L of affected) {
      try { await syncLayerToServer(L); } catch (_) {}
    }
  }
}

const groupShiftInputs = {};

function applyInlineGroupShift(groupKey, gIdx, dirX, dirY) {
  const ix = document.getElementById(`gShiftX_${gIdx}`);
  const iy = document.getElementById(`gShiftY_${gIdx}`);
  const vx = parseFloat(ix ? ix.value : "0");
  const vy = parseFloat(iy ? iy.value : "0");
  const safeX = isFinite(vx) ? vx : 0;
  const safeY = isFinite(vy) ? vy : 0;
  groupShiftInputs[groupKey] = { x: safeX, y: safeY };
  if (dirX === 0 && dirY === 0) {
    applyGroupDelta(groupKey, safeX, safeY);
  } else {
    const stepX = Math.abs(safeX) > 1e-9 ? Math.abs(safeX) : (Math.abs(safeY) > 1e-9 ? Math.abs(safeY) : 10);
    const stepY = Math.abs(safeY) > 1e-9 ? Math.abs(safeY) : (Math.abs(safeX) > 1e-9 ? Math.abs(safeX) : 10);
    applyGroupDelta(groupKey, dirX * stepX, dirY * stepY);
  }
}

function getGroupBBox(groupKey) {
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const L of overlayLayers) {
    if (getGroupKey(L) !== groupKey || !L.shapes.length) continue;
    const b = L.bbox_um;
    if (b[2] > b[0] || b[3] > b[1]) {
      minX = Math.min(minX, b[0]); minY = Math.min(minY, b[1]);
      maxX = Math.max(maxX, b[2]); maxY = Math.max(maxY, b[3]);
    }
  }
  if (!isFinite(minX)) return null;
  return { minX, minY, maxX, maxY };
}

function centerGroupToOrigin(groupKey) {
  const b = getGroupBBox(groupKey);
  if (!b) return;
  const cx = 0.5 * (b.minX + b.maxX);
  const cy = 0.5 * (b.minY + b.maxY);
  applyGroupDelta(groupKey, -cx, -cy);
  fitView();
}

async function resetGroupShift(groupKey) {
  let sx = 0, sy = 0, sc = 1.0, mx = false, my = false;
  for (const L of overlayLayers) {
    if (getGroupKey(L) === groupKey) {
      sx = L.shiftX || 0; sy = L.shiftY || 0; sc = L.scaleFactor || 1.0;
      mx = !!L.mirrorX; my = !!L.mirrorY;
      break;
    }
  }
  if (mx) await mirrorGroup(groupKey, "x");
  if (my) await mirrorGroup(groupKey, "y");
  if (Math.abs(sx) > 1e-9 || Math.abs(sy) > 1e-9) applyGroupDelta(groupKey, -sx, -sy);
  if (Math.abs(sc - 1.0) > 1e-9) scaleGroup(groupKey, 1.0 / sc);
  fitView();
}

function promptGroupMove(groupKey) {
  const b = getGroupBBox(groupKey);
  const curCx = b ? (0.5 * (b.minX + b.maxX)).toFixed(3) : "0";
  const curCy = b ? (0.5 * (b.minY + b.maxY)).toFixed(3) : "0";
  const input = prompt(
    `DB 파일 개별 좌표 이동 (현재 센터: ${curCx}, ${curCy} µm)\n\n` +
    `• 상대 이동(dX, dY): 예) 100, -50\n` +
    `• 센터를 특정 좌표로 이동: 예) c:0, 0  또는  c:500, 300`,
    "0, 0"
  );
  if (!input) return;
  const trimmed = input.trim();
  const isCenterTarget = trimmed.toLowerCase().startsWith("c:");
  const coordsStr = isCenterTarget ? trimmed.slice(2) : trimmed;
  const parts = coordsStr.split(/[,\s]+/).filter(Boolean);
  if (parts.length < 2) { alert("X, Y 두 개의 숫자를 입력하세요. 예: 100, -50"); return; }
  const vx = parseFloat(parts[0]), vy = parseFloat(parts[1]);
  if (!isFinite(vx) || !isFinite(vy)) { alert("유효한 숫자를 입력하세요."); return; }

  if (isCenterTarget && b) {
    const cx = 0.5 * (b.minX + b.maxX), cy = 0.5 * (b.minY + b.maxY);
    applyGroupDelta(groupKey, vx - cx, vy - cy);
  } else {
    applyGroupDelta(groupKey, vx, vy);
  }
  fitView();
}

function toggleGroupVisible(groupKey, checked) {
  for (const L of overlayLayers) {
    if (getGroupKey(L) === groupKey) L.visible = checked;
  }
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

function removeGroupLayers(groupKey) {
  overlayLayers = overlayLayers.filter(L => getGroupKey(L) !== groupKey);
  if (!overlayLayers.length) {
    collapsedGroups = {};
    clearAllOverlayArtifacts();
  }
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

function toggleGroupCollapse(groupKey) {
  collapsedGroups[groupKey] = !collapsedGroups[groupKey];
  renderLayerSidebar();
}

function renderLayerSidebar() {
  document.getElementById("layerCountBadge").textContent = overlayLayers.length;
  document.getElementById("statusLayers").textContent = `레이어: ${overlayLayers.length}개`;
  if (typeof syncEditActiveLayerDropdown === "function") syncEditActiveLayerDropdown();
  const list = document.getElementById("overlayLayerList");
  if (!overlayLayers.length) {
    list.innerHTML = '<div class="muted">GDS, OASIS, MEBES, Job Deck 파일을 여러 개 추가해 겹쳐 볼 수 있습니다.</div>';
    return;
  }

  // Group layers by unique DB instance key (same filename opened twice stays separate)
  const groups = [];
  const groupMap = new Map();
  overlayLayers.forEach((L, idx) => {
    const fmt = (L.source_format || "mebes").toLowerCase();
    const sfile = L.displaySourceFile || L.source_file || L.name;
    const key = getGroupKey(L);
    if (!groupMap.has(key)) {
      const g = { key, fmt, sfile, items: [] };
      groupMap.set(key, g);
      groups.push(g);
    }
    groupMap.get(key).items.push({ L, idx });
  });

  const fmtMeta = {
    gds:   { tag: "GDS",      bg: "rgba(56,189,248,0.18)",  fg: "#38bdf8" },
    oasis: { tag: "OASIS",    bg: "rgba(167,139,250,0.18)", fg: "#c4b5fd" },
    mebes: { tag: "MEBES",    bg: "rgba(74,222,128,0.18)",  fg: "#4ade80" },
    job:   { tag: "JOB DECK", bg: "rgba(251,146,60,0.18)",  fg: "#fb923c" }
  };

  list.innerHTML = groups.map((g, gIdx) => {
    const m = fmtMeta[g.fmt] || fmtMeta.mebes;
    const allVis = g.items.every(it => it.L.visible);
    const collapsed = !!collapsedGroups[g.key];
    const encKey = esc(g.key);
    const firstL = g.items[0].L;
    const sx = firstL.shiftX || 0, sy = firstL.shiftY || 0, sc = firstL.scaleFactor || 1.0;
    const mx = !!firstL.mirrorX, my = !!firstL.mirrorY;
    const shifted = (Math.abs(sx) > 1e-6 || Math.abs(sy) > 1e-6);
    const scaled = (Math.abs(sc - 1.0) > 1e-6);
    const mirrored = (mx || my);
    const mirLabel = (mx && my) ? "XY" : (mx ? "X(좌우)" : (my ? "Y(상하)" : ""));

    const itemsHtml = collapsed ? "" : g.items.map(({ L, idx }) => {
      const layerBadge = (g.fmt === "gds" || g.fmt === "oasis")
        ? `L${L.layer}:${L.datatype}`
        : (g.fmt === "job" ? `#${L.layer}` : `L${L.layer}:${L.datatype}`);
      const subLabel = (g.fmt === "gds" || g.fmt === "oasis")
        ? `${L.total_shapes.toLocaleString()}개 · ${L.pattern_area_um2.toFixed(1)} µm²`
        : `${esc(L.name)} (${L.total_shapes.toLocaleString()}개)`;

      return `
        <div class="layer-item" style="margin-left:6px;padding:5px 7px;">
          <div class="row" style="justify-content:space-between;flex-wrap:nowrap;gap:5px;">
            <label style="display:flex;align-items:center;gap:6px;cursor:pointer;overflow:hidden;flex:1;">
              <input type="checkbox" ${L.visible ? 'checked' : ''} onchange="overlayLayers[${idx}].visible=this.checked; renderLayerSidebar(); recalcDensity(); renderCanvas();" />
              <button type="button" title="색상 및 무늬 패턴 선택 (단색·사선·바둑판·해치 등)" onclick="event.preventDefault(); openLayerStylePopover(${idx}, this, event)" style="width:22px;height:17px;padding:0;border:none;background:none;cursor:pointer;flex-shrink:0;display:inline-flex;align-items:center;justify-content:center;">
                <img src="${getPatternSwatchDataUrl(L.color, L.pattern || 'solid')}" width="20" height="16" style="border-radius:3px;display:block;" />
              </button>
              <span style="font-family:monospace;font-weight:700;font-size:12px;color:#f8fafc;background:rgba(15,23,42,0.9);border:1px solid var(--border);padding:1px 6px;border-radius:4px;flex-shrink:0;">${layerBadge}</span>
              <span class="muted" style="font-size:11px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;" title="${esc(L.name)}">${subLabel}</span>
            </label>
            <input type="range" min="0.1" max="1" step="0.05" value="${L.opacity}" title="투명도" style="width:42px;flex-shrink:0;" onchange="overlayLayers[${idx}].opacity=parseFloat(this.value); renderCanvas();" />
            <button class="danger small" style="padding:1px 6px;" onclick="removeOverlayLayer(${idx})">×</button>
          </div>
        </div>`;
    }).join("");

    return `
      <div style="border:1px solid var(--border);border-radius:8px;padding:6px;background:rgba(15,23,42,0.45);display:flex;flex-direction:column;gap:5px;">
        <div class="row" style="justify-content:space-between;flex-wrap:nowrap;gap:6px;">
          <div class="row" style="gap:5px;flex-wrap:nowrap;overflow:hidden;flex:1;">
            <input type="checkbox" ${allVis ? 'checked' : ''} title="그룹 전체 표시/숨김" onchange="toggleGroupVisible('${encKey}', this.checked)" />
            <button class="small" style="padding:1px 5px;font-size:10px;" onclick="toggleGroupCollapse('${encKey}')">${collapsed ? '▶' : '▼'}</button>
            <span style="font-size:10px;font-weight:700;padding:1px 5px;border-radius:4px;background:${m.bg};color:${m.fg};flex-shrink:0;">${m.tag}</span>
            <b style="font-size:11.5px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;" title="${esc(g.sfile)}">${esc(g.sfile)}</b>
            <span class="muted" style="font-size:10.5px;flex-shrink:0;">(${g.items.length})</span>
          </div>
          <button class="danger small" style="padding:1px 6px;" title="그룹 삭제" onclick="removeGroupLayers('${encKey}')">×</button>
        </div>
        <div class="row" style="gap:3px;padding-left:4px;flex-wrap:wrap;">
          <button class="small" style="padding:2px 5px;font-size:10px;" title="이 DB 파일의 중심을 원점 (0,0)으로 이동" onclick="centerGroupToOrigin('${encKey}')">🎯 센터→0</button>
          <button class="small" style="padding:2px 5px;font-size:10px;" title="절대/상대 좌표 입력 팝업 (예: c:0,0)" onclick="promptGroupMove('${encKey}')">⇄ 좌표</button>
          <button class="small ${mx ? 'primary' : ''}" style="padding:2px 5px;font-size:10px;" title="이 DB 좌우 반전 (Mirror X)" onclick="mirrorGroup('${encKey}', 'x')">↔ 미러X</button>
          <button class="small ${my ? 'primary' : ''}" style="padding:2px 5px;font-size:10px;" title="이 DB 상하 반전 (Mirror Y)" onclick="mirrorGroup('${encKey}', 'y')">↕ 미러Y</button>
          <button class="small" style="padding:2px 4px;font-size:10px;" title="1X → 4X 확대" onclick="scaleGroup('${encKey}', 4)">×4</button>
          <button class="small" style="padding:2px 4px;font-size:10px;" title="4X → 1X 축소" onclick="scaleGroup('${encKey}', 0.25)">×0.25</button>
          <button class="small" style="padding:2px 4px;font-size:10px;" title="1X → 5X 확대" onclick="scaleGroup('${encKey}', 5)">×5</button>
          <button class="small" style="padding:2px 4px;font-size:10px;" title="5X → 1X 축소" onclick="scaleGroup('${encKey}', 0.2)">×0.2</button>
          ${(shifted || scaled || mirrored) ? `<button class="small" style="padding:2px 5px;font-size:10px;" title="이동·미러·배율 원복" onclick="resetGroupShift('${encKey}')">↺ 원복</button>` : ''}
        </div>
        <div class="row" style="gap:3px;padding-left:4px;align-items:center;font-size:10.5px;">
          <span class="muted">ΔX</span>
          <input id="gShiftX_${gIdx}" type="number" step="any" value="${(groupShiftInputs[g.key]?.x ?? 0)}" style="width:48px;padding:1px 3px;font-size:10.5px;" onkeydown="if(event.key==='Enter') applyInlineGroupShift('${encKey}', ${gIdx}, 0, 0);" />
          <span class="muted">ΔY</span>
          <input id="gShiftY_${gIdx}" type="number" step="any" value="${(groupShiftInputs[g.key]?.y ?? 0)}" style="width:48px;padding:1px 3px;font-size:10.5px;" onkeydown="if(event.key==='Enter') applyInlineGroupShift('${encKey}', ${gIdx}, 0, 0);" />
          <button class="primary small" style="padding:1px 5px;font-size:10px;" title="입력한 ΔX, ΔY만큼 즉시 이동" onclick="applyInlineGroupShift('${encKey}', ${gIdx}, 0, 0)">이동</button>
          <button class="small" style="padding:1px 4px;font-size:10px;" title="왼쪽으로 쉬프트 (-ΔX)" onclick="applyInlineGroupShift('${encKey}', ${gIdx}, -1, 0)">◀</button>
          <button class="small" style="padding:1px 4px;font-size:10px;" title="오른쪽으로 쉬프트 (+ΔX)" onclick="applyInlineGroupShift('${encKey}', ${gIdx}, 1, 0)">▶</button>
          <button class="small" style="padding:1px 4px;font-size:10px;" title="위로 쉬프트 (+ΔY)" onclick="applyInlineGroupShift('${encKey}', ${gIdx}, 0, 1)">▲</button>
          <button class="small" style="padding:1px 4px;font-size:10px;" title="아래로 쉬프트 (-ΔY)" onclick="applyInlineGroupShift('${encKey}', ${gIdx}, 0, -1)">▼</button>
        </div>
        ${(shifted || scaled || mirrored) ? `<div style="margin-left:4px;padding:3px 7px;border-radius:5px;background:rgba(56,189,248,0.12);border:1px solid rgba(56,189,248,0.3);font-size:11px;font-family:monospace;color:var(--accent);">${scaled ? `배율: ${sc}X ` : ''}${mirrored ? `미러: ${mirLabel} ` : ''}${shifted ? `이동: ΔX=${fmtSigned(sx)}, ΔY=${fmtSigned(sy)} µm` : ''}</div>` : ''}
        ${itemsHtml}
      </div>`;
  }).join("");
}

// ==================== CHIP AREA & PATTERN DENSITY ====================
function onDensityModeChange() {
  const mode = document.getElementById("densityGridN").value;
  document.getElementById("densityUmRow").style.display = (mode === "um") ? "block" : "none";
  recalcDensity();
  renderCanvas();
}

function setDensityWindowUm(val) {
  document.getElementById("densityWinW").value = val;
  document.getElementById("densityWinH").value = val;
  recalcDensity();
  renderCanvas();
}

function recalcDensity() {
  const el = document.getElementById("densityStats");
  const bb = getCombinedBBox();
  if (!bb) {
    densityGrid = null;
    el.innerHTML = '<div class="muted">활성 레이어가 없습니다.</div>';
    return;
  }
  const chipW = bb.maxX - bb.minX;
  const chipH = bb.maxY - bb.minY;
  const chipArea = chipW * chipH;
  let patArea = 0;
  let totalShapes = 0;
  for (const L of overlayLayers) {
    if (!L.visible) continue;
    patArea += L.pattern_area_um2;
    totalShapes += L.total_shapes;
  }
  const globalDensity = chipArea > 0 ? Math.min(100, (patArea / chipArea) * 100.0) : 0;

  // Compute local density grid: either NxN division or fixed µm window
  const mode = document.getElementById("densityGridN").value || "16";
  let cols = 16, rows = 16, cellW = 1, cellH = 1, capped = false;
  if (mode === "um") {
    let winW = parseFloat(document.getElementById("densityWinW").value);
    let winH = parseFloat(document.getElementById("densityWinH").value);
    if (!isFinite(winW) || winW <= 0) winW = 100;
    if (!isFinite(winH) || winH <= 0) winH = winW;
    let reqCols = Math.max(1, Math.ceil(chipW / winW));
    let reqRows = Math.max(1, Math.ceil(chipH / winH));
    if (reqCols > 256) { reqCols = 256; winW = Math.max(1e-9, chipW / reqCols); capped = true; }
    if (reqRows > 256) { reqRows = 256; winH = Math.max(1e-9, chipH / reqRows); capped = true; }
    cols = reqCols;
    rows = reqRows;
    cellW = Math.max(1e-9, winW);
    cellH = Math.max(1e-9, winH);
  } else {
    const N = parseInt(mode, 10) || 16;
    cols = N;
    rows = N;
    cellW = Math.max(1e-9, chipW / N);
    cellH = Math.max(1e-9, chipH / N);
  }
  const cells = new Float64Array(cols * rows);

  for (const L of overlayLayers) {
    if (!L.visible) continue;
    for (const s of L.shapes) {
      let sx0 = Infinity, sy0 = Infinity, sx1 = -Infinity, sy1 = -Infinity;
      let area2 = 0;
      const n = (s.length - 1) >> 1;
      for (let i = 0; i < n; ++i) {
        const x1 = s[1 + i * 2], y1 = s[2 + i * 2];
        const j = (i + 1) % n;
        const x2 = s[1 + j * 2], y2 = s[2 + j * 2];
        area2 += (x1 * y2 - x2 * y1);
        if (x1 < sx0) sx0 = x1; if (x1 > sx1) sx1 = x1;
        if (y1 < sy0) sy0 = y1; if (y1 > sy1) sy1 = y1;
      }
      const polyArea = Math.abs(area2) * 0.5;
      const bbArea = Math.max(1e-12, (sx1 - sx0) * (sy1 - sy0));
      const fillRatio = Math.min(1.0, polyArea / bbArea);

      const c0 = Math.max(0, Math.floor((sx0 - bb.minX) / cellW));
      const c1 = Math.min(cols - 1, Math.floor((sx1 - bb.minX) / cellW));
      const r0 = Math.max(0, Math.floor((sy0 - bb.minY) / cellH));
      const r1 = Math.min(rows - 1, Math.floor((sy1 - bb.minY) / cellH));
      for (let r = r0; r <= r1; ++r) {
        const cy0 = bb.minY + r * cellH, cy1 = Math.min(bb.maxY, cy0 + cellH);
        const oy = Math.max(0, Math.min(sy1, cy1) - Math.max(sy0, cy0));
        if (oy <= 0) continue;
        for (let c = c0; c <= c1; ++c) {
          const cx0 = bb.minX + c * cellW, cx1 = Math.min(bb.maxX, cx0 + cellW);
          const ox = Math.max(0, Math.min(sx1, cx1) - Math.max(sx0, cx0));
          if (ox > 0) cells[r * cols + c] += ox * oy * fillRatio;
        }
      }
    }
  }
  let minD = 100, maxD = 0, sumD = 0;
  for (let r = 0; r < rows; ++r) {
    const cy0 = bb.minY + r * cellH, cy1 = Math.min(bb.maxY, cy0 + cellH);
    const tileH = Math.max(1e-9, cy1 - cy0);
    for (let c = 0; c < cols; ++c) {
      const cx0 = bb.minX + c * cellW, cx1 = Math.min(bb.maxX, cx0 + cellW);
      const tileW = Math.max(1e-9, cx1 - cx0);
      const idx = r * cols + c;
      const pct = Math.min(100, (cells[idx] / (tileW * tileH)) * 100.0);
      cells[idx] = pct;
      if (pct < minD) minD = pct;
      if (pct > maxD) maxD = pct;
      sumD += pct;
    }
  }
  densityGrid = {
    cols, rows, minX: bb.minX, minY: bb.minY, maxX: bb.maxX, maxY: bb.maxY,
    cellW, cellH, cells, minPct: minD, maxPct: maxD, avgPct: sumD / (cols * rows)
  };

  const cellDesc = `${cellW.toFixed(2)}×${cellH.toFixed(2)} µm`;
  const gridLabel = `${cols}×${rows}${capped ? " 제한" : ""}`;
  el.innerHTML = `
    <div class="kv"><span>Chip Size</span><b>${chipW.toFixed(3)} × ${chipH.toFixed(3)} µm</b></div>
    <div class="kv"><span>Chip Area</span><b>${chipArea.toFixed(2)} µm² (${(chipArea * 1e-6).toFixed(6)} mm²)</b></div>
    <div class="kv"><span>Pattern Area</span><b>${patArea.toFixed(2)} µm²</b></div>
    <div class="kv"><span>Global Density</span><b style="color:var(--accent);">${globalDensity.toFixed(2)} %</b></div>
    <div class="kv"><span>Tile (${gridLabel})</span><b>${cellDesc}</b></div>
    <div class="kv"><span>Local Density</span><b>Min ${minD.toFixed(1)}% / Max ${maxD.toFixed(1)}%</b></div>
    <div class="kv"><span>Active Shapes</span><b>${totalShapes.toLocaleString()}</b></div>`;
}

function toggleDensityMap() {
  if (document.getElementById("optDensityMap").checked && !densityGrid) recalcDensity();
  renderCanvas();
}

function buildDbLayerDateName(layers, suffix) {
  const list = (layers && layers.length) ? layers : overlayLayers.filter(L => L.visible);
  const srcList = list.length ? list : overlayLayers;
  let base = "gds";
  if (srcList.length) {
    const raw = String(srcList[0].source_file || srcList[0].name || "gds");
    const fileOnly = raw.split(/[\\/]/).pop() || "gds";
    const stem = fileOnly.replace(/\.[^.]+$/, "");
    base = stem.replace(/[^A-Za-z0-9가-힣._-]+/g, "_").replace(/^_+|_+$/g, "") || "gds";
  }
  const seen = [];
  for (const L of srcList) {
    const lnum = (L.layer !== undefined && L.layer !== null) ? Number(L.layer) : 0;
    const dt = (L.datatype !== undefined && L.datatype !== null) ? Number(L.datatype) : 0;
    const tag = (dt !== 0) ? `L${lnum}_${dt}` : `L${lnum}`;
    if (!seen.includes(tag)) seen.push(tag);
  }
  let layerTag = "L0";
  if (seen.length === 1) layerTag = seen[0];
  else if (seen.length <= 4) layerTag = seen.join("-");
  else if (seen.length > 4) layerTag = `${seen[0]}-${seen[1]}_etc${seen.length}`;

  const d = new Date();
  const ymd = `${d.getFullYear()}${String(d.getMonth() + 1).padStart(2, "0")}${String(d.getDate()).padStart(2, "0")}`;
  return suffix ? `${base}_${layerTag}_${ymd}_${suffix}` : `${base}_${layerTag}_${ymd}`;
}

async function exportDensityReportTxt() {
  const active = overlayLayers.filter(L => L.visible);
  if (!active.length) { alert("덴시티를 출력할 활성 레이어가 없습니다."); return; }
  const ids = active.map(L => L.id).join(",");
  const mode = document.getElementById("densityGridN").value || "16";
  let url = `/api/export-density?ids=${encodeURIComponent(ids)}`;
  const fname = `${buildDbLayerDateName(active)}.txt`;
  if (mode === "um") {
    const winW = parseFloat(document.getElementById("densityWinW").value) || 100;
    const winH = parseFloat(document.getElementById("densityWinH").value) || winW;
    url += `&win_w=${encodeURIComponent(winW)}&win_h=${encodeURIComponent(winH)}`;
  } else {
    url += `&grid=${encodeURIComponent(mode)}`;
  }
  url += `&name=${encodeURIComponent(fname)}`;
  const resp = await fetch(url, { method: "POST" });
  if (!resp.ok) { alert("덴시티 리포트 생성 오류"); return; }
  const blob = await resp.blob();
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = fname;
  a.click();
}

// ==================== GEOMETRY SNAPPING FOR MEASUREMENTS ====================
function findNearestVertex(wx, wy, maxPx) {
  const maxW = maxPx / cam.scale;
  let bestDist2 = maxW * maxW;
  let best = null;
  for (const L of overlayLayers) {
    if (!L.visible) continue;
    for (const s of L.shapes) {
      const n = (s.length - 1) >> 1;
      for (let idx = 0; idx < n; ++idx) {
        const vx = s[1 + idx * 2], vy = s[2 + idx * 2];
        const dx = vx - wx, dy = vy - wy;
        const d2 = dx * dx + dy * dy;
        if (d2 < bestDist2) {
          bestDist2 = d2;
          const pIdx = (idx - 1 + n) % n;
          const nIdx = (idx + 1) % n;
          best = {
            x: vx, y: vy, kind: "vertex",
            prev: n >= 2 ? { x: s[1 + pIdx * 2], y: s[2 + pIdx * 2] } : null,
            next: n >= 2 ? { x: s[1 + nIdx * 2], y: s[2 + nIdx * 2] } : null,
            layer: L.layer, dt: L.datatype
          };
        }
      }
    }
  }
  return best;
}

function findNearestEdge(wx, wy, maxPx) {
  const maxW = maxPx / cam.scale;
  let bestDist2 = maxW * maxW;
  let best = null;
  for (const L of overlayLayers) {
    if (!L.visible) continue;
    for (const s of L.shapes) {
      const n = (s.length - 1) >> 1;
      for (let i = 0; i < n; ++i) {
        const j = (i + 1) % n;
        const x1 = s[1 + i * 2], y1 = s[2 + i * 2];
        const x2 = s[1 + j * 2], y2 = s[2 + j * 2];
        const ex = x2 - x1, ey = y2 - y1;
        const len2 = ex * ex + ey * ey;
        if (len2 < 1e-18) continue;
        let t = ((wx - x1) * ex + (wy - y1) * ey) / len2;
        t = Math.max(0, Math.min(1, t));
        const px = x1 + t * ex, py = y1 + t * ey;
        const dx = wx - px, dy = wy - py;
        const d2 = dx * dx + dy * dy;
        if (d2 < bestDist2) {
          bestDist2 = d2;
          best = { x: px, y: py, kind: "edge", edge: [x1, y1, x2, y2], layer: L.layer, dt: L.datatype };
        }
      }
    }
  }
  return best;
}

function snap45(origin, wx, wy) {
  const dx = wx - origin.x, dy = wy - origin.y;
  const dist = Math.hypot(dx, dy);
  if (dist < 1e-12) return { x: wx, y: wy };
  const ang = Math.atan2(dy, dx);
  const snappedAng = Math.round(ang / (Math.PI / 4)) * (Math.PI / 4);
  return { x: origin.x + dist * Math.cos(snappedAng), y: origin.y + dist * Math.sin(snappedAng) };
}

function projectPointToLine(px, py, edge) {
  const [x1, y1, x2, y2] = edge;
  const ex = x2 - x1, ey = y2 - y1;
  const len2 = ex * ex + ey * ey;
  if (len2 < 1e-18) return { x: x1, y: y1 };
  const t = ((px - x1) * ex + (py - y1) * ey) / len2;
  return { x: x1 + t * ex, y: y1 + t * ey };
}

function formatDistLabel(p1, p2, prefix) {
  const dx = p2.x - p1.x, dy = p2.y - p1.y;
  const d = Math.hypot(dx, dy);
  const cx = 0.5 * (p1.x + p2.x), cy = 0.5 * (p1.y + p2.y);
  const deg = (Math.atan2(dy, dx) * 180 / Math.PI);
  const dStr = d < 1.0 ? `${(d * 1000).toFixed(1)} nm` : `${d.toFixed(4)} µm`;
  return `${prefix}D=${dStr} (ΔX=${Math.abs(dx).toFixed(3)}, ΔY=${Math.abs(dy).toFixed(3)}, ${deg.toFixed(1)}°) C=(${cx.toFixed(3)}, ${cy.toFixed(3)})`;
}

function renderMeasurementsList() {
  document.getElementById("measCountBadge").textContent = measurements.length;
  const el = document.getElementById("measurementsList");
  if (!measurements.length) {
    el.innerHTML = '<div class="muted">상단 측정 도구를 선택해 캔버스를 클릭하세요.</div>';
    return;
  }
  el.innerHTML = measurements.map((m, idx) => `
    <div class="meas-item">
      <span style="flex:1;">${esc(m.label)}</span>
      <div class="row" style="gap:3px;">
        ${(m.type === "ruler" || m.type === "oneedge") ? `<button class="primary small" style="padding:1px 5px;font-size:10px;" onclick="addCdSiteFromMeasurement(${idx})" title="이 측정 좌표·폭을 CD Map Guide 포인트로 등록">+ CD</button>` : ""}
        <button class="danger small" onclick="measurements.splice(${idx},1); renderMeasurementsList(); renderCanvas();">×</button>
      </div>
    </div>`).join("");
}

function clearMeasurements() {
  measurements = [];
  pendingPts = [];
  if (typeof navGotoPin !== "undefined") navGotoPin = null;
  renderMeasurementsList();
  renderCanvas();
}

// ==================== CANVAS RENDERING ====================
function hexToRgba(hex, alpha) {
  const c = hex.replace("#", "");
  const r = parseInt(c.slice(0, 2), 16), g = parseInt(c.slice(2, 4), 16), b = parseInt(c.slice(4, 6), 16);
  return `rgba(${r},${g},${b},${alpha})`;
}

function drawRulerOverlay(p1, p2, label, isPreview) {
  const [x1, y1] = worldToScreen(p1.x, p1.y);
  const [x2, y2] = worldToScreen(p2.x, p2.y);
  const mx = 0.5 * (x1 + x2), my = 0.5 * (y1 + y2);
  ctx.save();
  ctx.strokeStyle = isPreview ? "#fde047" : "#facc15";
  ctx.lineWidth = 1.8;
  if (isPreview) ctx.setLineDash([4, 4]);
  ctx.beginPath();
  ctx.moveTo(x1, y1); ctx.lineTo(x2, y2);
  ctx.stroke();

  // Delta X / Delta Y guide lines
  ctx.setLineDash([2, 3]);
  ctx.strokeStyle = "rgba(250,204,21,0.45)";
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(x1, y1); ctx.lineTo(x2, y1); ctx.lineTo(x2, y2);
  ctx.stroke();

  // Endpoints
  ctx.setLineDash([]);
  ctx.fillStyle = "#facc15";
  ctx.beginPath(); ctx.arc(x1, y1, 3.5, 0, Math.PI * 2); ctx.fill();
  ctx.beginPath(); ctx.arc(x2, y2, 3.5, 0, Math.PI * 2); ctx.fill();

  // Center point crosshair (+)
  ctx.strokeStyle = "#38bdf8";
  ctx.lineWidth = 1.6;
  ctx.beginPath();
  ctx.moveTo(mx - 5, my); ctx.lineTo(mx + 5, my);
  ctx.moveTo(mx, my - 5); ctx.lineTo(mx, my + 5);
  ctx.stroke();

  // Label pill
  const ly = my - 12;
  ctx.font = "11.5px monospace";
  const tw = ctx.measureText(label).width;
  ctx.fillStyle = "rgba(15,23,42,0.90)";
  ctx.fillRect(mx - tw * 0.5 - 5, ly - 12, tw + 10, 17);
  ctx.strokeStyle = "#facc15";
  ctx.strokeRect(mx - tw * 0.5 - 5, ly - 12, tw + 10, 17);
  ctx.fillStyle = "#fef08a";
  ctx.fillText(label, mx - tw * 0.5, ly);
  ctx.restore();
}

function drawCornerOverlay(m) {
  const [sx, sy] = worldToScreen(m.p.x, m.p.y);
  ctx.save();
  // Highlight adjacent corner legs if available
  if (m.prev && m.next) {
    const [px, py] = worldToScreen(m.prev.x, m.prev.y);
    const [nx, ny] = worldToScreen(m.next.x, m.next.y);
    ctx.strokeStyle = "rgba(56,189,248,0.85)";
    ctx.lineWidth = 2.4;
    ctx.beginPath();
    ctx.moveTo(px, py); ctx.lineTo(sx, sy); ctx.lineTo(nx, ny);
    ctx.stroke();
  }
  // Corner reticle
  ctx.strokeStyle = "#fde047";
  ctx.lineWidth = 2;
  ctx.strokeRect(sx - 6, sy - 6, 12, 12);
  ctx.fillStyle = "#fde047";
  ctx.beginPath(); ctx.arc(sx, sy, 3.2, 0, Math.PI * 2); ctx.fill();

  // Info pill
  const ly = sy - 14;
  ctx.font = "11px monospace";
  const tw = ctx.measureText(m.label).width;
  ctx.fillStyle = "rgba(15,23,42,0.92)";
  ctx.fillRect(sx - tw * 0.5 - 5, ly - 12, tw + 10, 17);
  ctx.strokeStyle = "#38bdf8";
  ctx.strokeRect(sx - tw * 0.5 - 5, ly - 12, tw + 10, 17);
  ctx.fillStyle = "#e0f2fe";
  ctx.fillText(m.label, sx - tw * 0.5, ly);
  ctx.restore();
}

function drawOneEdgeOverlay(m) {
  const [x1, y1] = worldToScreen(m.p1.x, m.p1.y);
  const [x2, y2] = worldToScreen(m.p2.x, m.p2.y);
  const mx = 0.5 * (x1 + x2), my = 0.5 * (y1 + y2);
  ctx.save();
  ctx.strokeStyle = "#4ade80";
  ctx.lineWidth = 3;
  ctx.beginPath(); ctx.moveTo(x1, y1); ctx.lineTo(x2, y2); ctx.stroke();

  // Endpoint markers
  ctx.fillStyle = "#4ade80";
  ctx.beginPath(); ctx.arc(x1, y1, 3.5, 0, Math.PI * 2); ctx.fill();
  ctx.beginPath(); ctx.arc(x2, y2, 3.5, 0, Math.PI * 2); ctx.fill();

  // Midpoint crosshair
  ctx.strokeStyle = "#fde047";
  ctx.lineWidth = 1.6;
  ctx.beginPath();
  ctx.moveTo(mx - 5, my); ctx.lineTo(mx + 5, my);
  ctx.moveTo(mx, my - 5); ctx.lineTo(mx, my + 5);
  ctx.stroke();

  // Info pill
  const ly = my - 13;
  ctx.font = "11px monospace";
  const tw = ctx.measureText(m.label).width;
  ctx.fillStyle = "rgba(15,23,42,0.92)";
  ctx.fillRect(mx - tw * 0.5 - 5, ly - 12, tw + 10, 17);
  ctx.strokeStyle = "#4ade80";
  ctx.strokeRect(mx - tw * 0.5 - 5, ly - 12, tw + 10, 17);
  ctx.fillStyle = "#bbf7d0";
  ctx.fillText(m.label, mx - tw * 0.5, ly);
  ctx.restore();
}

function drawAngleOverlay(p1, pv, p2, label, isPreview) {
  const [x1, y1] = worldToScreen(p1.x, p1.y);
  const [xv, yv] = worldToScreen(pv.x, pv.y);
  const [x2, y2] = worldToScreen(p2.x, p2.y);
  ctx.save();
  ctx.strokeStyle = isPreview ? "#f472b6" : "#ec4899";
  ctx.lineWidth = 1.8;
  ctx.beginPath();
  ctx.moveTo(x1, y1); ctx.lineTo(xv, yv); ctx.lineTo(x2, y2);
  ctx.stroke();

  const a1 = Math.atan2(y1 - yv, x1 - xv);
  const a2 = Math.atan2(y2 - yv, x2 - xv);
  let diff = a2 - a1;
  while (diff > Math.PI) diff -= Math.PI * 2;
  while (diff < -Math.PI) diff += Math.PI * 2;
  ctx.beginPath();
  ctx.arc(xv, yv, 24, a1, a1 + diff, diff < 0);
  ctx.stroke();

  ctx.font = "12px monospace";
  const tw = ctx.measureText(label).width;
  ctx.fillStyle = "rgba(15,23,42,0.88)";
  ctx.fillRect(xv + 10, yv - 20, tw + 10, 18);
  ctx.fillStyle = "#fbcfe8";
  ctx.fillText(label, xv + 15, yv - 7);
  ctx.restore();
}

function renderCanvas() {
  const w = canvas.clientWidth, h = canvas.clientHeight;
  if (w <= 0 || h <= 0) return;
  ctx.clearRect(0, 0, w, h);

  // Origin axes & mask plate
  if (document.getElementById("optAxis").checked) {
    const [ox, oy] = worldToScreen(0, 0);
    ctx.strokeStyle = "rgba(148,163,184,0.22)";
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(0, oy); ctx.lineTo(w, oy);
    ctx.moveTo(ox, 0); ctx.lineTo(ox, h);
    ctx.stroke();

    for (const L of overlayLayers) {
      if (L.visible && L.plate_size_um > 0) {
        const half = L.plate_size_um * 0.5;
        const [p0x, p0y] = worldToScreen(-half, half);
        const [p1x, p1y] = worldToScreen(half, -half);
        ctx.save();
        ctx.setLineDash([8, 6]);
        ctx.strokeStyle = "rgba(248,250,252,0.28)";
        ctx.strokeRect(p0x, p0y, p1x - p0x, p1y - p0y);
        ctx.restore();
        break;
      }
    }
  }

  const doFill = document.getElementById("optFill").checked;
  const doOutline = document.getElementById("optOutline").checked;
  const mebesTypeCol = document.getElementById("optMebesTypeColor").checked;
  const showStripes = document.getElementById("optStripes").checked;
  const typeColors = ["#38bdf8", "#4ade80", "#fb923c", "#a78bfa"];

  // Viewport world bounds for Frustum Culling & LOD
  const [vpMinX, vpMaxY] = screenToWorld(0, 0);
  const [vpMaxX, vpMinY] = screenToWorld(w, h);
  const minLodUm = 0.35 / Math.max(1e-9, cam.scale);

  // Hierarchy Display Depth limit (-1 = All, 0 = Top only, 1+ = up to depth N)
  const depthVal = document.getElementById("optDisplayDepth")?.value || "all";
  const maxDisplayDepth = (depthVal === "all") ? -1 : parseInt(depthVal, 10);

  // Render all visible overlay layers
  for (const L of overlayLayers) {
    if (!L.visible) continue;
    if (L.bbox_um && (L.bbox_um[2] < vpMinX || L.bbox_um[0] > vpMaxX || L.bbox_um[3] < vpMinY || L.bbox_um[1] > vpMaxY)) {
      continue;
    }
    const baseHex = L.color || "#38bdf8";
    const layerPat = L.pattern || "solid";
    const fillCol = getLayerFillStyle(ctx, baseHex, L.opacity, layerPat);
    const depthsArr = L.depths || null;

    for (let sIdx = 0; sIdx < L.shapes.length; sIdx++) {
      if (maxDisplayDepth >= 0 && depthsArr && sIdx < depthsArr.length && depthsArr[sIdx] > maxDisplayDepth) {
        continue;
      }
      const s = L.shapes[sIdx];
      if (s.length < 7) continue;
      // Fast per-shape bbox frustum cull & sub-pixel LOD
      let bx0 = s[1], bx1 = s[1], by0 = s[2], by1 = s[2];
      for (let i = 3; i + 1 < s.length; i += 2) {
        const vx = s[i], vy = s[i + 1];
        if (vx < bx0) bx0 = vx; else if (vx > bx1) bx1 = vx;
        if (vy < by0) by0 = vy; else if (vy > by1) by1 = vy;
      }
      if (bx1 < vpMinX || bx0 > vpMaxX || by1 < vpMinY || by0 > vpMaxY) continue;
      if ((bx1 - bx0) < minLodUm && (by1 - by0) < minLodUm) continue;

      const kind = s[0];
      ctx.beginPath();
      const [sx0, sy0] = worldToScreen(s[1], s[2]);
      ctx.moveTo(sx0, sy0);
      for (let i = 3; i + 1 < s.length; i += 2) {
        const [sx, sy] = worldToScreen(s[i], s[i + 1]);
        ctx.lineTo(sx, sy);
      }
      ctx.closePath();

      const useColor = (mebesTypeCol && L.source_format === "mebes") ? typeColors[kind] : baseHex;
      if (doFill && layerPat !== "hollow") {
        const fs = (mebesTypeCol && L.source_format === "mebes")
          ? getLayerFillStyle(ctx, useColor, L.opacity, layerPat)
          : fillCol;
        if (fs) {
          ctx.fillStyle = fs;
          ctx.fill();
        }
      }
      if (doOutline) {
        ctx.strokeStyle = useColor;
        ctx.lineWidth = 1;
        ctx.stroke();
      }
    }

    // Stripe boundary overlay for MEBES layers
    if (showStripes && L.stripe_height_um > 0 && L.num_stripes > 0) {
      ctx.save();
      ctx.setLineDash([5, 5]);
      ctx.strokeStyle = "rgba(148,163,184,0.4)";
      ctx.fillStyle = "rgba(148,163,184,0.75)";
      ctx.font = "10.5px monospace";
      const ox = L.origin_um[0], oy = L.origin_um[1];
      const maxX = Math.max(L.bbox_um[2], ox + L.stripe_height_um);
      for (let st = 0; st <= L.num_stripes; ++st) {
        const yUm = oy + st * L.stripe_height_um;
        const [x0, sy] = worldToScreen(ox, yUm);
        const [x1] = worldToScreen(maxX, yUm);
        ctx.beginPath(); ctx.moveTo(x0, sy); ctx.lineTo(x1, sy); ctx.stroke();
        if (st < L.num_stripes) ctx.fillText("S" + st, x0 + 3, sy - 3);
      }
      ctx.restore();
    }
  }

  // When Hierarchy Depth is limited (not 'all'), draw subcell bounding boxes at depth === maxDisplayDepth + 1
  if (maxDisplayDepth >= 0 && typeof cellHierarchies !== "undefined" && cellHierarchies.length && !(typeof cellViewStack !== "undefined" && cellViewStack.length > 0)) {
    ctx.save();
    ctx.strokeStyle = "rgba(56, 189, 248, 0.85)";
    ctx.fillStyle = "rgba(56, 189, 248, 0.08)";
    ctx.lineWidth = 1.4;
    ctx.setLineDash([5, 3]);
    ctx.font = "bold 10.5px ui-monospace, monospace";
    const targetDepth = maxDisplayDepth + 1;
    for (const ch of cellHierarchies) {
      const xf = getDbTransformForFile(ch.source_format, ch.source_file);
      for (const cname of Object.keys(ch.cells || {})) {
        const c = ch.cells[cname];
        for (const b of (c.bboxes || [])) {
          const bd = (b.length >= 5) ? b[4] : 0;
          if (bd !== targetDepth) continue;
          const wx0 = b[0] * xf.sc + xf.dx, wy0 = b[1] * xf.sc + xf.dy;
          const wx1 = b[2] * xf.sc + xf.dx, wy1 = b[3] * xf.sc + xf.dy;
          if (wx1 < vpMinX || wx0 > vpMaxX || wy1 < vpMinY || wy0 > vpMaxY) continue;
          const [sx0, sy1] = worldToScreen(wx0, wy1);
          const [sx1, sy0] = worldToScreen(wx1, wy0);
          const rw = Math.max(3, sx1 - sx0), rh = Math.max(3, sy0 - sy1);
          ctx.fillRect(sx0, sy1, rw, rh);
          ctx.strokeRect(sx0, sy1, rw, rh);
          if (rw > 28 && rh > 13) {
            ctx.fillStyle = "#7dd3fc";
            ctx.fillText(cname, sx0 + 4, sy1 + 12);
            ctx.fillStyle = "rgba(56, 189, 248, 0.08)";
          }
        }
      }
    }
    ctx.restore();
  }

  // Local Density Heatmap Overlay (grid division or fixed µm window)
  if (document.getElementById("optDensityMap").checked && densityGrid) {
    const g = densityGrid;
    ctx.save();
    for (let r = 0; r < g.rows; ++r) {
      for (let c = 0; c < g.cols; ++c) {
        const pct = g.cells[r * g.cols + c];
        const x0 = g.minX + c * g.cellW, y0 = g.minY + r * g.cellH;
        const x1 = (g.maxX !== undefined) ? Math.min(g.maxX, x0 + g.cellW) : (x0 + g.cellW);
        const y1 = (g.maxY !== undefined) ? Math.min(g.maxY, y0 + g.cellH) : (y0 + g.cellH);
        const [sx0, sy1] = worldToScreen(x0, y0);
        const [sx1, sy0] = worldToScreen(x1, y1);
        // Hue 220 (blue=0%) -> 0 (red=100%)
        const hue = Math.max(0, 220 - (pct / 100.0) * 220);
        ctx.fillStyle = `hsla(${hue}, 85%, 50%, 0.30)`;
        ctx.fillRect(sx0, sy0, sx1 - sx0, sy1 - sy0);
        ctx.strokeStyle = "rgba(255,255,255,0.18)";
        ctx.strokeRect(sx0, sy0, sx1 - sx0, sy1 - sy0);
        if ((sx1 - sx0) > 28 && (sy1 - sy0) > 16) {
          ctx.fillStyle = "#f8fafc";
          ctx.font = "10px monospace";
          ctx.fillText(pct.toFixed(0) + "%", sx0 + 3, sy0 + 12);
        }
      }
    }
    ctx.restore();
  }

  // Saved measurements
  for (const m of measurements) {
    if (m.type === "ruler") drawRulerOverlay(m.p1, m.p2, m.label, false);
    else if (m.type === "corner") drawCornerOverlay(m);
    else if (m.type === "oneedge") drawOneEdgeOverlay(m);
    else if (m.type === "angle") drawAngleOverlay(m.p1, m.p2, m.p3, m.label, false);
  }

  // Active in-progress measurement preview
  const curPt = snapPreview ? { x: snapPreview.x, y: snapPreview.y, edge: snapPreview.edge } : { x: cam.mouseWx, y: cam.mouseWy };
  if (pendingPts.length === 1 && (activeTool === "ruler" || activeTool === "ruler45" || activeTool === "c2c" || activeTool === "edge")) {
    let p2 = curPt;
    if (activeTool === "ruler45") p2 = snap45(pendingPts[0], curPt.x, curPt.y);
    else if (activeTool === "edge" && pendingPts[0].edge) {
      const proj = projectPointToLine(curPt.x, curPt.y, pendingPts[0].edge);
      drawRulerOverlay(proj, curPt, formatDistLabel(proj, curPt, "[E2E] "), true);
      p2 = null;
    }
    if (p2) {
      const pfx = activeTool === "c2c" ? "[C2C] " : (activeTool === "ruler45" ? "[45°] " : "");
      drawRulerOverlay(pendingPts[0], p2, formatDistLabel(pendingPts[0], p2, pfx), true);
    }
  } else if (activeTool === "angle") {
    if (pendingPts.length === 1) {
      drawRulerOverlay(pendingPts[0], curPt, "꼭짓점 클릭", true);
    } else if (pendingPts.length === 2) {
      const a1 = Math.atan2(pendingPts[0].y - pendingPts[1].y, pendingPts[0].x - pendingPts[1].x);
      const a2 = Math.atan2(curPt.y - pendingPts[1].y, curPt.x - pendingPts[1].x);
      let deg = Math.abs((a2 - a1) * 180 / Math.PI);
      if (deg > 180) deg = 360 - deg;
      drawAngleOverlay(pendingPts[0], pendingPts[1], curPt, `∠ ${deg.toFixed(2)}°`, true);
    }
  }

  // Snap target highlight
  if (snapPreview) {
    ctx.save();
    if (snapPreview.kind === "edge" && snapPreview.edge) {
      const [ex1, ey1] = worldToScreen(snapPreview.edge[0], snapPreview.edge[1]);
      const [ex2, ey2] = worldToScreen(snapPreview.edge[2], snapPreview.edge[3]);
      ctx.strokeStyle = "#4ade80";
      ctx.lineWidth = 3;
      ctx.beginPath(); ctx.moveTo(ex1, ey1); ctx.lineTo(ex2, ey2); ctx.stroke();
    }
    const [sx, sy] = worldToScreen(snapPreview.x, snapPreview.y);
    ctx.strokeStyle = "#fde047";
    ctx.lineWidth = 2;
    ctx.strokeRect(sx - 5, sy - 5, 10, 10);
    ctx.restore();
  }

  // Directional Drag Zoom selection rectangle (Top->Bottom: Zoom In, Bottom->Top: Zoom Out)
  if (boxZoomStart && boxZoomCur) {
    ctx.save();
    const isZoomOut = (boxZoomCur.sy < boxZoomStart.sy);
    ctx.strokeStyle = isZoomOut ? "#fb923c" : "#38bdf8";
    ctx.fillStyle = isZoomOut ? "rgba(251,146,60,0.18)" : "rgba(56,189,248,0.18)";
    ctx.lineWidth = 1.8;
    if (isZoomOut) ctx.setLineDash([5, 4]);
    const x = Math.min(boxZoomStart.sx, boxZoomCur.sx);
    const y = Math.min(boxZoomStart.sy, boxZoomCur.sy);
    const bw = Math.abs(boxZoomCur.sx - boxZoomStart.sx);
    const bh = Math.abs(boxZoomCur.sy - boxZoomStart.sy);
    ctx.fillRect(x, y, bw, bh);
    ctx.strokeRect(x, y, bw, bh);

    ctx.setLineDash([]);
    ctx.font = "11.5px sans-serif";
    const lbl = isZoomOut ? "🔎 축소 (Zoom Out)" : "🔍 확대 (Zoom In)";
    ctx.fillStyle = isZoomOut ? "#fed7aa" : "#bae6fd";
    ctx.fillText(lbl, x + 6, Math.max(14, y - 5));
    ctx.restore();
  }

  // MCD 6-inch Reticle Frame, Pellicle Keep-Out Zone, Exposure Field & Die Array
  if (typeof mcdConfig !== "undefined" && mcdConfig.showFrame) {
    ctx.save();
    const drawWorldRect = (x0, y0, x1, y1, stroke, dash, lw, label, labelColor) => {
      const [sx0, sy1] = worldToScreen(x0, y1);
      const [sx1, sy0] = worldToScreen(x1, y0);
      ctx.strokeStyle = stroke;
      ctx.lineWidth = lw;
      ctx.setLineDash(dash || []);
      ctx.strokeRect(sx0, sy1, sx1 - sx0, sy0 - sy1);
      if (label) {
        ctx.setLineDash([]);
        ctx.fillStyle = labelColor || stroke;
        ctx.font = "11px ui-monospace, monospace";
        ctx.fillText(label, sx0 + 6, sy1 + 14);
      }
    };
    // 1. 6-inch Mask Plate (152.4 x 152.4 mm = 152400 x 152400 um)
    drawWorldRect(-76200, -76200, 76200, 76200, "rgba(148,163,184,0.7)", [8, 5], 1.5, '6" Mask Plate (152.4×152.4 mm)', "#cbd5e1");
    // 2. Pellicle Keep-Out Zone (110 x 138 mm)
    drawWorldRect(-55000, -69000, 55000, 69000, "rgba(251,191,36,0.75)", [6, 4], 1.3, "Pellicle Keep-Out (110×138 mm)", "#fde68a");
    // 3. Scanner Exposure Field (ASML 4X: 104x132 mm, 5X: 100x100 mm)
    const fw = mcdConfig.fieldW * 0.5, fh = mcdConfig.fieldH * 0.5;
    drawWorldRect(-fw, -fh, fw, fh, "rgba(56,189,248,0.8)", [4, 3], 1.4, mcdConfig.fieldLabel, "#7dd3fc");

    // 4. Reticle Alignment Crosses (±68 mm)
    ctx.setLineDash([]);
    ctx.strokeStyle = "rgba(74,222,128,0.85)";
    ctx.lineWidth = 1.4;
    for (const [ax, ay] of [[-68000, 0], [68000, 0], [0, -68000], [0, 68000]]) {
      const [sx, sy] = worldToScreen(ax, ay);
      ctx.beginPath();
      ctx.moveTo(sx - 7, sy); ctx.lineTo(sx + 7, sy);
      ctx.moveTo(sx, sy - 7); ctx.lineTo(sx, sy + 7);
      ctx.stroke();
    }

    // 5. Step-and-Repeat Die Array (Outer: Pitch with Scribe Lane, Inner: Main Chip)
    const cols = Math.max(1, mcdConfig.cols | 0);
    const rows = Math.max(1, mcdConfig.rows | 0);
    const px = Math.max(1, mcdConfig.pitchX);
    const py = Math.max(1, mcdConfig.pitchY);
    const cw = Math.max(0.5, Math.min(px, mcdConfig.reticleChipW || px));
    const ch = Math.max(0.5, Math.min(py, mcdConfig.reticleChipH || py));
    const halfSx = (px - cw) * 0.5;
    const halfSy = (py - ch) * 0.5;
    const totW = cols * px, totH = rows * py;
    const startX = mcdConfig.offsetX - totW * 0.5;
    const startY = mcdConfig.offsetY - totH * 0.5;
    for (let r = 0; r < rows; r++) {
      for (let c = 0; c < cols; c++) {
        const dx0 = startX + c * px, dy0 = startY + r * py;
        // Outer Pitch boundary (includes Scribe Lane)
        const [sx0, sy1] = worldToScreen(dx0, dy0 + py);
        const [sx1, sy0] = worldToScreen(dx0 + px, dy0);
        const rw = sx1 - sx0, rh = sy0 - sy1;
        ctx.fillStyle = "rgba(251,191,36,0.06)";
        ctx.strokeStyle = "rgba(251,191,36,0.55)";
        ctx.lineWidth = 1.0;
        ctx.setLineDash([3, 3]);
        ctx.fillRect(sx0, sy1, rw, rh);
        ctx.strokeRect(sx0, sy1, rw, rh);

        // Inner Main Chip boundary (inset by half Scribe Lane)
        const [cx0, cy1] = worldToScreen(dx0 + halfSx, dy0 + halfSy + ch);
        const [cx1, cy0] = worldToScreen(dx0 + halfSx + cw, dy0 + halfSy);
        const crw = cx1 - cx0, crh = cy0 - cy1;
        ctx.setLineDash([]);
        ctx.fillStyle = "rgba(167,139,250,0.12)";
        ctx.strokeStyle = "rgba(167,139,250,0.9)";
        ctx.lineWidth = 1.2;
        ctx.fillRect(cx0, cy1, crw, crh);
        ctx.strokeRect(cx0, cy1, crw, crh);

        if (crw > 34 && crh > 16) {
          ctx.fillStyle = "#ddd6fe";
          ctx.font = "10px ui-monospace, monospace";
          ctx.fillText(`(${c + 1},${r + 1})`, cx0 + 4, cy1 + 12);
        }
      }
    }
    ctx.restore();
  }

  // K2 Viewer XOR Diff Overlay
  if (typeof xorOverlay !== "undefined" && xorOverlay && xorOverlay.canvas) {
    const b = xorOverlay.bbox;
    const [sx0, sy1] = worldToScreen(b[0], b[3]);
    const [sx1, sy0] = worldToScreen(b[2], b[1]);
    ctx.save();
    ctx.imageSmoothingEnabled = false;
    ctx.drawImage(xorOverlay.canvas, sx0, sy1, sx1 - sx0, sy0 - sy1);
    ctx.restore();
  }

  // K2 Viewer Bookmarks & XOR Diff Markers
  if (typeof viewerMarkers !== "undefined" && viewerMarkers.length) {
    ctx.save();
    for (let i = 0; i < viewerMarkers.length; i++) {
      const m = viewerMarkers[i];
      const [sx, sy] = worldToScreen(m.x, m.y);
      if (sx < -20 || sx > w + 20 || sy < -20 || sy > h + 20) continue;
      const isAct = (i === activeMarkerIdx);
      const col = (m.type === "xor") ? "#f43f5e" : "#facc15";
      ctx.strokeStyle = isAct ? "#38bdf8" : col;
      ctx.lineWidth = isAct ? 2.4 : 1.5;
      ctx.beginPath();
      ctx.arc(sx, sy, isAct ? 9 : 6, 0, Math.PI * 2);
      ctx.stroke();
      ctx.beginPath();
      ctx.moveTo(sx - 10, sy); ctx.lineTo(sx + 10, sy);
      ctx.moveTo(sx, sy - 10); ctx.lineTo(sx, sy + 10);
      ctx.stroke();
      ctx.fillStyle = isAct ? "#bae6fd" : col;
      ctx.font = "10.5px ui-monospace, monospace";
      const tag = (m.type === "xor" ? "D" : "M") + (i + 1);
      ctx.fillText(tag, sx + 9, sy - 6);
      if (isAct && m.bbox && m.bbox.length === 4) {
        const [bx0, by1] = worldToScreen(m.bbox[0], m.bbox[3]);
        const [bx1, by0] = worldToScreen(m.bbox[2], m.bbox[1]);
        ctx.strokeStyle = "#38bdf8";
        ctx.fillStyle = "rgba(56,189,248,0.16)";
        ctx.lineWidth = 2.0;
        ctx.setLineDash([5, 3]);
        ctx.fillRect(bx0 - 3, by1 - 3, Math.max(6, bx1 - bx0 + 6), Math.max(6, by0 - by1 + 6));
        ctx.strokeRect(bx0 - 3, by1 - 3, Math.max(6, bx1 - bx0 + 6), Math.max(6, by0 - by1 + 6));
        ctx.setLineDash([]);
      }
    }
    ctx.restore();
  }

  // Highlight selected Cell Hierarchy placement bounding boxes
  if (typeof selectedCellHighlight !== "undefined" && selectedCellHighlight && selectedCellHighlight.bboxes.length) {
    const xf = getDbTransformForFile(selectedCellHighlight.source_format, selectedCellHighlight.source_file);
    ctx.save();
    ctx.fillStyle = "rgba(250, 204, 21, 0.16)";
    ctx.strokeStyle = "#fde047";
    ctx.lineWidth = 2.2;
    ctx.setLineDash([6, 4]);
    for (let i = 0; i < selectedCellHighlight.bboxes.length; i++) {
      const b = selectedCellHighlight.bboxes[i];
      const wx0 = b[0] * xf.sc + xf.dx, wy0 = b[1] * xf.sc + xf.dy;
      const wx1 = b[2] * xf.sc + xf.dx, wy1 = b[3] * xf.sc + xf.dy;
      const [sx0, sy1] = worldToScreen(wx0, wy1);
      const [sx1, sy0] = worldToScreen(wx1, wy0);
      const rw = Math.max(4, sx1 - sx0), rh = Math.max(4, sy0 - sy1);
      ctx.fillRect(sx0, sy1, rw, rh);
      ctx.strokeRect(sx0, sy1, rw, rh);
      if (i < 25) {
        ctx.setLineDash([]);
        ctx.fillStyle = "#fef08a";
        ctx.font = "bold 11px ui-monospace, monospace";
        ctx.fillText(selectedCellHighlight.cellName, sx0 + 4, Math.max(26, sy1 - 4));
        ctx.fillStyle = "rgba(250, 204, 21, 0.16)";
        ctx.setLineDash([6, 4]);
      }
    }
    ctx.restore();
  }

  // CD Map Guide Site Pins (CD01 (X, Y) · Target nm)
  if (typeof cdGuideSites !== "undefined" && cdGuideSites.length) {
    ctx.save();
    for (let i = 0; i < cdGuideSites.length; i++) {
      const s = cdGuideSites[i];
      const [sx, sy] = worldToScreen(s.x, s.y);
      if (sx < -40 || sx > w + 40 || sy < -40 || sy > h + 40) continue;
      ctx.strokeStyle = "#34d399";
      ctx.fillStyle = "rgba(52,211,153,0.22)";
      ctx.lineWidth = 1.8;
      ctx.beginPath();
      ctx.moveTo(sx, sy - 7); ctx.lineTo(sx + 7, sy); ctx.lineTo(sx, sy + 7); ctx.lineTo(sx - 7, sy);
      ctx.closePath();
      ctx.fill();
      ctx.stroke();
      const out = (typeof computeCdExportCoord === "function") ? computeCdExportCoord(s.x, s.y, s.targetNm) : { xOut: s.x, yOut: s.y, targetMask: s.targetNm };
      const lbl = `${s.id} (${out.xOut.toFixed(1)},${out.yOut.toFixed(1)}) · ${Number(out.targetMask).toFixed(0)}nm[${s.dir}]`;
      ctx.fillStyle = "rgba(6,10,18,0.78)";
      const tw = ctx.measureText(lbl).width + 8;
      ctx.fillRect(sx + 8, sy - 9, tw, 16);
      ctx.fillStyle = "#6ee7b7";
      ctx.font = "bold 10.5px ui-monospace, monospace";
      ctx.fillText(lbl, sx + 12, sy + 3);
    }
    ctx.restore();
  }

  // Live preview: Draw Box [B]
  if (typeof drawRectStart !== "undefined" && drawRectStart && drawRectCur) {
    ctx.save();
    const x0 = Math.min(drawRectStart.sx, drawRectCur.sx);
    const y0 = Math.min(drawRectStart.sy, drawRectCur.sy);
    const rw = Math.abs(drawRectCur.sx - drawRectStart.sx);
    const rh = Math.abs(drawRectCur.sy - drawRectStart.sy);
    ctx.fillStyle = "rgba(52,211,153,0.18)";
    ctx.strokeStyle = "#34d399";
    ctx.lineWidth = 1.8;
    ctx.setLineDash([5, 3]);
    ctx.fillRect(x0, y0, rw, rh);
    ctx.strokeRect(x0, y0, rw, rh);
    const ww = Math.abs(drawRectCur.wx - drawRectStart.wx);
    const wh = Math.abs(drawRectCur.wy - drawRectStart.wy);
    ctx.setLineDash([]);
    ctx.fillStyle = "#6ee7b7";
    ctx.font = "11px ui-monospace, monospace";
    ctx.fillText(`Box: ${ww.toFixed(3)} × ${wh.toFixed(3)} µm`, x0 + 4, Math.max(16, y0 - 5));
    ctx.restore();
  }

  // Live preview: Draw Polygon [N]
  if (typeof drawPolyPts !== "undefined" && drawPolyPts.length) {
    ctx.save();
    ctx.strokeStyle = "#34d399";
    ctx.fillStyle = "rgba(52,211,153,0.15)";
    ctx.lineWidth = 1.8;
    ctx.beginPath();
    const [p0x, p0y] = worldToScreen(drawPolyPts[0].x, drawPolyPts[0].y);
    ctx.moveTo(p0x, p0y);
    for (let i = 1; i < drawPolyPts.length; i++) {
      const [px, py] = worldToScreen(drawPolyPts[i].x, drawPolyPts[i].y);
      ctx.lineTo(px, py);
    }
    if (cam.mouseWx !== undefined) {
      const [mx, my] = worldToScreen(cam.mouseWx, cam.mouseWy);
      ctx.lineTo(mx, my);
    }
    if (drawPolyPts.length >= 3) ctx.fill();
    ctx.stroke();
    ctx.fillStyle = "#6ee7b7";
    for (const pt of drawPolyPts) {
      const [px, py] = worldToScreen(pt.x, pt.y);
      ctx.beginPath(); ctx.arc(px, py, 3.5, 0, Math.PI * 2); ctx.fill();
    }
    ctx.restore();
  }

  // Navigation Go-To coordinate '+' target mark
  if (typeof navGotoPin !== "undefined" && navGotoPin) {
    const [gx, gy] = worldToScreen(navGotoPin.x, navGotoPin.y);
    ctx.save();
    // Dark halo for high contrast on any layer color
    ctx.strokeStyle = "rgba(15,23,42,0.9)";
    ctx.lineWidth = 4.2;
    ctx.beginPath();
    ctx.moveTo(gx - 15, gy); ctx.lineTo(gx + 15, gy);
    ctx.moveTo(gx, gy - 15); ctx.lineTo(gx, gy + 15);
    ctx.stroke();

    // Bright '+' crosshair
    ctx.strokeStyle = "#f43f5e";
    ctx.lineWidth = 2.2;
    ctx.beginPath();
    ctx.moveTo(gx - 14, gy); ctx.lineTo(gx + 14, gy);
    ctx.moveTo(gx, gy - 14); ctx.lineTo(gx, gy + 14);
    ctx.stroke();

    // Outer target ring
    ctx.strokeStyle = "#fde047";
    ctx.lineWidth = 1.4;
    ctx.beginPath();
    ctx.arc(gx, gy, 5.5, 0, Math.PI * 2);
    ctx.stroke();

    // Coordinate label pill
    const gLabel = `+ (${navGotoPin.x.toFixed(3)}, ${navGotoPin.y.toFixed(3)}) µm`;
    ctx.font = "bold 11px ui-monospace, monospace";
    const tw = ctx.measureText(gLabel).width;
    const lx = gx + 12, ly = gy - 10;
    ctx.fillStyle = "rgba(15,23,42,0.92)";
    ctx.fillRect(lx - 4, ly - 12, tw + 8, 17);
    ctx.strokeStyle = "#f43f5e";
    ctx.lineWidth = 1.2;
    ctx.strokeRect(lx - 4, ly - 12, tw + 8, 17);
    ctx.fillStyle = "#ffe4e6";
    ctx.fillText(gLabel, lx, ly);
    ctx.restore();
  }

  // Highlight inspected/selected shape + interactive Layout Editor handles (Vertex □ / Edge Stretch ◇)
  if (selectedShape && selectedShape.shape) {
    const s = selectedShape.shape;
    const n = (s.length - 1) >> 1;
    if (n >= 3) {
      ctx.save();
      ctx.beginPath();
      const [sx0, sy0] = worldToScreen(s[1], s[2]);
      ctx.moveTo(sx0, sy0);
      let bMinX = s[1], bMaxX = s[1], bMinY = s[2], bMaxY = s[2];
      for (let i = 1; i < n; i++) {
        const vx = s[1 + i * 2], vy = s[2 + i * 2];
        if (vx < bMinX) bMinX = vx; else if (vx > bMaxX) bMaxX = vx;
        if (vy < bMinY) bMinY = vy; else if (vy > bMaxY) bMaxY = vy;
        const [sx, sy] = worldToScreen(vx, vy);
        ctx.lineTo(sx, sy);
      }
      ctx.closePath();
      ctx.fillStyle = "rgba(56, 189, 248, 0.22)";
      ctx.fill();
      ctx.strokeStyle = "#38bdf8";
      ctx.lineWidth = 2.2;
      ctx.stroke();

      // Interactive Edge Stretch handles (◇) & Vertex handles (□) — ONLY when Layer Edit Mode is ON
      if (layerEditMode) {
        const hov = (typeof editHoverHandle !== "undefined") ? editHoverHandle : null;
        for (let i = 0; i < n; i++) {
          const j = (i + 1) % n;
          const x1 = s[1 + i * 2], y1 = s[2 + i * 2];
          const x2 = s[1 + j * 2], y2 = s[2 + j * 2];
          const [ex1, ey1] = worldToScreen(x1, y1);
          const [ex2, ey2] = worldToScreen(x2, y2);
          const mx = 0.5 * (ex1 + ex2), my = 0.5 * (ey1 + ey2);
          const isEdgeHov = (hov && hov.mode === "edge" && hov.idx === i) || (typeof editDrag !== "undefined" && editDrag && editDrag.mode === "edge" && editDrag.idx === i);
          if (isEdgeHov) {
            ctx.strokeStyle = "#4ade80";
            ctx.lineWidth = 3.2;
            ctx.beginPath(); ctx.moveTo(ex1, ey1); ctx.lineTo(ex2, ey2); ctx.stroke();
          }
          // Midpoint stretch diamond
          const dsz = isEdgeHov ? 5.5 : 4.2;
          ctx.fillStyle = isEdgeHov ? "#4ade80" : "#0f172a";
          ctx.strokeStyle = "#4ade80";
          ctx.lineWidth = 1.6;
          ctx.beginPath();
          ctx.moveTo(mx, my - dsz); ctx.lineTo(mx + dsz, my); ctx.lineTo(mx, my + dsz); ctx.lineTo(mx - dsz, my);
          ctx.closePath();
          ctx.fill(); ctx.stroke();
        }
        for (let i = 0; i < n; i++) {
          const [vx, vy] = worldToScreen(s[1 + i * 2], s[2 + i * 2]);
          const isVHov = (hov && hov.mode === "vertex" && hov.idx === i) || (typeof editDrag !== "undefined" && editDrag && editDrag.mode === "vertex" && editDrag.idx === i);
          const hs = isVHov ? 5.5 : 4.0;
          ctx.fillStyle = isVHov ? "#fde047" : "#0f172a";
          ctx.strokeStyle = "#fde047";
          ctx.lineWidth = 1.8;
          ctx.fillRect(vx - hs, vy - hs, hs * 2, hs * 2);
          ctx.strokeRect(vx - hs, vy - hs, hs * 2, hs * 2);
        }
      }

      // Live drag feedback pill (ΔX, ΔY or W×H)
      if (typeof editDrag !== "undefined" && editDrag && editDrag.liveLabel) {
        const [cxS, cyS] = worldToScreen(0.5 * (bMinX + bMaxX), bMaxY);
        ctx.font = "bold 11.5px ui-monospace, monospace";
        const tw = ctx.measureText(editDrag.liveLabel).width;
        const lx = cxS - tw * 0.5, ly = Math.max(26, cyS - 14);
        ctx.fillStyle = "rgba(15,23,42,0.94)";
        ctx.fillRect(lx - 6, ly - 13, tw + 12, 18);
        ctx.strokeStyle = "#4ade80";
        ctx.lineWidth = 1.3;
        ctx.strokeRect(lx - 6, ly - 13, tw + 12, 18);
        ctx.fillStyle = "#bbf7d0";
        ctx.fillText(editDrag.liveLabel, lx, ly);
      }
      ctx.restore();
    }
  }

  // Full-canvas Crosshair [G]
  if (document.getElementById("optCrosshair")?.checked && cam.lastCanvasX !== undefined) {
    ctx.save();
    ctx.strokeStyle = "rgba(56, 189, 248, 0.35)";
    ctx.lineWidth = 1;
    ctx.setLineDash([4, 4]);
    ctx.beginPath();
    ctx.moveTo(0, cam.lastCanvasY); ctx.lineTo(w, cam.lastCanvasY);
    ctx.moveTo(cam.lastCanvasX, 0); ctx.lineTo(cam.lastCanvasX, h);
    ctx.stroke();
    ctx.restore();
  }

  // Dynamic Engineering Scale Bar (Bottom-Right)
  if (overlayLayers.length > 0 && cam.scale > 0) {
    const targetPx = 110;
    const rawUm = targetPx / cam.scale;
    const mag = Math.pow(10, Math.floor(Math.log10(Math.max(1e-9, rawUm))));
    let niceUm = mag;
    if (rawUm / mag >= 5) niceUm = 5 * mag;
    else if (rawUm / mag >= 2) niceUm = 2 * mag;
    const barPx = niceUm * cam.scale;
    const lbl = (niceUm >= 1000) ? `${(niceUm / 1000).toFixed(niceUm % 1000 === 0 ? 0 : 2)} mm`
              : (niceUm < 1 ? `${(niceUm * 1000).toFixed(0)} nm` : `${niceUm} µm`);
    const bx1 = w - 16, bx0 = bx1 - barPx, by = h - 14;
    ctx.save();
    ctx.fillStyle = "rgba(8, 12, 19, 0.80)";
    ctx.fillRect(bx0 - 8, by - 22, barPx + 16, 28);
    ctx.strokeStyle = "#e2e8f0";
    ctx.lineWidth = 1.6;
    ctx.beginPath();
    ctx.moveTo(bx0, by - 5); ctx.lineTo(bx0, by); ctx.lineTo(bx1, by); ctx.lineTo(bx1, by - 5);
    ctx.stroke();
    ctx.fillStyle = "#e2e8f0";
    ctx.font = "11px ui-monospace, monospace";
    ctx.textAlign = "center";
    ctx.fillText(lbl, (bx0 + bx1) * 0.5, by - 8);
    ctx.textAlign = "left";
    ctx.restore();
  }

  // Precision Top & Left Coordinate Rulers
  if (document.getElementById("optRulers")?.checked) {
    const rSize = 20;
    const rawStep = 85 / Math.max(1e-9, cam.scale);
    const mag = Math.pow(10, Math.floor(Math.log10(Math.max(1e-9, rawStep))));
    let step = mag;
    if (rawStep / mag >= 5) step = 5 * mag;
    else if (rawStep / mag >= 2) step = 2 * mag;
    const prec = step < 0.01 ? 3 : (step < 0.1 ? 2 : (step < 1 ? 1 : 0));

    ctx.save();
    // Top X ruler bar
    ctx.fillStyle = "#0a0f18";
    ctx.fillRect(0, 0, w, rSize);
    ctx.fillRect(0, 0, rSize, h);
    ctx.strokeStyle = "#263248";
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(rSize, rSize); ctx.lineTo(w, rSize);
    ctx.moveTo(rSize, rSize); ctx.lineTo(rSize, h);
    ctx.stroke();

    ctx.fillStyle = "#8b9bb4";
    ctx.strokeStyle = "#475569";
    ctx.font = "10px ui-monospace, monospace";

    const [wxMin, wyMax] = screenToWorld(rSize, rSize);
    const [wxMax, wyMin] = screenToWorld(w, h);

    // X ticks
    const xStart = Math.floor(wxMin / step) * step;
    for (let x = xStart; x <= wxMax + step; x += step) {
      const [sx] = worldToScreen(x, 0);
      if (sx < rSize + 2 || sx > w - 2) continue;
      ctx.beginPath(); ctx.moveTo(sx, rSize - 5); ctx.lineTo(sx, rSize); ctx.stroke();
      ctx.fillText(x.toFixed(prec), sx + 3, 12);
    }
    // Y ticks
    const yStart = Math.floor(wyMin / step) * step;
    for (let y = yStart; y <= wyMax + step; y += step) {
      const [, sy] = worldToScreen(0, y);
      if (sy < rSize + 10 || sy > h - 4) continue;
      ctx.beginPath(); ctx.moveTo(rSize - 5, sy); ctx.lineTo(rSize, sy); ctx.stroke();
      ctx.save();
      ctx.translate(11, sy - 2);
      ctx.rotate(-Math.PI / 2);
      ctx.fillText(y.toFixed(prec), 0, 0);
      ctx.restore();
    }

    // Live cursor tracker on rulers
    if (cam.lastCanvasX !== undefined) {
      ctx.strokeStyle = "#38bdf8";
      ctx.lineWidth = 1.5;
      if (cam.lastCanvasX > rSize) {
        ctx.beginPath(); ctx.moveTo(cam.lastCanvasX, 0); ctx.lineTo(cam.lastCanvasX, rSize); ctx.stroke();
      }
      if (cam.lastCanvasY > rSize) {
        ctx.beginPath(); ctx.moveTo(0, cam.lastCanvasY); ctx.lineTo(rSize, cam.lastCanvasY); ctx.stroke();
      }
    }
    // Corner unit label
    ctx.fillStyle = "#0a0f18";
    ctx.fillRect(0, 0, rSize, rSize);
    ctx.fillStyle = "#38bdf8";
    ctx.font = "9px monospace";
    ctx.fillText("µm", 3, 13);
    ctx.restore();
  }

  if (!overlayLayers.length) {
    ctx.fillStyle = "#64748b";
    ctx.font = "13.5px sans-serif";
    ctx.textAlign = "center";
    const emptyHint = (typeof currentLang !== "undefined" && currentLang === "en")
      ? "Drag & drop GDS / OASIS / MEBES / Job Deck files or click 'Open File'"
      : "GDS / OASIS / MEBES / Job Deck 파일을 드래그하거나 '파일 오픈'을 클릭하세요";
    ctx.fillText(emptyHint, w * 0.5, h * 0.5);
    ctx.textAlign = "left";
  }

  document.getElementById("statusZoom").textContent = `Scale: ${cam.scale.toFixed(2)} px/µm`;
  if (typeof renderNavMinimap === "function") renderNavMinimap();
}

// ==================== SHAPE INSPECTOR (CLICK PROPERTIES) ====================
let selectedShape = null;

function pointInPolyFlat(wx, wy, s) {
  const n = (s.length - 1) >> 1;
  if (n < 3) return false;
  let inside = false;
  for (let i = 0, j = n - 1; i < n; j = i++) {
    const xi = s[1 + i * 2], yi = s[2 + i * 2];
    const xj = s[1 + j * 2], yj = s[2 + j * 2];
    const intersect = ((yi > wy) !== (yj > wy)) && (wx < (xj - xi) * (wy - yi) / ((yj - yi) || 1e-12) + xi);
    if (intersect) inside = !inside;
  }
  return inside;
}

function pickShapeAt(wx, wy) {
  for (let li = overlayLayers.length - 1; li >= 0; --li) {
    const L = overlayLayers[li];
    if (!L.visible) continue;
    for (let si = L.shapes.length - 1; si >= 0; --si) {
      const s = L.shapes[si];
      if (!pointInPolyFlat(wx, wy, s)) continue;
      const n = (s.length - 1) >> 1;
      let x0 = Infinity, y0 = Infinity, x1 = -Infinity, y1 = -Infinity, area2 = 0;
      for (let i = 0; i < n; ++i) {
        const px = s[1 + i * 2], py = s[2 + i * 2];
        const j = (i + 1) % n;
        area2 += (px * s[2 + j * 2] - s[1 + j * 2] * py);
        if (px < x0) x0 = px; if (px > x1) x1 = px;
        if (py < y0) y0 = py; if (py > y1) y1 = py;
      }
      const typeCode = s[0];
      const typeName = typeCode === 0 ? "Rectangle" : (typeCode === 1 ? "Parallelogram" : (typeCode === 2 ? "Trapezoid" : "Polygon"));
      return {
        layer: L, shape: s, typeName, vertices: n,
        minX: x0, minY: y0, maxX: x1, maxY: y1,
        width: x1 - x0, height: y1 - y0,
        area: Math.abs(area2) * 0.5
      };
    }
  }
  return null;
}

function clearSelectedShape() {
  selectedShape = null;
  const hud = document.getElementById("inspectHud");
  if (hud) hud.classList.add("hidden");
  renderCanvas();
}

let hudVertsExpanded = false;

function toggleHudVertices() {
  hudVertsExpanded = !hudVertsExpanded;
  renderInspectHud();
}

function highlightHudVertex(vi) {
  if (typeof editHoverHandle !== "undefined") {
    editHoverHandle = (vi >= 0 && selectedShape && selectedShape.shape) ? { mode: "vertex", idx: vi } : null;
    renderCanvas();
  }
}

function onHudCoordKeyDown(e, action) {
  if (e.key === "Enter") {
    e.preventDefault();
    if (action === "size") applyHudSize();
    else if (action === "center") applyHudCenter();
    else if (action === "bbox") applyHudBBox();
    else if (action === "verts") applyHudVertices();
  } else if (e.key === "Escape") {
    e.preventDefault();
    e.target.blur();
    highlightHudVertex(-1);
    renderInspectHud();
  }
}

async function commitSelectedShapeHudEdit(mutatorFn) {
  if (!layerEditMode || !selectedShape || !selectedShape.shape || !selectedShape.layer) return;
  const L = selectedShape.layer;
  const s = selectedShape.shape;
  pushLayerUndo();
  const changed = mutatorFn(s, L);
  if (changed === false) {
    editUndoStack.pop();
    return;
  }
  highlightHudVertex(-1);
  await syncLayerToServer(L);
  renderInspectHud();
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

function getShapeBBoxFlat(s) {
  const n = (s.length - 1) >> 1;
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (let i = 0; i < n; i++) {
    const x = s[1 + i * 2], y = s[2 + i * 2];
    if (x < minX) minX = x; if (x > maxX) maxX = x;
    if (y < minY) minY = y; if (y > maxY) maxY = y;
  }
  return { n, minX, minY, maxX, maxY, w: maxX - minX, h: maxY - minY, cx: (minX + maxX) * 0.5, cy: (minY + maxY) * 0.5 };
}

async function applyHudSize() {
  const newW = parseFloat(document.getElementById("hudPropW")?.value);
  const newH = parseFloat(document.getElementById("hudPropH")?.value);
  if (!isFinite(newW) || !isFinite(newH) || newW <= 1e-6 || newH <= 1e-6) {
    alert("유효한 양수 크기(µm)를 입력해주세요.");
    return;
  }
  await commitSelectedShapeHudEdit(s => {
    const b = getShapeBBoxFlat(s);
    if (Math.abs(newW - b.w) < 1e-7 && Math.abs(newH - b.h) < 1e-7) return false;
    const sx = b.w > 1e-9 ? (newW / b.w) : 1.0;
    const sy = b.h > 1e-9 ? (newH / b.h) : 1.0;
    for (let i = 0; i < b.n; i++) {
      s[1 + i * 2] = b.cx + (s[1 + i * 2] - b.cx) * sx;
      s[2 + i * 2] = b.cy + (s[2 + i * 2] - b.cy) * sy;
    }
    return true;
  });
}

async function applyHudCenter() {
  const newCx = parseFloat(document.getElementById("hudPropCx")?.value);
  const newCy = parseFloat(document.getElementById("hudPropCy")?.value);
  if (!isFinite(newCx) || !isFinite(newCy)) {
    alert("유효한 중심 좌표(µm)를 입력해주세요.");
    return;
  }
  await commitSelectedShapeHudEdit(s => {
    const b = getShapeBBoxFlat(s);
    const dx = newCx - b.cx, dy = newCy - b.cy;
    if (Math.abs(dx) < 1e-7 && Math.abs(dy) < 1e-7) return false;
    for (let i = 0; i < b.n; i++) {
      s[1 + i * 2] += dx;
      s[2 + i * 2] += dy;
    }
    return true;
  });
}

async function applyHudBBox() {
  let nx0 = parseFloat(document.getElementById("hudPropMinX")?.value);
  let ny0 = parseFloat(document.getElementById("hudPropMinY")?.value);
  let nx1 = parseFloat(document.getElementById("hudPropMaxX")?.value);
  let ny1 = parseFloat(document.getElementById("hudPropMaxY")?.value);
  if (!isFinite(nx0) || !isFinite(ny0) || !isFinite(nx1) || !isFinite(ny1)) {
    alert("유효한 BBox 좌표(µm)를 입력해주세요.");
    return;
  }
  if (nx1 < nx0) [nx0, nx1] = [nx1, nx0];
  if (ny1 < ny0) [ny0, ny1] = [ny1, ny0];
  if ((nx1 - nx0) <= 1e-6 || (ny1 - ny0) <= 1e-6) {
    alert("BBox의 폭과 높이는 0보다 커야 합니다.");
    return;
  }
  await commitSelectedShapeHudEdit(s => {
    const b = getShapeBBoxFlat(s);
    if (Math.abs(nx0 - b.minX) < 1e-7 && Math.abs(ny0 - b.minY) < 1e-7 &&
        Math.abs(nx1 - b.maxX) < 1e-7 && Math.abs(ny1 - b.maxY) < 1e-7) return false;
    const nw = nx1 - nx0, nh = ny1 - ny0;
    for (let i = 0; i < b.n; i++) {
      s[1 + i * 2] = b.w > 1e-9 ? (nx0 + (s[1 + i * 2] - b.minX) * (nw / b.w)) : (nx0 + nx1) * 0.5;
      s[2 + i * 2] = b.h > 1e-9 ? (ny0 + (s[2 + i * 2] - b.minY) * (nh / b.h)) : (ny0 + ny1) * 0.5;
    }
    return true;
  });
}

async function applyHudVertices() {
  const rows = document.querySelectorAll("#inspectHud .hud-vert-row");
  const pts = [];
  for (const row of rows) {
    const vx = parseFloat(row.querySelector(".hud-vert-x")?.value);
    const vy = parseFloat(row.querySelector(".hud-vert-y")?.value);
    if (!isFinite(vx) || !isFinite(vy)) {
      alert("모든 꼭짓점에 유효한 숫자 좌표를 입력해주세요.");
      return;
    }
    pts.push([vx, vy]);
  }
  if (pts.length < 3) {
    alert("최소 3개 이상의 꼭짓점이 필요합니다.");
    return;
  }
  await commitSelectedShapeHudEdit(s => {
    const oldN = (s.length - 1) >> 1;
    let same = (pts.length === oldN);
    if (same) {
      for (let i = 0; i < oldN; i++) {
        if (Math.abs(s[1 + i * 2] - pts[i][0]) > 1e-7 || Math.abs(s[2 + i * 2] - pts[i][1]) > 1e-7) {
          same = false; break;
        }
      }
    }
    if (same) return false;
    if (pts.length !== oldN) s[0] = 3;
    s.length = 1 + pts.length * 2;
    for (let i = 0; i < pts.length; i++) {
      s[1 + i * 2] = pts[i][0];
      s[2 + i * 2] = pts[i][1];
    }
    return true;
  });
}

async function addHudVertex() {
  hudVertsExpanded = true;
  await commitSelectedShapeHudEdit(s => {
    const n = (s.length - 1) >> 1;
    if (n < 3) return false;
    const mx = 0.5 * (s[1 + (n - 1) * 2] + s[1]);
    const my = 0.5 * (s[2 + (n - 1) * 2] + s[2]);
    s[0] = 3;
    s.push(mx, my);
    return true;
  });
}

async function removeHudVertex(vi) {
  hudVertsExpanded = true;
  await commitSelectedShapeHudEdit(s => {
    const n = (s.length - 1) >> 1;
    if (n <= 3 || vi < 0 || vi >= n) return false;
    s.splice(1 + vi * 2, 2);
    s[0] = 3;
    return true;
  });
}

function renderInspectHud() {
  const hud = document.getElementById("inspectHud");
  if (!hud) return;
  if (!selectedShape || !selectedShape.shape) { hud.classList.add("hidden"); return; }
  const d = selectedShape;
  const L = d.layer;
  const s = d.shape;
  const n = (s.length - 1) >> 1;
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity, area2 = 0;
  for (let i = 0; i < n; i++) {
    const x1 = s[1 + i * 2], y1 = s[2 + i * 2];
    const j = (i + 1) % n;
    const x2 = s[1 + j * 2], y2 = s[2 + j * 2];
    area2 += (x1 * y2 - x2 * y1);
    if (x1 < minX) minX = x1; if (x1 > maxX) maxX = x1;
    if (y1 < minY) minY = y1; if (y1 > maxY) maxY = y1;
  }
  const width = isFinite(minX) ? (maxX - minX) : 0;
  const height = isFinite(minY) ? (maxY - minY) : 0;
  const cx = isFinite(minX) ? (minX + maxX) * 0.5 : 0;
  const cy = isFinite(minY) ? (minY + maxY) * 0.5 : 0;
  const area = Math.abs(area2) * 0.5;
  d.minX = minX; d.minY = minY; d.maxX = maxX; d.maxY = maxY;
  d.width = width; d.height = height; d.area = area; d.vertices = n;

  const typeName = d.typeName || (n === 4 ? "Rectangle/Quad" : `Polygon(${n})`);
  const isEn = (typeof currentLang !== "undefined" && currentLang === "en");
  const title = isEn ? "Shape Inspector" : "도형 속성 인스펙터";
  const applyLbl = isEn ? "Apply" : "적용";
  const layerOpts = overlayLayers.map((ol, i) =>
    `<option value="${i}" ${ol === L ? "selected" : ""}>L${ol.layer}:${ol.datatype} (${esc(ol.displaySourceFile || ol.source_file || ol.name)})</option>`
  ).join("");

  let vertsHtml = "";
  if (hudVertsExpanded) {
    const vRows = [];
    for (let i = 0; i < n; i++) {
      const vx = s[1 + i * 2], vy = s[2 + i * 2];
      if (layerEditMode) {
        const delBtn = (n > 3)
          ? `<button class="danger small hud-apply-btn" onclick="removeHudVertex(${i})" title="${isEn ? "Delete vertex" : "꼭짓점 삭제"}">×</button>`
          : "";
        vRows.push(`<div class="hud-vert-row">
          <span class="muted" style="width:24px;">V${i + 1}</span>
          <span class="muted">X</span><input class="hud-num hud-vert-x" type="number" step="any" value="${vx.toFixed(4)}" onfocus="highlightHudVertex(${i})" onblur="highlightHudVertex(-1)" onkeydown="onHudCoordKeyDown(event,'verts')" />
          <span class="muted">Y</span><input class="hud-num hud-vert-y" type="number" step="any" value="${vy.toFixed(4)}" onfocus="highlightHudVertex(${i})" onblur="highlightHudVertex(-1)" onkeydown="onHudCoordKeyDown(event,'verts')" />
          ${delBtn}
        </div>`);
      } else {
        vRows.push(`<div class="hud-vert-row"><span class="muted" style="width:24px;">V${i + 1}</span><span>(${vx.toFixed(4)}, ${vy.toFixed(4)}) µm</span></div>`);
      }
    }
    const vFooter = layerEditMode ? `
      <div class="row" style="gap:4px;margin-top:4px;justify-content:space-between;">
        <button class="small hud-apply-btn" onclick="addHudVertex()">${isEn ? "+ Vertex" : "+ 꼭짓점"}</button>
        <button class="primary small hud-apply-btn" onclick="applyHudVertices()">${isEn ? "Apply Vertices" : "꼭짓점 적용"}</button>
      </div>` : "";
    vertsHtml = `<div class="hud-verts-box"><div class="hud-verts-list">${vRows.join("")}</div>${vFooter}</div>`;
  }

  const propsHtml = layerEditMode ? `
    <div class="hud-prop-row">
      <span class="muted">Size:</span>
      <input id="hudPropW" class="hud-num" type="number" step="any" value="${width.toFixed(4)}" onkeydown="onHudCoordKeyDown(event,'size')" title="${isEn ? "Width (µm)" : "가로 폭 (µm)"}" />
      <span>×</span>
      <input id="hudPropH" class="hud-num" type="number" step="any" value="${height.toFixed(4)}" onkeydown="onHudCoordKeyDown(event,'size')" title="${isEn ? "Height (µm)" : "세로 높이 (µm)"}" />
      <span class="muted">µm</span>
      <button class="small hud-apply-btn" onclick="applyHudSize()">${applyLbl}</button>
      <button class="small hud-apply-btn" style="margin-left:auto;" onclick="toggleHudVertices()" title="${isEn ? "Edit vertex coordinates" : "꼭짓점 좌표 편집"}">V:${n} ${hudVertsExpanded ? "▴" : "▾"}</button>
    </div>
    <div class="hud-prop-row">
      <span class="muted">Area:</span> <b>${area.toFixed(4)}</b> <span class="muted">µm² · Center:</span>
      <span>(</span><input id="hudPropCx" class="hud-num" type="number" step="any" value="${cx.toFixed(4)}" onkeydown="onHudCoordKeyDown(event,'center')" title="Center X (µm)" /><span>,</span>
      <input id="hudPropCy" class="hud-num" type="number" step="any" value="${cy.toFixed(4)}" onkeydown="onHudCoordKeyDown(event,'center')" title="Center Y (µm)" /><span>)</span>
      <button class="small hud-apply-btn" onclick="applyHudCenter()">${applyLbl}</button>
    </div>
    <div class="hud-prop-row">
      <span class="muted">BBox:</span>
      <span>(</span><input id="hudPropMinX" class="hud-num" type="number" step="any" value="${minX.toFixed(4)}" onkeydown="onHudCoordKeyDown(event,'bbox')" title="Min X (µm)" /><span>,</span>
      <input id="hudPropMinY" class="hud-num" type="number" step="any" value="${minY.toFixed(4)}" onkeydown="onHudCoordKeyDown(event,'bbox')" title="Min Y (µm)" /><span>)~(</span>
      <input id="hudPropMaxX" class="hud-num" type="number" step="any" value="${maxX.toFixed(4)}" onkeydown="onHudCoordKeyDown(event,'bbox')" title="Max X (µm)" /><span>,</span>
      <input id="hudPropMaxY" class="hud-num" type="number" step="any" value="${maxY.toFixed(4)}" onkeydown="onHudCoordKeyDown(event,'bbox')" title="Max Y (µm)" /><span>)</span>
      <button class="small hud-apply-btn" onclick="applyHudBBox()">${applyLbl}</button>
    </div>
    ${vertsHtml}` : `
    <div style="display:flex;align-items:center;gap:6px;pointer-events:auto;">
      <span>Size: <b>${width.toFixed(4)} × ${height.toFixed(4)} µm</b> · Vertices: <b>${n}</b></span>
      <button class="small hud-apply-btn" style="margin-left:auto;" onclick="toggleHudVertices()">${isEn ? "Coords" : "좌표"} ${hudVertsExpanded ? "▴" : "▾"}</button>
    </div>
    <div>Area: <b>${area.toFixed(4)} µm²</b> · Center: <b>(${cx.toFixed(3)}, ${cy.toFixed(3)})</b></div>
    <div>BBox: (${minX.toFixed(3)}, ${minY.toFixed(3)}) ~ (${maxX.toFixed(3)}, ${maxY.toFixed(3)}) µm</div>
    ${vertsHtml}`;

  const editControlsHtml = layerEditMode ? `
    <div style="margin-top:6px;padding-top:6px;border-top:1px solid #263248;display:flex;flex-direction:column;gap:5px;pointer-events:auto;">
      <div class="row" style="gap:4px;align-items:center;">
        <span class="muted">ΔX</span><input id="hudMoveDx" type="number" step="any" value="0" style="width:52px;padding:1px 4px;font-size:10.5px;" />
        <span class="muted">ΔY</span><input id="hudMoveDy" type="number" step="any" value="0" style="width:52px;padding:1px 4px;font-size:10.5px;" />
        <button class="primary small" style="padding:1px 6px;font-size:10px;" onclick="moveOrDupSelectedShape(false)">이동</button>
        <button class="small" style="padding:1px 6px;font-size:10px;" onclick="moveOrDupSelectedShape(true)">복제</button>
        <button class="danger small" style="padding:1px 6px;font-size:10px;margin-left:auto;" onclick="deleteSelectedShape()" title="선택 도형 삭제 (Delete)">삭제</button>
      </div>
      <div class="row" style="gap:4px;align-items:center;">
        <select id="hudTargetLayer" style="flex:1;padding:1px 4px;font-size:10.5px;">${layerOpts}</select>
        <button class="small" style="padding:1px 6px;font-size:10px;" onclick="moveSelectedShapeToLayer()">레이어 변경</button>
      </div>
    </div>` : `
    <div style="margin-top:5px;padding-top:4px;border-top:1px solid #263248;font-size:10.5px;color:#94a3b8;pointer-events:auto;">
      읽기 전용 — 수정하려면 상단 <button class="small" style="padding:1px 6px;font-size:10px;color:#6ee7b7;border-color:#34d399;" onclick="toggleLayerEditMode(true)">레이어 편집 ON</button>
    </div>`;

  hud.innerHTML = `
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:4px;border-bottom:1px solid #263248;padding-bottom:3px;gap:6px;">
      <b style="color:#38bdf8;">${title} — L${L.layer}:${L.datatype} (${typeName})</b>
      <div style="display:flex;gap:3px;pointer-events:auto;">
        <button class="small" style="padding:1px 5px;font-size:10px;" onclick="openF3PropsModal('shape')" title="${isEn ? "Open full properties dialog (F3)" : "상세 속성 창 열기 (F3)"}">F3</button>
        <button class="small" style="padding:1px 5px;font-size:10px;" onclick="clearSelectedShape()">×</button>
      </div>
    </div>
    <div>DB: <span style="color:#cbd5e1;">${esc(L.displaySourceFile || L.source_file || L.name)}</span> (${esc(L.source_format || L.format || "")})</div>
    ${propsHtml}
    ${editControlsHtml}`;
  hud.classList.remove("hidden");
}

// ==================== CANVAS MOUSE & KEYBOARD EVENTS ====================
let drawRectStart = null, drawRectCur = null;
let drawPolyPts = [];
let measDragStart = null;

function handleMeasurementClick(info) {
  const { wx, wy, snap, shiftKey, altKey } = info;

  // Marker tool [M] or Shift+Click drops a K2 Viewer Bookmark Marker (with optional corner snap)
  if (activeTool === "marker" || shiftKey) {
    const mx = snap ? snap.x : wx;
    const my = snap ? snap.y : wy;
    addMarkerAt(mx, my, "", "bookmark");
    return;
  }

  // Shape Inspector [Q] or Alt+Click in any tool
  if (activeTool === "inspect" || altKey) {
    selectedShape = pickShapeAt(wx, wy);
    renderInspectHud();
    renderCanvas();
    return;
  }

  const pt = snap ? {
    x: snap.x, y: snap.y, edge: snap.edge,
    prev: snap.prev, next: snap.next,
    layer: snap.layer, dt: snap.dt
  } : { x: wx, y: wy };

  if (activeTool === "corner") {
    // 1-Corner: single click shows exact corner coordinate, angle, adjacent edge lengths & layer
    const sp = snap || findNearestVertex(wx, wy, 20);
    if (!sp) { alert("도형의 꼭짓점(코너) 가까이 클릭해주세요."); return; }
    let angStr = "", legStr = "";
    if (sp.prev && sp.next) {
      const a1 = Math.atan2(sp.prev.y - sp.y, sp.prev.x - sp.x);
      const a2 = Math.atan2(sp.next.y - sp.y, sp.next.x - sp.x);
      let deg = Math.abs((a2 - a1) * 180 / Math.PI);
      if (deg > 180) deg = 360 - deg;
      const l1 = Math.hypot(sp.prev.x - sp.x, sp.prev.y - sp.y);
      const l2 = Math.hypot(sp.next.x - sp.x, sp.next.y - sp.y);
      const fLen = v => v < 1.0 ? `${(v * 1000).toFixed(1)}nm` : `${v.toFixed(3)}µm`;
      angStr = ` ∠${deg.toFixed(1)}°`;
      legStr = ` (${fLen(l1)}, ${fLen(l2)})`;
    }
    const layStr = (sp.layer !== undefined) ? ` [L${sp.layer}:${sp.dt ?? 0}]` : "";
    const lbl = `[1-Corner] (${sp.x.toFixed(4)}, ${sp.y.toFixed(4)}) µm${angStr}${legStr}${layStr}`;
    measurements.push({ type: "corner", p: { x: sp.x, y: sp.y }, prev: sp.prev, next: sp.next, label: lbl });
    renderMeasurementsList();
    renderCanvas();
  } else if (activeTool === "ruler" || activeTool === "ruler45" || activeTool === "c2c") {
    if (pendingPts.length === 0) {
      pendingPts.push(pt);
    } else {
      const p1 = pendingPts[0];
      const p2 = (activeTool === "ruler45") ? snap45(p1, pt.x, pt.y) : pt;
      const prefix = activeTool === "c2c" ? "[C2C] " : (activeTool === "ruler45" ? "[45°] " : "");
      measurements.push({ type: "ruler", p1, p2, label: formatDistLabel(p1, p2, prefix) });
      pendingPts = [];
      renderMeasurementsList();
    }
    renderCanvas();
  } else if (activeTool === "oneedge") {
    // 1-Edge: single click shows exact edge length, orientation, endpoints, midpoint & layer
    const sp = snap || findNearestEdge(wx, wy, 20);
    if (!sp || !sp.edge) { alert("도형의 변(Edge) 가까이 클릭해주세요."); return; }
    const [x1, y1, x2, y2] = sp.edge;
    const dx = x2 - x1, dy = y2 - y1;
    const len = Math.hypot(dx, dy);
    const cx = 0.5 * (x1 + x2), cy = 0.5 * (y1 + y2);
    const deg = Math.atan2(dy, dx) * 180 / Math.PI;
    const orient = Math.abs(dy) < 1e-6 ? "H" : (Math.abs(dx) < 1e-6 ? "V" : `${deg.toFixed(1)}°`);
    const lenStr = len < 1.0 ? `${(len * 1000).toFixed(1)} nm` : `${len.toFixed(4)} µm`;
    const layStr = (sp.layer !== undefined) ? ` [L${sp.layer}:${sp.dt ?? 0}]` : "";
    const lbl = `[1-Edge] L=${lenStr} (${orient}) C=(${cx.toFixed(3)}, ${cy.toFixed(3)}) P1=(${x1.toFixed(3)},${y1.toFixed(3)})→P2=(${x2.toFixed(3)},${y2.toFixed(3)})${layStr}`;
    measurements.push({ type: "oneedge", p1: { x: x1, y: y1 }, p2: { x: x2, y: y2 }, label: lbl });
    renderMeasurementsList();
    renderCanvas();
  } else if (activeTool === "edge") {
    if (pendingPts.length === 0) {
      if (!pt.edge) { alert("도형의 변(Edge) 가까이 클릭해주세요."); return; }
      pendingPts.push(pt);
    } else {
      const proj = projectPointToLine(pt.x, pt.y, pendingPts[0].edge);
      measurements.push({ type: "ruler", p1: proj, p2: pt, label: formatDistLabel(proj, pt, "[E2E] ") });
      pendingPts = [];
      renderMeasurementsList();
    }
    renderCanvas();
  } else if (activeTool === "angle") {
    pendingPts.push(pt);
    if (pendingPts.length === 3) {
      const [p1, pv, p2] = pendingPts;
      const a1 = Math.atan2(p1.y - pv.y, p1.x - pv.x);
      const a2 = Math.atan2(p2.y - pv.y, p2.x - pv.x);
      let deg = Math.abs((a2 - a1) * 180 / Math.PI);
      if (deg > 180) deg = 360 - deg;
      measurements.push({ type: "angle", p1, p2: pv, p3: p2, label: `∠ ${deg.toFixed(2)}° (보각 ${(180 - deg).toFixed(2)}°)` });
      pendingPts = [];
      renderMeasurementsList();
    }
    renderCanvas();
  }
}

canvas.addEventListener("contextmenu", e => e.preventDefault());

canvas.addEventListener("dblclick", e => {
  if (activeTool === "drawpoly" && drawPolyPts.length >= 3) {
    e.preventDefault();
    commitDrawnPolygon(drawPolyPts);
    drawPolyPts = [];
    renderCanvas();
  }
});

canvas.addEventListener("wheel", e => {
  e.preventDefault();
  const rect = canvas.getBoundingClientRect();
  zoomBy(e.deltaY < 0 ? 1.22 : 1 / 1.22, e.clientX - rect.left, e.clientY - rect.top);
}, { passive: false });

// ==================== INTERACTIVE MOUSE LAYOUT EDITOR ENGINE ====================
let editDrag = null;        // { mode: 'move'|'vertex'|'edge', idx, startWx, startWy, origShape, nx, ny, moved, liveLabel }
let editHoverHandle = null; // { mode: 'move'|'vertex'|'edge', idx }
let editClipboardShape = null;

function getEditGridUm() {
  const v = parseFloat(document.getElementById("editGridUm")?.value || "0.01");
  return (isFinite(v) && v > 0) ? v : 0;
}

function snapValToGrid(val) {
  const g = getEditGridUm();
  if (g <= 0) return val;
  return Math.round(val / g) * g;
}

function syncEditActiveLayerDropdown() {
  const sel = document.getElementById("editActiveLayer");
  if (!sel) return;
  const prev = sel.value;
  if (!overlayLayers.length) {
    sel.innerHTML = '<option value="">(새 레이어 L1:0 자동생성)</option>';
    return;
  }
  sel.innerHTML = overlayLayers.map((L, i) =>
    `<option value="${i}">L${L.layer}:${L.datatype} — ${esc(L.displaySourceFile || L.source_file || L.name)}</option>`
  ).join("");
  if (prev !== "" && Number(prev) < overlayLayers.length) sel.value = prev;
  else {
    const firstVis = overlayLayers.findIndex(L => L.visible);
    if (firstVis >= 0) sel.value = String(firstVis);
  }
}

function hitTestSelectedEditHandle(sx, sy, wx, wy) {
  if (!selectedShape || !selectedShape.shape) return null;
  const s = selectedShape.shape;
  const n = (s.length - 1) >> 1;
  if (n < 3) return null;

  // 1. Check vertex handles (□) within 10px
  let bestV = -1, bestVD2 = 100;
  for (let i = 0; i < n; i++) {
    const [vx, vy] = worldToScreen(s[1 + i * 2], s[2 + i * 2]);
    const d2 = (vx - sx) * (vx - sx) + (vy - sy) * (vy - sy);
    if (d2 <= bestVD2) { bestVD2 = d2; bestV = i; }
  }
  if (bestV >= 0) return { mode: "vertex", idx: bestV };

  // 2. Check edge midpoint handles (◇) within 10px OR edge segments within 6px
  let bestE = -1, bestED2 = 100;
  for (let i = 0; i < n; i++) {
    const j = (i + 1) % n;
    const [x1, y1] = worldToScreen(s[1 + i * 2], s[2 + i * 2]);
    const [x2, y2] = worldToScreen(s[1 + j * 2], s[2 + j * 2]);
    const mx = 0.5 * (x1 + x2), my = 0.5 * (y1 + y2);
    const md2 = (mx - sx) * (mx - sx) + (my - sy) * (my - sy);
    if (md2 <= bestED2) { bestED2 = md2; bestE = i; }
    // Also check direct edge proximity
    const ex = x2 - x1, ey = y2 - y1;
    const len2 = ex * ex + ey * ey;
    if (len2 > 1e-6) {
      let t = ((sx - x1) * ex + (sy - y1) * ey) / len2;
      if (t >= 0.1 && t <= 0.9) {
        const px = x1 + t * ex, py = y1 + t * ey;
        const d2 = (sx - px) * (sx - px) + (sy - py) * (sy - py);
        if (d2 <= 36 && d2 < bestED2) { bestED2 = d2; bestE = i; }
      }
    }
  }
  if (bestE >= 0) return { mode: "edge", idx: bestE };

  // 3. Check interior of selected shape
  if (pointInPolyFlat(wx, wy, s)) return { mode: "move", idx: -1 };
  return null;
}

function getSelectedShapeCenter(s) {
  let x0 = Infinity, y0 = Infinity, x1 = -Infinity, y1 = -Infinity;
  for (let i = 1; i + 1 < s.length; i += 2) {
    if (s[i] < x0) x0 = s[i]; if (s[i] > x1) x1 = s[i];
    if (s[i + 1] < y0) y0 = s[i + 1]; if (s[i + 1] > y1) y1 = s[i + 1];
  }
  return { cx: 0.5 * (x0 + x1), cy: 0.5 * (y0 + y1), w: x1 - x0, h: y1 - y0 };
}

async function duplicateSelectedShapeQuick() {
  if (!selectedShape || !selectedShape.shape) { alert("복제할 도형을 먼저 클릭해 선택하세요."); return; }
  const L = selectedShape.layer;
  const s = selectedShape.shape;
  const g = getEditGridUm();
  const c = getSelectedShapeCenter(s);
  const off = g > 0 ? Math.max(g * 5, Math.min(c.w * 0.25, 2.0)) : 0.5;
  pushLayerUndo();
  const clone = s.slice();
  for (let i = 1; i + 1 < clone.length; i += 2) {
    clone[i] = snapValToGrid(clone[i] + off);
    clone[i + 1] = snapValToGrid(clone[i + 1] + off);
  }
  L.shapes.push(clone);
  selectedShape = { layer: L, shape: clone };
  await syncLayerToServer(L);
  renderInspectHud(); renderLayerSidebar(); recalcDensity(); renderCanvas();
}

async function pasteClipboardShape() {
  if (!editClipboardShape) return;
  let target = selectedShape ? selectedShape.layer : null;
  const selEl = document.getElementById("editActiveLayer");
  if (!target && selEl && selEl.value !== "") target = overlayLayers[Number(selEl.value)];
  if (!target) target = overlayLayers.find(L => L.visible);
  if (!target) return;

  const clone = editClipboardShape.slice();
  const c = getSelectedShapeCenter(clone);
  const tx = (cam.mouseWx !== undefined) ? snapValToGrid(cam.mouseWx) : (c.cx + 1.0);
  const ty = (cam.mouseWy !== undefined) ? snapValToGrid(cam.mouseWy) : (c.cy + 1.0);
  const dx = tx - c.cx, dy = ty - c.cy;
  for (let i = 1; i + 1 < clone.length; i += 2) { clone[i] += dx; clone[i + 1] += dy; }
  pushLayerUndo();
  target.shapes.push(clone);
  selectedShape = { layer: target, shape: clone };
  await syncLayerToServer(target);
  renderInspectHud(); renderLayerSidebar(); recalcDensity(); renderCanvas();
}

async function rotateSelectedShape90() {
  if (!selectedShape || !selectedShape.shape) { alert("회전할 도형을 먼저 클릭해 선택하세요."); return; }
  const L = selectedShape.layer, s = selectedShape.shape;
  const { cx, cy } = getSelectedShapeCenter(s);
  pushLayerUndo();
  for (let i = 1; i + 1 < s.length; i += 2) {
    const rx = s[i] - cx, ry = s[i + 1] - cy;
    s[i] = snapValToGrid(cx + ry);
    s[i + 1] = snapValToGrid(cy - rx);
  }
  await syncLayerToServer(L);
  renderInspectHud(); renderLayerSidebar(); recalcDensity(); renderCanvas();
}

async function flipSelectedShape(axis) {
  if (!selectedShape || !selectedShape.shape) { alert("반전할 도형을 먼저 클릭해 선택하세요."); return; }
  const L = selectedShape.layer, s = selectedShape.shape;
  const { cx, cy } = getSelectedShapeCenter(s);
  pushLayerUndo();
  for (let i = 1; i + 1 < s.length; i += 2) {
    if (axis === "x") s[i] = snapValToGrid(2 * cx - s[i]);
    if (axis === "y") s[i + 1] = snapValToGrid(2 * cy - s[i + 1]);
  }
  await syncLayerToServer(L);
  renderInspectHud(); renderLayerSidebar(); recalcDensity(); renderCanvas();
}

async function nudgeSelectedShape(dx, dy) {
  if (!selectedShape || !selectedShape.shape) return;
  const L = selectedShape.layer, s = selectedShape.shape;
  pushLayerUndo();
  for (let i = 1; i + 1 < s.length; i += 2) {
    s[i] += dx;
    s[i + 1] += dy;
  }
  await syncLayerToServer(L);
  renderInspectHud(); renderLayerSidebar(); recalcDensity(); renderCanvas();
}

function startEditDrag(mode, idx, wx, wy) {
  const s = selectedShape.shape;
  const n = (s.length - 1) >> 1;
  let nx = 0, ny = 0;
  if (mode === "edge" && idx >= 0 && idx < n) {
    const j = (idx + 1) % n;
    const ex = s[1 + j * 2] - s[1 + idx * 2];
    const ey = s[2 + j * 2] - s[2 + idx * 2];
    const len = Math.hypot(ex, ey);
    if (len > 1e-12) { nx = -ey / len; ny = ex / len; }
  }
  editDrag = {
    mode, idx, startWx: wx, startWy: wy,
    origShape: s.slice(),
    nx, ny,
    moved: false,
    undoSaved: false,
    liveLabel: ""
  };
}

canvas.addEventListener("mousedown", e => {
  const rect = canvas.getBoundingClientRect();
  const sx = e.clientX - rect.left, sy = e.clientY - rect.top;
  const [wx, wy] = screenToWorld(sx, sy);

  // Right-click or Middle-click always pans, or Left-click in Pan mode
  if (e.button === 1 || e.button === 2 || activeTool === "pan") {
    cam.dragging = true;
    cam.lastMx = e.clientX; cam.lastMy = e.clientY;
    cam.panStartX = cam.x; cam.panStartY = cam.y;
    cam.panClickStart = (e.button === 0 && activeTool === "pan") ? { clientX: e.clientX, clientY: e.clientY, wx, wy } : null;
    canvas.style.cursor = "grabbing";
    return;
  }
  if (e.button !== 0) return;

  // Draw Box [B] (with grid snap)
  if (activeTool === "drawrect") {
    const swx = snapValToGrid(wx), swy = snapValToGrid(wy);
    drawRectStart = { sx, sy, wx: swx, wy: swy };
    drawRectCur = { sx, sy, wx: swx, wy: swy };
    return;
  }
  // Draw Polygon [N] (with corner or grid snap)
  if (activeTool === "drawpoly") {
    const px = snapPreview ? snapPreview.x : snapValToGrid(wx);
    const py = snapPreview ? snapPreview.y : snapValToGrid(wy);
    drawPolyPts.push({ x: px, y: py });
    renderCanvas();
    return;
  }

  if (activeTool === "boxzoom") {
    boxZoomStart = { sx, sy, wx, wy };
    boxZoomCur = { sx, sy, wx, wy };
    return;
  }

  // Interactive Mouse Layout Editor in Select [Q] mode — ONLY when Layer Edit Mode is ON!
  if (layerEditMode && activeTool === "inspect" && !e.shiftKey) {
    const hitH = hitTestSelectedEditHandle(sx, sy, wx, wy);
    if (hitH) {
      startEditDrag(hitH.mode, hitH.idx, wx, wy);
      renderCanvas();
      return;
    }
    const picked = pickShapeAt(wx, wy);
    if (picked) {
      selectedShape = picked;
      renderInspectHud();
      startEditDrag("move", -1, wx, wy);
      renderCanvas();
      return;
    }
    // Clicked empty space in Select mode -> allow drag-zoom if dragged, or deselect on click
    selectedShape = null;
    renderInspectHud();
    renderCanvas();
  }

  // Measurement / Marker / Empty-space Select:
  // Short Left-Click = place measurement/marker;
  // Left-Drag (>6px) = Directional Drag Zoom (Top->Bottom: Zoom In, Bottom->Top: Zoom Out) while keeping pendingPts!
  measDragStart = {
    sx, sy, wx, wy,
    snap: snapPreview ? { ...snapPreview } : null,
    shiftKey: e.shiftKey,
    altKey: e.altKey
  };
});

window.addEventListener("mouseup", async e => {
  if (cam.dragging) {
    cam.dragging = false;
    canvas.style.cursor = (activeTool === "pan") ? "grab" : "crosshair";
    if (cam.panClickStart) {
      const movedPx = Math.hypot(e.clientX - cam.panClickStart.clientX, e.clientY - cam.panClickStart.clientY);
      const clickPt = cam.panClickStart;
      cam.panClickStart = null;
      if (movedPx <= 6) {
        cam.x = clickPt.wx;
        cam.y = clickPt.wy;
        const stEl = document.getElementById("statusMove");
        if (stEl) stEl.textContent = `클릭 중앙 이동: (${clickPt.wx.toFixed(3)}, ${clickPt.wy.toFixed(3)}) µm`;
        renderCanvas();
      }
    }
  }
  if (editDrag) {
    const finished = editDrag;
    editDrag = null;
    if (finished.moved && selectedShape && selectedShape.layer) {
      await syncLayerToServer(selectedShape.layer);
      renderInspectHud();
      renderLayerSidebar();
      recalcDensity();
    }
    renderCanvas();
    return;
  }
  if (measDragStart) {
    const clickInfo = measDragStart;
    measDragStart = null;
    handleMeasurementClick(clickInfo);
  }
  if (boxZoomStart && boxZoomCur) {
    const dxPx = Math.abs(boxZoomCur.sx - boxZoomStart.sx);
    const dyPx = Math.abs(boxZoomCur.sy - boxZoomStart.sy);
    if (dyPx > 8 || dxPx > 8) {
      const w = canvas.clientWidth, h = canvas.clientHeight;
      const isZoomOut = (boxZoomCur.sy < boxZoomStart.sy);
      if (isZoomOut) {
        // Bottom -> Top drag: Zoom Out proportionally (1.5x to 8x)
        const ratio = Math.max(dxPx / Math.max(1, w), dyPx / Math.max(1, h));
        const factor = Math.max(1.5, Math.min(8.0, 1.2 + ratio * 6.0));
        cam.x = 0.5 * (boxZoomStart.wx + boxZoomCur.wx);
        cam.y = 0.5 * (boxZoomStart.wy + boxZoomCur.wy);
        cam.scale = Math.max(1e-6, cam.scale / factor);
      } else {
        // Top -> Bottom drag: Zoom In to selected box (or 2x around point if thin vertical drag)
        const bw = Math.abs(boxZoomCur.wx - boxZoomStart.wx);
        const bh = Math.abs(boxZoomCur.wy - boxZoomStart.wy);
        cam.x = 0.5 * (boxZoomStart.wx + boxZoomCur.wx);
        cam.y = 0.5 * (boxZoomStart.wy + boxZoomCur.wy);
        if (dxPx > 10 && dyPx > 10 && bw > 1e-9 && bh > 1e-9) {
          cam.scale = Math.min(1e7, Math.min((w * 0.92) / bw, (h * 0.92) / bh));
        } else {
          cam.scale = Math.min(1e7, cam.scale * 2.0);
        }
      }
    } else if (activeTool === "boxzoom") {
      // Short left-click in Zoom [Z] mode: center viewport on clicked point
      cam.x = boxZoomStart.wx;
      cam.y = boxZoomStart.wy;
      const stEl = document.getElementById("statusMove");
      if (stEl) stEl.textContent = `클릭 중앙 이동: (${boxZoomStart.wx.toFixed(3)}, ${boxZoomStart.wy.toFixed(3)}) µm`;
    }
    boxZoomStart = null; boxZoomCur = null;
    renderCanvas();
  }
  if (drawRectStart && drawRectCur) {
    const x0 = Math.min(drawRectStart.wx, drawRectCur.wx);
    const y0 = Math.min(drawRectStart.wy, drawRectCur.wy);
    const x1 = Math.max(drawRectStart.wx, drawRectCur.wx);
    const y1 = Math.max(drawRectStart.wy, drawRectCur.wy);
    drawRectStart = null; drawRectCur = null;
    if ((x1 - x0) > 1e-4 && (y1 - y0) > 1e-4) {
      commitDrawnPolygon([{ x: x0, y: y0 }, { x: x1, y: y0 }, { x: x1, y: y1 }, { x: x0, y: y1 }]);
    }
    renderCanvas();
  }
});

canvas.addEventListener("mousemove", e => {
  const rect = canvas.getBoundingClientRect();
  const sx = e.clientX - rect.left, sy = e.clientY - rect.top;
  const [wx, wy] = screenToWorld(sx, sy);
  cam.mouseWx = wx; cam.mouseWy = wy;
  cam.lastCanvasX = sx; cam.lastCanvasY = sy;

  if (editDrag && selectedShape && selectedShape.shape) {
    const s = selectedShape.shape;
    const orig = editDrag.origShape;
    const n = (s.length - 1) >> 1;
    let dx = wx - editDrag.startWx;
    let dy = wy - editDrag.startWy;
    if (!editDrag.undoSaved && (Math.hypot(dx, dy) * cam.scale > 2.5)) {
      // Save pre-drag state once for clean Ctrl+Z Undo
      for (let i = 0; i < orig.length; i++) s[i] = orig[i];
      pushLayerUndo();
      editDrag.undoSaved = true;
      editDrag.moved = true;
    }
    if (editDrag.moved) {
      if (editDrag.mode === "move") {
        if (e.shiftKey) {
          if (Math.abs(dx) >= Math.abs(dy)) dy = 0; else dx = 0;
        }
        dx = snapValToGrid(dx);
        dy = snapValToGrid(dy);
        for (let i = 1; i + 1 < s.length; i += 2) {
          s[i] = orig[i] + dx;
          s[i + 1] = orig[i + 1] + dy;
        }
        editDrag.liveLabel = `이동 ΔX=${fmtSigned(dx)}, ΔY=${fmtSigned(dy)} µm`;
      } else if (editDrag.mode === "vertex") {
        const vi = editDrag.idx;
        const nx = snapValToGrid(wx), ny = snapValToGrid(wy);
        s[1 + vi * 2] = nx;
        s[2 + vi * 2] = ny;
        editDrag.liveLabel = `꼭짓점 (${nx.toFixed(3)}, ${ny.toFixed(3)}) µm`;
      } else if (editDrag.mode === "edge") {
        const ei = editDrag.idx;
        const ej = (ei + 1) % n;
        let proj = dx * editDrag.nx + dy * editDrag.ny;
        proj = snapValToGrid(proj);
        const sdx = editDrag.nx * proj, sdy = editDrag.ny * proj;
        s[1 + ei * 2] = orig[1 + ei * 2] + sdx;
        s[2 + ei * 2] = orig[2 + ei * 2] + sdy;
        s[1 + ej * 2] = orig[1 + ej * 2] + sdx;
        s[2 + ej * 2] = orig[2 + ej * 2] + sdy;
        const c = getSelectedShapeCenter(s);
        editDrag.liveLabel = `스트레치 Δ=${fmtSigned(proj)} µm (${c.w.toFixed(3)}×${c.h.toFixed(3)})`;
      }
      renderCanvas();
    }
  } else if (measDragStart && (Math.abs(sx - measDragStart.sx) > 6 || Math.abs(sy - measDragStart.sy) > 6)) {
    // Promote left-drag in measurement mode to directional Drag Zoom (preserving pendingPts!)
    boxZoomStart = { sx: measDragStart.sx, sy: measDragStart.sy, wx: measDragStart.wx, wy: measDragStart.wy };
    boxZoomCur = { sx, sy, wx, wy };
    measDragStart = null;
    snapPreview = null;
    renderCanvas();
  } else if (cam.dragging) {
    cam.x -= (e.clientX - cam.lastMx) / cam.scale;
    cam.y += (e.clientY - cam.lastMy) / cam.scale;
    cam.lastMx = e.clientX; cam.lastMy = e.clientY;
    const stEl = document.getElementById("statusMove");
    if (stEl && cam.panStartX !== undefined) {
      const pdx = cam.x - cam.panStartX;
      const pdy = cam.y - cam.panStartY;
      stEl.textContent = `화면 이동: ΔX=${fmtSigned(pdx)} µm, ΔY=${fmtSigned(pdy)} µm`;
    }
    renderCanvas();
  } else if (drawRectStart) {
    drawRectCur = { sx, sy, wx: snapValToGrid(wx), wy: snapValToGrid(wy) };
    renderCanvas();
  } else if (boxZoomStart) {
    boxZoomCur = { sx, sy, wx, wy };
    renderCanvas();
  } else if (layerEditMode && activeTool === "inspect") {
    const prevH = editHoverHandle;
    editHoverHandle = hitTestSelectedEditHandle(sx, sy, wx, wy);
    if (editHoverHandle) {
      if (editHoverHandle.mode === "move") canvas.style.cursor = "move";
      else if (editHoverHandle.mode === "vertex") canvas.style.cursor = "pointer";
      else if (editHoverHandle.mode === "edge") {
        const s = selectedShape.shape, n = (s.length - 1) >> 1;
        const i = editHoverHandle.idx, j = (i + 1) % n;
        const ex = Math.abs(s[1 + j * 2] - s[1 + i * 2]);
        const ey = Math.abs(s[2 + j * 2] - s[2 + i * 2]);
        canvas.style.cursor = ex > ey ? "ns-resize" : "ew-resize";
      }
    } else {
      canvas.style.cursor = "default";
    }
    const changed = (!!prevH !== !!editHoverHandle) || (prevH && editHoverHandle && (prevH.mode !== editHoverHandle.mode || prevH.idx !== editHoverHandle.idx));
    if (changed || document.getElementById("optCrosshair")?.checked || document.getElementById("optRulers")?.checked) renderCanvas();
  } else if (activeTool === "corner" || activeTool === "c2c" || activeTool === "angle" || activeTool === "marker" || activeTool === "drawpoly") {
    snapPreview = findNearestVertex(wx, wy, 16);
    renderCanvas();
  } else if (activeTool === "oneedge" || activeTool === "edge") {
    snapPreview = findNearestEdge(wx, wy, 16);
    renderCanvas();
  } else if (pendingPts.length > 0 || drawPolyPts.length > 0 || document.getElementById("optCrosshair")?.checked || document.getElementById("optRulers")?.checked) {
    snapPreview = null;
    renderCanvas();
  }

  document.getElementById("statusCursor").textContent =
    `X: ${wx.toFixed(4)} µm (${Math.round(wx * 1000)} nm), Y: ${wy.toFixed(4)} µm (${Math.round(wy * 1000)} nm)`;
});

canvas.addEventListener("mouseleave", () => {
  cam.lastCanvasX = undefined;
  cam.lastCanvasY = undefined;
  if (document.getElementById("optCrosshair")?.checked || document.getElementById("optRulers")?.checked) renderCanvas();
});

// CAD Keyboard Shortcuts (active when viewer is visible and not typing in a text/number input)
window.addEventListener("keydown", e => {
  const el = e.target;
  const tag = (el && el.tagName) ? el.tagName.toUpperCase() : "";
  if (tag === "TEXTAREA" || tag === "SELECT") return;
  if (tag === "INPUT") {
    const itype = (el.type || "text").toLowerCase();
    if (!["checkbox", "range", "radio", "button", "color", "file"].includes(itype)) return;
  }
  if (document.getElementById("viewViewer").classList.contains("hidden")) return;

  const k = e.key.toLowerCase();
  if ((e.ctrlKey || e.metaKey) && k === "z") { undoLayerEdit(); e.preventDefault(); return; }
  if ((e.ctrlKey || e.metaKey) && k === "y") { redoLayerEdit(); e.preventDefault(); return; }
  if (layerEditMode && (e.ctrlKey || e.metaKey) && k === "d" && selectedShape) { duplicateSelectedShapeQuick(); e.preventDefault(); return; }
  if (layerEditMode && (e.ctrlKey || e.metaKey) && k === "c" && selectedShape && selectedShape.shape) {
    editClipboardShape = selectedShape.shape.slice();
    const stEl = document.getElementById("statusMove");
    if (stEl) stEl.textContent = "도형 복사됨 (Ctrl+V로 붙여넣기)";
    e.preventDefault(); return;
  }
  if (layerEditMode && (e.ctrlKey || e.metaKey) && k === "v" && editClipboardShape) { pasteClipboardShape(); e.preventDefault(); return; }
  if (e.key === "Enter" && activeTool === "drawpoly" && drawPolyPts.length >= 3) {
    commitDrawnPolygon(drawPolyPts);
    drawPolyPts = [];
    renderCanvas();
    e.preventDefault();
    return;
  }
  if (e.key === "F3") {
    e.preventDefault();
    openF3PropsModal();
    return;
  }
  if (e.key === "Escape") {
    pendingPts = []; boxZoomStart = null; boxZoomCur = null; snapPreview = null; measDragStart = null; editDrag = null;
    drawRectStart = null; drawRectCur = null; drawPolyPts = [];
    clearSelectedShape();
    setTool("boxzoom");
    return;
  }
  if (layerEditMode && (e.key === "Delete" || e.key === "Backspace") && selectedShape) { deleteSelectedShape(); e.preventDefault(); return; }
  if (k === "z") { setTool("boxzoom"); e.preventDefault(); }
  else if (k === "p") { setTool("pan"); e.preventDefault(); }
  else if (k === "q") { setTool("inspect"); e.preventDefault(); }
  else if (k === "b" && layerEditMode) { setTool("drawrect"); e.preventDefault(); }
  else if (k === "n" && layerEditMode) { setTool("drawpoly"); e.preventDefault(); }
  else if (k === "r") { setTool("ruler"); e.preventDefault(); }
  else if (k === "4") { setTool("ruler45"); e.preventDefault(); }
  else if (k === "c") { setTool("corner"); e.preventDefault(); }
  else if (k === "x") { setTool("c2c"); e.preventDefault(); }
  else if (k === "v") { setTool("oneedge"); e.preventDefault(); }
  else if (k === "e") { setTool("edge"); e.preventDefault(); }
  else if (k === "a") { setTool("angle"); e.preventDefault(); }
  else if (k === "f" || e.key === "Home") { fitView(); e.preventDefault(); }
  else if (k === "k" || e.key === "Delete") { clearMeasurements(); e.preventDefault(); }
  else if (k === "+" || k === "=") { zoomBy(1.3); e.preventDefault(); }
  else if (k === "-") { zoomBy(1 / 1.3); e.preventDefault(); }
  else if (k === "d") {
    const el = document.getElementById("optDensityMap"); el.checked = !el.checked; toggleDensityMap(); e.preventDefault();
  } else if (k === "s") {
    const el = document.getElementById("optStripes"); el.checked = !el.checked; renderCanvas(); e.preventDefault();
  } else if (k === "o") {
    const el = document.getElementById("optOutline"); el.checked = !el.checked; renderCanvas(); e.preventDefault();
  } else if (k === "i") {
    const el = document.getElementById("optFill"); el.checked = !el.checked; renderCanvas(); e.preventDefault();
  } else if (k === "g") {
    const el = document.getElementById("optCrosshair"); if (el) { el.checked = !el.checked; renderCanvas(); } e.preventDefault();
  } else if (k === "m") {
    setTool("marker"); e.preventDefault();
  } else if (e.key === "ArrowLeft" || e.key === "ArrowRight" || e.key === "ArrowUp" || e.key === "ArrowDown") {
    // In Layer Edit ON + Select [Q] mode with a selected shape: arrow keys nudge the shape!
    if (layerEditMode && activeTool === "inspect" && selectedShape && selectedShape.shape) {
      const baseStep = getEditGridUm() || 0.01;
      const step = e.shiftKey ? baseStep * 10 : baseStep;
      const ndx = e.key === "ArrowLeft" ? -step : (e.key === "ArrowRight" ? step : 0);
      const ndy = e.key === "ArrowUp" ? step : (e.key === "ArrowDown" ? -step : 0);
      nudgeSelectedShape(ndx, ndy);
      e.preventDefault();
      return;
    }
    const step = (canvas.clientWidth * 0.12) / cam.scale;
    if (e.key === "ArrowLeft") cam.x -= step;
    else if (e.key === "ArrowRight") cam.x += step;
    else if (e.key === "ArrowUp") cam.y += step;
    else if (e.key === "ArrowDown") cam.y -= step;
    renderCanvas();
    e.preventDefault();
  }
});

// ==================== OVERLAY FILE UPLOAD & SAVE AS OASIS ====================
async function uploadOverlayFiles(fileList) {
  const dir = document.getElementById("outputDir").value.trim() || ".";
  for (const f of fileList) {
    const resp = await fetch(`/api/overlay-upload?name=${encodeURIComponent(f.name)}&dir=${encodeURIComponent(dir)}`, {
      method: "POST", body: f
    });
    const data = await resp.json();
    if (!resp.ok) { alert(`${f.name} 로드 오류: ${data.error}`); continue; }
    if (data.hierarchy) registerCellHierarchy(data.hierarchy);
    appendOverlayLayers(data.layers, true);
  }
}

async function addOverlayByPath() {
  const p = document.getElementById("overlayLocalPath").value.trim();
  if (!p) { alert("파일 경로를 입력하세요."); return; }
  const resp = await fetch("/api/overlay-path", { method: "POST", body: p });
  const data = await resp.json();
  if (!resp.ok) { alert("경로 로드 오류: " + data.error); return; }
  if (data.hierarchy) registerCellHierarchy(data.hierarchy);
  appendOverlayLayers(data.layers, true);
}

function openExportOasModal() {
  if (!overlayLayers.length) { alert("저장할 레이어가 뷰어에 열려있지 않습니다."); return; }
  document.getElementById("oasModal").classList.remove("hidden");
}
function closeOasModal() { document.getElementById("oasModal").classList.add("hidden"); }

function onExportFmtChange() {
  const fmt = document.getElementById("oasExportFormat")?.value || "oas";
  const fnEl = document.getElementById("oasFileName");
  if (!fnEl) return;
  const v = fnEl.value.trim() || "merged_layout.oas";
  fnEl.value = v.replace(/\.(oas|gds)$/i, "") + (fmt === "gds" ? ".gds" : ".oas");
}

async function executeExportOas() {
  const scope = document.getElementById("oasScope").value;
  const fmt = document.getElementById("oasExportFormat")?.value || "oas";
  const isGds = (fmt === "gds");
  const target = overlayLayers.filter(L => scope === "all" || L.visible);
  if (!target.length) { alert("선택된 레이어가 없습니다."); return; }

  const ids = target.map(L => L.id).join(",");
  const shifts = target
    .filter(L => Math.abs(L.shiftX || 0) > 1e-9 || Math.abs(L.shiftY || 0) > 1e-9 || Math.abs((L.scaleFactor || 1.0) - 1.0) > 1e-9)
    .map(L => isGds
      ? `${L.id}:${L.shiftX || 0},${L.shiftY || 0},${L.scaleFactor || 1.0}`
      : `${L.id}:${L.shiftX || 0}:${L.shiftY || 0}:${L.scaleFactor || 1.0}`)
    .join(isGds ? ";" : ",");
  let fname = document.getElementById("oasFileName").value.trim() || (isGds ? "merged_layout.gds" : "merged_layout.oas");
  const ext = isGds ? ".gds" : ".oas";
  if (!fname.toLowerCase().endsWith(ext)) fname += ext;
  const cell = document.getElementById("oasCellName").value.trim() || "TOP";
  const exportScale = parseFloat(document.getElementById("oasExportScale").value || "1") || 1;
  const savePath = document.getElementById("oasSavePath").value.trim();

  const ep = isGds ? "/api/export-gds" : "/api/export-oas";
  const scaleParam = isGds ? "scale" : "export_scale";
  const url = `${ep}?ids=${encodeURIComponent(ids)}&shifts=${encodeURIComponent(shifts)}&${scaleParam}=${encodeURIComponent(exportScale)}&name=${encodeURIComponent(fname)}&cell=${encodeURIComponent(cell)}&save_path=${encodeURIComponent(savePath)}`;
  const resp = await fetch(url, { method: "POST" });
  if (!resp.ok) {
    const err = await resp.json().catch(() => ({ error: "Export failed" }));
    alert((isGds ? "GDSII" : "OASIS") + " 저장 오류: " + err.error);
    return;
  }

  if (savePath) {
    const res = await resp.json();
    alert(`${isGds ? "GDSII" : "OASIS"} 저장 완료!\n경로: ${res.path}\n도형 수: ${res.polygons.toLocaleString()}\n파일 크기: ${res.bytes.toLocaleString()} bytes`);
  } else {
    const blob = await resp.blob();
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = fname;
    a.click();
  }
  closeOasModal();
}

// ==================== NAVIGATION MINIMAP & DRAGGABLE TILE PANELS ====================
let navMapState = null;
let navDragging = false;

function renderNavMinimap() {
  const nc = document.getElementById("navCanvas");
  if (!nc || !nc.clientWidth || !nc.clientHeight) return;
  const dpr = window.devicePixelRatio || 1;
  const w = nc.clientWidth, h = nc.clientHeight;
  if (nc.width !== Math.round(w * dpr) || nc.height !== Math.round(h * dpr)) {
    nc.width = Math.round(w * dpr);
    nc.height = Math.round(h * dpr);
  }
  const nctx = nc.getContext("2d");
  nctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  nctx.fillStyle = "#050811";
  nctx.fillRect(0, 0, w, h);

  const bb = getCombinedBBox();
  if (!bb) {
    navMapState = null;
    nctx.fillStyle = "#64748b";
    nctx.font = "11px sans-serif";
    nctx.textAlign = "center";
    nctx.fillText(currentLang === "en" ? "No layout loaded" : "레이어 없음", w * 0.5, h * 0.5 + 4);
    nctx.textAlign = "left";
    return;
  }

  const bw = Math.max(1e-6, bb.maxX - bb.minX);
  const bh = Math.max(1e-6, bb.maxY - bb.minY);
  const cx = (bb.minX + bb.maxX) * 0.5;
  const cy = (bb.minY + bb.maxY) * 0.5;
  const scale = Math.min((w * 0.86) / bw, (h * 0.86) / bh);
  navMapState = { cx, cy, scale, w, h, bb };

  const toNav = (wx, wy) => [(wx - cx) * scale + w * 0.5, h * 0.5 - (wy - cy) * scale];

  // Chip BBox outline
  const [bx0, by1] = toNav(bb.minX, bb.minY);
  const [bx1, by0] = toNav(bb.maxX, bb.maxY);
  nctx.strokeStyle = "rgba(148,163,184,0.35)";
  nctx.lineWidth = 1;
  nctx.strokeRect(bx0, by0, bx1 - bx0, by1 - by0);

  // Origin crosshair if inside/near bbox
  const [ox, oy] = toNav(0, 0);
  if (ox >= 0 && ox <= w && oy >= 0 && oy <= h) {
    nctx.strokeStyle = "rgba(148,163,184,0.28)";
    nctx.beginPath();
    nctx.moveTo(ox, 0); nctx.lineTo(ox, h);
    nctx.moveTo(0, oy); nctx.lineTo(w, oy);
    nctx.stroke();
  }

  // Fast overview of visible layers
  for (const L of overlayLayers) {
    if (!L.visible) continue;
    nctx.fillStyle = L.color;
    nctx.globalAlpha = 0.55;
    const shapes = L.shapes;
    const step = shapes.length > 2500 ? Math.ceil(shapes.length / 2500) : 1;
    for (let idx = 0; idx < shapes.length; idx += step) {
      const s = shapes[idx];
      if (s.length < 7) continue;
      nctx.beginPath();
      const [sx0, sy0] = toNav(s[1], s[2]);
      nctx.moveTo(sx0, sy0);
      for (let i = 3; i + 1 < s.length; i += 2) {
        const [sx, sy] = toNav(s[i], s[i + 1]);
        nctx.lineTo(sx, sy);
      }
      nctx.closePath();
      nctx.fill();
    }
  }
  nctx.globalAlpha = 1.0;

  // Draw current main viewport rectangle
  const [vMinX, vMaxY] = screenToWorld(0, 0);
  const [vMaxX, vMinY] = screenToWorld(canvas.clientWidth, canvas.clientHeight);
  const [rx0, ry0] = toNav(vMinX, vMaxY);
  const [rx1, ry1] = toNav(vMaxX, vMinY);
  const rw = Math.max(4, rx1 - rx0);
  const rh = Math.max(4, ry1 - ry0);
  nctx.fillStyle = "rgba(250, 204, 21, 0.14)";
  nctx.fillRect(rx0, ry0, rw, rh);
  nctx.strokeStyle = "#facc15";
  nctx.lineWidth = 1.6;
  nctx.strokeRect(rx0, ry0, rw, rh);

  // Center dot
  const [ccx, ccy] = toNav(cam.x, cam.y);
  nctx.fillStyle = "#38bdf8";
  nctx.beginPath(); nctx.arc(ccx, ccy, 2.5, 0, Math.PI * 2); nctx.fill();

  // Go-To coordinate '+' mark on minimap
  if (navGotoPin) {
    const [px, py] = toNav(navGotoPin.x, navGotoPin.y);
    nctx.strokeStyle = "#f43f5e";
    nctx.lineWidth = 1.8;
    nctx.beginPath();
    nctx.moveTo(px - 5, py); nctx.lineTo(px + 5, py);
    nctx.moveTo(px, py - 5); nctx.lineTo(px, py + 5);
    nctx.stroke();
  }
}

let navGotoPin = null;

function navPanToPointer(e) {
  if (!navMapState) return;
  const nc = document.getElementById("navCanvas");
  const rect = nc.getBoundingClientRect();
  const mx = e.clientX - rect.left;
  const my = e.clientY - rect.top;
  const wx = (mx - navMapState.w * 0.5) / navMapState.scale + navMapState.cx;
  const wy = (navMapState.h * 0.5 - my) / navMapState.scale + navMapState.cy;
  cam.x = wx;
  cam.y = wy;
  const gx = document.getElementById("navGotoX");
  const gy = document.getElementById("navGotoY");
  if (gx) gx.value = wx.toFixed(2);
  if (gy) gy.value = wy.toFixed(2);
  renderCanvas();
}

(function bindNavCanvasEvents() {
  const nc = document.getElementById("navCanvas");
  if (!nc) return;
  nc.addEventListener("mousedown", e => {
    if (e.button !== 0) return;
    e.stopPropagation();
    navDragging = true;
    navPanToPointer(e);
  });
  window.addEventListener("mousemove", e => {
    if (!navDragging) return;
    navPanToPointer(e);
  });
  window.addEventListener("mouseup", () => { navDragging = false; });
})();

function navGotoCoord() {
  const rawX = (document.getElementById("navGotoX").value || "").trim();
  const rawY = (document.getElementById("navGotoY").value || "").trim();
  const x = rawX === "" ? 0 : parseFloat(rawX);
  const y = rawY === "" ? 0 : parseFloat(rawY);
  if (!isFinite(x) || !isFinite(y)) return;
  cam.x = x;
  cam.y = y;
  navGotoPin = { x, y };
  const stEl = document.getElementById("statusMove");
  if (stEl) stEl.textContent = `좌표 이동: (${x.toFixed(3)}, ${y.toFixed(3)}) µm`;
  renderCanvas();
}

function navJumpOrigin() {
  cam.x = 0;
  cam.y = 0;
  navGotoPin = { x: 0, y: 0 };
  const gx = document.getElementById("navGotoX");
  const gy = document.getElementById("navGotoY");
  if (gx) gx.value = "0";
  if (gy) gy.value = "0";
  renderCanvas();
}

// Panel Tile-Grid Layout & Cross-Dock (Right <-> Bottom) Drag-and-Drop
const DEFAULT_PANEL_ORDER = ["nav", "layers", "density", "measurements"];

function getAllDraggablePanelsMap() {
  const map = {};
  document.querySelectorAll(".draggable-panel").forEach(el => {
    map[el.getAttribute("data-panel-id")] = el;
  });
  return map;
}

function syncDockStates(skipSave) {
  const grid = document.getElementById("viewerGrid");
  const rightDock = document.getElementById("viewerPanels");
  const bottomDock = document.getElementById("dockBottom");
  const sel = document.getElementById("panelLayoutMode");
  if (!grid || !rightDock || !bottomDock) return;

  const rightPanels = Array.from(rightDock.querySelectorAll(".draggable-panel"));
  const bottomPanels = Array.from(bottomDock.querySelectorAll(".draggable-panel"));

  rightDock.classList.toggle("dock-empty", rightPanels.length === 0);
  bottomDock.classList.toggle("dock-empty", bottomPanels.length === 0);
  grid.classList.toggle("right-empty", rightPanels.length === 0);

  if (sel) {
    const rightIds = rightPanels.map(el => el.getAttribute("data-panel-id"));
    const isPinnedRightBottomGrid =
      bottomPanels.length > 0 &&
      rightIds.length === 2 &&
      rightIds.includes("nav") &&
      rightIds.includes("layers");
    if ((rightPanels.length === 0 && bottomPanels.length > 0) || isPinnedRightBottomGrid) {
      sel.value = "bottom-grid";
    } else if (bottomPanels.length > 0 && rightPanels.length > 0) {
      sel.value = "custom";
    } else {
      sel.value = rightDock.classList.contains("grid-tiles") ? "right-2" : "right-1";
    }
  }

  if (!skipSave) {
    const state = {
      layout: sel ? sel.value : "right-1",
      right: rightPanels.map(el => el.getAttribute("data-panel-id")),
      bottom: bottomPanels.map(el => el.getAttribute("data-panel-id"))
    };
    try { localStorage.setItem("gds2mebes_dock_state", JSON.stringify(state)); } catch (_) {}
  }
  setTimeout(() => renderCanvas(), 30);
}

function setPanelLayout(mode, silent) {
  const grid = document.getElementById("viewerGrid");
  const rightDock = document.getElementById("viewerPanels");
  const bottomDock = document.getElementById("dockBottom");
  if (!grid || !rightDock || !bottomDock) return;

  if (mode === "custom") {
    syncDockStates(silent);
    return;
  }

  const valid = ["right-1", "right-2", "bottom-grid"].includes(mode) ? mode : "right-1";
  // Collect all panels in current visual order (right first, then bottom)
  const allPanels = [
    ...Array.from(rightDock.querySelectorAll(".draggable-panel")),
    ...Array.from(bottomDock.querySelectorAll(".draggable-panel"))
  ];

  grid.classList.remove("layout-right-1", "layout-right-2", "layout-bottom-grid");
  grid.classList.add("layout-" + valid);

  if (valid === "bottom-grid") {
    rightDock.classList.remove("grid-tiles");
    const map = getAllDraggablePanelsMap();
    // Keep Navigation & Layer Info docked on the right; move remaining panels to bottom tile grid
    ["nav", "layers"].forEach(pid => {
      if (map[pid]) rightDock.appendChild(map[pid]);
    });
    allPanels.forEach(p => {
      const pid = p.getAttribute("data-panel-id");
      if (pid !== "nav" && pid !== "layers") bottomDock.appendChild(p);
    });
  } else {
    rightDock.classList.toggle("grid-tiles", valid === "right-2");
    allPanels.forEach(p => rightDock.appendChild(p));
  }
  syncDockStates(silent);
}

function resetPanelLayout() {
  const rightDock = document.getElementById("viewerPanels");
  const map = getAllDraggablePanelsMap();
  DEFAULT_PANEL_ORDER.forEach(pid => {
    if (map[pid] && rightDock) rightDock.appendChild(map[pid]);
  });
  setPanelLayout("right-1");
}

function initPanelDragDrop() {
  const rightDock = document.getElementById("viewerPanels");
  const bottomDock = document.getElementById("dockBottom");
  const grid = document.getElementById("viewerGrid");
  if (!rightDock || !bottomDock || !grid) return;

  // Restore saved cross-dock state
  try {
    const saved = JSON.parse(localStorage.getItem("gds2mebes_dock_state") || "null");
    if (saved && (Array.isArray(saved.right) || Array.isArray(saved.bottom))) {
      const map = getAllDraggablePanelsMap();
      const placed = new Set();
      (saved.right || []).forEach(pid => {
        if (map[pid]) { rightDock.appendChild(map[pid]); placed.add(pid); }
      });
      (saved.bottom || []).forEach(pid => {
        if (map[pid]) { bottomDock.appendChild(map[pid]); placed.add(pid); }
      });
      // Ensure any new panels not in saved state are placed in rightDock
      DEFAULT_PANEL_ORDER.forEach(pid => {
        if (!placed.has(pid) && map[pid]) rightDock.appendChild(map[pid]);
      });
      grid.classList.remove("layout-right-1", "layout-right-2", "layout-bottom-grid");
      if (saved.layout === "right-2") {
        grid.classList.add("layout-right-2");
        rightDock.classList.add("grid-tiles");
      } else if (saved.layout === "bottom-grid") {
        grid.classList.add("layout-bottom-grid");
        rightDock.classList.remove("grid-tiles");
      } else {
        grid.classList.add("layout-right-1");
        rightDock.classList.remove("grid-tiles");
      }
      syncDockStates(true);
    } else {
      syncDockStates(true);
    }
  } catch (_) {
    syncDockStates(true);
  }

  let draggedEl = null;
  const docks = [rightDock, bottomDock];

  function clearDragVisuals() {
    document.body.classList.remove("panel-dragging");
    document.querySelectorAll(".draggable-panel").forEach(p => {
      p.classList.remove("dragging", "drag-over");
    });
    docks.forEach(d => d.classList.remove("dock-hover"));
  }

  // Bind drag events on every panel
  document.querySelectorAll(".draggable-panel").forEach(panel => {
    panel.addEventListener("dragstart", e => {
      const tag = (e.target && e.target.tagName) ? e.target.tagName.toUpperCase() : "";
      if (["INPUT", "SELECT", "BUTTON", "TEXTAREA", "CANVAS"].includes(tag)) {
        e.preventDefault();
        return;
      }
      draggedEl = panel;
      panel.classList.add("dragging");
      document.body.classList.add("panel-dragging");
      e.dataTransfer.effectAllowed = "move";
      e.dataTransfer.setData("text/plain", panel.getAttribute("data-panel-id") || "");
    });

    panel.addEventListener("dragover", e => {
      if (!draggedEl || draggedEl === panel) return;
      e.preventDefault();
      e.stopPropagation();
      e.dataTransfer.dropEffect = "move";
      panel.classList.add("drag-over");
    });

    panel.addEventListener("dragleave", () => {
      panel.classList.remove("drag-over");
    });

    panel.addEventListener("drop", e => {
      if (!draggedEl || draggedEl === panel) return;
      e.preventDefault();
      e.stopPropagation();
      panel.classList.remove("drag-over");
      const targetDock = panel.parentElement;
      if (!targetDock) return;
      if (draggedEl.parentElement === targetDock) {
        const items = Array.from(targetDock.querySelectorAll(".draggable-panel"));
        const fromIdx = items.indexOf(draggedEl);
        const toIdx = items.indexOf(panel);
        if (fromIdx < toIdx) targetDock.insertBefore(draggedEl, panel.nextSibling);
        else targetDock.insertBefore(draggedEl, panel);
      } else {
        targetDock.insertBefore(draggedEl, panel);
      }
      clearDragVisuals();
      draggedEl = null;
      syncDockStates(false);
    });

    panel.addEventListener("dragend", () => {
      clearDragVisuals();
      draggedEl = null;
    });
  });

  // Bind drop events on both Right Dock and Bottom Dock containers
  docks.forEach(dock => {
    dock.addEventListener("dragover", e => {
      if (!draggedEl) return;
      e.preventDefault();
      e.dataTransfer.dropEffect = "move";
      dock.classList.add("dock-hover");
    });
    dock.addEventListener("dragleave", e => {
      if (e.target === dock) dock.classList.remove("dock-hover");
    });
    dock.addEventListener("drop", e => {
      if (!draggedEl) return;
      e.preventDefault();
      dock.classList.remove("dock-hover");
      dock.appendChild(draggedEl);
      clearDragVisuals();
      draggedEl = null;
      syncDockStates(false);
    });
  });
}

// ==================== K2 VIEWER: XOR, MARKERS & PNG ====================
let xorOverlay = null;
let viewerMarkers = [];
let activeMarkerIdx = -1;

let hostCpuInfo = null;
let activeXorJobId = null;
let activeBoolJobId = null;

async function loadHostCpuInfo() {
  if (!hostCpuInfo) {
    try {
      const resp = await fetch("/api/system-info");
      if (resp.ok) hostCpuInfo = await resp.json();
    } catch (_) {}
  }
  const info = hostCpuInfo || { logical_cores: 1, available_cores: 1, recommended_cores: 1, platform: "unknown" };
  const avail = Math.max(1, Number(info.available_cores) || 1);
  const rec = Math.max(1, Math.min(avail, Number(info.recommended_cores) || 1));
  const logical = Math.max(avail, Number(info.logical_cores) || avail);
  const plat = String(info.platform || "").toUpperCase();

  const buildOpts = () => {
    const opts = [`<option value="0">자동 (권장: ${rec} / ${avail} 코어)</option>`];
    const counts = new Set();
    if (avail <= 32) {
      for (let c = 1; c <= avail; c++) counts.add(c);
    } else {
      for (const c of [1, 2, 4, 6, 8, 12, 16, 20, 24, 28, 32]) {
        if (c <= avail) counts.add(c);
      }
      for (let c = 40; c <= avail; c += 8) counts.add(c);
      counts.add(rec);
      counts.add(avail);
    }
    const sorted = Array.from(counts).sort((a, b) => a - b);
    for (const c of sorted) {
      const tag = (c === avail) ? " (최대)" : (c === rec ? " (권장)" : (c === 1 ? " (단일 스레드)" : ""));
      opts.push(`<option value="${c}">${c} 코어${tag}</option>`);
    }
    return opts.join("");
  };

  const optHtml = buildOpts();
  const badgeText = `${plat ? plat + " · " : ""}가용 ${avail}코어${logical > avail ? " (전체 " + logical + ")" : ""}`;
  for (const [selId, badgeId] of [["xorCpuThreads", "xorCpuInfoBadge"], ["leBoolCpuThreads", "leBoolCpuBadge"]]) {
    const sel = document.getElementById(selId);
    if (sel) {
      const prev = sel.value;
      sel.innerHTML = optHtml;
      if (prev && Array.from(sel.options).some(o => o.value === prev)) sel.value = prev;
    }
    const badge = document.getElementById(badgeId);
    if (badge) badge.textContent = badgeText;
  }
}

function formatJobSec(ms) {
  const s = Math.max(0, Number(ms || 0) / 1000);
  if (s < 60) return `${s.toFixed(2)}s`;
  const m = Math.floor(s / 60);
  return `${m}m ${(s - m * 60).toFixed(1)}s`;
}

async function pollAsyncBoolJob(jobId, ui) {
  const stageLabels = {
    init: "초기화 중...",
    collect: "도형 엣지 수집 중...",
    partition: "Y-스트립 공간 분할 중...",
    compute: "멀티코어 스캔라인 연산 중...",
    merge: "결과 병합 및 면적 집계 중...",
    done: "연산 완료",
    cancelled: "연산 중단됨",
    error: "연산 오류"
  };

  let logOffset = 0;
  if (ui.box) ui.box.classList.remove("hidden");
  if (ui.logPre) ui.logPre.textContent = "";
  if (ui.bar) ui.bar.style.width = "0%";
  if (ui.pct) ui.pct.textContent = "0%";
  if (ui.stage) ui.stage.textContent = "작업 시작 중...";
  if (ui.time) ui.time.textContent = "0.00s";
  if (ui.cancelBtn) { ui.cancelBtn.disabled = false; ui.cancelBtn.classList.remove("hidden"); }

  while (true) {
    let st;
    try {
      const resp = await fetch(`/api/jobs/status?id=${encodeURIComponent(jobId)}&log_from=${logOffset}`);
      st = await resp.json();
      if (!resp.ok) throw new Error(st.error || `HTTP ${resp.status}`);
    } catch (err) {
      if (ui.stage) ui.stage.textContent = "상태 조회 오류: " + err.message;
      if (ui.cancelBtn) ui.cancelBtn.classList.add("hidden");
      return { state: "error", error: err.message };
    }

    if (Array.isArray(st.logs) && st.logs.length > 0 && ui.logPre) {
      ui.logPre.textContent += (ui.logPre.textContent ? "\n" : "") + st.logs.join("\n");
      ui.logPre.scrollTop = ui.logPre.scrollHeight;
    }
    logOffset = Number(st.log_total || logOffset);

    const pct = Math.max(0, Math.min(100, Number(st.percent || 0)));
    if (ui.bar) ui.bar.style.width = `${pct.toFixed(1)}%`;
    if (ui.pct) ui.pct.textContent = `${pct.toFixed(1)}%`;

    const elapsedMs = Number(st.elapsed_ms || 0);
    let timeStr = formatJobSec(elapsedMs);
    if (st.state === "running" && pct > 10 && pct < 98) {
      const etaMs = elapsedMs * ((100 - pct) / pct);
      timeStr += ` · ETA ~${formatJobSec(etaMs)}`;
    }
    if (ui.time) ui.time.textContent = timeStr;

    const stripTxt = (st.total_strips > 0) ? ` (${st.done_strips}/${st.total_strips} 스트립 · ${st.threads_used || 1}T)` : ` (${st.threads_used || 1}T)`;
    if (ui.stage) ui.stage.textContent = (stageLabels[st.stage] || st.stage || "실행 중...") + stripTxt;

    if (st.state === "done" || st.state === "cancelled" || st.state === "error") {
      if (ui.cancelBtn) ui.cancelBtn.classList.add("hidden");
      return st;
    }
    await new Promise(r => setTimeout(r, 250));
  }
}

async function cancelActiveXorJob() {
  if (!activeXorJobId) return;
  const btn = document.getElementById("xorCancelBtn");
  if (btn) btn.disabled = true;
  try { await fetch(`/api/jobs/cancel?id=${encodeURIComponent(activeXorJobId)}`, { method: "POST" }); } catch (_) {}
}

async function cancelActiveBoolJob() {
  if (!activeBoolJobId) return;
  const btn = document.getElementById("leBoolCancelBtn");
  if (btn) btn.disabled = true;
  try { await fetch(`/api/jobs/cancel?id=${encodeURIComponent(activeBoolJobId)}`, { method: "POST" }); } catch (_) {}
}

function openXorModal() {
  if (overlayLayers.length < 2) {
    alert((typeof currentLang !== "undefined" && currentLang === "en")
      ? "Please open at least 2 layers (e.g., GDS + MEBES) to run XOR comparison."
      : "XOR 비교를 위해 최소 2개 이상의 레이어(예: GDS + MEBES)를 먼저 열어주세요.");
    return;
  }
  const selA = document.getElementById("xorLayerA");
  const selB = document.getElementById("xorLayerB");
  if (!selA || !selB) return;
  const opts = overlayLayers.map((L, i) => {
    const label = `[#${i + 1}] ${L.source_file || L.name} — L${L.layer}:${L.datatype} (${L.format || ""})`;
    return `<option value="${i}">${esc(label)}</option>`;
  }).join("");
  selA.innerHTML = opts;
  selB.innerHTML = opts;
  selA.value = "0";
  selB.value = String(Math.min(1, overlayLayers.length - 1));
  const box = document.getElementById("xorSummaryBox");
  if (box) box.classList.add("hidden");
  loadHostCpuInfo();
  document.getElementById("xorModal")?.classList.remove("hidden");
}

function closeXorModal() {
  document.getElementById("xorModal")?.classList.add("hidden");
}

let lastXorLayerIds = [];

function clearXorOverlay() {
  xorOverlay = null;
  lastXorLayerIds = [];
  overlayLayers = overlayLayers.filter(L => (L.source_format || "").toLowerCase() !== "xor");
  viewerMarkers = viewerMarkers.filter(m => m.type !== "xor");
  if (activeMarkerIdx >= viewerMarkers.length) activeMarkerIdx = viewerMarkers.length - 1;
  renderLayerSidebar();
  recalcDensity();
  renderMarkerList();
  renderCanvas();
  document.getElementById("xorSummaryBox")?.classList.add("hidden");
  document.getElementById("xorExportRow")?.classList.add("hidden");
}

async function runLayerXor() {
  if (activeXorJobId) return;
  const idxA = parseInt(document.getElementById("xorLayerA")?.value || "0", 10);
  const idxB = parseInt(document.getElementById("xorLayerB")?.value || "1", 10);
  const LA = overlayLayers[idxA], LB = overlayLayers[idxB];
  if (!LA || !LB) return;

  const outLayer = parseInt(document.getElementById("xorOutLayer")?.value || "999", 10);
  const outDt = parseInt(document.getElementById("xorOutDt")?.value || "0", 10);
  const split = document.getElementById("xorSplitMode")?.value || "0";
  const threads = document.getElementById("xorCpuThreads")?.value || "0";

  const qs = new URLSearchParams({
    a: String(LA.id),
    b: String(LB.id),
    layer: String(isFinite(outLayer) ? outLayer : 999),
    dt: String(isFinite(outDt) ? outDt : 0),
    split,
    threads,
    dx_a: String(LA.shiftX || 0),
    dy_a: String(LA.shiftY || 0),
    sc_a: String(LA.scaleFactor || 1),
    dx_b: String(LB.shiftX || 0),
    dy_b: String(LB.shiftY || 0),
    sc_b: String(LB.scaleFactor || 1)
  });

  const runBtn = document.getElementById("xorRunBtn");
  if (runBtn) runBtn.disabled = true;
  document.getElementById("xorSummaryBox")?.classList.add("hidden");

  try {
    const startResp = await fetch("/api/xor-layers/start?" + qs.toString(), { method: "POST" });
    const startData = await startResp.json();
    if (!startResp.ok || !startData.job_id) {
      alert("도형 XOR 연산 시작 오류: " + (startData.error || startResp.status));
      return;
    }

    activeXorJobId = startData.job_id;
    const finalSt = await pollAsyncBoolJob(activeXorJobId, {
      box: document.getElementById("xorProgressBox"),
      stage: document.getElementById("xorProgStage"),
      time: document.getElementById("xorProgTime"),
      pct: document.getElementById("xorProgPct"),
      bar: document.getElementById("xorProgBar"),
      logPre: document.getElementById("xorLogPre"),
      cancelBtn: document.getElementById("xorCancelBtn")
    });

    if (finalSt.state === "cancelled") return;
    if (finalSt.state !== "done" || !finalSt.result) {
      alert("도형 XOR 연산 오류: " + (finalSt.error || "알 수 없는 오류"));
      return;
    }

    const data = finalSt.result;
    // Remove previous XOR layers & XOR markers before adding new result
    overlayLayers = overlayLayers.filter(L => (L.source_format || "").toLowerCase() !== "xor");
    viewerMarkers = viewerMarkers.filter(m => m.type !== "xor");
    lastXorLayerIds = data.created_ids || [];

    const newLayers = (data.overlay && data.overlay.layers) ? data.overlay.layers : [];
    if (newLayers.length) {
      appendOverlayLayers(newLayers, false);
      // Color XOR layers distinctly (Red / Magenta)
      const xorColors = ["#f43f5e", "#d946ef"];
      let ci = 0;
      for (const L of overlayLayers) {
        if ((L.source_format || "").toLowerCase() === "xor") {
          L.color = xorColors[ci % xorColors.length];
          L.opacity = 0.65;
          ci++;
        }
      }
      renderLayerSidebar();
    }

    const marks = data.markers || [];
    for (const m of marks) {
      viewerMarkers.push({ x: m.x, y: m.y, bbox: m.bbox || null, label: `XOR ${m.kind}`, type: "xor" });
    }
    if (marks.length > 0) activeMarkerIdx = viewerMarkers.length - marks.length;
    renderMarkerList();

    const totalDiff = data.total_diff_count || 0;
    const totalArea = Number(data.total_diff_area_um2 || 0);
    const secStr = formatJobSec(data.elapsed_ms || finalSt.elapsed_ms || 0);
    const thrStr = `${data.threads_used || finalSt.threads_used || 1}T`;
    const box = document.getElementById("xorSummaryBox");
    if (box) {
      box.innerHTML = totalDiff === 0
        ? `<span class="badge ok">✓ 100% 일치 (차이 도형 0개)</span><span>두 레이어의 도형이 기하학적으로 완전히 동일합니다. (${secStr} · ${thrStr})</span>`
        : `<span class="badge warn">차이 도형: ${totalDiff.toLocaleString()}개</span>
           <span>총 차이 면적: <b>${totalArea.toFixed(4)} µm²</b></span>
           <span>A-only: <b>${data.a_only_count}개</b> (${Number(data.a_only_area_um2).toFixed(3)} µm²)</span>
           <span>B-only: <b>${data.b_only_count}개</b> (${Number(data.b_only_area_um2).toFixed(3)} µm²)</span>
           <span class="muted">(${secStr} · ${thrStr})</span>`;
      box.classList.remove("hidden");
    }
    const expRow = document.getElementById("xorExportRow");
    if (expRow) expRow.classList.toggle("hidden", lastXorLayerIds.length === 0);
    renderCanvas();
  } finally {
    activeXorJobId = null;
    if (runBtn) runBtn.disabled = false;
  }
}

async function exportXorResult(fmt) {
  if (!lastXorLayerIds.length) {
    alert("저장할 XOR 결과 레이어가 없습니다. (차이 도형이 0개이거나 XOR 미실행)");
    return;
  }
  const isGds = (fmt === "gds");
  const outName = isGds ? "xor_result.gds" : "xor_result.oas";
  const endpoint = isGds ? "/api/export-gds" : "/api/export-oas";
  const qs = new URLSearchParams({
    ids: lastXorLayerIds.join(","),
    cell: "XOR_RESULT_TOP",
    name: outName,
    scale: "1"
  });
  const resp = await fetch(endpoint + "?" + qs.toString(), { method: "POST" });
  if (!resp.ok) {
    const err = await resp.json().catch(() => ({}));
    alert("XOR 저장 실패: " + (err.error || resp.status));
    return;
  }
  const blob = await resp.blob();
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = outName;
  a.click();
  URL.revokeObjectURL(a.href);
}

// ==================== CELL HIERARCHY TREE (GDS / OASIS) ====================
let cellHierarchies = [];
let selectedCellHighlight = null;
let collapsedCells = {};

function switchLayerCellTab(tab) {
  const isCells = (tab === "cells");
  document.getElementById("overlayLayerList")?.classList.toggle("hidden", isCells);
  document.getElementById("cellHierarchyList")?.classList.toggle("hidden", !isCells);
  document.getElementById("tabBtnLayers")?.classList.toggle("primary", !isCells);
  document.getElementById("tabBtnCells")?.classList.toggle("primary", isCells);
}

function getDbTransformForFile(sourceFormat, sourceFile) {
  for (const L of overlayLayers) {
    if ((L.source_format || "") === (sourceFormat || "") && (L.source_file || "") === (sourceFile || "")) {
      return { dx: L.shiftX || 0, dy: L.shiftY || 0, sc: L.scaleFactor || 1 };
    }
  }
  return { dx: 0, dy: 0, sc: 1 };
}

function registerCellHierarchy(h) {
  if (!h || !h.cells) return;
  const idx = cellHierarchies.findIndex(x => x.source_file === h.source_file && x.source_format === h.source_format);
  if (idx >= 0) cellHierarchies[idx] = h;
  else cellHierarchies.push(h);
  renderCellHierarchyTree();
}

function toggleCellNode(key, ev) {
  if (ev) ev.stopPropagation();
  collapsedCells[key] = !collapsedCells[key];
  renderCellHierarchyTree();
}

function clearCellHighlight() {
  selectedCellHighlight = null;
  document.getElementById("btnClearCellHl")?.classList.add("hidden");
  renderCellHierarchyTree();
  renderCanvas();
}

let cellViewStack = [];      // [{ hIdx, source_file, cellName, savedLayers, savedCam }]
let cellInstCycleIdx = 0;

function onDisplayDepthChange() {
  renderCanvas();
}

function stepDisplayDepth(delta) {
  const sel = document.getElementById("optDisplayDepth");
  if (!sel) return;
  const order = ["0", "1", "2", "3", "4", "5", "all"];
  let idx = order.indexOf(sel.value);
  if (idx < 0) idx = order.length - 1;
  idx = Math.max(0, Math.min(order.length - 1, idx + delta));
  sel.value = order[idx];
  renderCanvas();
}

function zoomToCellBBox(h, bboxes, singleIdx) {
  if (!bboxes || !bboxes.length) return;
  const xf = getDbTransformForFile(h.source_format, h.source_file);
  const targets = (singleIdx !== undefined && singleIdx >= 0 && singleIdx < bboxes.length)
    ? [bboxes[singleIdx]] : bboxes;
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const b of targets) {
    minX = Math.min(minX, b[0] * xf.sc + xf.dx);
    minY = Math.min(minY, b[1] * xf.sc + xf.dy);
    maxX = Math.max(maxX, b[2] * xf.sc + xf.dx);
    maxY = Math.max(maxY, b[3] * xf.sc + xf.dy);
  }
  if (isFinite(minX)) {
    const rect = canvas.getBoundingClientRect();
    const cw = Math.max(1.0, (maxX - minX) * 1.45);
    const ch = Math.max(1.0, (maxY - minY) * 1.45);
    cam.x = 0.5 * (minX + maxX);
    cam.y = 0.5 * (minY + maxY);
    cam.scale = Math.max(1e-4, Math.min(2000, Math.min(rect.width / cw, rect.height / ch)));
  }
}

function selectCellInTree(hIdx, cellName, forceLocate) {
  const h = cellHierarchies[hIdx];
  if (!h || !h.cells || !h.cells[cellName]) return;
  if (!forceLocate && selectedCellHighlight && selectedCellHighlight.source_file === h.source_file && selectedCellHighlight.cellName === cellName) {
    clearCellHighlight();
    return;
  }
  // If currently descended inside a cell, return to Top first so user sees Top-level placement!
  if (cellViewStack.length > 0) returnToTopCell(true);

  const c = h.cells[cellName];
  cellInstCycleIdx = 0;
  selectedCellHighlight = {
    hIdx,
    source_file: h.source_file,
    source_format: h.source_format,
    cellName,
    bboxes: c.bboxes || []
  };
  document.getElementById("btnClearCellHl")?.classList.remove("hidden");
  updateCellInstNavUi();
  renderCellHierarchyTree();
  renderCellDisplayModalTree();
  zoomToCellBBox(h, selectedCellHighlight.bboxes, selectedCellHighlight.bboxes.length > 1 ? 0 : -1);
  renderCanvas();
}

function updateCellInstNavUi() {
  const nav = document.getElementById("cellInstNav");
  const lbl = document.getElementById("cellInstIdxLbl");
  if (!nav || !lbl) return;
  const total = (selectedCellHighlight && selectedCellHighlight.bboxes) ? selectedCellHighlight.bboxes.length : 0;
  if (total > 1) {
    nav.classList.remove("hidden");
    lbl.textContent = `${cellInstCycleIdx + 1}/${total}`;
  } else {
    nav.classList.add("hidden");
  }
}

function cycleCellInstance(delta) {
  if (!selectedCellHighlight || !selectedCellHighlight.bboxes || !selectedCellHighlight.bboxes.length) return;
  const h = cellHierarchies[selectedCellHighlight.hIdx];
  if (!h) return;
  const n = selectedCellHighlight.bboxes.length;
  cellInstCycleIdx = (cellInstCycleIdx + delta + n) % n;
  updateCellInstNavUi();
  zoomToCellBBox(h, selectedCellHighlight.bboxes, cellInstCycleIdx);
  renderCanvas();
}

function updateCellViewBanner() {
  const banner = document.getElementById("cellViewBanner");
  const bc = document.getElementById("cellViewBreadcrumb");
  if (!banner || !bc) return;
  if (!cellViewStack.length) {
    banner.classList.add("hidden");
    return;
  }
  const pathStr = ["TOP", ...cellViewStack.map(s => s.cellName)].join(" > ");
  bc.textContent = pathStr;
  banner.classList.remove("hidden");
}

async function descendIntoCell(hIdx, cellName, ev) {
  if (ev) ev.stopPropagation();
  const h = cellHierarchies[hIdx];
  if (!h) return;
  try {
    const qs = new URLSearchParams({ file: h.source_file || "", cell: cellName });
    const resp = await fetch("/api/cell-view?" + qs.toString(), { method: "POST" });
    const data = await resp.json();
    if (!resp.ok) { alert("셀 진입 오류: " + (data.error || "셀을 찾을 수 없습니다.")); return; }

    // Push current view snapshot onto stack
    cellViewStack.push({
      hIdx,
      source_file: h.source_file,
      cellName,
      savedLayers: overlayLayers.slice(),
      savedCam: { x: cam.x, y: cam.y, scale: cam.scale }
    });

    // Replace canvas view with local cell layers
    overlayLayers = [];
    for (const L of (data.layers || [])) {
      const col = LAYER_COLORS[overlayLayers.length % LAYER_COLORS.length];
      L.color = col;
      L.pattern = "solid";
      L.opacity = 0.5;
      L.visible = true;
      L.shiftX = 0; L.shiftY = 0; L.scaleFactor = 1.0;
      L.dbGroupId = nextDbInstanceId++;
      L.displaySourceFile = `[CELL] ${cellName}`;
      overlayLayers.push(L);
    }
    selectedCellHighlight = null;
    updateCellViewBanner();
    closeCellDisplayModal();
    renderLayerSidebar();
    recalcDensity();
    fitView();
  } catch (err) {
    alert("셀 진입 실패: " + err.message);
  }
}

function ascendFromCell() {
  if (!cellViewStack.length) return;
  const prev = cellViewStack.pop();
  overlayLayers = prev.savedLayers;
  cam.x = prev.savedCam.x;
  cam.y = prev.savedCam.y;
  cam.scale = prev.savedCam.scale;
  updateCellViewBanner();
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

function returnToTopCell(silent) {
  if (!cellViewStack.length) return;
  const rootSnap = cellViewStack[0];
  cellViewStack = [];
  overlayLayers = rootSnap.savedLayers;
  cam.x = rootSnap.savedCam.x;
  cam.y = rootSnap.savedCam.y;
  cam.scale = rootSnap.savedCam.scale;
  updateCellViewBanner();
  renderLayerSidebar();
  recalcDensity();
  if (!silent) renderCanvas();
}

function locateCurrentCellInTop() {
  if (!cellViewStack.length) return;
  const top = cellViewStack[cellViewStack.length - 1];
  returnToTopCell(true);
  selectCellInTree(top.hIdx, top.cellName, true);
}

function openCellDisplayModal() {
  const modal = document.getElementById("cellDisplayModal");
  if (!modal) return;
  renderCellDisplayModalTree();
  modal.classList.remove("hidden");
}

function closeCellDisplayModal() {
  document.getElementById("cellDisplayModal")?.classList.add("hidden");
}

function renderCellDisplayModalTree() {
  const body = document.getElementById("cellDisplayModalBody");
  const sumEl = document.getElementById("cellDisplaySummary");
  if (!body) return;
  const q = (document.getElementById("cellDisplaySearch")?.value || "").trim().toLowerCase();
  if (!cellHierarchies.length) {
    if (sumEl) sumEl.textContent = "0 Cells";
    body.innerHTML = `<div class="muted" style="padding:18px;text-align:center;">GDS 또는 OASIS 파일을 열거나 '+ 새 Cell'로 셀을 추가하면 계층 구조가 여기에 표시됩니다.</div>`;
    return;
  }

  let totalCells = 0;
  let html = "";
  cellHierarchies.forEach((h, hIdx) => {
    const names = Object.keys(h.cells || {});
    totalCells += names.length;
    const fmtTag = (h.source_format || "gds").toUpperCase();
    html += `<div style="background:#0d1322;border:1px solid var(--border);border-radius:7px;padding:7px;margin-bottom:6px;">
      <div class="row" style="justify-content:space-between;margin-bottom:5px;">
        <b style="color:var(--accent);font-size:11.5px;"><span class="badge" style="font-size:9.5px;margin-right:4px;">${esc(fmtTag)}</span>${esc(h.source_file)}</b>
        <span class="muted" style="font-size:10.5px;">Max Depth: ${h.max_depth ?? 0} · ${names.length} Cells</span>
      </div>`;

    if (q) {
      const matched = names.filter(nm => nm.toLowerCase().includes(q));
      if (!matched.length) {
        html += `<div class="muted" style="font-size:11px;padding:4px;">검색 결과 없음</div>`;
      } else {
        for (const nm of matched.slice(0, 150)) {
          const c = h.cells[nm];
          const isSel = !!(selectedCellHighlight && selectedCellHighlight.source_file === h.source_file && selectedCellHighlight.cellName === nm);
          const safeName = esc(nm).replace(/'/g, "\\'");
          html += `<div style="display:flex;align-items:center;gap:6px;padding:3px 6px;border-radius:4px;background:${isSel ? "rgba(250,204,21,0.18)" : "transparent"};border:1px solid ${isSel ? "#fde047" : "transparent"};">
            <span style="flex:1;font-family:monospace;color:${isSel ? "#fef08a" : "#e2e8f0"};">${esc(nm)}</span>
            <span class="muted" style="font-size:10.5px;">${c.instances}개 배치 · ${c.shapes}도형</span>
            <button class="small" style="padding:1px 6px;font-size:10.5px;" onclick="selectCellInTree(${hIdx}, '${safeName}', true); closeCellDisplayModal();">📍 위치</button>
            <button class="primary small" style="padding:1px 6px;font-size:10.5px;" onclick="descendIntoCell(${hIdx}, '${safeName}', event)">🔍 진입</button>
          </div>`;
        }
      }
    } else {
      const renderRow = (cellName, depth, pathKey, refCount) => {
        const c = h.cells[cellName];
        if (!c || depth > 24) return "";
        const hasKids = (c.children && c.children.length > 0);
        const isCol = !!collapsedCells["m_" + pathKey];
        const isSel = !!(selectedCellHighlight && selectedCellHighlight.source_file === h.source_file && selectedCellHighlight.cellName === cellName);
        const safeName = esc(cellName).replace(/'/g, "\\'");
        const pad = depth * 14;
        const toggleIcon = hasKids ? (isCol ? "▸" : "▾") : "•";
        const countTxt = refCount > 1 ? ` ×${refCount}` : "";
        let out = `<div style="display:flex;align-items:center;gap:5px;padding:3px 6px 3px ${6 + pad}px;border-radius:4px;background:${isSel ? "rgba(250,204,21,0.18)" : "transparent"};border:1px solid ${isSel ? "#fde047" : "transparent"};">
          <span onclick="${hasKids ? `collapsedCells['m_${esc(pathKey).replace(/'/g, "\\'")}']=!collapsedCells['m_${esc(pathKey).replace(/'/g, "\\'")}']; renderCellDisplayModalTree();` : ""}" style="width:14px;text-align:center;cursor:${hasKids ? "pointer" : "default"};color:${hasKids ? "#38bdf8" : "#64748b"};font-family:monospace;">${toggleIcon}</span>
          <span style="flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-family:monospace;color:${isSel ? "#fef08a" : "#e2e8f0"};" title="${esc(cellName)}">${esc(cellName)}<span style="color:#a78bfa;">${countTxt}</span> <span class="muted" style="font-size:10px;">(D${depth} · ${c.instances}i · ${c.shapes}s)</span></span>
          <button class="small" style="padding:1px 6px;font-size:10.5px;" onclick="selectCellInTree(${hIdx}, '${safeName}', true); closeCellDisplayModal();" title="Top 레벨에서 이 셀 위치로 이동 &amp; 하이라이트">📍 위치</button>
          <button class="primary small" style="padding:1px 6px;font-size:10.5px;" onclick="descendIntoCell(${hIdx}, '${safeName}', event)" title="이 셀 내부로 진입하여 로컬 도면 보기">🔍 진입</button>
        </div>`;
        if (hasKids && !isCol) {
          for (const ch of c.children) {
            out += renderRow(ch.name, depth + 1, `${pathKey}/${ch.name}`, ch.count || 1);
          }
        }
        return out;
      };
      const roots = (h.roots && h.roots.length) ? h.roots : names.slice(0, 1);
      for (const r of roots) html += renderRow(r, 0, `${hIdx}:${r}`, 1);
    }
    html += `</div>`;
  });
  if (sumEl) sumEl.textContent = `총 ${totalCells} Cells`;
  body.innerHTML = html;
}

function renderCellHierarchyTree() {
  const el = document.getElementById("cellHierarchyList");
  const badge = document.getElementById("cellCountBadge");
  let totalCells = 0;
  for (const h of cellHierarchies) totalCells += Object.keys(h.cells || {}).length;
  if (badge) badge.textContent = String(totalCells);
  if (!el) return;
  if (!cellHierarchies.length) {
    el.innerHTML = `<div class="muted">GDS 또는 OASIS 파일을 열면 Cell 계층 구조(트리)가 표시됩니다. 셀을 클릭하면 위치 이동 또는 내부 진입이 가능합니다.</div>`;
    return;
  }

  let html = "";
  cellHierarchies.forEach((h, hIdx) => {
    const fmtTag = (h.source_format || "gds").toUpperCase();
    html += `<div style="background:#0d1322;border:1px solid var(--border);border-radius:6px;padding:6px;margin-bottom:4px;">
      <div style="font-weight:700;color:var(--accent);font-size:11px;margin-bottom:4px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;" title="${esc(h.source_file)}">
        <span class="badge" style="font-size:9.5px;margin-right:4px;">${esc(fmtTag)}</span>${esc(h.source_file)}
      </div>`;

    const renderNode = (cellName, depth, pathKey, refCount) => {
      const c = h.cells[cellName];
      if (!c || depth > 24) return "";
      const hasKids = (c.children && c.children.length > 0);
      const isCol = !!collapsedCells[pathKey];
      const isSel = !!(selectedCellHighlight && selectedCellHighlight.source_file === h.source_file && selectedCellHighlight.cellName === cellName);
      const pad = depth * 12;
      const toggleIcon = hasKids ? (isCol ? "▸" : "▾") : "•";
      const countTxt = refCount > 1 ? ` ×${refCount}` : "";
      const safeName = esc(cellName).replace(/'/g, "\\'");
      let out = `<div onclick="selectCellInTree(${hIdx}, '${safeName}', false)" style="display:flex;align-items:center;gap:4px;padding:2px 4px 2px ${4 + pad}px;border-radius:4px;cursor:pointer;background:${isSel ? "rgba(250,204,21,0.20)" : "transparent"};border:1px solid ${isSel ? "#fde047" : "transparent"};">
        <span onclick="${hasKids ? `toggleCellNode('${esc(pathKey).replace(/'/g, "\\'")}', event)` : ""}" style="width:12px;text-align:center;color:${hasKids ? "#38bdf8" : "#64748b"};font-family:monospace;">${toggleIcon}</span>
        <span style="flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-family:monospace;color:${isSel ? "#fef08a" : "#e2e8f0"};" title="${esc(cellName)}">${esc(cellName)}<span style="color:#a78bfa;">${countTxt}</span></span>
        <span class="muted" style="font-size:9.5px;white-space:nowrap;">${c.instances}i</span>
        <button class="small" style="padding:0 4px;font-size:9.5px;" onclick="descendIntoCell(${hIdx}, '${safeName}', event)" title="이 셀 내부로 진입">진입</button>
      </div>`;
      if (hasKids && !isCol) {
        for (const ch of c.children) {
          out += renderNode(ch.name, depth + 1, `${pathKey}/${ch.name}`, ch.count || 1);
        }
      }
      return out;
    };

    const roots = (h.roots && h.roots.length) ? h.roots : Object.keys(h.cells).slice(0, 1);
    for (const r of roots) {
      html += renderNode(r, 0, `${hIdx}:${r}`, 1);
    }
    html += `</div>`;
  });
  el.innerHTML = html;
}

// ==================== ADD NEW CELL & SREF PLACEMENT ====================
function openAddCellModal() {
  const srcSel = document.getElementById("acSource");
  if (srcSel) srcSel.value = (selectedShape && selectedShape.shape) ? "selected" : "rect";
  if (selectedShape && selectedShape.layer) {
    document.getElementById("acLayer").value = selectedShape.layer.layer ?? 1;
    document.getElementById("acDt").value = selectedShape.layer.datatype ?? 0;
  }
  onAcSourceChange();
  document.getElementById("addCellModal")?.classList.remove("hidden");
}

function closeAddCellModal() {
  document.getElementById("addCellModal")?.classList.add("hidden");
}

function onAcSourceChange() {
  const mode = document.getElementById("acSource")?.value || "rect";
  const row = document.getElementById("acRectRow");
  if (row) row.style.display = (mode === "rect") ? "grid" : "none";
}

async function executeAddCell() {
  const cname = (document.getElementById("acName")?.value || "CUSTOM_CELL_1").trim();
  const mode = document.getElementById("acSource")?.value || "rect";
  const layer = parseInt(document.getElementById("acLayer")?.value || "1", 10) || 1;
  const dt = parseInt(document.getElementById("acDt")?.value || "0", 10) || 0;
  const ox = parseFloat(document.getElementById("acX")?.value || "0") || 0;
  const oy = parseFloat(document.getElementById("acY")?.value || "0") || 0;
  const cols = parseInt(document.getElementById("acCols")?.value || "1", 10) || 1;
  const rows = parseInt(document.getElementById("acRows")?.value || "1", 10) || 1;
  const px = parseFloat(document.getElementById("acPx")?.value || "20") || 20;
  const py = parseFloat(document.getElementById("acPy")?.value || "20") || 20;

  let body = "";
  if (mode === "selected") {
    if (!selectedShape || !selectedShape.shape) { alert("선택된 도형이 없습니다. 도형을 먼저 선택하거나 '사각형' 방식을 선택하세요."); return; }
    const s = selectedShape.shape;
    const c = getSelectedShapeCenter(s);
    const pts = [];
    for (let i = 1; i + 1 < s.length; i += 2) {
      pts.push((s[i] - c.cx).toFixed(6), (s[i + 1] - c.cy).toFixed(6));
    }
    body = pts.join(",") + "\n";
  } else {
    const w = parseFloat(document.getElementById("acW")?.value || "10") || 10;
    const h = parseFloat(document.getElementById("acH")?.value || "10") || 10;
    const hw = w * 0.5, hh = h * 0.5;
    body = `${(-hw).toFixed(6)},${(-hh).toFixed(6)},${hw.toFixed(6)},${(-hh).toFixed(6)},${hw.toFixed(6)},${hh.toFixed(6)},${(-hw).toFixed(6)},${hh.toFixed(6)}\n`;
  }

  const qs = new URLSearchParams({
    name: cname, layer: String(layer), dt: String(dt),
    x: String(ox), y: String(oy), cols: String(cols), rows: String(rows),
    px: String(px), py: String(py)
  });
  const resp = await fetch("/api/edit/add-cell?" + qs.toString(), {
    method: "POST", headers: { "Content-Type": "text/plain" }, body
  });
  const data = await resp.json();
  if (!resp.ok) { alert("Cell 추가 오류: " + (data.error || "failed")); return; }
  if (data.layers) appendOverlayLayers(data.layers, false);

  // Register custom cell into cellHierarchies so it appears in Cell Display & Depth view!
  if (data.cell_info) {
    let customH = cellHierarchies.find(h => h.source_file === "CUSTOM_CELLS");
    if (!customH) {
      customH = {
        source_file: "CUSTOM_CELLS",
        source_format: "gds",
        max_depth: 1,
        roots: ["TOP"],
        cells: { TOP: { name: "TOP", shapes: 0, instances: 1, children: [], bboxes: [] } }
      };
      cellHierarchies.push(customH);
    }
    const ci = data.cell_info;
    customH.cells[ci.name] = { name: ci.name, shapes: ci.shapes, instances: ci.instances, children: [], bboxes: ci.bboxes || [] };
    const topC = customH.cells["TOP"];
    const exChild = topC.children.find(ch => ch.name === ci.name);
    if (exChild) exChild.count += ci.instances;
    else topC.children.push({ name: ci.name, count: ci.instances });
    renderCellHierarchyTree();
  }
  closeAddCellModal();
  renderCanvas();
}

function addMarkerAt(wx, wy, label, type) {
  const idx = viewerMarkers.length + 1;
  const lbl = label || (type === "xor" ? `XOR #${idx}` : `Bookmark #${idx}`);
  viewerMarkers.push({ x: wx, y: wy, label: lbl, type: type || "bookmark" });
  activeMarkerIdx = viewerMarkers.length - 1;
  renderMarkerList();
  renderCanvas();
}

function toggleMarkerMode() {
  if (activeTool === "marker") setTool("boxzoom");
  else setTool("marker");
}

function addMarkerAtInputCoord() {
  const gx = parseFloat(document.getElementById("navGotoX")?.value || "0");
  const gy = parseFloat(document.getElementById("navGotoY")?.value || "0");
  if (!isFinite(gx) || !isFinite(gy)) {
    alert("유효한 X, Y 좌표를 입력하세요.");
    return;
  }
  addMarkerAt(gx, gy, "", "bookmark");
  jumpToMarker(viewerMarkers.length - 1);
}

function renameMarker(idx, ev) {
  if (ev) ev.stopPropagation();
  const m = viewerMarkers[idx];
  if (!m) return;
  const next = prompt("마커 이름(라벨)을 입력하세요:", m.label || "");
  if (next === null) return;
  m.label = next.trim() || m.label;
  renderMarkerList();
  renderCanvas();
}

function removeMarker(idx, ev) {
  if (ev) ev.stopPropagation();
  if (idx < 0 || idx >= viewerMarkers.length) return;
  viewerMarkers.splice(idx, 1);
  if (activeMarkerIdx >= viewerMarkers.length) activeMarkerIdx = viewerMarkers.length - 1;
  renderMarkerList();
  renderCanvas();
}

function addCurrentBookmark() {
  toggleMarkerMode();
}

function renderMarkerList() {
  const badge = document.getElementById("markerCountBadge");
  if (badge) badge.textContent = String(viewerMarkers.length);
  const el = document.getElementById("markerList");
  if (!el) return;
  if (!viewerMarkers.length) {
    el.innerHTML = `<div class="muted" style="font-size:11px;">[+ 찍기[M]] 후 캔버스를 클릭하거나 좌표핀·Shift+클릭으로 마커를 찍으세요.</div>`;
    return;
  }
  el.innerHTML = viewerMarkers.map((m, i) => {
    const isAct = (i === activeMarkerIdx);
    const tag = (m.type === "xor" ? "D" : "M") + (i + 1);
    const col = m.type === "xor" ? "#f43f5e" : "#facc15";
    return `<div onclick="jumpToMarker(${i})" style="display:flex;align-items:center;gap:5px;padding:3px 6px;border-radius:4px;cursor:pointer;font-size:11px;background:${isAct ? "rgba(56,189,248,0.18)" : "#0d1322"};border:1px solid ${isAct ? "#38bdf8" : "rgba(38,50,72,0.7)"};">
      <b style="color:${col};font-family:monospace;">${tag}</b>
      <span style="flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;" title="${esc(m.label)}">${esc(m.label)}</span>
      <span class="muted" style="font-family:monospace;font-size:10px;">(${m.x.toFixed(1)}, ${m.y.toFixed(1)})</span>
      <button class="small" style="padding:0 4px;font-size:10px;line-height:1.4;" onclick="renameMarker(${i}, event)" title="이름 변경">✎</button>
      <button class="danger small" style="padding:0 4px;font-size:10px;line-height:1.4;" onclick="removeMarker(${i}, event)" title="마커 삭제">×</button>
    </div>`;
  }).join("");
}

function jumpToMarker(idx) {
  if (idx < 0 || idx >= viewerMarkers.length) return;
  activeMarkerIdx = idx;
  const m = viewerMarkers[idx];
  cam.x = m.x;
  cam.y = m.y;
  const rect = canvas.getBoundingClientRect();
  if (m.bbox && m.bbox.length === 4) {
    const spanW = Math.max(1.5, (m.bbox[2] - m.bbox[0]) * 4.5);
    const spanH = Math.max(1.5, (m.bbox[3] - m.bbox[1]) * 4.5);
    cam.scale = Math.max(1.0, Math.min(2000, Math.min(rect.width / spanW, rect.height / spanH)));
  } else {
    const minInspectScale = Math.min(rect.width, rect.height) / 15.0;
    if (cam.scale < minInspectScale) cam.scale = Math.min(2000, minInspectScale);
  }
  const gx = document.getElementById("navGotoX"), gy = document.getElementById("navGotoY");
  if (gx) gx.value = m.x.toFixed(3);
  if (gy) gy.value = m.y.toFixed(3);
  renderMarkerList();
  renderCanvas();
}

function stepMarker(delta) {
  if (!viewerMarkers.length) return;
  const next = (activeMarkerIdx < 0) ? 0 : (activeMarkerIdx + delta + viewerMarkers.length) % viewerMarkers.length;
  jumpToMarker(next);
}

function clearMarkers() {
  viewerMarkers = [];
  activeMarkerIdx = -1;
  xorOverlay = null;
  renderMarkerList();
  renderCanvas();
}

function exportMarkersCsv() {
  if (!viewerMarkers.length) {
    alert("내보낼 마커가 없습니다.");
    return;
  }
  const lines = ["x_um,y_um,type,label"];
  for (const m of viewerMarkers) {
    const safeLabel = String(m.label || "").replace(/"/g, '""');
    lines.push(`${m.x.toFixed(4)},${m.y.toFixed(4)},${m.type || "bookmark"},"${safeLabel}"`);
  }
  const blob = new Blob([lines.join("\n") + "\n"], { type: "text/csv;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "mask_studio_markers.csv";
  a.click();
  URL.revokeObjectURL(a.href);
}

function importMarkersCsv(input) {
  const file = input?.files?.[0];
  if (!file) return;
  const reader = new FileReader();
  reader.onload = () => {
    const lines = String(reader.result || "").split(/\r?\n/);
    let added = 0;
    for (const raw of lines) {
      const line = raw.trim();
      if (!line || line.startsWith("#") || line.toLowerCase().startsWith("x")) continue;
      const parts = line.split(",");
      if (parts.length < 2) continue;
      const x = parseFloat(parts[0]), y = parseFloat(parts[1]);
      if (!isFinite(x) || !isFinite(y)) continue;
      const type = (parts[2] && parts[2].trim().toLowerCase() === "xor") ? "xor" : "bookmark";
      const label = (parts.slice(3).join(",") || parts[2] || `CSV #${added + 1}`).replace(/^"|"$/g, "").trim();
      viewerMarkers.push({ x, y, label, type });
      added++;
    }
    if (added > 0) {
      activeMarkerIdx = viewerMarkers.length - added;
      renderMarkerList();
      jumpToMarker(activeMarkerIdx);
    }
    input.value = "";
  };
  reader.readAsText(file);
}

function captureCanvasPng() {
  renderCanvas();
  const a = document.createElement("a");
  a.href = canvas.toDataURL("image/png");
  const stamp = new Date().toISOString().replace(/[:.]/g, "-").slice(0, 19);
  a.download = `mask_studio_${stamp}.png`;
  a.click();
}

// ==================== MCD: 6-INCH RETICLE COMPOSER ====================
let mcdConfig = {
  showFrame: false,
  preset: "asml4x",
  unitMode: "wafer1x",
  scale: 4,
  fieldW: 104000,
  fieldH: 132000,
  fieldLabel: "ASML 4X Field (104×132 mm)",
  patternFile: "MASK_CHIP_01.01",
  chipW: 5000,
  chipH: 6000,
  scribeX: 80,
  scribeY: 80,
  reticleChipW: 20000,
  reticleChipH: 24000,
  cols: 4,
  rows: 5,
  pitchX: 20320,
  pitchY: 24320,
  offsetX: 0,
  offsetY: 0
};

function openMcdModal() {
  document.getElementById("mcdPreset").value = mcdConfig.preset;
  document.getElementById("mcdUnitMode").value = mcdConfig.unitMode;
  document.getElementById("mcdPatternFile").value = mcdConfig.patternFile;
  document.getElementById("mcdChipW").value = String(mcdConfig.chipW);
  document.getElementById("mcdChipH").value = String(mcdConfig.chipH);
  document.getElementById("mcdScribeX").value = String(mcdConfig.scribeX);
  document.getElementById("mcdScribeY").value = String(mcdConfig.scribeY);
  document.getElementById("mcdCols").value = String(mcdConfig.cols);
  document.getElementById("mcdRows").value = String(mcdConfig.rows);
  document.getElementById("mcdOffsetX").value = String(mcdConfig.offsetX);
  document.getElementById("mcdOffsetY").value = String(mcdConfig.offsetY);
  document.getElementById("mcdShowFrame").checked = !!mcdConfig.showFrame;
  updateMcdCalcPreview();
  document.getElementById("mcdModal")?.classList.remove("hidden");
}

function closeMcdModal() {
  document.getElementById("mcdModal")?.classList.add("hidden");
}

function applyMcdPreset() {
  const p = document.getElementById("mcdPreset")?.value || "asml4x";
  mcdConfig.preset = p;
  if (p === "step5x") {
    mcdConfig.scale = 5;
    mcdConfig.fieldW = 100000;
    mcdConfig.fieldH = 100000;
    mcdConfig.fieldLabel = "5X Stepper Field (100×100 mm)";
  } else {
    mcdConfig.scale = 4;
    mcdConfig.fieldW = 104000;
    mcdConfig.fieldH = 132000;
    mcdConfig.fieldLabel = "ASML 4X Field (104×132 mm)";
  }
}

function syncMcdConfigFromModal() {
  applyMcdPreset();
  mcdConfig.unitMode = document.getElementById("mcdUnitMode")?.value || "wafer1x";
  const mult = (mcdConfig.unitMode === "wafer1x") ? mcdConfig.scale : 1;
  mcdConfig.patternFile = (document.getElementById("mcdPatternFile")?.value || "MASK_CHIP_01.01").trim();
  mcdConfig.chipW = Math.max(1, parseFloat(document.getElementById("mcdChipW")?.value || "5000") || 5000);
  mcdConfig.chipH = Math.max(1, parseFloat(document.getElementById("mcdChipH")?.value || "6000") || 6000);
  mcdConfig.scribeX = Math.max(0, parseFloat(document.getElementById("mcdScribeX")?.value || "0") || 0);
  mcdConfig.scribeY = Math.max(0, parseFloat(document.getElementById("mcdScribeY")?.value || "0") || 0);
  mcdConfig.reticleChipW = mcdConfig.chipW * mult;
  mcdConfig.reticleChipH = mcdConfig.chipH * mult;
  mcdConfig.pitchX = (mcdConfig.chipW + mcdConfig.scribeX) * mult;
  mcdConfig.pitchY = (mcdConfig.chipH + mcdConfig.scribeY) * mult;
  mcdConfig.cols = Math.max(1, parseInt(document.getElementById("mcdCols")?.value || "1", 10) || 1);
  mcdConfig.rows = Math.max(1, parseInt(document.getElementById("mcdRows")?.value || "1", 10) || 1);
  mcdConfig.offsetX = parseFloat(document.getElementById("mcdOffsetX")?.value || "0") || 0;
  mcdConfig.offsetY = parseFloat(document.getElementById("mcdOffsetY")?.value || "0") || 0;
  mcdConfig.showFrame = !!document.getElementById("mcdShowFrame")?.checked;
}

function updateMcdCalcPreview() {
  syncMcdConfigFromModal();
  const mult = (mcdConfig.unitMode === "wafer1x") ? mcdConfig.scale : 1;
  const totW = mcdConfig.cols * mcdConfig.pitchX;
  const totH = mcdConfig.rows * mcdConfig.pitchY;
  const maxAbsX = Math.max(Math.abs(mcdConfig.offsetX - totW * 0.5), Math.abs(mcdConfig.offsetX + totW * 0.5));
  const maxAbsY = Math.max(Math.abs(mcdConfig.offsetY - totH * 0.5), Math.abs(mcdConfig.offsetY + totH * 0.5));
  const mX = (mcdConfig.fieldW * 0.5 - maxAbsX) / 1000.0;
  const mY = (mcdConfig.fieldH * 0.5 - maxAbsY) / 1000.0;
  const okField = (mX >= -1e-6 && mY >= -1e-6);
  const el = document.getElementById("mcdCalcSummary");
  if (el) {
    el.innerHTML = `
      <span class="badge ${okField ? "ok" : "warn"}">${okField ? "Field PASS" : "OUT-OF-FIELD"} (${mX.toFixed(2)} / ${mY.toFixed(2)} mm)</span>
      <span><b>Main Chip Pitch (Mask):</b> ${mcdConfig.pitchX.toFixed(2)} × ${mcdConfig.pitchY.toFixed(2)} µm</span>
      <span><b>Scribe (Mask):</b> ${(mcdConfig.scribeX * mult).toFixed(1)} × ${(mcdConfig.scribeY * mult).toFixed(1)} µm</span>
      <span><b>Total Shot (${mcdConfig.cols}×${mcdConfig.rows}=${mcdConfig.cols * mcdConfig.rows} dies):</b> ${(totW / 1000).toFixed(2)} × ${(totH / 1000).toFixed(2)} mm</span>`;
  }
}

function autoMaxMcdArray() {
  syncMcdConfigFromModal();
  const maxC = Math.max(1, Math.floor(mcdConfig.fieldW / Math.max(1, mcdConfig.pitchX)));
  const maxR = Math.max(1, Math.floor(mcdConfig.fieldH / Math.max(1, mcdConfig.pitchY)));
  document.getElementById("mcdCols").value = String(maxC);
  document.getElementById("mcdRows").value = String(maxR);
  updateMcdCalcPreview();
}

function autoFillMcdPitchFromViewer() {
  if (!overlayLayers.length) {
    alert("열린 레이어가 없어 칩 크기를 가져올 수 없습니다.");
    return;
  }
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const L of overlayLayers) {
    if (!L.visible || !L.bbox_um) continue;
    minX = Math.min(minX, L.bbox_um[0]); minY = Math.min(minY, L.bbox_um[1]);
    maxX = Math.max(maxX, L.bbox_um[2]); maxY = Math.max(maxY, L.bbox_um[3]);
  }
  if (isFinite(minX) && maxX > minX && maxY > minY) {
    document.getElementById("mcdChipW").value = (maxX - minX).toFixed(3);
    document.getElementById("mcdChipH").value = (maxY - minY).toFixed(3);
    const firstFile = overlayLayers[0].source_file || "MASK_CHIP_01.01";
    document.getElementById("mcdPatternFile").value = formatMebes12_2(firstFile, 0);
    updateMcdCalcPreview();
  }
}

function applyMcdOverlay() {
  syncMcdConfigFromModal();
  closeMcdModal();
  if (mcdConfig.showFrame) {
    const rect = canvas.getBoundingClientRect();
    const scale = Math.min((rect.width - 80) / 160000, (rect.height - 80) / 160000);
    cam.scale = Math.max(1e-6, scale);
    cam.x = 0;
    cam.y = 0;
  }
  renderCanvas();
}

function exportMcdJobDeck() {
  syncMcdConfigFromModal();
  const pat = formatMebes12_2(mcdConfig.patternFile, 0);
  const mult = (mcdConfig.unitMode === "wafer1x") ? mcdConfig.scale : 1;
  const totW = mcdConfig.cols * mcdConfig.pitchX;
  const totH = mcdConfig.rows * mcdConfig.pitchY;
  const startX = mcdConfig.offsetX - totW * 0.5;
  const startY = mcdConfig.offsetY - totH * 0.5;
  const lines = [
    "# Generated by Mask Studio MCD Reticle Composer",
    `# Preset: ${mcdConfig.fieldLabel}`,
    `# Main Chip (Mask): ${mcdConfig.reticleChipW.toFixed(3)} x ${mcdConfig.reticleChipH.toFixed(3)} um`,
    `# Scribe Lane (Mask): ${(mcdConfig.scribeX * mult).toFixed(3)} x ${(mcdConfig.scribeY * mult).toFixed(3)} um`,
    `# Step-and-Repeat Pitch (Mask): ${mcdConfig.pitchX.toFixed(3)} x ${mcdConfig.pitchY.toFixed(3)} um`,
    "TITLE MASK_STUDIO_RETICLE",
    "PLATESIZE 6",
    "MODE 5",
    "ADDRESS 0.001",
    "ROW 1",
    `  ARRAY ${pat} ${startX.toFixed(3)} ${startY.toFixed(3)} ${mcdConfig.cols} ${mcdConfig.rows} ${mcdConfig.pitchX.toFixed(3)} ${mcdConfig.pitchY.toFixed(3)}`,
    "ENDROW",
    ""
  ];
  const blob = new Blob([lines.join("\n")], { type: "text/plain;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "mcd_reticle.jb";
  a.click();
  URL.revokeObjectURL(a.href);
}

// ==================== MASKSHOP DELIVERY: CD MAP GUIDE ====================
let cdGuideSites = [];

function openCdGuideModal() {
  const hasJob = overlayLayers.some(L => L.visible && (L.source_format || "").toLowerCase() === "job");
  const refEl = document.getElementById("cdRefMode");
  if (refEl) refEl.value = hasJob ? "jobdeck" : "gds";
  const firstVis = overlayLayers.find(L => L.visible);
  if (firstVis) {
    const lEl = document.getElementById("cdLayerName");
    if (lEl && (!lEl.value || lEl.value === "L1:0")) {
      lEl.value = `L${firstVis.layer}:${firstVis.datatype}`;
    }
  }
  renderCdSitesTable();
  document.getElementById("cdGuideModal")?.classList.remove("hidden");
}

function closeCdGuideModal() {
  document.getElementById("cdGuideModal")?.classList.add("hidden");
}

function getCdRefBBox() {
  const refMode = document.getElementById("cdRefMode")?.value || "gds";
  let pool = overlayLayers.filter(L => L.visible && L.bbox_um);
  if (refMode === "jobdeck") {
    const jPool = pool.filter(L => (L.source_format || "").toLowerCase() === "job");
    if (jPool.length) pool = jPool;
  } else {
    const gPool = pool.filter(L => ["gds", "oasis"].includes((L.source_format || "").toLowerCase()));
    if (gPool.length) pool = gPool;
  }
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const L of pool) {
    minX = Math.min(minX, L.bbox_um[0]); minY = Math.min(minY, L.bbox_um[1]);
    maxX = Math.max(maxX, L.bbox_um[2]); maxY = Math.max(maxY, L.bbox_um[3]);
  }
  if (!isFinite(minX)) return [0, 0, 100, 100];
  return [minX, minY, maxX, maxY];
}

function computeCdExportCoord(xDb, yDb, targetNm) {
  const refMode = document.getElementById("cdRefMode")?.value || "gds";
  const originMode = document.getElementById("cdOriginMode")?.value || "asis";
  const scale = parseFloat(document.getElementById("cdScale")?.value || "4") || 4;
  const mirror = document.getElementById("cdMirror")?.value || "none";
  const bb = getCdRefBBox();

  let ox = 0, oy = 0;
  if (originMode === "center") {
    ox = 0.5 * (bb[0] + bb[2]);
    oy = 0.5 * (bb[1] + bb[3]);
  } else if (originMode === "ll") {
    ox = bb[0];
    oy = bb[1];
  }

  let rx = xDb - ox;
  let ry = yDb - oy;
  if (mirror === "x" || mirror === "xy") rx = -rx;
  if (mirror === "y" || mirror === "xy") ry = -ry;

  if (refMode === "jobdeck") {
    // Job Deck is already in Mask (Reticle) coordinates
    return {
      xOut: rx,
      yOut: ry,
      target1x: targetNm / scale,
      targetMask: targetNm
    };
  }
  // GDS / OASIS 1X -> Maskshop delivery coordinates with Scale
  return {
    xOut: rx * scale,
    yOut: ry * scale,
    target1x: targetNm,
    targetMask: targetNm * scale
  };
}

function renumberCdSites() {
  cdGuideSites.forEach((s, i) => {
    s.id = "CD" + String(i + 1).padStart(2, "0");
  });
}

function getPolyRaySpansAt(s, wx, wy) {
  const n = (s.length - 1) >> 1;
  if (n < 3) return { spanX: 0, spanY: 0 };
  const xs = [];
  const ys = [];
  for (let i = 0, j = n - 1; i < n; j = i++) {
    const x1 = s[1 + i * 2], y1 = s[2 + i * 2];
    const x2 = s[1 + j * 2], y2 = s[2 + j * 2];
    if ((y1 <= wy && y2 > wy) || (y2 <= wy && y1 > wy)) {
      xs.push(x1 + ((wy - y1) * (x2 - x1)) / (y2 - y1));
    }
    if ((x1 <= wx && x2 > wx) || (x2 <= wx && x1 > wx)) {
      ys.push(y1 + ((wx - x1) * (y2 - y1)) / (x2 - x1));
    }
  }
  xs.sort((a, b) => a - b);
  ys.sort((a, b) => a - b);
  let spanX = 0, spanY = 0;
  for (let k = 0; k + 1 < xs.length; k += 2) {
    if (xs[k] <= wx + 1e-7 && xs[k + 1] >= wx - 1e-7) {
      spanX = xs[k + 1] - xs[k];
      break;
    }
  }
  for (let k = 0; k + 1 < ys.length; k += 2) {
    if (ys[k] <= wy + 1e-7 && ys[k + 1] >= wy - 1e-7) {
      spanY = ys[k + 1] - ys[k];
      break;
    }
  }
  return { spanX, spanY };
}

function measureCdAtPoint(wx, wy, preferredDir) {
  const layers = overlayLayers.filter(L => L.visible);
  const searchLayers = layers.length ? layers : overlayLayers;

  // 1. Check if (wx, wy) is inside any visible polygon -> Line tone
  let bestHit = null;
  for (let li = searchLayers.length - 1; li >= 0; --li) {
    const L = searchLayers[li];
    for (let si = (L.shapes || []).length - 1; si >= 0; --si) {
      const s = L.shapes[si];
      if (!s || s.length < 7 || !pointInPolyFlat(wx, wy, s)) continue;
      const { spanX, spanY } = getPolyRaySpansAt(s, wx, wy);
      const minDim = Math.min(spanX > 1e-7 ? spanX : Infinity, spanY > 1e-7 ? spanY : Infinity);
      if (!isFinite(minDim)) continue;
      if (!bestHit || minDim < bestHit.minDim) {
        bestHit = { spanX, spanY, minDim };
      }
    }
  }
  if (bestHit) {
    let dir = "H";
    let widthUm = 0;
    if (preferredDir === "H" && bestHit.spanX > 1e-7) {
      dir = "H"; widthUm = bestHit.spanX;
    } else if (preferredDir === "V" && bestHit.spanY > 1e-7) {
      dir = "V"; widthUm = bestHit.spanY;
    } else if (bestHit.spanY > 1e-7 && (!(bestHit.spanX > 1e-7) || bestHit.spanY <= bestHit.spanX)) {
      dir = "V"; widthUm = bestHit.spanY;
    } else {
      dir = "H"; widthUm = bestHit.spanX;
    }
    return {
      found: true,
      tone: "Line",
      dir,
      widthUm,
      targetNm: Number((widthUm * 1000).toFixed(2))
    };
  }

  // 2. Otherwise (wx, wy) is outside shapes -> cast horizontal & vertical rays for Space tone
  let maxLeftX = -Infinity, minRightX = Infinity;
  let maxBotY = -Infinity, minTopY = Infinity;
  for (const L of searchLayers) {
    for (const s of (L.shapes || [])) {
      const n = (s.length - 1) >> 1;
      if (n < 3) continue;
      for (let i = 0, j = n - 1; i < n; j = i++) {
        const x1 = s[1 + i * 2], y1 = s[2 + i * 2];
        const x2 = s[1 + j * 2], y2 = s[2 + j * 2];
        if ((y1 <= wy && y2 > wy) || (y2 <= wy && y1 > wy)) {
          const ix = x1 + ((wy - y1) * (x2 - x1)) / (y2 - y1);
          if (ix < wx - 1e-7 && ix > maxLeftX) maxLeftX = ix;
          if (ix > wx + 1e-7 && ix < minRightX) minRightX = ix;
        }
        if ((x1 <= wx && x2 > wx) || (x2 <= wx && x1 > wx)) {
          const iy = y1 + ((wx - x1) * (y2 - y1)) / (x2 - x1);
          if (iy < wy - 1e-7 && iy > maxBotY) maxBotY = iy;
          if (iy > wy + 1e-7 && iy < minTopY) minTopY = iy;
        }
      }
    }
  }
  const spaceX = (isFinite(maxLeftX) && isFinite(minRightX)) ? (minRightX - maxLeftX) : 0;
  const spaceY = (isFinite(maxBotY) && isFinite(minTopY)) ? (minTopY - maxBotY) : 0;
  if (spaceX > 1e-7 || spaceY > 1e-7) {
    let dir = "H", widthUm = 0;
    if (preferredDir === "H" && spaceX > 1e-7) {
      dir = "H"; widthUm = spaceX;
    } else if (preferredDir === "V" && spaceY > 1e-7) {
      dir = "V"; widthUm = spaceY;
    } else if (spaceY > 1e-7 && (!(spaceX > 1e-7) || spaceY <= spaceX)) {
      dir = "V"; widthUm = spaceY;
    } else {
      dir = "H"; widthUm = spaceX;
    }
    return {
      found: true,
      tone: "Space",
      dir,
      widthUm,
      targetNm: Number((widthUm * 1000).toFixed(2))
    };
  }

  // 3. Fallback: check nearest ruler/E2E measurement near (wx, wy)
  let bestMeas = null, bestD = Infinity;
  for (const m of (measurements || [])) {
    if ((m.type !== "ruler" && m.type !== "oneedge") || !m.p1 || !m.p2) continue;
    const mx = 0.5 * (m.p1.x + m.p2.x), my = 0.5 * (m.p1.y + m.p2.y);
    const md = Math.hypot(wx - mx, wy - my);
    const len = Math.hypot(m.p2.x - m.p1.x, m.p2.y - m.p1.y);
    if (len > 1e-7 && md < Math.max(5.0, len * 3.0) && md < bestD) {
      bestD = md;
      const dx = Math.abs(m.p2.x - m.p1.x), dy = Math.abs(m.p2.y - m.p1.y);
      bestMeas = {
        found: true,
        tone: "Line",
        dir: dy > dx * 2.0 ? "V" : (dx > dy * 2.0 ? "H" : "45°"),
        widthUm: len,
        targetNm: Number((len * 1000).toFixed(2))
      };
    }
  }
  if (bestMeas) return bestMeas;

  return { found: false, tone: "Line", dir: preferredDir || "H", widthUm: 0, targetNm: 130.0 };
}

function addCdSite(x, y, dir, targetNm, category, note, tone) {
  const defFov = parseFloat(document.getElementById("cdDefaultFov")?.value || "10") || 10;
  const defTol = parseFloat(document.getElementById("cdDefaultTol")?.value || "5") || 5;
  cdGuideSites.push({
    id: "CD" + String(cdGuideSites.length + 1).padStart(2, "0"),
    category: category || "Main Dense",
    x: Number(x) || 0,
    y: Number(y) || 0,
    dir: dir || "H",
    tone: tone || "Line",
    targetNm: Number(targetNm) > 0 ? Number(targetNm) : 130.0,
    tolNm: defTol,
    fovUm: defFov,
    note: note || ""
  });
  renumberCdSites();
  renderCdSitesTable();
  renderCanvas();
}

function remeasureCdSite(idx, preferredDir) {
  const s = cdGuideSites[idx];
  if (!s) return;
  const meas = measureCdAtPoint(s.x, s.y, preferredDir || "");
  if (meas.found) {
    s.dir = preferredDir || meas.dir;
    s.tone = meas.tone;
    s.targetNm = meas.targetNm;
    if (meas.widthUm > 0) {
      const defFov = parseFloat(document.getElementById("cdDefaultFov")?.value || "10") || 10;
      s.fovUm = Math.max(2, Math.min(100, Math.max(defFov, Math.ceil(meas.widthUm * 5))));
    }
  } else if (preferredDir) {
    s.dir = preferredDir;
  }
  renderCdSitesTable();
  renderCanvas();
}

function addCdSiteFromMeasurement(idx) {
  const m = measurements[idx];
  if (!m || (m.type !== "ruler" && m.type !== "oneedge") || !m.p1 || !m.p2) return;
  const cx = 0.5 * (m.p1.x + m.p2.x);
  const cy = 0.5 * (m.p1.y + m.p2.y);
  const dx = Math.abs(m.p2.x - m.p1.x);
  const dy = Math.abs(m.p2.y - m.p1.y);
  const distUm = Math.hypot(dx, dy);
  let dir = "H";
  if (dy > dx * 2.0) dir = "V";
  else if (dx > dy * 2.0) dir = "H";
  else dir = "45°";
  const fov = Math.max(2, Math.min(50, Math.ceil(distUm * 6)));
  const meas = measureCdAtPoint(cx, cy, dir === "45°" ? "" : dir);
  addCdSite(cx, cy, dir, Number((distUm * 1000).toFixed(2)), "Main Dense", "From Meas", meas.found ? meas.tone : "Line");
  cdGuideSites[cdGuideSites.length - 1].fovUm = fov;
  openCdGuideModal();
}

function addManualCdSite() {
  const bb = getCdRefBBox();
  const px = 0.5 * (bb[0] + bb[2]), py = 0.5 * (bb[1] + bb[3]);
  const meas = measureCdAtPoint(px, py);
  addCdSite(px, py, meas.dir, meas.targetNm, "Main Dense", "", meas.tone);
}

function importCdSitesFromMarkers() {
  if (!viewerMarkers.length) {
    alert("변환할 마커가 없습니다. 먼저 캔버스에 마커를 찍어주세요.");
    return;
  }
  const defFov = parseFloat(document.getElementById("cdDefaultFov")?.value || "10") || 10;
  for (const m of viewerMarkers) {
    const meas = measureCdAtPoint(m.x, m.y);
    addCdSite(m.x, m.y, meas.dir, meas.targetNm, m.type === "xor" ? "Hotspot" : "Main Dense", m.label || "", meas.tone);
    if (meas.found && meas.widthUm > 0) {
      cdGuideSites[cdGuideSites.length - 1].fovUm = Math.max(2, Math.min(100, Math.max(defFov, Math.ceil(meas.widthUm * 5))));
    }
  }
  renderCdSitesTable();
}

function autoSampleCdSites(count) {
  const bb = getCdRefBBox();
  const w = Math.max(1e-3, bb[2] - bb[0]);
  const h = Math.max(1e-3, bb[3] - bb[1]);
  const padX = w * 0.12, padY = h * 0.12;
  const x0 = bb[0] + padX, x1 = bb[2] - padX;
  const y0 = bb[1] + padY, y1 = bb[3] - padY;
  const cx = 0.5 * (bb[0] + bb[2]), cy = 0.5 * (bb[1] + bb[3]);

  const pts = [];
  if (count === 5) {
    pts.push([cx, cy, "Center"], [x0, y1, "Top-Left"], [x1, y1, "Top-Right"], [x0, y0, "Bot-Left"], [x1, y0, "Bot-Right"]);
  } else if (count === 9 || count === 25) {
    const n = (count === 9) ? 3 : 5;
    for (let r = n - 1; r >= 0; r--) {
      for (let c = 0; c < n; c++) {
        const px = x0 + (x1 - x0) * (c / (n - 1));
        const py = y0 + (y1 - y0) * (r / (n - 1));
        pts.push([px, py, `Grid(${c + 1},${n - r})`]);
      }
    }
  } else if (count === 13) {
    pts.push([cx, cy, "Center"]);
    const mx0 = 0.5 * (cx + x0), mx1 = 0.5 * (cx + x1);
    const my0 = 0.5 * (cy + y0), my1 = 0.5 * (cy + y1);
    pts.push([mx0, my1, "Mid-TL"], [mx1, my1, "Mid-TR"], [mx0, my0, "Mid-BL"], [mx1, my0, "Mid-BR"]);
    pts.push([cx, y1, "Top"], [cx, y0, "Bot"], [x0, cy, "Left"], [x1, cy, "Right"]);
    pts.push([x0, y1, "Corner-TL"], [x1, y1, "Corner-TR"], [x0, y0, "Corner-BL"], [x1, y0, "Corner-BR"]);
  }

  cdGuideSites = [];
  for (const [px, py, note] of pts) {
    const meas = measureCdAtPoint(px, py);
    addCdSite(px, py, meas.dir, meas.targetNm, "Main Dense", note, meas.tone);
  }
}

function clearCdSites() {
  cdGuideSites = [];
  renderCdSitesTable();
  renderCanvas();
}

function jumpToCdSite(idx) {
  const s = cdGuideSites[idx];
  if (!s) return;
  closeCdGuideModal();
  const rect = canvas.getBoundingClientRect();
  cam.x = s.x;
  cam.y = s.y;
  const fov = Math.max(2, s.fovUm || 10);
  cam.scale = Math.max(1, Math.min(2000, Math.min(rect.width / fov, rect.height / fov)));
  renderCanvas();
}

function removeCdSite(idx) {
  cdGuideSites.splice(idx, 1);
  renumberCdSites();
  renderCdSitesTable();
  renderCanvas();
}

function renderCdSitesTable() {
  const tb = document.getElementById("cdSitesBody");
  if (!tb) return;
  if (!cdGuideSites.length) {
    tb.innerHTML = '<tr><td colspan="12" class="muted" style="text-align:center;padding:14px;">측정 결과에서 [+ CD]를 누르거나 위 자동 배치(5/9/13/25-Pt) · 마커 변환을 클릭하세요.</td></tr>';
    return;
  }
  const cats = ["Main Dense", "Iso Line", "Iso Space", "Contact/Via", "Scribe TEG", "Hotspot"];
  tb.innerHTML = cdGuideSites.map((s, i) => {
    const out = computeCdExportCoord(s.x, s.y, s.targetNm);
    const catOpts = cats.map(c => `<option value="${c}" ${s.category === c ? "selected" : ""}>${c}</option>`).join("");
    return `<tr>
      <td><b style="color:#34d399;font-family:monospace;">${s.id}</b></td>
      <td><select style="padding:2px;font-size:11px;" onchange="cdGuideSites[${i}].category=this.value">${catOpts}</select></td>
      <td><input type="number" step="any" value="${s.x.toFixed(3)}" style="width:72px;padding:2px 4px;font-size:11px;" onchange="cdGuideSites[${i}].x=parseFloat(this.value)||0; remeasureCdSite(${i});" /></td>
      <td><input type="number" step="any" value="${s.y.toFixed(3)}" style="width:72px;padding:2px 4px;font-size:11px;" onchange="cdGuideSites[${i}].y=parseFloat(this.value)||0; remeasureCdSite(${i});" /></td>
      <td style="font-family:monospace;font-size:10.5px;color:#7dd3fc;">(${out.xOut.toFixed(2)}, ${out.yOut.toFixed(2)})</td>
      <td><select style="padding:2px;font-size:11px;" onchange="remeasureCdSite(${i}, this.value)">
        <option value="H" ${s.dir === "H" ? "selected" : ""}>H</option>
        <option value="V" ${s.dir === "V" ? "selected" : ""}>V</option>
        <option value="45°" ${s.dir === "45°" ? "selected" : ""}>45°</option>
      </select></td>
      <td><select style="padding:2px;font-size:11px;" onchange="cdGuideSites[${i}].tone=this.value">
        <option value="Line" ${s.tone === "Line" ? "selected" : ""}>Line</option>
        <option value="Space" ${s.tone === "Space" ? "selected" : ""}>Space</option>
      </select></td>
      <td><input type="number" step="any" value="${s.targetNm}" style="width:68px;padding:2px 4px;font-size:11px;" onchange="cdGuideSites[${i}].targetNm=parseFloat(this.value)||0; renderCdSitesTable();" /></td>
      <td><input type="number" step="any" value="${s.tolNm}" style="width:44px;padding:2px 4px;font-size:11px;" onchange="cdGuideSites[${i}].tolNm=parseFloat(this.value)||0;" /></td>
      <td><input type="number" step="any" value="${s.fovUm}" style="width:46px;padding:2px 4px;font-size:11px;" onchange="cdGuideSites[${i}].fovUm=parseFloat(this.value)||10;" /></td>
      <td><input type="text" value="${esc(s.note)}" style="width:86px;padding:2px 4px;font-size:11px;" onchange="cdGuideSites[${i}].note=this.value" /></td>
      <td><div class="row" style="gap:3px;">
        <button class="small" style="padding:1px 5px;font-size:10px;" onclick="remeasureCdSite(${i})" title="해당 좌표의 실제 도형 폭(CD) 자동 재측정">측정</button>
        <button class="small" style="padding:1px 5px;font-size:10px;" onclick="jumpToCdSite(${i})" title="도면 위치 보기">이동</button>
        <button class="danger small" style="padding:1px 5px;font-size:10px;" onclick="removeCdSite(${i})">×</button>
      </div></td>
    </tr>`;
  }).join("");
}

function renderLayoutSnapshotDataUrl(cx, cy, fovW, fovH, pxW, pxH, siteObj) {
  const c = document.createElement("canvas");
  c.width = pxW;
  c.height = pxH;
  const g = c.getContext("2d");
  g.fillStyle = "#060a12";
  g.fillRect(0, 0, pxW, pxH);

  const sc = Math.min((pxW - 16) / Math.max(1e-4, fovW), (pxH - 16) / Math.max(1e-4, fovH));
  const toSx = wx => pxW * 0.5 + (wx - cx) * sc;
  const toSy = wy => pxH * 0.5 - (wy - cy) * sc;
  const minX = cx - (pxW * 0.5) / sc, maxX = cx + (pxW * 0.5) / sc;
  const minY = cy - (pxH * 0.5) / sc, maxY = cy + (pxH * 0.5) / sc;

  // Draw visible vector polygons
  for (const L of overlayLayers) {
    if (!L.visible) continue;
    const snapPat = L.pattern || "solid";
    const snapFill = getLayerFillStyle(g, L.color || "#38bdf8", Math.min(0.65, L.opacity || 0.45), snapPat);
    if (snapFill) g.fillStyle = snapFill;
    g.strokeStyle = L.color || "#38bdf8";
    g.lineWidth = 1.0;
    for (const s of (L.shapes || [])) {
      if (s.length < 7) continue;
      let sMinX = s[1], sMaxX = s[1], sMinY = s[2], sMaxY = s[2];
      for (let i = 3; i + 1 < s.length; i += 2) {
        if (s[i] < sMinX) sMinX = s[i]; else if (s[i] > sMaxX) sMaxX = s[i];
        if (s[i + 1] < sMinY) sMinY = s[i + 1]; else if (s[i + 1] > sMaxY) sMaxY = s[i + 1];
      }
      if (sMaxX < minX || sMinX > maxX || sMaxY < minY || sMinY > maxY) continue;
      g.beginPath();
      g.moveTo(toSx(s[1]), toSy(s[2]));
      for (let i = 3; i + 1 < s.length; i += 2) g.lineTo(toSx(s[i]), toSy(s[i + 1]));
      g.closePath();
      if (snapFill) g.fill();
      g.stroke();
    }
  }

  if (siteObj) {
    const out = computeCdExportCoord(siteObj.x, siteObj.y, siteObj.targetNm);
    // Draw red measurement crosshair & direction arrow in center
    const mx = pxW * 0.5, my = pxH * 0.5;
    g.strokeStyle = "#f43f5e";
    g.lineWidth = 2.0;
    g.beginPath();
    if (siteObj.dir === "V") {
      g.moveTo(mx, my - 26); g.lineTo(mx, my + 26);
      g.moveTo(mx - 6, my - 20); g.lineTo(mx, my - 26); g.lineTo(mx + 6, my - 20);
      g.moveTo(mx - 6, my + 20); g.lineTo(mx, my + 26); g.lineTo(mx + 6, my + 20);
    } else if (siteObj.dir === "45°") {
      g.moveTo(mx - 20, my + 20); g.lineTo(mx + 20, my - 20);
    } else {
      g.moveTo(mx - 26, my); g.lineTo(mx + 26, my);
      g.moveTo(mx - 20, my - 6); g.lineTo(mx - 26, my); g.lineTo(mx - 20, my + 6);
      g.moveTo(mx + 20, my - 6); g.lineTo(mx + 26, my); g.lineTo(mx + 20, my + 6);
    }
    g.stroke();
    // Top badge: Site ID + Target Line Size + Direction + Tone
    g.fillStyle = "rgba(8,12,20,0.86)";
    g.fillRect(6, 6, pxW - 12, 18);
    g.fillStyle = "#fda4af";
    g.font = "bold 10.5px ui-monospace, monospace";
    g.fillText(`${siteObj.id} · ${out.targetMask.toFixed(1)}nm [${siteObj.dir}/${siteObj.tone}]`, 10, 19);
    // Bottom badge: Exact Coordinates + FOV
    g.fillStyle = "rgba(8,12,20,0.86)";
    g.fillRect(6, pxH - 22, pxW - 12, 17);
    g.fillStyle = "#7dd3fc";
    g.font = "10px ui-monospace, monospace";
    g.fillText(`(${out.xOut.toFixed(2)}, ${out.yOut.toFixed(2)}) µm · FOV ${siteObj.fovUm}µm`, 10, pxH - 10);
  } else {
    // Overview map: draw all CD pins with Coordinates + Line Size
    for (const s of cdGuideSites) {
      const out = computeCdExportCoord(s.x, s.y, s.targetNm);
      const sx = toSx(s.x), sy = toSy(s.y);
      g.strokeStyle = "#34d399";
      g.fillStyle = "rgba(52,211,153,0.35)";
      g.lineWidth = 1.6;
      g.beginPath();
      g.moveTo(sx, sy - 6); g.lineTo(sx + 6, sy); g.lineTo(sx, sy + 6); g.lineTo(sx - 6, sy);
      g.closePath();
      g.fill();
      g.stroke();
      const tag = `${s.id} (${out.xOut.toFixed(1)},${out.yOut.toFixed(1)}) ${out.targetMask.toFixed(0)}nm`;
      g.font = "bold 9.5px ui-monospace, monospace";
      const tw = g.measureText(tag).width + 6;
      g.fillStyle = "rgba(6,10,18,0.82)";
      g.fillRect(sx + 7, sy - 8, tw, 14);
      g.fillStyle = "#6ee7b7";
      g.fillText(tag, sx + 10, sy + 3);
    }
  }
  return c.toDataURL("image/png");
}

function exportCdGuideCsv() {
  if (!cdGuideSites.length) { alert("저장할 CD 포인트가 없습니다."); return; }
  const refMode = document.getElementById("cdRefMode")?.value || "gds";
  const originMode = document.getElementById("cdOriginMode")?.value || "asis";
  const scale = document.getElementById("cdScale")?.value || "4";
  const mirror = document.getElementById("cdMirror")?.value || "none";

  const lines = ["SiteID,RefMode,OriginMode,Scale,Mirror,Category,X_db_um,Y_db_um,X_out_um,Y_out_um,Dir,Tone,Target_1X_nm,Target_Mask_nm,Tol_nm,FOV_um,Note"];
  for (const s of cdGuideSites) {
    const out = computeCdExportCoord(s.x, s.y, s.targetNm);
    const note = String(s.note || "").replace(/"/g, '""');
    lines.push([
      s.id, refMode, originMode, scale + "X", mirror, `"${s.category}"`,
      s.x.toFixed(4), s.y.toFixed(4), out.xOut.toFixed(4), out.yOut.toFixed(4),
      s.dir, s.tone, out.target1x.toFixed(2), out.targetMask.toFixed(2),
      s.tolNm, s.fovUm, `"${note}"`
    ].join(","));
  }
  const baseName = buildDbLayerDateName(null, "CD_Guide");
  const blob = new Blob([lines.join("\n") + "\n"], { type: "text/csv;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = `${baseName}.csv`;
  a.click();
  URL.revokeObjectURL(a.href);
}

function buildCdGuideHtmlDoc(autoPrint) {
  const prod = (document.getElementById("cdProduct")?.value || "DBH_PRODUCT_A").trim();
  const layerName = (document.getElementById("cdLayerName")?.value || "L1:0").trim();
  const refMode = document.getElementById("cdRefMode")?.value || "gds";
  const originMode = document.getElementById("cdOriginMode")?.value || "asis";
  const scale = document.getElementById("cdScale")?.value || "4";
  const mirror = document.getElementById("cdMirror")?.value || "none";
  const refLabel = (refMode === "jobdeck") ? "Job Deck 기준 (Mask / Reticle)" : "GDS / OASIS 기준 (Wafer → Mask 환산)";

  const bb = getCdRefBBox();
  const ovW = Math.max(1, (bb[2] - bb[0]) * 1.15);
  const ovH = Math.max(1, (bb[3] - bb[1]) * 1.15);
  const overviewImg = renderLayoutSnapshotDataUrl(0.5 * (bb[0] + bb[2]), 0.5 * (bb[1] + bb[3]), ovW, ovH, 680, 460, null);

  const rowsHtml = cdGuideSites.map(s => {
    const out = computeCdExportCoord(s.x, s.y, s.targetNm);
    return `<tr>
      <td><b>${esc(s.id)}</b></td>
      <td>${esc(s.category)}</td>
      <td style="font-family:monospace;">(${out.xOut.toFixed(3)}, ${out.yOut.toFixed(3)})</td>
      <td style="font-family:monospace;color:#64748b;">(${s.x.toFixed(3)}, ${s.y.toFixed(3)})</td>
      <td>${esc(s.dir)}</td>
      <td>${esc(s.tone)}</td>
      <td><b>${out.targetMask.toFixed(2)} nm</b> <span style="color:#64748b;">(1X: ${out.target1x.toFixed(2)})</span></td>
      <td>±${s.tolNm} nm</td>
      <td>${esc(s.note)}</td>
    </tr>`;
  }).join("");

  const cardsHtml = cdGuideSites.map(s => {
    const out = computeCdExportCoord(s.x, s.y, s.targetNm);
    const fov = Math.max(1, s.fovUm || 10);
    const snap = renderLayoutSnapshotDataUrl(s.x, s.y, fov, fov, 280, 230, s);
    return `<div class="site-card">
      <img src="${snap}" alt="${esc(s.id)}" />
      <div class="site-meta">
        <div><b>${esc(s.id)}</b> — ${esc(s.category)} (${esc(s.dir)} / ${esc(s.tone)})</div>
        <div class="mono">Maskshop: (${out.xOut.toFixed(3)}, ${out.yOut.toFixed(3)}) µm</div>
        <div>Target: <b>${out.targetMask.toFixed(2)} nm</b> (±${s.tolNm} nm) ${s.note ? "· " + esc(s.note) : ""}</div>
      </div>
    </div>`;
  }).join("");

  const docBaseName = buildDbLayerDateName(null, "CD_Guide");
  return `<!DOCTYPE html><html lang="ko"><head><meta charset="utf-8">
<title>${esc(docBaseName)}</title>
<style>
  *{-webkit-print-color-adjust:exact;print-color-adjust:exact;box-sizing:border-box;}
  body{font-family:system-ui,-apple-system,sans-serif;background:#0b1120;color:#e2e8f0;margin:20px;}
  .doc{max-width:1040px;margin:0 auto;background:#111827;border:1px solid #263248;border-radius:10px;padding:22px;}
  h1{margin:0 0 6px;font-size:20px;color:#38bdf8;}
  .meta-bar{display:flex;flex-wrap:wrap;gap:14px;font-size:12px;color:#94a3b8;margin-bottom:14px;padding-bottom:10px;border-bottom:1px solid #263248;}
  .overview{text-align:center;margin-bottom:16px;}
  .overview img{max-width:100%;border:1px solid #263248;border-radius:8px;}
  table{width:100%;border-collapse:collapse;font-size:12px;margin-bottom:18px;}
  th,td{border:1px solid #263248;padding:6px 8px;text-align:left;}
  th{background:#0f172a;color:#94a3b8;}
  .cards{display:grid;grid-template-columns:repeat(3,1fr);gap:12px;}
  .site-card{background:#0b1120;border:1px solid #263248;border-radius:8px;overflow:hidden;break-inside:avoid;}
  .site-card img{width:100%;display:block;}
  .site-meta{padding:8px;font-size:11px;line-height:1.45;}
  .mono{font-family:ui-monospace,monospace;color:#7dd3fc;}
  footer{margin-top:18px;padding-top:10px;border-top:1px solid #263248;font-size:11px;color:#64748b;text-align:center;}
  @media print{@page{size:A4 landscape;margin:10mm;}body{background:#fff;color:#000;margin:0;}.doc{background:#fff;border:none;padding:4px;}th{background:#f1f5f9;color:#0f172a;}td,th{border-color:#cbd5e1;}.site-card{background:#fff;border-color:#cbd5e1;}.mono{color:#0369a1;}}
</style></head><body><div class="doc">
  <h1>Mask Studio — Maskshop CD Map Guide</h1>
  <div class="meta-bar">
    <span>Product: <b>${esc(prod)}</b></span>
    <span>Layer: <b>${esc(layerName)}</b></span>
    <span>Ref DB: <b>${esc(refLabel)}</b></span>
    <span>Origin: <b>${esc(originMode)}</b></span>
    <span>Scale / Mirror: <b>${esc(scale)}X / ${esc(mirror)}</b></span>
    <span>Total Sites: <b>${cdGuideSites.length}</b></span>
    <span>Date: <b>${new Date().toISOString().slice(0, 10)}</b></span>
  </div>
  <div class="overview"><img src="${overviewImg}" alt="CD Overview Map" /></div>
  <table>
    <thead><tr><th>Site</th><th>Category</th><th>Maskshop 전달 좌표 (µm)</th><th>원본 DB 좌표 (µm)</th><th>Dir</th><th>Tone</th><th>Target CD</th><th>Tol</th><th>Note</th></tr></thead>
    <tbody>${rowsHtml}</tbody>
  </table>
  <h3 style="margin:0 0 10px;color:#38bdf8;font-size:14px;">포인트별 확대 측정 위치 가이드 (Local Layout Snapshots)</h3>
  <div class="cards">${cardsHtml}</div>
  <footer>Copyright © 2026 DB HiTek Mask팀 서정민 (jungmin.seo@dbhitek.com / sejm21@gmail.com) · Mask Studio</footer>
</div>${autoPrint ? "<script>window.onload=function(){setTimeout(function(){window.print();},250);};<" + "/script>" : ""}</body></html>`;
}

function exportCdGuideHtml() {
  if (!cdGuideSites.length) { alert("출력할 CD 포인트가 없습니다."); return; }
  const baseName = buildDbLayerDateName(null, "CD_Guide");
  const html = buildCdGuideHtmlDoc(false);
  const blob = new Blob([html], { type: "text/html;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = `${baseName}.html`;
  a.click();
  URL.revokeObjectURL(a.href);
}

function printCdGuidePdf() {
  if (!cdGuideSites.length) { alert("PDF로 저장할 CD 포인트가 없습니다."); return; }
  const html = buildCdGuideHtmlDoc(true);
  const win = window.open("", "_blank");
  if (!win) {
    alert("팝업이 차단되었습니다. HTML 저장 후 브라우저에서 Ctrl+P(PDF로 저장)를 사용해 주세요.");
    exportCdGuideHtml();
    return;
  }
  win.document.open();
  win.document.write(html);
  win.document.close();
}

// ==================== VIEWER SIMPLE LAYER & SHAPE EDITING ====================
let editUndoStack = [];
let editRedoStack = [];

function recomputeLayerStats(L) {
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity, area = 0;
  for (const s of (L.shapes || [])) {
    if (s.length < 7) continue;
    let a2 = 0;
    const n = (s.length - 1) >> 1;
    for (let i = 0; i < n; i++) {
      const x1 = s[1 + i * 2], y1 = s[2 + i * 2];
      const j = (i + 1) % n;
      const x2 = s[1 + j * 2], y2 = s[2 + j * 2];
      if (x1 < minX) minX = x1; if (x1 > maxX) maxX = x1;
      if (y1 < minY) minY = y1; if (y1 > maxY) maxY = y1;
      a2 += (x1 * y2 - x2 * y1);
    }
    area += Math.abs(a2) * 0.5;
  }
  L.bbox_um = isFinite(minX) ? [minX, minY, maxX, maxY] : [0, 0, 0, 0];
  L.pattern_area_um2 = area;
  L.shape_count = (L.shapes || []).length;
}

function serializeLayerShapesPlain(L) {
  const sc = L.scaleFactor || 1.0, dx = L.shiftX || 0.0, dy = L.shiftY || 0.0;
  const lines = [];
  for (const s of (L.shapes || [])) {
    if (s.length < 7) continue;
    const coords = [];
    for (let i = 1; i + 1 < s.length; i += 2) {
      // Store un-shifted base coords so backend matches viewer transform cleanly
      coords.push(((s[i] - dx) / sc).toFixed(6));
      coords.push(((s[i + 1] - dy) / sc).toFixed(6));
    }
    lines.push(coords.join(","));
  }
  return lines.join("\n");
}

let cellViewDirty = false;

async function syncLayerToServer(L) {
  recomputeLayerStats(L);
  // If descended inside a cell, mark cell view dirty rather than overwriting Top session_layers!
  if (typeof cellViewStack !== "undefined" && cellViewStack.length > 0) {
    cellViewDirty = true;
    const btn = document.getElementById("btnSaveCellEdits");
    if (btn) btn.textContent = "💾 셀 변경 적용 *";
    return;
  }
  const qs = new URLSearchParams({
    id: String(L.id),
    layer: String(L.layer),
    dt: String(L.datatype),
    name: L.name || ""
  });
  await fetch("/api/edit/sync-layer?" + qs.toString(), {
    method: "POST",
    headers: { "Content-Type": "text/plain" },
    body: serializeLayerShapesPlain(L)
  });
}

async function ensureOrCreateLayer(layerNum, dt, nameHint) {
  const lnum = parseInt(layerNum, 10);
  const ldt = parseInt(dt, 10) || 0;
  if (!isFinite(lnum)) return null;
  let existing = overlayLayers.find(L => Number(L.layer) === lnum && Number(L.datatype) === ldt);
  if (existing) {
    existing.visible = true;
    return existing;
  }
  const lname = nameHint || `L${lnum}:${ldt}`;
  if (typeof cellViewStack !== "undefined" && cellViewStack.length > 0) {
    // Inside a descended cell: create local editable layer in current cell view
    const curCell = cellViewStack[cellViewStack.length - 1].cellName;
    const newL = {
      id: -1 - overlayLayers.length,
      name: lname,
      source_file: curCell,
      source_format: "gds",
      layer: lnum,
      datatype: ldt,
      address_unit_um: 0.001,
      stripe_height_um: 0,
      num_stripes: 0,
      origin_um: [0, 0],
      plate_size_um: 0,
      bbox_um: [0, 0, 0, 0],
      pattern_area_um2: 0,
      total_shapes: 0,
      shapes: [],
      depths: [],
      color: LAYER_COLORS[overlayLayers.length % LAYER_COLORS.length],
      pattern: "solid",
      opacity: 0.5,
      visible: true,
      shiftX: 0, shiftY: 0, scaleFactor: 1.0,
      dbGroupId: nextDbInstanceId++,
      displaySourceFile: `[CELL] ${curCell}`
    };
    overlayLayers.push(newL);
    cellViewDirty = true;
    const btn = document.getElementById("btnSaveCellEdits");
    if (btn) btn.textContent = "💾 셀 변경 적용 *";
    renderLayerSidebar();
    return newL;
  }
  // Top level: create on backend via /api/edit/sync-layer?id=new
  const qs = new URLSearchParams({ id: "new", layer: String(lnum), dt: String(ldt), name: lname });
  const resp = await fetch("/api/edit/sync-layer?" + qs.toString(), {
    method: "POST", headers: { "Content-Type": "text/plain" }, body: ""
  });
  const data = await resp.json();
  if (!resp.ok || !data.layers || !data.layers.length) {
    alert("새 레이어 생성 오류: " + (data.error || "failed"));
    return null;
  }
  appendOverlayLayers(data.layers, false);
  return overlayLayers[overlayLayers.length - 1];
}

async function addNewLayerQuick() {
  const inp = prompt("추가할 새 레이어 번호를 입력하세요 (형식: Layer 또는 Layer:DT, 예: 50 또는 100:1)", "50:0");
  if (!inp) return;
  const parts = inp.trim().split(/[:,\s]+/).filter(Boolean);
  const lnum = parseInt(parts[0], 10);
  const ldt = parts.length > 1 ? (parseInt(parts[1], 10) || 0) : 0;
  if (!isFinite(lnum)) { alert("유효한 Layer 번호를 입력하세요."); return; }
  const L = await ensureOrCreateLayer(lnum, ldt, `L${lnum}:${ldt}`);
  if (!L) return;
  const idx = overlayLayers.indexOf(L);
  syncEditActiveLayerDropdown();
  const sel = document.getElementById("editActiveLayer");
  if (sel && idx >= 0) sel.value = String(idx);
  renderCanvas();
}

async function saveDescendedCellEdits() {
  if (!cellViewStack.length) return;
  const topCtx = cellViewStack[cellViewStack.length - 1];
  const lines = [];
  for (const L of overlayLayers) {
    const lnum = Number(L.layer) || 0;
    const ldt = Number(L.datatype) || 0;
    for (const s of (L.shapes || [])) {
      if (s.length < 7) continue;
      const pts = [];
      for (let i = 1; i + 1 < s.length; i += 2) pts.push(`${s[i].toFixed(6)},${s[i + 1].toFixed(6)}`);
      lines.push(`${lnum}:${ldt}:${pts.join(",")}`);
    }
  }
  const qs = new URLSearchParams({ file: topCtx.source_file || "", cell: topCtx.cellName });
  const resp = await fetch("/api/cell-edit-save?" + qs.toString(), {
    method: "POST", headers: { "Content-Type": "text/plain" }, body: lines.join("\n")
  });
  const data = await resp.json();
  if (!resp.ok) { alert("셀 변경 저장 오류: " + (data.error || "failed")); return; }

  // Update saved Top-level layers for this file so Top reflects all updated cell instances!
  const rootSnap = cellViewStack[0];
  const srcFile = data.source_file || topCtx.source_file;
  const kept = (rootSnap.savedLayers || []).filter(L => (L.source_file || L.name) !== srcFile);
  const refreshed = (data.layers || []).map((L, i) => {
    const oldMatch = (rootSnap.savedLayers || []).find(o => (o.source_file || o.name) === srcFile && o.layer === L.layer && o.datatype === L.datatype);
    L.color = oldMatch ? oldMatch.color : LAYER_COLORS[(kept.length + i) % LAYER_COLORS.length];
    L.pattern = oldMatch ? (oldMatch.pattern || "solid") : "solid";
    L.opacity = oldMatch ? oldMatch.opacity : 0.45;
    L.visible = oldMatch ? oldMatch.visible : true;
    L.shiftX = 0; L.shiftY = 0; L.scaleFactor = 1.0;
    L.dbGroupId = oldMatch ? oldMatch.dbGroupId : (nextDbInstanceId++);
    L.displaySourceFile = oldMatch ? oldMatch.displaySourceFile : (L.source_file || srcFile);
    return L;
  });
  rootSnap.savedLayers = [...kept, ...refreshed];

  if (data.hierarchy) registerCellHierarchy(data.hierarchy);
  else if (data.cell_info) {
    const ch = cellHierarchies.find(h => h.source_file === "CUSTOM_CELLS");
    if (ch && ch.cells[data.cell_info.name]) {
      ch.cells[data.cell_info.name].shapes = data.cell_info.shapes;
      ch.cells[data.cell_info.name].bboxes = data.cell_info.bboxes || [];
      renderCellHierarchyTree();
    }
  }
  cellViewDirty = false;
  const btn = document.getElementById("btnSaveCellEdits");
  if (btn) btn.textContent = "💾 셀 변경 적용 ✓";
  const stEl = document.getElementById("statusMove");
  if (stEl) stEl.textContent = `셀 [${topCtx.cellName}] 변경사항이 Top 모든 인스턴스에 반영되었습니다.`;
}

// ==================== F3 PROPERTIES & COORDINATE POLYGON DRAW ====================
function switchF3Tab(tab) {
  for (const [k, bid, pid] of [
    ["shape", "f3BtnTabShape", "f3TabShape"],
    ["layer", "f3BtnTabLayer", "f3TabLayer"],
    ["draw",  "f3BtnTabDraw",  "f3TabDraw"]
  ]) {
    const b = document.getElementById(bid), p = document.getElementById(pid);
    if (b) b.classList.toggle("primary", k === tab);
    if (p) p.classList.toggle("hidden", k !== tab);
  }
}

function openF3PropsModal(preferredTab) {
  const modal = document.getElementById("f3PropsModal");
  if (!modal) return;
  // Populate Tab 1 (Selected Shape)
  const hasShape = !!(selectedShape && selectedShape.shape);
  document.getElementById("f3NoShapeMsg")?.classList.toggle("hidden", hasShape);
  document.getElementById("f3ShapeForm")?.classList.toggle("hidden", !hasShape);
  if (hasShape) {
    const L = selectedShape.layer, s = selectedShape.shape;
    const c = getSelectedShapeCenter(s);
    document.getElementById("f3ShLayer").value = L.layer ?? 1;
    document.getElementById("f3ShDt").value = L.datatype ?? 0;
    document.getElementById("f3ShCx").value = c.cx.toFixed(4);
    document.getElementById("f3ShCy").value = c.cy.toFixed(4);
    document.getElementById("f3ShW").value = c.w.toFixed(4);
    document.getElementById("f3ShH").value = c.h.toFixed(4);
    document.getElementById("f3ShDx").value = "0";
    document.getElementById("f3ShDy").value = "0";
    const vLines = [];
    for (let i = 1; i + 1 < s.length; i += 2) vLines.push(`${s[i].toFixed(4)}, ${s[i + 1].toFixed(4)}`);
    document.getElementById("f3ShVerts").value = vLines.join("\n");
  }

  // Populate Tab 2 (Layer / Cell)
  const lsel = document.getElementById("f3LayerSel");
  if (lsel) {
    if (!overlayLayers.length) {
      lsel.innerHTML = '<option value="">(열린 레이어 없음)</option>';
    } else {
      lsel.innerHTML = overlayLayers.map((L, i) =>
        `<option value="${i}">[#${i + 1}] L${L.layer}:${L.datatype} — ${esc(L.displaySourceFile || L.source_file || L.name)} (${L.shapes.length}개)</option>`
      ).join("");
      const defIdx = (hasShape && overlayLayers.indexOf(selectedShape.layer) >= 0) ? overlayLayers.indexOf(selectedShape.layer) : 0;
      lsel.value = String(defIdx);
    }
    onF3LayerSelectChange();
  }
  const cbox = document.getElementById("f3CellContextBox");
  if (cbox) {
    if (cellViewStack.length > 0) {
      const cur = cellViewStack[cellViewStack.length - 1];
      cbox.innerHTML = `<div><b>현재 진입 중인 셀:</b> <span style="color:#7dd3fc;font-family:monospace;">${esc(cur.cellName)}</span> (${esc(cur.source_file)})</div>
        <div class="row" style="gap:6px;margin-top:6px;">
          <button class="success small" onclick="saveDescendedCellEdits()">💾 셀 변경 적용</button>
          <button class="small" onclick="closeF3PropsModal(); locateCurrentCellInTop();">📍 Top 위치 보기</button>
          <button class="small" onclick="closeF3PropsModal(); returnToTopCell();">🏠 Top 복귀</button>
        </div>`;
    } else {
      cbox.innerHTML = `<div class="muted">현재 Top 레벨 보기 중입니다. <button class="small" style="margin-left:6px;" onclick="closeF3PropsModal(); openCellDisplayModal();">셀 디스플레이 열기</button></div>`;
    }
  }

  // Populate Tab 3 (Draw by Coordinates) default Layer:DT
  const activeSel = document.getElementById("editActiveLayer");
  const curL = (hasShape ? selectedShape.layer : (activeSel && activeSel.value !== "" ? overlayLayers[Number(activeSel.value)] : overlayLayers[0]));
  if (curL) {
    document.getElementById("f3DrawLayer").value = curL.layer ?? 1;
    document.getElementById("f3DrawDt").value = curL.datatype ?? 0;
  }
  onF3DrawModeChange();

  const tab = preferredTab || (hasShape ? "shape" : (overlayLayers.length ? "layer" : "draw"));
  switchF3Tab(tab);
  modal.classList.remove("hidden");
}

function closeF3PropsModal() {
  document.getElementById("f3PropsModal")?.classList.add("hidden");
}

function onF3LayerSelectChange() {
  const idx = parseInt(document.getElementById("f3LayerSel")?.value || "-1", 10);
  const L = overlayLayers[idx];
  if (!L) return;
  document.getElementById("f3LayNum").value = L.layer ?? 1;
  document.getElementById("f3LayDt").value = L.datatype ?? 0;
  document.getElementById("f3LayName").value = L.name || "";
  document.getElementById("f3LayDx").value = "0";
  document.getElementById("f3LayDy").value = "0";
}

function applyF3ShapeDelta() {
  const dx = parseFloat(document.getElementById("f3ShDx")?.value || "0") || 0;
  const dy = parseFloat(document.getElementById("f3ShDy")?.value || "0") || 0;
  if (dx === 0 && dy === 0) return;
  const cxEl = document.getElementById("f3ShCx"), cyEl = document.getElementById("f3ShCy");
  if (cxEl) cxEl.value = (parseFloat(cxEl.value || "0") + dx).toFixed(4);
  if (cyEl) cyEl.value = (parseFloat(cyEl.value || "0") + dy).toFixed(4);
  const ta = document.getElementById("f3ShVerts");
  if (ta) {
    const shifted = ta.value.split(/\r?\n/).map(ln => {
      const p = ln.trim().split(/[,\s]+/).filter(Boolean).map(Number);
      return (p.length >= 2 && isFinite(p[0]) && isFinite(p[1])) ? `${(p[0] + dx).toFixed(4)}, ${(p[1] + dy).toFixed(4)}` : ln;
    }).join("\n");
    ta.value = shifted;
  }
  document.getElementById("f3ShDx").value = "0";
  document.getElementById("f3ShDy").value = "0";
}

async function applyF3ShapeProps() {
  if (!selectedShape || !selectedShape.shape) return;
  const oldL = selectedShape.layer;
  const s = selectedShape.shape;
  const newLayerNum = parseInt(document.getElementById("f3ShLayer")?.value || "1", 10);
  const newDt = parseInt(document.getElementById("f3ShDt")?.value || "0", 10) || 0;

  // Parse vertex list
  const rawVerts = (document.getElementById("f3ShVerts")?.value || "").trim();
  const parsedPts = [];
  for (const ln of rawVerts.split(/\r?\n/)) {
    const nums = ln.trim().split(/[,\s]+/).filter(Boolean).map(Number);
    for (let i = 0; i + 1 < nums.length; i += 2) {
      if (isFinite(nums[i]) && isFinite(nums[i + 1])) parsedPts.push([nums[i], nums[i + 1]]);
    }
  }
  if (parsedPts.length < 3) { alert("최소 3개 이상의 유효한 꼭짓점 좌표가 필요합니다."); return; }

  // Apply Center / Size adjustment if user changed Cx/Cy/W/H relative to parsedPts bbox
  let x0 = Infinity, y0 = Infinity, x1 = -Infinity, y1 = -Infinity;
  for (const [px, py] of parsedPts) {
    if (px < x0) x0 = px; if (px > x1) x1 = px;
    if (py < y0) y0 = py; if (py > y1) y1 = py;
  }
  const curCx = 0.5 * (x0 + x1), curCy = 0.5 * (y0 + y1);
  const curW = Math.max(1e-9, x1 - x0), curH = Math.max(1e-9, y1 - y0);
  const tgtCx = parseFloat(document.getElementById("f3ShCx")?.value);
  const tgtCy = parseFloat(document.getElementById("f3ShCy")?.value);
  const tgtW = parseFloat(document.getElementById("f3ShW")?.value);
  const tgtH = parseFloat(document.getElementById("f3ShH")?.value);
  const sx = (isFinite(tgtW) && tgtW > 1e-6 && Math.abs(tgtW - curW) > 1e-4) ? (tgtW / curW) : 1.0;
  const sy = (isFinite(tgtH) && tgtH > 1e-6 && Math.abs(tgtH - curH) > 1e-4) ? (tgtH / curH) : 1.0;
  const offX = (isFinite(tgtCx) && Math.abs(tgtCx - curCx) > 1e-4) ? (tgtCx - curCx) : 0.0;
  const offY = (isFinite(tgtCy) && Math.abs(tgtCy - curCy) > 1e-4) ? (tgtCy - curCy) : 0.0;

  pushLayerUndo();
  const updated = [s[0] ?? 3];
  for (const [px, py] of parsedPts) {
    updated.push(curCx + (px - curCx) * sx + offX, curCy + (py - curCy) * sy + offY);
  }
  const sIdx = oldL.shapes.indexOf(s);
  if (sIdx >= 0) oldL.shapes[sIdx] = updated;
  selectedShape.shape = updated;

  // Move to new Layer:DT if changed
  if (isFinite(newLayerNum) && (Number(oldL.layer) !== newLayerNum || Number(oldL.datatype) !== newDt)) {
    const dstL = await ensureOrCreateLayer(newLayerNum, newDt, `L${newLayerNum}:${newDt}`);
    if (dstL && dstL !== oldL && sIdx >= 0) {
      oldL.shapes.splice(sIdx, 1);
      dstL.shapes.push(updated);
      selectedShape.layer = dstL;
      await syncLayerToServer(oldL);
      await syncLayerToServer(dstL);
    } else {
      await syncLayerToServer(oldL);
    }
  } else {
    await syncLayerToServer(oldL);
  }
  renderInspectHud();
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
  closeF3PropsModal();
}

async function applyF3LayerProps(moveWholeDb) {
  const idx = parseInt(document.getElementById("f3LayerSel")?.value || "-1", 10);
  const L = overlayLayers[idx];
  if (!L) { alert("대상 레이어가 없습니다."); return; }
  const dx = parseFloat(document.getElementById("f3LayDx")?.value || "0") || 0;
  const dy = parseFloat(document.getElementById("f3LayDy")?.value || "0") || 0;

  if (moveWholeDb) {
    if (dx !== 0 || dy !== 0) applyGroupDelta(getGroupKey(L), dx, dy);
    closeF3PropsModal();
    return;
  }

  const newNum = parseInt(document.getElementById("f3LayNum")?.value || String(L.layer), 10);
  const newDt = parseInt(document.getElementById("f3LayDt")?.value || String(L.datatype), 10) || 0;
  const newName = (document.getElementById("f3LayName")?.value || L.name || "").trim();
  pushLayerUndo();
  if (isFinite(newNum)) L.layer = newNum;
  L.datatype = newDt;
  if (newName) L.name = newName;
  if (dx !== 0 || dy !== 0) {
    for (const s of (L.shapes || [])) {
      for (let i = 1; i + 1 < s.length; i += 2) { s[i] += dx; s[i + 1] += dy; }
    }
  }
  await syncLayerToServer(L);
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
  closeF3PropsModal();
}

function onF3DrawModeChange() {
  const mode = document.getElementById("f3DrawMode")?.value || "poly";
  document.getElementById("f3DrawPolyBox")?.classList.toggle("hidden", mode !== "poly");
  document.getElementById("f3DrawRectBox")?.classList.toggle("hidden", mode === "poly");
  if (mode === "rect_wh") {
    document.getElementById("f3DrLbl1").textContent = "센터 Cx (µm)";
    document.getElementById("f3DrLbl2").textContent = "센터 Cy (µm)";
    document.getElementById("f3DrLbl3").textContent = "폭 W (µm)";
    document.getElementById("f3DrLbl4").textContent = "높이 H (µm)";
  } else {
    document.getElementById("f3DrLbl1").textContent = "X1 (µm)";
    document.getElementById("f3DrLbl2").textContent = "Y1 (µm)";
    document.getElementById("f3DrLbl3").textContent = "X2 (µm)";
    document.getElementById("f3DrLbl4").textContent = "Y2 (µm)";
  }
}

async function createF3CoordShape() {
  const lnum = parseInt(document.getElementById("f3DrawLayer")?.value || "1", 10);
  const ldt = parseInt(document.getElementById("f3DrawDt")?.value || "0", 10) || 0;
  const mode = document.getElementById("f3DrawMode")?.value || "poly";
  let pts = [];
  if (mode === "poly") {
    const raw = (document.getElementById("f3DrawPolyCoords")?.value || "").trim();
    const nums = raw.split(/[\s,;]+/).filter(Boolean).map(Number);
    for (let i = 0; i + 1 < nums.length; i += 2) {
      if (isFinite(nums[i]) && isFinite(nums[i + 1])) pts.push({ x: nums[i], y: nums[i + 1] });
    }
    if (pts.length < 3) { alert("폴리곤을 그리려면 최소 3개 이상의 (x, y) 좌표가 필요합니다."); return; }
  } else if (mode === "rect") {
    const x1 = parseFloat(document.getElementById("f3DrV1")?.value || "0");
    const y1 = parseFloat(document.getElementById("f3DrV2")?.value || "0");
    const x2 = parseFloat(document.getElementById("f3DrV3")?.value || "10");
    const y2 = parseFloat(document.getElementById("f3DrV4")?.value || "10");
    if (![x1, y1, x2, y2].every(isFinite) || Math.abs(x2 - x1) < 1e-9 || Math.abs(y2 - y1) < 1e-9) {
      alert("유효한 사각형 좌표를 입력하세요."); return;
    }
    pts = [{ x: Math.min(x1, x2), y: Math.min(y1, y2) }, { x: Math.max(x1, x2), y: Math.min(y1, y2) },
           { x: Math.max(x1, x2), y: Math.max(y1, y2) }, { x: Math.min(x1, x2), y: Math.max(y1, y2) }];
  } else {
    const cx = parseFloat(document.getElementById("f3DrV1")?.value || "0");
    const cy = parseFloat(document.getElementById("f3DrV2")?.value || "0");
    const w = parseFloat(document.getElementById("f3DrV3")?.value || "10");
    const h = parseFloat(document.getElementById("f3DrV4")?.value || "10");
    if (![cx, cy, w, h].every(isFinite) || w <= 0 || h <= 0) {
      alert("유효한 센터 좌표와 양수 폭/높이를 입력하세요."); return;
    }
    pts = [{ x: cx - w * 0.5, y: cy - h * 0.5 }, { x: cx + w * 0.5, y: cy - h * 0.5 },
           { x: cx + w * 0.5, y: cy + h * 0.5 }, { x: cx - w * 0.5, y: cy + h * 0.5 }];
  }

  const target = await ensureOrCreateLayer(lnum, ldt, `L${lnum}:${ldt}`);
  if (!target) return;
  const flat = [3];
  for (const p of pts) flat.push(p.x, p.y);
  pushLayerUndo();
  target.shapes.push(flat);
  selectedShape = { layer: target, shape: flat };
  await syncLayerToServer(target);
  renderInspectHud();
  renderLayerSidebar();
  recalcDensity();
  closeF3PropsModal();
  // Center camera on newly created shape
  const c = getSelectedShapeCenter(flat);
  cam.x = c.cx; cam.y = c.cy;
  renderCanvas();
}

function snapshotLayersState() {
  return overlayLayers.map(L => ({
    id: L.id, layer: L.layer, datatype: L.datatype, name: L.name,
    shapes: (L.shapes || []).map(s => s.slice())
  }));
}

function pushLayerUndo() {
  editUndoStack.push(snapshotLayersState());
  if (editUndoStack.length > 30) editUndoStack.shift();
  editRedoStack = [];
}

async function restoreLayersSnapshot(snap) {
  if (!snap) return;
  for (const item of snap) {
    const L = overlayLayers.find(x => x.id === item.id);
    if (!L) continue;
    L.layer = item.layer;
    L.datatype = item.datatype;
    L.name = item.name;
    L.shapes = item.shapes.map(s => s.slice());
    await syncLayerToServer(L);
  }
  clearSelectedShape();
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

async function undoLayerEdit() {
  if (!editUndoStack.length) return;
  editRedoStack.push(snapshotLayersState());
  await restoreLayersSnapshot(editUndoStack.pop());
}

async function redoLayerEdit() {
  if (!editRedoStack.length) return;
  editUndoStack.push(snapshotLayersState());
  await restoreLayersSnapshot(editRedoStack.pop());
}

async function deleteSelectedShape() {
  if (!selectedShape || !selectedShape.layer) return;
  const L = selectedShape.layer;
  const idx = L.shapes.indexOf(selectedShape.shape);
  if (idx < 0) return;
  pushLayerUndo();
  L.shapes.splice(idx, 1);
  clearSelectedShape();
  await syncLayerToServer(L);
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

async function moveOrDupSelectedShape(isDuplicate) {
  if (!selectedShape || !selectedShape.layer) return;
  const dx = parseFloat(document.getElementById("hudMoveDx")?.value || "0") || 0;
  const dy = parseFloat(document.getElementById("hudMoveDy")?.value || "0") || 0;
  if (!isDuplicate && dx === 0 && dy === 0) return;
  const L = selectedShape.layer;
  const orig = selectedShape.shape;
  pushLayerUndo();
  const target = isDuplicate ? orig.slice() : orig;
  for (let i = 1; i + 1 < target.length; i += 2) {
    target[i] += dx;
    target[i + 1] += dy;
  }
  if (isDuplicate) L.shapes.push(target);
  selectedShape = pickShapeAt((selectedShape.minX + selectedShape.maxX) * 0.5 + dx,
                              (selectedShape.minY + selectedShape.maxY) * 0.5 + dy);
  await syncLayerToServer(L);
  renderInspectHud();
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

async function moveSelectedShapeToLayer() {
  if (!selectedShape || !selectedShape.layer) return;
  const tIdx = parseInt(document.getElementById("hudTargetLayer")?.value || "-1", 10);
  const dst = overlayLayers[tIdx];
  const src = selectedShape.layer;
  if (!dst || dst === src) return;
  const idx = src.shapes.indexOf(selectedShape.shape);
  if (idx < 0) return;
  pushLayerUndo();
  const [moved] = src.shapes.splice(idx, 1);
  dst.shapes.push(moved);
  selectedShape.layer = dst;
  await syncLayerToServer(src);
  await syncLayerToServer(dst);
  renderInspectHud();
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

async function commitDrawnPolygon(pts) {
  if (!pts || pts.length < 3) return;
  const flat = [3];
  for (const p of pts) { flat.push(p.x, p.y); }
  const selEl = document.getElementById("editActiveLayer");
  let target = (selEl && selEl.value !== "") ? overlayLayers[Number(selEl.value)] : null;
  if (!target) target = overlayLayers.find(L => L.visible);
  if (!target) {
    // Create a brand new editable layer on server if canvas is empty
    const body = pts.map(p => `${p.x.toFixed(6)},${p.y.toFixed(6)}`).join(",");
    const resp = await fetch("/api/edit/sync-layer?id=new&layer=1&dt=0&name=EDIT_L1:0", {
      method: "POST", headers: { "Content-Type": "text/plain" }, body
    });
    const data = await resp.json();
    if (resp.ok && data.layers) appendOverlayLayers(data.layers, false);
    return;
  }
  pushLayerUndo();
  target.shapes.push(flat);
  selectedShape = { layer: target, shape: flat };
  await syncLayerToServer(target);
  renderInspectHud();
  renderLayerSidebar();
  recalcDensity();
  renderCanvas();
}

function openLayerEditModal() {
  if (!overlayLayers.length) {
    alert("편집할 레이어가 없습니다. 먼저 파일을 열거나 사각형 [B]로 도형을 그려주세요.");
    return;
  }
  const selA = document.getElementById("leTargetLayer");
  const selB = document.getElementById("leLayerB");
  const opts = overlayLayers.map((L, i) =>
    `<option value="${i}">[#${i + 1}] L${L.layer}:${L.datatype} — ${esc(L.source_file || L.name)} (${L.shapes.length}개)</option>`
  ).join("");
  if (selA) selA.innerHTML = opts;
  if (selB) selB.innerHTML = opts;
  if (selB && overlayLayers.length > 1) selB.value = "1";
  onLeTargetChange();
  loadHostCpuInfo();
  document.getElementById("layerEditModal")?.classList.remove("hidden");
}

function closeLayerEditModal() {
  document.getElementById("layerEditModal")?.classList.add("hidden");
}

function onLeTargetChange() {
  const idx = parseInt(document.getElementById("leTargetLayer")?.value || "0", 10);
  const L = overlayLayers[idx];
  if (!L) return;
  document.getElementById("leNewLayer").value = String(L.layer);
  document.getElementById("leNewDt").value = String(L.datatype);
  if (L.bbox_um && L.bbox_um.length === 4) {
    document.getElementById("leClipX0").value = L.bbox_um[0].toFixed(3);
    document.getElementById("leClipY0").value = L.bbox_um[1].toFixed(3);
    document.getElementById("leClipX1").value = L.bbox_um[2].toFixed(3);
    document.getElementById("leClipY1").value = L.bbox_um[3].toFixed(3);
  }
}

async function runLayerRemap() {
  const idx = parseInt(document.getElementById("leTargetLayer")?.value || "0", 10);
  const L = overlayLayers[idx];
  if (!L) return;
  const nl = parseInt(document.getElementById("leNewLayer")?.value || "1", 10);
  const ndt = parseInt(document.getElementById("leNewDt")?.value || "0", 10);
  pushLayerUndo();
  L.layer = isFinite(nl) ? nl : L.layer;
  L.datatype = isFinite(ndt) ? ndt : L.datatype;
  await syncLayerToServer(L);
  renderLayerSidebar();
  openLayerEditModal();
  renderCanvas();
}

async function runLayerDuplicate() {
  const idx = parseInt(document.getElementById("leTargetLayer")?.value || "0", 10);
  const L = overlayLayers[idx];
  if (!L) return;
  const nl = parseInt(document.getElementById("leNewLayer")?.value || String(L.layer), 10);
  const ndt = parseInt(document.getElementById("leNewDt")?.value || String(L.datatype), 10);
  const qs = new URLSearchParams({
    id: "new", layer: String(nl), dt: String(ndt),
    name: `${L.name} (Copy)`, source_file: L.source_file || "EDITED_DB", source_format: "gds"
  });
  const resp = await fetch("/api/edit/sync-layer?" + qs.toString(), {
    method: "POST", headers: { "Content-Type": "text/plain" }, body: serializeLayerShapesPlain(L)
  });
  const data = await resp.json();
  if (!resp.ok) { alert("복제 실패: " + (data.error || resp.status)); return; }
  appendOverlayLayers(data.layers, false);
  closeLayerEditModal();
}

async function runLayerOp(op) {
  const idxA = parseInt(document.getElementById("leTargetLayer")?.value || "0", 10);
  const LA = overlayLayers[idxA];
  if (!LA) return;
  const nl = document.getElementById("leNewLayer")?.value || String(LA.layer);
  const ndt = document.getElementById("leNewDt")?.value || String(LA.datatype);

  if (op === "boolean") {
    if (activeBoolJobId) return;
    const idxB = parseInt(document.getElementById("leLayerB")?.value || "0", 10);
    const LB = overlayLayers[idxB];
    if (!LB) return;
    const threads = document.getElementById("leBoolCpuThreads")?.value || "0";
    const qs = new URLSearchParams({
      id: String(LA.id),
      b: String(LB.id),
      bool_op: document.getElementById("leBoolOp")?.value || "union",
      out_layer: nl,
      out_dt: ndt,
      threads,
      dx: String(LA.shiftX || 0), dy: String(LA.shiftY || 0), sc: String(LA.scaleFactor || 1),
      dx_b: String(LB.shiftX || 0), dy_b: String(LB.shiftY || 0), sc_b: String(LB.scaleFactor || 1)
    });
    const runBtn = document.getElementById("leBoolRunBtn");
    if (runBtn) runBtn.disabled = true;
    try {
      const startResp = await fetch("/api/layer-op/boolean/start?" + qs.toString(), { method: "POST" });
      const startData = await startResp.json();
      if (!startResp.ok || !startData.job_id) {
        alert("Boolean 연산 시작 오류: " + (startData.error || startResp.status));
        return;
      }
      activeBoolJobId = startData.job_id;
      const finalSt = await pollAsyncBoolJob(activeBoolJobId, {
        box: document.getElementById("leBoolProgressBox"),
        stage: document.getElementById("leBoolProgStage"),
        time: document.getElementById("leBoolProgTime"),
        pct: document.getElementById("leBoolProgPct"),
        bar: document.getElementById("leBoolProgBar"),
        logPre: document.getElementById("leBoolLogPre"),
        cancelBtn: document.getElementById("leBoolCancelBtn")
      });
      if (finalSt.state === "cancelled") return;
      if (finalSt.state !== "done" || !finalSt.result) {
        alert("Boolean 연산 오류: " + (finalSt.error || "알 수 없는 오류"));
        return;
      }
      if (finalSt.result.layers) appendOverlayLayers(finalSt.result.layers, false);
      renderCanvas();
    } finally {
      activeBoolJobId = null;
      if (runBtn) runBtn.disabled = false;
    }
    return;
  }

  const qs = new URLSearchParams({
    op, a: String(LA.id), layer: nl, dt: ndt,
    dx_a: String(LA.shiftX || 0), dy_a: String(LA.shiftY || 0), sc_a: String(LA.scaleFactor || 1)
  });
  if (op === "bias") qs.set("val", document.getElementById("leBiasUm")?.value || "0");
  else if (op === "invert") qs.set("val", document.getElementById("leInvertMargin")?.value || "2");
  else if (op === "clip") {
    qs.set("x0", document.getElementById("leClipX0")?.value || "0");
    qs.set("y0", document.getElementById("leClipY0")?.value || "0");
    qs.set("x1", document.getElementById("leClipX1")?.value || "10");
    qs.set("y1", document.getElementById("leClipY1")?.value || "10");
  }
  const resp = await fetch("/api/edit/layer-op?" + qs.toString(), { method: "POST" });
  const data = await resp.json();
  if (!resp.ok) { alert("레이어 편집 오류: " + (data.error || resp.status)); return; }
  if (data.layers) appendOverlayLayers(data.layers, false);
  closeLayerEditModal();
}

async function addExactRectToLayer() {
  const idx = parseInt(document.getElementById("leTargetLayer")?.value || "0", 10);
  const L = overlayLayers[idx];
  if (!L) return;
  const x0 = parseFloat(document.getElementById("leRectX0")?.value || "0");
  const y0 = parseFloat(document.getElementById("leRectY0")?.value || "0");
  const x1 = parseFloat(document.getElementById("leRectX1")?.value || "5");
  const y1 = parseFloat(document.getElementById("leRectY1")?.value || "5");
  if (!isFinite(x0) || !isFinite(y0) || !isFinite(x1) || !isFinite(y1) || x0 === x1 || y0 === y1) {
    alert("유효한 사각형 좌표를 입력하세요.");
    return;
  }
  const lx0 = Math.min(x0, x1), ly0 = Math.min(y0, y1), lx1 = Math.max(x0, x1), ly1 = Math.max(y0, y1);
  pushLayerUndo();
  L.shapes.push([3, lx0, ly0, lx1, ly0, lx1, ly1, lx0, ly1]);
  await syncLayerToServer(L);
  renderLayerSidebar();
  recalcDensity();
  closeLayerEditModal();
  renderCanvas();
}

// ==================== PG WORK M1: PROJECT, TAPE-IN QA & RETICLE MAP ====================
let pgLastTapeIn = null;
let pgLastMap = null;

function collectPgProjectState() {
  return {
    version: "1.0",
    updated_at: new Date().toISOString(),
    product_name: (document.getElementById("pgProduct")?.value || "DBH_PRODUCT_A").trim(),
    revision: (document.getElementById("pgRevision")?.value || "R01").trim(),
    engineer: (document.getElementById("pgEngineer")?.value || "Jung-Min Seo").trim(),
    db_path: (document.getElementById("pgDbPathInput")?.value || "").trim(),
    check_grid_um: parseFloat(document.getElementById("pgCheckGrid")?.value || "0.001") || 0.001,
    map: {
      preset: document.getElementById("pgMapPreset")?.value || "asml4x",
      chip_w_um: parseFloat(document.getElementById("pgChipW")?.value || "5000") || 5000,
      chip_h_um: parseFloat(document.getElementById("pgChipH")?.value || "6000") || 6000,
      scribe_x_um: parseFloat(document.getElementById("pgScribeX")?.value || "80") || 0,
      scribe_y_um: parseFloat(document.getElementById("pgScribeY")?.value || "80") || 0,
      cols: parseInt(document.getElementById("pgMapCols")?.value || "0", 10) || 0,
      rows: parseInt(document.getElementById("pgMapRows")?.value || "0", 10) || 0,
      off_x_um: parseFloat(document.getElementById("pgOffX")?.value || "0") || 0,
      off_y_um: parseFloat(document.getElementById("pgOffY")?.value || "0") || 0,
      pattern_file: (document.getElementById("pgPatternFile")?.value || "MASK_CHIP_01.01").trim()
    },
    tapein_summary: pgLastTapeIn ? {
      file_name: pgLastTapeIn.file_name,
      sha256: pgLastTapeIn.sha256,
      top_cell: pgLastTapeIn.top_cell,
      chip_width_um: pgLastTapeIn.chip_width_um,
      chip_height_um: pgLastTapeIn.chip_height_um,
      total_polygons: pgLastTapeIn.total_polygons,
      total_offgrid_vertices: pgLastTapeIn.total_offgrid_vertices,
      passed: pgLastTapeIn.passed
    } : null
  };
}

function applyPgProjectState(proj) {
  if (!proj || typeof proj !== "object") return;
  if (proj.product_name) document.getElementById("pgProduct").value = proj.product_name;
  if (proj.revision) document.getElementById("pgRevision").value = proj.revision;
  if (proj.engineer) document.getElementById("pgEngineer").value = proj.engineer;
  if (proj.db_path) document.getElementById("pgDbPathInput").value = proj.db_path;
  if (proj.check_grid_um) document.getElementById("pgCheckGrid").value = String(proj.check_grid_um);
  if (proj.map) {
    const m = proj.map;
    if (m.preset) document.getElementById("pgMapPreset").value = m.preset;
    if (m.chip_w_um !== undefined) document.getElementById("pgChipW").value = String(m.chip_w_um);
    if (m.chip_h_um !== undefined) document.getElementById("pgChipH").value = String(m.chip_h_um);
    if (m.scribe_x_um !== undefined) document.getElementById("pgScribeX").value = String(m.scribe_x_um);
    if (m.scribe_y_um !== undefined) document.getElementById("pgScribeY").value = String(m.scribe_y_um);
    if (m.cols !== undefined) document.getElementById("pgMapCols").value = String(m.cols);
    if (m.rows !== undefined) document.getElementById("pgMapRows").value = String(m.rows);
    if (m.off_x_um !== undefined) document.getElementById("pgOffX").value = String(m.off_x_um);
    if (m.off_y_um !== undefined) document.getElementById("pgOffY").value = String(m.off_y_um);
    if (m.pattern_file) document.getElementById("pgPatternFile").value = m.pattern_file;
  }
}

async function savePgProjectToServer() {
  const proj = collectPgProjectState();
  const res = await fetch("/api/pg/project", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(proj, null, 2)
  });
  const data = await res.json();
  if (!res.ok) { alert("저장 실패: " + (data.error || res.status)); return; }
  const lbl = document.getElementById("pgProjectPathLabel");
  if (lbl) lbl.value = data.path || "pg_project.json";
}

async function loadPgProjectFromServer() {
  try {
    const res = await fetch("/api/pg/project");
    if (!res.ok) return;
    const data = await res.json();
    const lbl = document.getElementById("pgProjectPathLabel");
    if (lbl && data.path) lbl.value = data.path;
    if (data.project) applyPgProjectState(data.project);
  } catch (_) {}
}

function exportPgProjectJson() {
  const proj = collectPgProjectState();
  const blob = new Blob([JSON.stringify(proj, null, 2) + "\n"], { type: "application/json;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = `${proj.product_name || "pg"}_${proj.revision || "R01"}_pg_project.json`;
  a.click();
  URL.revokeObjectURL(a.href);
}

function importPgProjectJson(input) {
  const file = input?.files?.[0];
  if (!file) return;
  const reader = new FileReader();
  reader.onload = () => {
    try {
      const proj = JSON.parse(String(reader.result || "{}"));
      applyPgProjectState(proj);
      savePgProjectToServer();
    } catch (e) {
      alert("pg_project.json 파싱 오류: " + e.message);
    }
    input.value = "";
  };
  reader.readAsText(file);
}

async function runPgTapeInUpload(input) {
  const file = input?.files?.[0];
  if (!file) return;
  const grid = document.getElementById("pgCheckGrid")?.value || "0.001";
  const url = `/api/pg/upload-db?name=${encodeURIComponent(file.name)}&grid=${encodeURIComponent(grid)}`;
  const res = await fetch(url, { method: "POST", body: await file.arrayBuffer() });
  const data = await res.json();
  input.value = "";
  if (!res.ok) { alert("DB 입수 QA 실패: " + (data.error || res.status)); return; }
  document.getElementById("pgDbPathInput").value = data.file_path || "";
  renderPgTapeInResult(data);
  savePgProjectToServer();
}

async function runPgTapeInPath() {
  const dbPath = (document.getElementById("pgDbPathInput")?.value || "").trim();
  if (!dbPath) { alert("GDS 또는 OASIS 파일 경로를 입력하거나 파일을 선택하세요."); return; }
  const grid = document.getElementById("pgCheckGrid")?.value || "0.001";
  const res = await fetch(`/api/pg/tapein-qa?grid=${encodeURIComponent(grid)}`, {
    method: "POST",
    body: dbPath
  });
  const data = await res.json();
  if (!res.ok) { alert("DB 입수 QA 실패: " + (data.error || res.status)); return; }
  renderPgTapeInResult(data);
  savePgProjectToServer();
}

function renderPgTapeInResult(d) {
  pgLastTapeIn = d;
  const b1 = document.getElementById("pgBadgeS1");
  if (b1) {
    b1.textContent = d.passed ? "PASS" : "CHECK";
    b1.className = "badge " + (d.passed ? "ok" : "warn");
  }
  const sum = document.getElementById("pgTapeInSummary");
  if (sum) {
    const shortSha = (d.sha256 || "").slice(0, 16) + "...";
    sum.innerHTML = `
      <span class="badge ${d.passed ? "ok" : "warn"}">${d.passed ? "✓ PASS" : "⚠ CHECK REQUIRED"}</span>
      <span><b>${esc(d.file_name)}</b> (${esc(d.format)})</span>
      <span>Top: <b>${esc(d.top_cell)}</b> (${d.cell_count} cells)</span>
      <span>1X Size: <b>${Number(d.chip_width_um).toFixed(3)} × ${Number(d.chip_height_um).toFixed(3)} µm</b></span>
      <span>Polygons: <b>${Number(d.total_polygons).toLocaleString()}</b></span>
      <span>Off-grid: <b style="color:${d.total_offgrid_vertices ? "#fbbf24" : "#4ade80"};">${d.total_offgrid_vertices} pts</b> (max ${Number(d.max_offgrid_nm).toFixed(2)} nm)</span>
      <span title="${esc(d.sha256)}" style="font-family:monospace;font-size:11px;">SHA-256: ${esc(shortSha)}</span>`;
    sum.classList.remove("hidden");
  }
  const tb = document.getElementById("pgTapeInLayersBody");
  const wrap = document.getElementById("pgTapeInTableWrap");
  if (tb && wrap) {
    tb.innerHTML = (d.layers || []).map(L => `<tr>
      <td><b>${L.layer}:${L.datatype}</b></td>
      <td>${Number(L.polygons).toLocaleString()}</td>
      <td>${Number(L.vertices).toLocaleString()}</td>
      <td style="color:${L.offgrid_vertices ? "#fbbf24" : "#4ade80"};font-weight:700;">${L.offgrid_vertices}</td>
      <td>${Number(L.max_offgrid_nm).toFixed(3)}</td>
      <td>${Number(L.width_um).toFixed(3)} × ${Number(L.height_um).toFixed(3)}</td>
    </tr>`).join("");
    wrap.classList.remove("hidden");
  }
}

function applyTapeInToReticleMap() {
  if (!pgLastTapeIn) { alert("먼저 Stage 1 DB 입수 QA를 실행하세요."); return; }
  if (pgLastTapeIn.chip_width_um > 0 && pgLastTapeIn.chip_height_um > 0) {
    document.getElementById("pgChipW").value = pgLastTapeIn.chip_width_um.toFixed(3);
    document.getElementById("pgChipH").value = pgLastTapeIn.chip_height_um.toFixed(3);
  }
  document.getElementById("pgPatternFile").value = formatMebes12_2(pgLastTapeIn.file_name || "MASK_CHIP_01", 0);
  runPgReticleMap();
}

function downloadTapeInReport() {
  if (!pgLastTapeIn || !pgLastTapeIn.report_text) { alert("먼저 Stage 1 DB 입수 QA를 실행하세요."); return; }
  const blob = new Blob([pgLastTapeIn.report_text], { type: "text/plain;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "01_tapein_qa.txt";
  a.click();
  URL.revokeObjectURL(a.href);
}

function onPgPresetChange() {
  if (pgLastMap) runPgReticleMap();
}

async function runPgReticleMap() {
  const preset = document.getElementById("pgMapPreset")?.value || "asml4x";
  const scale = (preset === "step5x") ? 5 : 4;
  const qs = new URLSearchParams({
    product: (document.getElementById("pgProduct")?.value || "DBH_PRODUCT_A").trim(),
    rev: (document.getElementById("pgRevision")?.value || "R01").trim(),
    preset,
    scale: String(scale),
    chip_w: document.getElementById("pgChipW")?.value || "5000",
    chip_h: document.getElementById("pgChipH")?.value || "6000",
    scribe_x: document.getElementById("pgScribeX")?.value || "80",
    scribe_y: document.getElementById("pgScribeY")?.value || "80",
    cols: document.getElementById("pgMapCols")?.value || "0",
    rows: document.getElementById("pgMapRows")?.value || "0",
    off_x: document.getElementById("pgOffX")?.value || "0",
    off_y: document.getElementById("pgOffY")?.value || "0",
    pattern: (document.getElementById("pgPatternFile")?.value || "MASK_CHIP_01.01").trim()
  });
  const res = await fetch("/api/pg/reticle-map?" + qs.toString(), { method: "POST" });
  const data = await res.json();
  if (!res.ok) { alert("Reticle Map 계산 오류: " + (data.error || res.status)); return; }
  renderPgReticleMapResult(data);
  savePgProjectToServer();
}

function renderPgReticleMapResult(d) {
  pgLastMap = d;
  const okAll = d.fits_exposure_field && d.fits_pellicle_zone;
  const b2 = document.getElementById("pgBadgeS2");
  if (b2) {
    b2.textContent = okAll ? `${d.cols}×${d.rows} PASS` : "간섭 경고";
    b2.className = "badge " + (okAll ? "ok" : "warn");
  }
  const grid = document.getElementById("pgMapResultGrid");
  if (grid) grid.classList.remove("hidden");

  // Extract the inline <svg> from map_sheet_html for live preview
  const host = document.getElementById("pgMapSvgHost");
  if (host && d.map_sheet_html) {
    const m = d.map_sheet_html.match(/<svg[\s\S]*?<\/svg>/i);
    host.innerHTML = m ? m[0] : "";
  }
  const badges = document.getElementById("pgMapBadges");
  if (badges) {
    badges.innerHTML = `
      <span class="badge ${d.fits_exposure_field ? "ok" : "warn"}">Field: ${d.fits_exposure_field ? "PASS" : "OUT-OF-FIELD"} (${(d.field_margin_x_um/1000).toFixed(2)} / ${(d.field_margin_y_um/1000).toFixed(2)} mm)</span>
      <span class="badge ${d.fits_pellicle_zone ? "ok" : "warn"}">Pellicle: ${d.fits_pellicle_zone ? "PASS" : "VIOLATION"}</span>
      <span>Die Array: <b>${d.cols} × ${d.rows} (${d.total_dies} dies)</b></span>`;
  }
  const tbl = document.getElementById("pgMapSpecTable");
  if (tbl) {
    tbl.innerHTML = `<table>
      <tr><th>Reticle Chip Size</th><td>${Number(d.reticle_chip_w_um).toFixed(2)} × ${Number(d.reticle_chip_h_um).toFixed(2)} µm</td><th>Reticle Pitch</th><td>${Number(d.pitch_x_um).toFixed(2)} × ${Number(d.pitch_y_um).toFixed(2)} µm</td></tr>
      <tr><th>Total Array Size</th><td>${(d.array_w_um/1000).toFixed(3)} × ${(d.array_h_um/1000).toFixed(3)} mm</td><th>Array Origin (BL)</th><td>(${Number(d.start_x_um).toFixed(2)}, ${Number(d.start_y_um).toFixed(2)}) µm</td></tr>
    </table>`;
  }
  const pre = document.getElementById("pgMapJobDeckPreview");
  if (pre) pre.textContent = d.job_deck_text || "";
}

function downloadPgMapSheet() {
  if (!pgLastMap || !pgLastMap.map_sheet_html) { alert("먼저 Stage 2 Map 계산을 실행하세요."); return; }
  const blob = new Blob([pgLastMap.map_sheet_html], { type: "text/html;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "02_reticle_map.html";
  a.click();
  URL.revokeObjectURL(a.href);
}

function downloadPgJobDeck() {
  if (!pgLastMap || !pgLastMap.job_deck_text) { alert("먼저 Stage 2 Map 계산을 실행하세요."); return; }
  const blob = new Blob([pgLastMap.job_deck_text], { type: "text/plain;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "06_reticle_jobdeck.jb";
  a.click();
  URL.revokeObjectURL(a.href);
}

function sendPgMapToFracture() {
  const preset = document.getElementById("pgMapPreset")?.value || "asml4x";
  const scaleEl = document.getElementById("defaultScale");
  if (scaleEl) scaleEl.value = (preset === "step5x") ? "5" : "4";
  const dbPath = (document.getElementById("pgDbPathInput")?.value || "").trim();
  if (dbPath && document.getElementById("localGdsPath")) {
    document.getElementById("localGdsPath").value = dbPath;
  }
  if (window.MASK_APP_MODE !== "viewer") {
    switchMainView("convert");
    if (dbPath && dbPath.toLowerCase().endsWith(".gds")) scanLocalPath();
  } else {
    alert("mask_fracture 프로그램에서 4X/5X Fracturing을 실행할 수 있습니다.");
  }
}

// ==================== GLOBAL I18N (KOREAN / ENGLISH) ====================
let currentLang = (function() {
  try { return localStorage.getItem("gds2mebes_lang") || "ko"; } catch (_) { return "ko"; }
})();

const KO_TO_EN = {
  // PG Work M1
  "PG Work (6단계)": "PG Work (6-Stage)",
  "프로젝트 저장": "Save Project",
  "pg_project.json 내보내기": "Export pg_project.json",
  "불러오기": "Import",
  "1. DB 입수 QA": "1. Tape-in QA",
  "2. Reticle Map": "2. Reticle Map",
  "3. Calibre OPC": "3. Calibre OPC",
  "4. Frame 합성": "4. Frame Merge",
  "5. Fracturing": "5. Fracturing",
  "6. Job Deck & QA": "6. Job Deck & QA",
  "GDS / OASIS 파일 선택": "Select GDS / OASIS",
  "입수 QA 실행": "Run Tape-in QA",
  "01_tapein_qa.txt 저장": "Save 01_tapein_qa.txt",
  "칩 크기 → Stage 2 Map 반영": "Apply Chip Size → Stage 2 Map",
  "Map 계산": "Compute Map",
  "02_reticle_map.html 저장": "Save 02_reticle_map.html",
  "Job Deck (.jb) 저장": "Save Job Deck (.jb)",
  "Stage 5 Fracturing 전달": "Send to Stage 5 Fracturing",
  // K2 Viewer & MCD & MDP Bias
  "XOR 비교": "XOR Diff",
  "MCD 프레임": "MCD Frame",
  "XOR 비교 — 레이어 / DB 차이 검증 (K2 Viewer)": "XOR Diff — Layer / DB Verification (K2 Viewer)",
  "기준 레이어 A (Reference)": "Reference Layer A",
  "비교 레이어 B (Target)": "Target Layer B",
  "XOR 검증 해상도 (Grid Resolution)": "XOR Grid Resolution",
  "XOR 오버레이 지우기": "Clear XOR Overlay",
  "XOR 비교 실행": "Run XOR Diff",
  "MCD 레티클 프레임 & Step-and-Repeat 컴포저": "MCD Reticle Frame & Step-and-Repeat Composer",
  "마스크 / 노광기 프리셋": "Mask / Scanner Preset",
  "패턴 파일명 (12.2 MEBES)": "Pattern File (12.2 MEBES)",
  "배열 열 수 (Cols N)": "Array Columns (N)",
  "배열 행 수 (Rows M)": "Array Rows (M)",
  "Pitch X (µm, 0=칩 폭 자동)": "Pitch X (µm)",
  "Pitch Y (µm, 0=칩 높이 자동)": "Pitch Y (µm)",
  "배열 중심 오프셋 X (µm)": "Array Center Offset X (µm)",
  "배열 중심 오프셋 Y (µm)": "Array Center Offset Y (µm)",
  "열린 칩 크기로 Pitch 자동 맞춤": "Auto-Fit Pitch from Loaded Chip",
  "캔버스에 적용": "Apply to Canvas",
  "Job Deck (.jb) 생성": "Export Job Deck (.jb)",
  "+ 마커": "+ Marker",
  "Sizing / Bias (µm, ±)": "Sizing / Bias (µm, ±)",
  // Header & Footer & Panel Layout / Navigation
  "패널 배치": "Panels",
  "우측 1열": "Right 1-Col",
  "우측 바둑판 (2열)": "Right Tile Grid (2-Col)",
  "하단 바둑판 (2×2)": "Bottom Tile Grid (2×2)",
  "사용자 드래그 배치": "Custom Drag Layout",
  "⬇ 우측 패널을 여기로 드래그하면 하단 바둑판으로 배치됩니다": "⬇ Drag panels here to dock in bottom tile grid",
  "➡ 여기에 놓으면 우측 패널에 배치됩니다": "➡ Drop here to dock on the right",
  "↺ 배치": "↺ Layout",
  "환경 저장": "Workspace",
  "💾 환경 저장": "💾 Workspace",
  "💾 배치 환경 저장 / 사용자 프로필": "💾 Save Workspace / User Profiles",
  "기본 실행 환경 (자동 로드)": "Default Workspace (Auto-Load on Startup)",
  "💾 현재 환경을 기본값으로 저장": "💾 Save Current as Default",
  "사용자별 프로필 저장 / 전환": "Named User Profiles",
  "프로필 이름 (예: 하단바둑판, QA_덴시티, 내스타일)": "Profile name (e.g. BottomGrid, QA_Density, MyStyle)",
  "+ 프로필 저장": "+ Save Profile",
  "저장된 프로필이 없습니다.": "No saved profiles yet.",
  "⬇ .json 파일 내보내기": "⬇ Export .json",
  "⬆ .json 파일 불러오기": "⬆ Import .json",
  "줌 [Z]": "Zoom [Z]",
  "이동 [P]": "Pan [P]",
  "선택 [Q]": "Inspect [Q]",
  "줄자 [R]": "Ruler [R]",
  "원코너 [C]": "1-Corner [C]",
  "코너↔코너 [X]": "C2C [X]",
  "원엣지 [V]": "1-Edge [V]",
  "엣지↔엣지 [E]": "E2E [E]",
  "각도 [A]": "Angle [A]",
  "눈금자": "Rulers",
  "십자선[G]": "Crosshair[G]",
  "🧭 네비게이션": "🧭 Navigation",
  "원점": "Origin",
  "전체": "Fit",
  "좌표 이동": "Go",
  "초기화 [K]": "Clear [K]",
  "GDS → MEBES 변환": "GDS → MEBES Convert",
  "멀티 포맷 CAD 뷰어": "Multi-Format CAD Viewer",
  "📖 사용 매뉴얼": "📖 User Manual",
  "Copyright © 2026 DB HiTek Mask팀 서정민 (jungmin.seo@dbhitek.com / sejm21@gmail.com) · Mask Studio": "Copyright © 2026 DB HiTek Mask Team — Jung-Min Seo (jungmin.seo@dbhitek.com / sejm21@gmail.com) · Mask Studio",
  "종료": "Exit",

  // Converter Step 1
  "GDSII 파일 불러오기": "Load GDSII File",
  "파일을 올리면 셀과 레이어 목록이 자동으로 스캔됩니다": "Drop or select a GDS file to automatically scan cells and layers",
  "GDS 파일(.gds, .gds2)을 여기로 드래그하거나 클릭해서 선택하세요": "Drag & drop a GDS file (.gds, .gds2) here, or click to browse",
  "또는 아래에 로컬 PC 경로를 직접 입력할 수도 있습니다": "Or enter a local file path below",
  "로컬 GDS 파일 경로 (예: C:\\data\\chip.gds)": "Local GDS file path (e.g. C:\\data\\chip.gds)",
  "경로 스캔": "Scan Path",
  "원본 GDS 뷰어로 보내기": "Open GDS in Viewer",

  // Converter Step 2
  "레이어별 MEBES 출력 설정 (12.2 파일명 & Batch)": "Per-Layer MEBES Output Settings (12.2 Naming & Batch)",
  "12.2 이름 자동 맞춤": "Auto-Format 12.2 Names",
  "batch.txt 불러오기": "Load batch.txt",
  "batch.txt 저장": "Save batch.txt",
  "(자동 감지)": "(Auto-detect)",
  "출력 폴더 (Output Dir)": "Output Folder (Output Dir)",
  "기본 MEBES Mode": "Default MEBES Mode",
  "Mode 5 (32-bit 확장)": "Mode 5 (32-bit Extended)",
  "Mode 4 (16-bit 컴팩트)": "Mode 4 (16-bit Compact)",
  "기본 Address Unit (µm)": "Default Address Unit (µm)",
  "마스크 배율 (Scale)": "Mask Scale",
  "1X (Wafer 원본)": "1X (Wafer Original)",
  "반전 (Mirror)": "Mirror",
  "없음": "None",
  "Mirror X (좌우 반전)": "Mirror X (Horizontal)",
  "Mirror Y (상하 반전)": "Mirror Y (Vertical)",
  "Mirror XY (상하좌우)": "Mirror XY (Both)",
  "기본 Stripe Height (AU)": "Default Stripe Height (AU)",
  "인접 사다리꼴 병합": "Merge Adjacent Trapezoids",
  "사용 (권장)": "Enabled (Recommended)",
  "사용 안 함": "Disabled",
  "표 편집기": "Table Editor",
  "Batch 텍스트 (batch.txt)": "Batch Text (batch.txt)",
  "+ 레이어 추가": "+ Add Layer",
  "전체 선택": "Select All",
  "전체 해제": "Deselect All",
  "선택": "Use",
  "레이어": "Layer",
  "MEBES 출력 파일명 (12.2)": "MEBES Output Filename (12.2)",
  "규칙": "Rule",
  "패턴 이름": "Pattern Name",
  "삭제": "Del",
  "텍스트 → 표에 반영": "Apply Text → Table",
  "표 → 텍스트 새로고침": "Sync Table → Text",

  // Converter Step 3
  "일괄 Fracturing 실행 및 결과": "Run Batch Fracturing & Results",
  "Job Deck(.jb) 오버랩 보기": "Open Job Deck (.jb) in Viewer",
  "mask_job.jb 저장": "Save mask_job.jb",
  "일괄 Fracturing 실행": "Run Batch Fracturing",
  "GDS 파일을 불러온 뒤 실행 버튼을 눌러주세요.": "Load a GDS file and click Run Batch Fracturing.",
  "상태": "Status",
  "출력 파일": "Output File",
  "크기": "Size",
  "작업": "Actions",

  // Viewer Toolbar & Sidebar
  "파일 오픈": "Open File",
  "다른 이름으로 저장": "Save As",
  "전체 비우기": "Clear All",
  "로컬 파일 경로 (.gds, .oas, .00, .jb)": "Local file path (.gds, .oas, .00, .jb)",
  "경로 추가": "Add Path",
  "🔍 줌 [Z]": "🔍 Zoom [Z]",
  "🖐 이동 [P]": "🖐 Pan [P]",
  "📏 줄자 [R]": "📏 Ruler [R]",
  "🎯 코너 [C]": "🎯 Corner [C]",
  "🎯↔ 코너·엣지 [X]": "🎯↔ C2E [X]",
  "↔ 엣지 [E]": "↔ Edge [E]",
  "∠ 각도 [A]": "∠ Angle [A]",
  "전체맞춤 [F]": "Fit [F]",
  "지우기 [K]": "Clear [K]",
  "외곽선[O]": "Outline[O]",
  "채우기[I]": "Fill[I]",
  "MEBES색": "MEBES Color",
  "덴시티맵[D]": "Density[D]",
  "원점/플레이트": "Origin/Plate",
  "좌드래그 위→아래: 확대 / 아래→위: 축소 · 우드래그: 이동 · 휠: 줌": "Left-drag Down: Zoom In / Up: Zoom Out · Right-drag: Pan · Wheel: Zoom",
  "레이어: 0개": "Layers: 0",
  "이동량: -": "Shift: -",
  "칩 면적 & 패턴 덴시티": "Chip Area & Pattern Density",
  "8×8 등분": "8×8 Grid",
  "16×16 등분": "16×16 Grid",
  "32×32 등분": "32×32 Grid",
  "크기 (µm)": "Size (µm)",
  "리포트 (.txt)": "Report (.txt)",
  "윈도우": "Window",
  "적용": "Apply",
  "열린 레이어가 없습니다.": "No layers loaded.",
  "활성 레이어가 없습니다.": "No active layers.",
  "GDS, OASIS, MEBES, Job Deck 파일을 여러 개 추가해 겹쳐 볼 수 있습니다.": "Open multiple GDS, OASIS, MEBES, or Job Deck files to overlay and compare.",
  "📏 측정 결과 (": "📏 Measurements (",
  "측정 전체 초기화 [K]": "Clear All Measurements [K]",
  "상단 측정 도구를 선택해 캔버스를 클릭하면 결과가 여기에 표시됩니다.": "Select a measurement tool above and click on the canvas to measure.",
  "🎯 센터→(0,0)": "🎯 Center→(0,0)",
  "⇄ 이동": "⇄ Shift",
  "↺ 원복": "↺ Reset",
  "전체 켜기": "All On",
  "전체 끄기": "All Off",

  // OASIS Save As Modal
  "다른 이름으로 저장 — OASIS (.oas)": "Save As — OASIS (.oas)",
  "닫기": "Close",
  "저장 대상 레이어": "Target Layers",
  "현재 체크된(표시 중인) 레이어만": "Visible (checked) layers only",
  "뷰어에 열린 전체 레이어": "All open layers in viewer",
  "OASIS 파일명 (다운로드용)": "OASIS Filename (Download)",
  "Top Cell 이름": "Top Cell Name",
  "출력 스케일 (Export Scale — Job Deck/MEBES → Wafer 1X 변환 시 0.25 또는 0.2 선택)": "Export Scale (Select 0.25 or 0.2 for 4X/5X Job Deck/MEBES → 1X Wafer)",
  "1.0 (현재 뷰어 상태 그대로)": "1.0 (Keep current viewer scale)",
  "직접 입력": "Custom",
  "로컬 PC 경로에 직접 저장 (선택 — 비워두면 브라우저 다운로드)": "Save directly to local path (optional — leave blank to download)",
  "예: ./mebes_out/merged_layout.oas": "e.g. ./mebes_out/merged_layout.oas",
  "취소": "Cancel",
  "OASIS (.oas) 저장": "Save OASIS (.oas)"
};

let isTranslatingDom = false;

function translateNodeTree(root, lang) {
  if (!root) return;
  isTranslatingDom = true;
  try {
    const walker = document.createTreeWalker(root, NodeFilter.SHOW_TEXT, null);
    let node;
    while ((node = walker.nextNode())) {
      const p = node.parentElement;
      if (!p || p.tagName === "SCRIPT" || p.tagName === "STYLE" || p.closest("#manualKo") || p.closest("#manualEn")) continue;
      if (node._koOrig === undefined) node._koOrig = node.nodeValue;
      const orig = node._koOrig;
      const trimmed = orig.trim();
      if (!trimmed) continue;
      if (lang === "en") {
        if (KO_TO_EN[trimmed]) {
          node.nodeValue = orig.replace(trimmed, KO_TO_EN[trimmed]);
        }
      } else {
        node.nodeValue = orig;
      }
    }
    root.querySelectorAll("input[placeholder], textarea[placeholder]").forEach(el => {
      if (el.closest("#manualKo") || el.closest("#manualEn")) return;
      if (el._koPh === undefined) el._koPh = el.getAttribute("placeholder") || "";
      if (lang === "en" && KO_TO_EN[el._koPh]) el.setAttribute("placeholder", KO_TO_EN[el._koPh]);
      else el.setAttribute("placeholder", el._koPh);
    });
  } finally {
    isTranslatingDom = false;
  }
}

function setLang(lang, silent) {
  currentLang = (lang === "en") ? "en" : "ko";
  if (!silent) {
    try { localStorage.setItem("gds2mebes_lang", currentLang); } catch (_) {}
  }
  document.documentElement.lang = currentLang;

  // Toggle language button styles
  const bKo = document.getElementById("langKoBtn");
  const bEn = document.getElementById("langEnBtn");
  if (bKo && bEn) {
    if (currentLang === "ko") {
      bKo.style.background = "var(--accent)"; bKo.style.color = "#0f172a"; bKo.style.fontWeight = "700";
      bEn.style.background = "transparent";   bEn.style.color = "var(--muted)"; bEn.style.fontWeight = "400";
    } else {
      bEn.style.background = "var(--accent)"; bEn.style.color = "#0f172a"; bEn.style.fontWeight = "700";
      bKo.style.background = "transparent";   bKo.style.color = "var(--muted)"; bKo.style.fontWeight = "400";
    }
  }

  // Toggle Korean / English User Manual
  const mKo = document.getElementById("manualKo");
  const mEn = document.getElementById("manualEn");
  if (mKo && mEn) {
    mKo.classList.toggle("hidden", currentLang === "en");
    mEn.classList.toggle("hidden", currentLang !== "en");
  }

  translateNodeTree(document.body, currentLang);
}

// Keep dynamically rendered viewer panels translated when in English mode
["overlayLayerList", "measurementsList", "densityStats"].forEach(id => {
  const target = document.getElementById(id);
  if (!target) return;
  new MutationObserver(() => {
    if (!isTranslatingDom && currentLang === "en") translateNodeTree(target, "en");
  }).observe(target, { childList: true, subtree: true });
});

async function shutdownServer() {
  const msg = (currentLang === "en")
    ? "Exit Mask Studio?"
    : "Mask Studio 프로그램을 종료할까요?";
  if (!confirm(msg)) return;
  try {
    await fetch("/api/shutdown", { method: "POST", keepalive: true });
  } catch (_) {}
  try { window.open("", "_self"); window.close(); } catch (_) {}
  try { window.close(); } catch (_) {}
  const doneTitle = (currentLang === "en")
    ? "Mask Studio has been terminated."
    : "Mask Studio 프로그램이 종료되었습니다.";
  const doneSub = (currentLang === "en")
    ? "You may close this tab if it did not close automatically."
    : "창이 자동으로 닫히지 않으면 이 탭을 닫아주세요.";
  document.body.innerHTML = `<div style="padding:60px 24px;text-align:center;"><h2>${doneTitle}</h2><p style="color:#94a3b8;margin-top:8px;">${doneSub}</p></div>`;
}

// Drag & drop hooks
const gdsDrop = document.getElementById("gdsDrop");
gdsDrop.addEventListener("dragover", e => { e.preventDefault(); gdsDrop.classList.add("dragover"); });
gdsDrop.addEventListener("dragleave", () => gdsDrop.classList.remove("dragover"));
gdsDrop.addEventListener("drop", e => { e.preventDefault(); gdsDrop.classList.remove("dragover"); if (e.dataTransfer.files.length) uploadGdsFile(e.dataTransfer.files[0]); });

const vDrop = document.getElementById("viewerDropArea");
vDrop.addEventListener("dragover", e => { e.preventDefault(); });
vDrop.addEventListener("drop", e => { e.preventDefault(); if (e.dataTransfer.files.length) uploadOverlayFiles(e.dataTransfer.files); });

document.getElementById("gdsFileInput").addEventListener("change", e => { if (e.target.files.length) uploadGdsFile(e.target.files[0]); });
document.getElementById("overlayFileInput").addEventListener("change", e => { if (e.target.files.length) uploadOverlayFiles(e.target.files); e.target.value = ""; });
document.getElementById("batchFileInput").addEventListener("change", async e => {
  if (!e.target.files.length) return;
  document.getElementById("batchTextarea").value = await e.target.files[0].text();
  await applyTextToTable();
});

function applyAppMode() {
  const mode = window.MASK_APP_MODE || "all";
  const titleEl = document.getElementById("appTitleText");
  const badgeEl = document.getElementById("appBadgeText");
  const navConv = document.getElementById("navConvert");
  const navView = document.getElementById("navViewer");
  const navPg = document.getElementById("navPgWork");

  if (mode === "viewer") {
    document.title = "Mask Studio — Viewer";
    if (titleEl) titleEl.textContent = "Mask Studio — Viewer";
    if (badgeEl) badgeEl.textContent = "GDS · OASIS · MEBES · Job Deck · CAD Viewer";
    if (navConv) navConv.classList.add("hidden");
    if (navPg) navPg.classList.add("hidden");
    switchMainView("viewer");
  } else if (mode === "fracture") {
    document.title = "Mask Studio — Fracturing";
    if (titleEl) titleEl.textContent = "Mask Studio — Fracturing";
    if (badgeEl) badgeEl.textContent = "GDSII → MEBES Mode 4/5 · Batch · Job Deck";
    if (navView) navView.classList.add("hidden");
    // Hide viewer-only buttons inside converter
    document.querySelectorAll('button[onclick*="sendCurrentGdsToViewer"], button[onclick*="openGeneratedJobDeckOverlay"]').forEach(b => {
      b.classList.add("hidden");
    });
    switchMainView("convert");
  }
}

// ==================== WORKSPACE PREFERENCES & USER PROFILES ====================
let workspaceStore = { defaultWorkspace: null, profiles: {} };
let prefsFilePath = "";

function captureCurrentWorkspace() {
  const rightDock = document.getElementById("viewerPanels");
  const bottomDock = document.getElementById("dockBottom");
  const sel = document.getElementById("panelLayoutMode");
  const right = rightDock ? Array.from(rightDock.querySelectorAll(".draggable-panel")).map(el => el.getAttribute("data-panel-id")) : [];
  const bottom = bottomDock ? Array.from(bottomDock.querySelectorAll(".draggable-panel")).map(el => el.getAttribute("data-panel-id")) : [];
  return {
    version: 1,
    layout: sel ? sel.value : "right-1",
    right,
    bottom,
    lang: currentLang,
    tool: (typeof activeTool !== "undefined") ? activeTool : "boxzoom",
    optOutline: !!document.getElementById("optOutline")?.checked,
    optFill: !!document.getElementById("optFill")?.checked,
    optMebesTypeColor: !!document.getElementById("optMebesTypeColor")?.checked,
    optStripes: !!document.getElementById("optStripes")?.checked,
    optDensityMap: !!document.getElementById("optDensityMap")?.checked,
    optAxis: !!document.getElementById("optAxis")?.checked,
    optRulers: !!document.getElementById("optRulers")?.checked,
    optCrosshair: !!document.getElementById("optCrosshair")?.checked,
    densityGridN: document.getElementById("densityGridN")?.value || "16",
    densityWinW: document.getElementById("densityWinW")?.value || "100",
    densityWinH: document.getElementById("densityWinH")?.value || "100",
    layerListHeight: document.getElementById("overlayLayerList")?.style.height || "480px",
    rightDockWidth: getComputedStyle(document.documentElement).getPropertyValue("--right-dock-w").trim() || "365px"
  };
}

function applyWorkspace(ws) {
  if (!ws || typeof ws !== "object") return;
  const grid = document.getElementById("viewerGrid");
  const rightDock = document.getElementById("viewerPanels");
  const bottomDock = document.getElementById("dockBottom");
  if (grid && rightDock && bottomDock && (Array.isArray(ws.right) || Array.isArray(ws.bottom))) {
    const map = getAllDraggablePanelsMap();
    const placed = new Set();
    (ws.right || []).forEach(pid => { if (map[pid]) { rightDock.appendChild(map[pid]); placed.add(pid); } });
    (ws.bottom || []).forEach(pid => { if (map[pid]) { bottomDock.appendChild(map[pid]); placed.add(pid); } });
    DEFAULT_PANEL_ORDER.forEach(pid => { if (!placed.has(pid) && map[pid]) rightDock.appendChild(map[pid]); });
    grid.classList.remove("layout-right-1", "layout-right-2", "layout-bottom-grid");
    if (ws.layout === "right-2") {
      grid.classList.add("layout-right-2");
      rightDock.classList.add("grid-tiles");
    } else if (ws.layout === "bottom-grid") {
      grid.classList.add("layout-bottom-grid");
      rightDock.classList.remove("grid-tiles");
    } else {
      grid.classList.add("layout-right-1");
      rightDock.classList.remove("grid-tiles");
    }
    syncDockStates(true);
  }
  const setChk = (id, v) => { const el = document.getElementById(id); if (el && typeof v === "boolean") el.checked = v; };
  setChk("optOutline", ws.optOutline);
  setChk("optFill", ws.optFill);
  setChk("optMebesTypeColor", ws.optMebesTypeColor);
  setChk("optStripes", ws.optStripes);
  setChk("optDensityMap", ws.optDensityMap);
  setChk("optAxis", ws.optAxis);
  setChk("optRulers", ws.optRulers);
  setChk("optCrosshair", ws.optCrosshair);

  if (ws.densityGridN && document.getElementById("densityGridN")) {
    document.getElementById("densityGridN").value = ws.densityGridN;
    document.getElementById("densityUmRow").style.display = (ws.densityGridN === "um") ? "block" : "none";
  }
  if (ws.densityWinW && document.getElementById("densityWinW")) document.getElementById("densityWinW").value = ws.densityWinW;
  if (ws.densityWinH && document.getElementById("densityWinH")) document.getElementById("densityWinH").value = ws.densityWinH;
  if (ws.layerListHeight && document.getElementById("overlayLayerList")) {
    document.getElementById("overlayLayerList").style.height = ws.layerListHeight;
  }
  if (ws.rightDockWidth) {
    document.documentElement.style.setProperty("--right-dock-w", ws.rightDockWidth);
  }
  if (ws.tool && typeof setTool === "function") setTool(ws.tool);
  if (ws.lang) setLang(ws.lang, true);
  if (typeof recalcDensity === "function") recalcDensity();
  setTimeout(() => renderCanvas(), 30);
}

async function persistWorkspaceStore() {
  const resp = await fetch("/api/prefs", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(workspaceStore, null, 2)
  });
  if (!resp.ok) throw new Error("Failed to save preferences");
  const data = await resp.json();
  if (data.path) prefsFilePath = data.path;
  return data;
}

async function loadUserPrefsFromServer() {
  try {
    const resp = await fetch("/api/prefs");
    if (!resp.ok) return;
    const data = await resp.json();
    if (data.path) prefsFilePath = data.path;
    if (data.prefs && typeof data.prefs === "object") {
      workspaceStore = {
        defaultWorkspace: data.prefs.defaultWorkspace || null,
        profiles: (data.prefs.profiles && typeof data.prefs.profiles === "object") ? data.prefs.profiles : {}
      };
      if (workspaceStore.defaultWorkspace) {
        applyWorkspace(workspaceStore.defaultWorkspace);
      }
    }
  } catch (_) {}
}

function renderSavedProfilesList() {
  const box = document.getElementById("savedProfilesList");
  const pathEl = document.getElementById("prefsFilePathLabel");
  if (pathEl) {
    const lbl = (currentLang === "en") ? "Saved file: " : "저장 경로: ";
    pathEl.textContent = prefsFilePath ? (lbl + prefsFilePath) : "";
  }
  if (!box) return;
  const names = Object.keys(workspaceStore.profiles || {});
  if (!names.length) {
    box.innerHTML = `<div class="muted">${currentLang === "en" ? "No saved profiles yet." : "저장된 프로필이 없습니다."}</div>`;
    return;
  }
  const loadTxt = (currentLang === "en") ? "Load" : "불러오기";
  const delTxt = (currentLang === "en") ? "Del" : "삭제";
  box.innerHTML = names.map(name => {
    const enc = encodeURIComponent(name);
    const p = workspaceStore.profiles[name] || {};
    const info = `${p.layout || "right-1"} · R:${(p.right||[]).length} / B:${(p.bottom||[]).length}`;
    return `<div class="row" style="justify-content:space-between;padding:5px 8px;background:rgba(15,23,42,0.7);border:1px solid var(--border);border-radius:6px;">
      <div>
        <b style="color:#e2e8f0;">${esc(name)}</b>
        <span class="muted" style="margin-left:6px;font-size:11px;font-family:monospace;">(${esc(info)})</span>
      </div>
      <div class="row" style="gap:4px;">
        <button class="primary small" style="padding:2px 7px;font-size:11px;" onclick="loadNamedProfile(decodeURIComponent('${enc}'))">${loadTxt}</button>
        <button class="danger small" style="padding:2px 7px;font-size:11px;" onclick="deleteNamedProfile(decodeURIComponent('${enc}'))">${delTxt}</button>
      </div>
    </div>`;
  }).join("");
}

function openPrefsModal() {
  renderSavedProfilesList();
  document.getElementById("prefsModal").classList.remove("hidden");
  if (currentLang === "en") translateNodeTree(document.getElementById("prefsModal"), "en");
}

function closePrefsModal() {
  document.getElementById("prefsModal").classList.add("hidden");
}

async function saveCurrentAsDefaultPrefs() {
  try {
    workspaceStore.defaultWorkspace = captureCurrentWorkspace();
    const res = await persistWorkspaceStore();
    renderSavedProfilesList();
    alert(currentLang === "en"
      ? `Saved as default workspace!\n${res.path || ""}`
      : `현재 배치 환경이 기본값으로 저장되었습니다!\n(다음 실행 시 자동 적용)\n${res.path || ""}`);
  } catch (e) {
    alert((currentLang === "en" ? "Save failed: " : "저장 실패: ") + e.message);
  }
}

async function saveNamedProfile() {
  const inp = document.getElementById("profileNameInput");
  const name = (inp ? inp.value : "").trim();
  if (!name) {
    alert(currentLang === "en" ? "Please enter a profile name." : "프로필 이름을 입력해 주세요.");
    return;
  }
  try {
    if (!workspaceStore.profiles) workspaceStore.profiles = {};
    workspaceStore.profiles[name] = captureCurrentWorkspace();
    await persistWorkspaceStore();
    if (inp) inp.value = "";
    renderSavedProfilesList();
  } catch (e) {
    alert((currentLang === "en" ? "Save failed: " : "프로필 저장 실패: ") + e.message);
  }
}

async function loadNamedProfile(name) {
  const ws = workspaceStore.profiles && workspaceStore.profiles[name];
  if (!ws) return;
  applyWorkspace(ws);
  workspaceStore.defaultWorkspace = ws;
  try { await persistWorkspaceStore(); } catch (_) {}
  closePrefsModal();
}

async function deleteNamedProfile(name) {
  if (!workspaceStore.profiles || !workspaceStore.profiles[name]) return;
  delete workspaceStore.profiles[name];
  try { await persistWorkspaceStore(); } catch (_) {}
  renderSavedProfilesList();
}

function exportPrefsJsonFile() {
  const payload = {
    defaultWorkspace: captureCurrentWorkspace(),
    profiles: workspaceStore.profiles || {}
  };
  const blob = new Blob([JSON.stringify(payload, null, 2)], { type: "application/json" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "mask_studio_workspace.json";
  a.click();
}

async function importPrefsJsonFile(input) {
  if (!input.files || !input.files.length) return;
  try {
    const txt = await input.files[0].text();
    const parsed = JSON.parse(txt);
    const ws = parsed.defaultWorkspace || (parsed.layout ? parsed : null);
    if (parsed.profiles && typeof parsed.profiles === "object") {
      workspaceStore.profiles = Object.assign({}, workspaceStore.profiles || {}, parsed.profiles);
    }
    if (ws) {
      workspaceStore.defaultWorkspace = ws;
      applyWorkspace(ws);
    }
    await persistWorkspaceStore();
    renderSavedProfilesList();
    alert(currentLang === "en" ? "Workspace file loaded and saved!" : "배치 환경(.json)을 불러와 적용 및 저장했습니다!");
  } catch (e) {
    alert((currentLang === "en" ? "Invalid JSON file: " : "JSON 불러오기 오류: ") + e.message);
  } finally {
    input.value = "";
  }
}

function initSplitter() {
  const splitter = document.getElementById("viewerSplitter");
  const grid = document.getElementById("viewerGrid");
  if (!splitter || !grid) return;
  let resizing = false;
  splitter.addEventListener("mousedown", e => {
    if (e.button !== 0) return;
    resizing = true;
    splitter.classList.add("active");
    document.body.style.cursor = "col-resize";
    document.body.style.userSelect = "none";
    e.preventDefault();
  });
  window.addEventListener("mousemove", e => {
    if (!resizing) return;
    const rect = grid.getBoundingClientRect();
    const newW = Math.max(260, Math.min(820, Math.round(rect.right - e.clientX)));
    document.documentElement.style.setProperty("--right-dock-w", newW + "px");
    renderCanvas();
  });
  window.addEventListener("mouseup", () => {
    if (!resizing) return;
    resizing = false;
    splitter.classList.remove("active");
    document.body.style.cursor = "";
    document.body.style.userSelect = "";
    renderCanvas();
  });
}

function syncStickyMenuOffset() {
  const hdr = document.querySelector("header");
  if (hdr) {
    document.documentElement.style.setProperty("--header-h", `${Math.ceil(hdr.getBoundingClientRect().height)}px`);
  }
}
window.addEventListener("resize", syncStickyMenuOffset);

(async function init() {
  syncStickyMenuOffset();
  renderJobs();
  initPanelDragDrop();
  initSplitter();
  applyAppMode();
  await loadUserPrefsFromServer();
  await loadPgProjectFromServer();
  setLang(currentLang, true);
  syncStickyMenuOffset();
  try {
    const resp = await fetch("/api/initial-state");
    const st = await resp.json();
    if (st.mode === "overlay" && st.data && st.data.layers) {
      appendOverlayLayers(st.data.layers, true);
    }
  } catch (_) {}
})();
</script>
</body>
</html>
)HTML";

} // namespace fracturing
