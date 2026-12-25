#pragma once

namespace fracturing {

// Embedded single-page GUI application (HTML + CSS + JS) for gds2mebes
// Includes: GDS -> MEBES Batch Studio (with 12.2 naming) + Interactive MEBES & Job Deck Viewer
inline constexpr const char* kGuiIndexHtml = R"HTML(<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="UTF-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0" />
<title>GDS2MEBES Studio — Fracturing &amp; MEBES / Job Deck Viewer</title>
<style>
  :root {
    --bg: #0f172a;
    --card: #1e293b;
    --card2: #273449;
    --border: #334155;
    --text: #f1f5f9;
    --muted: #94a3b8;
    --accent: #38bdf8;
    --accent2: #0284c7;
    --ok: #22c55e;
    --err: #ef4444;
    --warn: #f59e0b;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    background: var(--bg); color: var(--text); line-height: 1.5;
  }
  header {
    display: flex; align-items: center; justify-content: space-between; flex-wrap: wrap; gap: 12px;
    padding: 12px 24px; background: #0b1120; border-bottom: 1px solid var(--border);
  }
  header h1 { margin: 0; font-size: 19px; font-weight: 700; display: flex; align-items: center; gap: 10px; }
  .badge {
    font-size: 11px; padding: 3px 8px; border-radius: 999px;
    background: rgba(56,189,248,0.15); color: var(--accent); font-weight: 600;
  }
  .nav-tabs { display: flex; gap: 8px; }
  .nav-tab {
    background: transparent; border: 1px solid var(--border); color: var(--muted);
    padding: 7px 14px; border-radius: 8px; font-size: 13px; font-weight: 600; cursor: pointer;
  }
  .nav-tab.active {
    background: var(--accent2); border-color: var(--accent2); color: #fff;
  }
  main { max-width: 1320px; margin: 20px auto; padding: 0 20px 60px; display: flex; flex-direction: column; gap: 18px; }
  .card {
    background: var(--card); border: 1px solid var(--border); border-radius: 12px;
    padding: 18px 22px;
  }
  .card-title {
    display: flex; align-items: center; justify-content: space-between; flex-wrap: wrap; gap: 10px;
    margin: 0 0 14px; font-size: 16px; font-weight: 700;
  }
  .step-num {
    display: inline-flex; align-items: center; justify-content: center;
    width: 24px; height: 24px; border-radius: 50%; background: var(--accent2);
    color: #fff; font-size: 13px; margin-right: 8px;
  }
  .dropzone {
    border: 2px dashed var(--border); border-radius: 10px; padding: 22px;
    text-align: center; cursor: pointer; transition: all .15s; background: rgba(15,23,42,0.4);
  }
  .dropzone:hover, .dropzone.dragover { border-color: var(--accent); background: rgba(56,189,248,0.08); }
  .row { display: flex; flex-wrap: wrap; gap: 10px; align-items: center; }
  .grid-4 { display: grid; grid-template-columns: repeat(auto-fit, minmax(170px, 1fr)); gap: 12px; }
  label.field { display: flex; flex-direction: column; gap: 4px; font-size: 12px; color: var(--muted); }
  input[type="text"], input[type="number"], select, textarea {
    background: #0f172a; color: var(--text); border: 1px solid var(--border);
    border-radius: 6px; padding: 7px 10px; font-size: 13px; font-family: inherit;
  }
  textarea { font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; width: 100%; min-height: 200px; resize: vertical; }
  button {
    background: var(--card2); color: var(--text); border: 1px solid var(--border);
    border-radius: 7px; padding: 7px 13px; font-size: 13px; font-weight: 600;
    cursor: pointer; transition: all .12s;
  }
  button:hover { border-color: var(--accent); }
  button.primary { background: var(--accent2); border-color: var(--accent2); color: #fff; }
  button.primary:hover { background: #0369a1; }
  button.danger { background: rgba(239,68,68,0.15); border-color: rgba(239,68,68,0.4); color: #fca5a5; }
  button.small { padding: 4px 9px; font-size: 12px; }
  button:disabled { opacity: 0.5; cursor: not-allowed; }
  .tabs { display: flex; gap: 6px; margin-bottom: 12px; border-bottom: 1px solid var(--border); padding-bottom: 8px; }
  .tab { background: transparent; border: 1px solid transparent; color: var(--muted); }
  .tab.active { background: rgba(56,189,248,0.15); border-color: rgba(56,189,248,0.35); color: var(--accent); }
  table { width: 100%; border-collapse: collapse; font-size: 13px; }
  th, td { padding: 7px 9px; border-bottom: 1px solid var(--border); text-align: left; }
  th { color: var(--muted); font-weight: 600; font-size: 12px; background: rgba(15,23,42,0.45); }
  td input[type="text"], td input[type="number"], td select { width: 100%; padding: 5px 7px; font-size: 12px; }
  .status-ok { color: var(--ok); font-weight: 700; }
  .status-err { color: var(--err); font-weight: 700; }
  .status-warn { color: var(--warn); font-weight: 600; font-size: 11px; }
  .info-bar {
    display: flex; flex-wrap: wrap; gap: 16px; margin-top: 12px; padding: 10px 14px;
    background: rgba(56,189,248,0.08); border: 1px solid rgba(56,189,248,0.25);
    border-radius: 8px; font-size: 13px;
  }
  .hidden { display: none !important; }
  .muted { color: var(--muted); font-size: 12px; }

  /* Viewer Layout */
  .viewer-grid { display: grid; grid-template-columns: 1fr 330px; gap: 16px; align-items: stretch; }
  @media (max-width: 960px) { .viewer-grid { grid-template-columns: 1fr; } }
  .canvas-box {
    display: flex; flex-direction: column; background: #070b14;
    border: 1px solid var(--border); border-radius: 10px; overflow: hidden;
  }
  .viewer-toolbar {
    display: flex; flex-wrap: wrap; gap: 10px; align-items: center; justify-content: space-between;
    padding: 8px 12px; background: #111827; border-bottom: 1px solid var(--border); font-size: 12px;
  }
  .viewer-toolbar label { display: inline-flex; align-items: center; gap: 4px; cursor: pointer; color: #cbd5e1; }
  #viewerCanvas { width: 100%; height: 560px; display: block; cursor: grab; background: #050811; }
  #viewerCanvas:active { cursor: grabbing; }
  .viewer-statusbar {
    display: flex; flex-wrap: wrap; justify-content: space-between; gap: 12px;
    padding: 6px 12px; background: #111827; border-top: 1px solid var(--border);
    font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; font-size: 12px; color: var(--muted);
  }
  .sidebar {
    background: #131c2e; border: 1px solid var(--border); border-radius: 10px;
    padding: 14px; display: flex; flex-direction: column; gap: 12px; max-height: 645px; overflow-y: auto;
  }
  .kv { display: flex; justify-content: space-between; font-size: 12px; padding: 3px 0; border-bottom: 1px solid rgba(51,65,85,0.45); }
  .kv span:first-child { color: var(--muted); }
  .swatch { display: inline-block; width: 11px; height: 11px; border-radius: 2px; margin-right: 5px; vertical-align: middle; }
  .layer-item {
    display: flex; align-items: flex-start; gap: 8px; padding: 7px 8px;
    border: 1px solid var(--border); border-radius: 7px; background: rgba(15,23,42,0.5); font-size: 12px;
  }
  pre {
    background: #0b1120; padding: 10px; border-radius: 8px; overflow: auto;
    font-size: 11px; border: 1px solid var(--border); max-height: 220px; margin: 0;
  }
</style>
</head>
<body>
<header>
  <h1>
    <span>GDS2MEBES Studio</span>
    <span class="badge">12.2 Naming · Batch · MEBES &amp; Job Deck Viewer</span>
  </h1>
  <div class="nav-tabs">
    <button id="navConvert" class="nav-tab active" onclick="switchMainView('convert')">GDS → MEBES 변환</button>
    <button id="navViewer" class="nav-tab" onclick="switchMainView('viewer')">MEBES / Job Deck 뷰어</button>
  </div>
  <div class="row">
    <button class="danger small" onclick="shutdownServer()">종료</button>
  </div>
</header>

<main>
  <!-- ==================== VIEW 1: CONVERTER ==================== -->
  <div id="viewConvert" style="display:flex;flex-direction:column;gap:18px;">
    <!-- STEP 1 -->
    <section class="card">
      <div class="card-title">
        <span><span class="step-num">1</span>GDSII 파일 불러오기</span>
        <span class="muted">파일을 올리면 셀과 레이어 목록이 자동으로 스캔됩니다</span>
      </div>
      <div id="gdsDrop" class="dropzone" onclick="document.getElementById('gdsFileInput').click()">
        <div style="font-size:15px;font-weight:600;">GDS 파일(.gds, .gds2)을 여기로 드래그하거나 클릭해서 선택하세요</div>
        <div class="muted" style="margin-top:4px;">또는 아래에 로컬 PC 경로를 직접 입력할 수도 있습니다</div>
        <input id="gdsFileInput" type="file" accept=".gds,.gds2,.gdsii" class="hidden" />
      </div>
      <div class="row" style="margin-top:12px;">
        <input id="localGdsPath" type="text" placeholder="로컬 GDS 파일 경로 직접 입력 (예: C:\data\chip.gds)" style="flex:1;min-width:260px;" />
        <button onclick="scanLocalPath()">경로 스캔</button>
      </div>
      <div id="gdsInfo" class="info-bar hidden"></div>
    </section>

    <!-- STEP 2 -->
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

      <div class="grid-4" style="margin-bottom:14px;">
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
        <button id="tabTableBtn" class="tab active" onclick="switchBatchTab('table')">표 편집기 (초보자 추천)</button>
        <button id="tabTextBtn" class="tab" onclick="switchBatchTab('text')">Batch 텍스트 (batch.txt)</button>
      </div>

      <div id="tabTable">
        <div class="row" style="margin-bottom:10px;justify-content:space-between;">
          <div class="row">
            <button class="small" onclick="addJobRow()">+ 레이어 작업 추가</button>
            <button class="small" onclick="toggleAllRows(true)">전체 선택</button>
            <button class="small" onclick="toggleAllRows(false)">전체 해제</button>
          </div>
          <span class="muted">MEBES 표준 파일명 규칙: <b>이름 최대 12자 + 확장자 2자</b> (예: <code>METAL1_L01.00</code>)</span>
        </div>
        <div style="overflow-x:auto;">
          <table>
            <thead>
              <tr>
                <th style="width:36px;">선택</th>
                <th style="width:120px;">레이어 (L:DT)</th>
                <th>MEBES 출력 파일명 (12.2)</th>
                <th style="width:88px;">규칙</th>
                <th style="width:135px;">패턴 이름</th>
                <th style="width:85px;">Mode</th>
                <th style="width:90px;">AU (µm)</th>
                <th style="width:85px;">Stripe</th>
                <th style="width:55px;">삭제</th>
              </tr>
            </thead>
            <tbody id="jobsBody"></tbody>
          </table>
        </div>
      </div>

      <div id="tabText" class="hidden">
        <div class="muted" style="margin-bottom:8px;">
          형식: <code>레이어[:DT], 출력파일명(12.2) [, 패턴이름] [, Mode] [, AU] [, Stripe]</code>
        </div>
        <textarea id="batchTextarea" spellcheck="false"></textarea>
        <div class="row" style="margin-top:8px;">
          <button onclick="applyTextToTable()">텍스트 → 표에 반영</button>
          <button onclick="syncTableToText()">표 → 텍스트 새로고침</button>
        </div>
      </div>
    </section>

    <!-- STEP 3 -->
    <section class="card">
      <div class="card-title">
        <span><span class="step-num">3</span>일괄 Fracturing 실행 및 결과</span>
        <div class="row">
          <button id="openJobDeckBtn" class="hidden" onclick="openGeneratedJobDeck()">생성된 Job Deck(.jb) 뷰어로 보기</button>
          <button id="dlJobDeckBtn" class="small hidden" onclick="downloadGeneratedJobDeck()">mask_job.jb 저장</button>
          <button id="runBtn" class="primary" onclick="runBatch()">일괄 Fracturing 실행</button>
        </div>
      </div>
      <div id="runStatus" class="muted">GDS 파일을 불러온 뒤 실행 버튼을 눌러주세요.</div>
      <div id="resultsWrap" class="hidden" style="margin-top:12px;overflow-x:auto;">
        <table>
          <thead>
            <tr>
              <th>상태</th>
              <th>레이어</th>
              <th>출력 파일</th>
              <th>Figures (Rect/Para/Trap)</th>
              <th>Stripes</th>
              <th>파일 크기</th>
              <th>작업</th>
            </tr>
          </thead>
          <tbody id="resultsBody"></tbody>
        </table>
      </div>
    </section>
  </div>

  <!-- ==================== VIEW 2: MEBES & JOB DECK VIEWER ==================== -->
  <div id="viewViewer" class="hidden" style="display:flex;flex-direction:column;gap:16px;">
    <section class="card" style="padding:14px 18px;">
      <div class="row" style="justify-content:space-between;">
        <div class="row">
          <button class="primary" onclick="document.getElementById('viewerMebesInput').click()">MEBES 파일 열기 (.00 / .01)</button>
          <input id="viewerMebesInput" type="file" class="hidden" />
          <button onclick="document.getElementById('viewerJobInput').click()">Job Deck 열기 (.jb / .job)</button>
          <input id="viewerJobInput" type="file" accept=".jb,.job,.txt,.jdb" class="hidden" />
        </div>
        <div class="row" style="flex:1;min-width:280px;max-width:560px;">
          <input id="viewerLocalPath" type="text" placeholder="로컬 MEBES 또는 Job Deck (.jb) 경로 입력" style="flex:1;" />
          <button class="small" onclick="openViewerLocalPath('mebes')">MEBES 열기</button>
          <button class="small" onclick="openViewerLocalPath('job')">Job Deck 열기</button>
        </div>
      </div>
      <div class="muted" style="margin-top:6px;">
        팁: Job Deck(.jb) 파일이 참조하는 MEBES 패턴 파일들을 자동으로 불러오려면 <b>로컬 경로로 열기</b>를 사용하거나, 변환 직후 <b>"생성된 Job Deck 뷰어로 보기"</b>를 클릭하세요.
      </div>
    </section>

    <div class="viewer-grid">
      <div class="canvas-box">
        <div class="viewer-toolbar">
          <div class="row" style="gap:6px;">
            <button class="small" onclick="zoomBy(1.3)">+ 확대</button>
            <button class="small" onclick="zoomBy(1/1.3)">- 축소</button>
            <button class="small" onclick="fitView()">전체 맞춤 (Fit)</button>
          </div>
          <div class="row" style="gap:12px;">
            <label><input id="optColorByType" type="checkbox" checked onchange="renderCanvas()" /> 타입별 색상 (Rect/Para/Trap)</label>
            <label><input id="optOutline" type="checkbox" checked onchange="renderCanvas()" /> 분할 외곽선</label>
            <label><input id="optStripes" type="checkbox" checked onchange="renderCanvas()" /> Stripe 경계</label>
            <label><input id="optPlate" type="checkbox" checked onchange="renderCanvas()" /> 플레이트/축</label>
          </div>
        </div>
        <canvas id="viewerCanvas"></canvas>
        <div class="viewer-statusbar">
          <span id="statusFile">열린 파일 없음</span>
          <span id="statusCursor">X: 0.000 µm, Y: 0.000 µm</span>
          <span id="statusZoom">Zoom: 1.0x</span>
        </div>
      </div>

      <aside class="sidebar">
        <div style="font-weight:700;font-size:14px;" id="sidebarTitle">패턴 / Job Deck 정보</div>
        <div id="sidebarInfo" class="muted">MEBES 파일이나 Job Deck(.jb)을 열어주세요.</div>
        <div id="legendBox" class="hidden">
          <div style="font-size:12px;font-weight:600;margin-bottom:4px;">프리미티브 범례</div>
          <div class="row" style="gap:10px;font-size:12px;">
            <span><span class="swatch" style="background:#38bdf8;"></span>Rectangle</span>
            <span><span class="swatch" style="background:#4ade80;"></span>Parallelogram</span>
            <span><span class="swatch" style="background:#fb923c;"></span>Trapezoid</span>
          </div>
        </div>
        <div id="jobLayersBox" class="hidden" style="display:flex;flex-direction:column;gap:6px;">
          <div style="font-size:12px;font-weight:700;">Job Deck 배치 목록 (클릭하여 ON/OFF)</div>
          <div id="jobLayersList" style="display:flex;flex-direction:column;gap:6px;"></div>
        </div>
        <div id="jobRawBox" class="hidden">
          <div style="font-size:12px;font-weight:700;margin-bottom:4px;">Job Deck 소스 (.jb)</div>
          <pre id="jobRawPre"></pre>
        </div>
      </aside>
    </div>
  </div>
</main>

<script>
// ==================== COMMON & CONVERTER STATE ====================
let currentGdsPath = "";
let jobs = [];
let lastJobDeckPath = "";
let lastJobDeckText = "";

function esc(s) {
  return String(s ?? "").replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}

function isValidMebes12_2(name) {
  const base = String(name || "").split(/[\\/]/).pop();
  const dot = base.lastIndexOf(".");
  if (dot <= 0) return false;
  const stem = base.slice(0, dot);
  const ext = base.slice(dot + 1);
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
  const isConv = (v === "convert");
  document.getElementById("viewConvert").classList.toggle("hidden", !isConv);
  document.getElementById("viewViewer").classList.toggle("hidden", isConv);
  document.getElementById("navConvert").classList.toggle("active", isConv);
  document.getElementById("navViewer").classList.toggle("active", !isConv);
  if (!isConv) {
    resizeCanvas();
    renderCanvas();
  }
}

function renderJobs() {
  const tb = document.getElementById("jobsBody");
  if (!jobs.length) {
    tb.innerHTML = '<tr><td colspan="9" class="muted" style="text-align:center;padding:18px;">작업이 없습니다. GDS 파일을 불러오거나 "+ 레이어 작업 추가"를 클릭하세요.</td></tr>';
    return;
  }
  tb.innerHTML = jobs.map((j, idx) => {
    const ok = isValidMebes12_2(j.output_filename);
    const badge = ok
      ? '<span class="status-ok" style="font-size:11px;">✓ 12.2</span>'
      : '<span class="status-warn" title="이름 최대 12자 + 2자 확장자 권장">⚠ 비표준</span>';
    return `
      <tr>
        <td><input type="checkbox" ${j.enabled !== false ? 'checked' : ''} onchange="jobs[${idx}].enabled=this.checked" /></td>
        <td><input type="text" value="${esc(j.layer_spec)}" onchange="jobs[${idx}].layer_spec=this.value" placeholder="1:0" /></td>
        <td><input type="text" value="${esc(j.output_filename)}" onchange="jobs[${idx}].output_filename=this.value; renderJobs();" placeholder="MASK_L01.00" /></td>
        <td>${badge}</td>
        <td><input type="text" value="${esc(j.pattern_name)}" onchange="jobs[${idx}].pattern_name=this.value" placeholder="MASK_L01" /></td>
        <td>
          <select onchange="jobs[${idx}].mode=this.value">
            <option value="" ${!j.mode ? 'selected' : ''}>기본</option>
            <option value="5" ${j.mode==='5' ? 'selected' : ''}>Mode 5</option>
            <option value="4" ${j.mode==='4' ? 'selected' : ''}>Mode 4</option>
          </select>
        </td>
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
  renderJobs();
  syncTableToText();
}

function addJobRow() {
  const idx = jobs.length;
  const fname = formatMebes12_2(`MASK_L${idx + 1}`, idx);
  jobs.push({ enabled: true, layer_spec: "1:0", output_filename: fname, pattern_name: fname.split(".")[0], mode: "", au: "", stripe: "" });
  renderJobs();
}

function removeJob(idx) { jobs.splice(idx, 1); renderJobs(); }
function toggleAllRows(v) { jobs.forEach(j => j.enabled = v); renderJobs(); }

function buildBatchTextFromUI() {
  const lines = [
    "# GDSII to MEBES Batch Configuration (12.2 Naming)",
    "# Format: layer[:datatype][+layer2:dt2], output_filename [, pattern_name] [, mode] [, au] [, stripe]",
    "",
    `input = ${currentGdsPath}`,
    `output_dir = ${document.getElementById("outputDir").value.trim() || "./mebes_out"}`,
  ];
  const top = document.getElementById("topCell").value.trim();
  if (top) lines.push(`top = ${top}`);
  lines.push(`mode = ${document.getElementById("defaultMode").value}`);
  lines.push(`au = ${document.getElementById("defaultAu").value}`);
  lines.push(`stripe = ${document.getElementById("defaultStripe").value}`);
  lines.push(`merge = ${document.getElementById("mergeAdjacent").value}`);
  lines.push("");
  for (const j of jobs) {
    if (j.enabled === false) continue;
    let row = `${j.layer_spec}, ${j.output_filename}`;
    const hasTail = j.pattern_name || j.mode || j.au || j.stripe;
    if (hasTail) row += `, ${j.pattern_name || ""}`;
    if (j.mode || j.au || j.stripe) row += `, ${j.mode || ""}`;
    if (j.au || j.stripe) row += `, ${j.au || ""}`;
    if (j.stripe) row += `, ${j.stripe}`;
    lines.push(row);
  }
  return lines.join("\n") + "\n";
}

function syncTableToText() { document.getElementById("batchTextarea").value = buildBatchTextFromUI(); }

async function applyTextToTable() {
  const text = document.getElementById("batchTextarea").value;
  const resp = await fetch("/api/parse-batch", { method: "POST", body: text });
  const data = await resp.json();
  if (!resp.ok) { alert("파싱 오류: " + data.error); return; }
  if (data.input_gds_path) {
    currentGdsPath = data.input_gds_path;
    document.getElementById("localGdsPath").value = currentGdsPath;
  }
  if (data.output_dir) document.getElementById("outputDir").value = data.output_dir;
  document.getElementById("defaultMode").value = String(data.default_mode || 5);
  document.getElementById("defaultAu").value = String(data.default_au || 0.001);
  document.getElementById("defaultStripe").value = String(data.default_stripe || 1024);
  document.getElementById("mergeAdjacent").value = data.merge_adjacent ? "true" : "false";
  jobs = (data.jobs || []).map(j => ({
    enabled: true, layer_spec: j.layer_spec || "", output_filename: j.output_filename || "",
    pattern_name: j.pattern_name || "", mode: j.mode ? String(j.mode) : "",
    au: j.au ? String(j.au) : "", stripe: j.stripe ? String(j.stripe) : ""
  }));
  renderJobs();
  switchBatchTab("table");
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
    if (seen.has(c)) continue;
    seen.add(c);
    const opt = document.createElement("option");
    opt.value = c;
    opt.textContent = (data.top_cells || []).includes(c) ? `${c} (Top)` : c;
    sel.appendChild(opt);
  }
  if (data.top_cells && data.top_cells.length > 0) sel.value = data.top_cells[0];

  const info = document.getElementById("gdsInfo");
  info.classList.remove("hidden");
  info.innerHTML = `
    <div><b>라이브러리:</b> ${esc(data.library_name || "(없음)")}</div>
    <div><b>DBU:</b> ${data.dbu_um} µm</div>
    <div><b>셀 개수:</b> ${(data.all_cells || []).length}</div>
    <div><b>발견된 레이어:</b> ${(data.layers || []).length}개</div>`;

  const prefix = (data.display_name || "MASK").replace(/\.[^.]+$/, "").replace(/[^A-Za-z0-9]/g, "").toUpperCase().slice(0, 5) || "MASK";
  jobs = (data.layers || []).map((l, idx) => {
    let base = `${prefix}_L${l.layer}_${l.datatype}`;
    if (base.length > 12) base = `L${l.layer}_D${l.datatype}`;
    const fname = formatMebes12_2(base, idx);
    return {
      enabled: true, layer_spec: `${l.layer}:${l.datatype}`,
      output_filename: fname, pattern_name: fname.split(".")[0],
      mode: "", au: "", stripe: ""
    };
  });
  renderJobs();
  syncTableToText();
  document.getElementById("runStatus").textContent = `${jobs.length}개 레이어가 12.2 파일명 규칙으로 로드되었습니다.`;
}

async function uploadGdsFile(file) {
  document.getElementById("runStatus").textContent = "GDS 파일 업로드 및 스캔 중...";
  const resp = await fetch("/api/upload-gds?name=" + encodeURIComponent(file.name), { method: "POST", body: file });
  const data = await resp.json();
  if (!resp.ok) { alert("GDS 스캔 오류: " + data.error); return; }
  applyScanResult(data);
}

async function scanLocalPath() {
  const path = document.getElementById("localGdsPath").value.trim();
  if (!path) { alert("GDS 파일 경로를 입력하세요."); return; }
  const resp = await fetch("/api/scan-path", { method: "POST", body: path });
  const data = await resp.json();
  if (!resp.ok) { alert("경로 스캔 오류: " + data.error); return; }
  applyScanResult(data);
}

async function runBatch() {
  const inTextTab = !document.getElementById("tabText").classList.contains("hidden");
  const batchText = inTextTab ? document.getElementById("batchTextarea").value : buildBatchTextFromUI();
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
    document.getElementById("runStatus").textContent =
      `완료: 총 ${data.results.length}건 중 ${okCount}건 성공 (Job Deck 자동 생성: ${lastJobDeckPath})`;

    document.getElementById("resultsWrap").classList.remove("hidden");
    document.getElementById("resultsBody").innerHTML = data.results.map(r => `
      <tr>
        <td>${r.success ? '<span class="status-ok">성공</span>' : '<span class="status-err">실패</span>'}</td>
        <td><code>${esc(r.layer_spec)}</code></td>
        <td>${esc(r.output_path)} ${r.valid_mebes_name ? '<span class="status-ok" style="font-size:11px;">[12.2]</span>' : ''}</td>
        <td>${r.success ? `${r.total_figures} (${r.rectangles}/${r.parallelograms}/${r.trapezoids})` : esc(r.error)}</td>
        <td>${r.success ? r.stripes : '-'}</td>
        <td>${r.success ? (r.bytes.toLocaleString() + ' B') : '-'}</td>
        <td>
          ${r.success ? `
            <button class="primary small" onclick="openViewerById(${r.download_id})">뷰어로 보기</button>
            <a href="/api/download?id=${r.download_id}" style="margin-left:4px;"><button class="small">다운로드</button></a>
          ` : '-'}
        </td>
      </tr>`).join("");
  } finally {
    btn.disabled = false;
  }
}

function downloadBatchText() {
  const inTextTab = !document.getElementById("tabText").classList.contains("hidden");
  const content = inTextTab ? document.getElementById("batchTextarea").value : buildBatchTextFromUI();
  const blob = new Blob([content], { type: "text/plain;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "batch.txt";
  a.click();
}

function downloadGeneratedJobDeck() {
  if (!lastJobDeckText) return;
  const blob = new Blob([lastJobDeckText], { type: "text/plain;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "mask_job.jb";
  a.click();
}

async function openGeneratedJobDeck() {
  if (!lastJobDeckPath) return;
  const resp = await fetch("/api/view-job-path", { method: "POST", body: lastJobDeckPath });
  const data = await resp.json();
  if (!resp.ok) { alert("Job Deck 열기 오류: " + data.error); return; }
  loadJobDeckIntoViewer(data);
}

// ==================== INTERACTIVE MEBES & JOB DECK VIEWER ====================
const canvas = document.getElementById("viewerCanvas");
const ctx = canvas.getContext("2d");

const LAYER_PALETTE = [
  "#38bdf8", "#4ade80", "#fb923c", "#f472b6", "#a78bfa",
  "#facc15", "#2dd4bf", "#f87171", "#60a5fa", "#c084fc"
];

// Viewer model: either mode="mebes" (single MEBES doc) or mode="job" (Job Deck)
let viewerState = {
  mode: "none",
  mebes: null,   // { label, header, figures: [[kind,stripe,yb,yt,xbl,xbr,xtl,xtr], ...], truncated }
  job: null,     // { title, directory, plate_size_um, placements, patterns, raw_text }
  visiblePlacements: [],
  camX: 0,       // world center X in um
  camY: 0,       // world center Y in um
  scale: 1.0,    // pixels per um
  worldBBox: { minX: 0, minY: 0, maxX: 100, maxY: 100 },
  dragging: false,
  lastMx: 0, lastMy: 0
};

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
  return [
    (wx - viewerState.camX) * viewerState.scale + w * 0.5,
    h * 0.5 - (wy - viewerState.camY) * viewerState.scale
  ];
}

function screenToWorld(sx, sy) {
  const w = canvas.clientWidth, h = canvas.clientHeight;
  return [
    (sx - w * 0.5) / viewerState.scale + viewerState.camX,
    (h * 0.5 - sy) / viewerState.scale + viewerState.camY
  ];
}

function fitView() {
  const b = viewerState.worldBBox;
  const w = canvas.clientWidth || 800, h = canvas.clientHeight || 560;
  const bw = Math.max(1e-6, b.maxX - b.minX);
  const bh = Math.max(1e-6, b.maxY - b.minY);
  viewerState.camX = 0.5 * (b.minX + b.maxX);
  viewerState.camY = 0.5 * (b.minY + b.maxY);
  viewerState.scale = Math.min((w * 0.88) / bw, (h * 0.88) / bh);
  renderCanvas();
}

function zoomBy(factor, cx, cy) {
  const w = canvas.clientWidth, h = canvas.clientHeight;
  const sx = (cx !== undefined) ? cx : w * 0.5;
  const sy = (cy !== undefined) ? cy : h * 0.5;
  const [wx, wy] = screenToWorld(sx, sy);
  viewerState.scale = Math.max(1e-6, Math.min(1e7, viewerState.scale * factor));
  viewerState.camX = wx - (sx - w * 0.5) / viewerState.scale;
  viewerState.camY = wy - (h * 0.5 - sy) / viewerState.scale;
  renderCanvas();
}

function drawPatternFigures(pat, offsetX, offsetY, overrideColor, drawStripes) {
  const au = pat.header.address_unit_um || 0.001;
  const colorByType = document.getElementById("optColorByType").checked && !overrideColor;
  const drawOutline = document.getElementById("optOutline").checked;

  const typeFills = ["rgba(56,189,248,0.45)", "rgba(74,222,128,0.45)", "rgba(251,146,60,0.50)"];
  const typeStrokes = ["#38bdf8", "#4ade80", "#fb923c"];

  const figs = pat.figures || [];
  for (let i = 0; i < figs.length; ++i) {
    const f = figs[i];
    const kind = f[0];
    const yb = offsetY + f[2] * au;
    const yt = offsetY + f[3] * au;
    const xbl = offsetX + f[4] * au;
    const xbr = offsetX + f[5] * au;
    const xtl = offsetX + f[6] * au;
    const xtr = offsetX + f[7] * au;

    const [sblx, sbly] = worldToScreen(xbl, yb);
    const [sbrx, sbry] = worldToScreen(xbr, yb);
    const [strx, stry] = worldToScreen(xtr, yt);
    const [stlx, stly] = worldToScreen(xtl, yt);

    ctx.beginPath();
    ctx.moveTo(sblx, sbly);
    ctx.lineTo(sbrx, sbry);
    ctx.lineTo(strx, stry);
    ctx.lineTo(stlx, stly);
    ctx.closePath();

    ctx.fillStyle = overrideColor ? (overrideColor + "66") : (colorByType ? typeFills[kind] : "rgba(56,189,248,0.45)");
    ctx.fill();
    if (drawOutline) {
      ctx.strokeStyle = overrideColor || (colorByType ? typeStrokes[kind] : "#38bdf8");
      ctx.lineWidth = 1;
      ctx.stroke();
    }
  }

  if (drawStripes && pat.header.stripe_height_au > 0) {
    const shUm = pat.header.stripe_height_au * au;
    const extW = (pat.header.extent_au[0] || 0) * au;
    ctx.save();
    ctx.setLineDash([5, 5]);
    ctx.strokeStyle = "rgba(148,163,184,0.45)";
    ctx.fillStyle = "rgba(148,163,184,0.75)";
    ctx.font = "11px monospace";
    for (let s = 0; s <= pat.header.num_stripes; ++s) {
      const yUm = offsetY + s * shUm;
      const [x0, sy] = worldToScreen(offsetX, yUm);
      const [x1] = worldToScreen(offsetX + Math.max(extW, shUm), yUm);
      ctx.beginPath();
      ctx.moveTo(x0, sy);
      ctx.lineTo(x1, sy);
      ctx.stroke();
      if (s < pat.header.num_stripes) {
        ctx.fillText("S" + s, x0 + 4, sy - 4);
      }
    }
    ctx.restore();
  }
}

function renderCanvas() {
  const w = canvas.clientWidth, h = canvas.clientHeight;
  if (w <= 0 || h <= 0) return;
  ctx.clearRect(0, 0, w, h);

  // Subtle origin crosshair
  if (document.getElementById("optPlate").checked) {
    const [ox, oy] = worldToScreen(0, 0);
    ctx.strokeStyle = "rgba(148,163,184,0.22)";
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(0, oy); ctx.lineTo(w, oy);
    ctx.moveTo(ox, 0); ctx.lineTo(ox, h);
    ctx.stroke();
  }

  if (viewerState.mode === "mebes" && viewerState.mebes) {
    drawPatternFigures(viewerState.mebes, 0, 0, null, document.getElementById("optStripes").checked);
  } else if (viewerState.mode === "job" && viewerState.job) {
    const job = viewerState.job;
    // Draw mask plate boundary centered at (0,0) if enabled
    if (document.getElementById("optPlate").checked && job.plate_size_um > 0) {
      const half = job.plate_size_um * 0.5;
      const [p0x, p0y] = worldToScreen(-half, half);
      const [p1x, p1y] = worldToScreen(half, -half);
      ctx.save();
      ctx.setLineDash([8, 6]);
      ctx.strokeStyle = "rgba(248,250,252,0.3)";
      ctx.strokeRect(p0x, p0y, p1x - p0x, p1y - p0y);
      ctx.restore();
    }

    const showStripes = document.getElementById("optStripes").checked;
    job.placements.forEach((pl, idx) => {
      if (!viewerState.visiblePlacements[idx]) return;
      const col = LAYER_PALETTE[idx % LAYER_PALETTE.length];
      const pat = (pl.loaded && pl.pattern_index >= 0) ? job.patterns[pl.pattern_index] : null;
      for (let r = 0; r < Math.max(1, pl.rows); ++r) {
        for (let c = 0; c < Math.max(1, pl.cols); ++c) {
          const px = pl.x_um + c * (pl.pitch_x_um || 0);
          const py = pl.y_um + r * (pl.pitch_y_um || 0);
          if (pat) {
            drawPatternFigures(pat, px, py, col, showStripes);
          } else {
            // Missing file placeholder box
            const [sx0, sy0] = worldToScreen(px, py + 10);
            const [sx1, sy1] = worldToScreen(px + 10, py);
            ctx.strokeStyle = col;
            ctx.strokeRect(sx0, sy0, Math.max(16, sx1 - sx0), Math.max(16, sy1 - sy0));
            ctx.fillStyle = col;
            ctx.font = "11px monospace";
            ctx.fillText(pl.pattern_file + " (미발견)", sx0 + 3, sy0 + 12);
          }
        }
      }
    });
  } else {
    ctx.fillStyle = "#64748b";
    ctx.font = "14px sans-serif";
    ctx.textAlign = "center";
    ctx.fillText("MEBES 파일(.00/.01) 또는 Job Deck(.jb)을 열어 패턴을 확인하세요", w * 0.5, h * 0.5);
    ctx.textAlign = "left";
  }

  document.getElementById("statusZoom").textContent = `Scale: ${viewerState.scale.toFixed(2)} px/µm`;
}

function loadMebesIntoViewer(data) {
  viewerState.mode = "mebes";
  viewerState.mebes = data;
  viewerState.job = null;

  const h = data.header;
  const au = h.address_unit_um || 0.001;
  viewerState.worldBBox = {
    minX: 0, minY: 0,
    maxX: Math.max(1e-3, (h.extent_au[0] || 100) * au),
    maxY: Math.max(1e-3, (h.extent_au[1] || 100) * au)
  };

  document.getElementById("sidebarTitle").textContent = `MEBES 패턴: ${data.label}`;
  document.getElementById("statusFile").textContent = `${data.label} (Mode ${h.mode}, ${h.total_figures} figs)`;
  document.getElementById("legendBox").classList.remove("hidden");
  document.getElementById("jobLayersBox").classList.add("hidden");
  document.getElementById("jobRawBox").classList.add("hidden");

  document.getElementById("sidebarInfo").innerHTML = `
    <div class="kv"><span>Pattern Name</span><b>${esc(h.pattern_name)}</b></div>
    <div class="kv"><span>MEBES Mode</span><b>Mode ${h.mode}</b></div>
    <div class="kv"><span>Address Unit</span><b>${h.address_unit_um} µm (${h.address_unit_nm} nm)</b></div>
    <div class="kv"><span>Stripe Height</span><b>${h.stripe_height_au} AU (${(h.stripe_height_au * au).toFixed(3)} µm)</b></div>
    <div class="kv"><span>Stripes</span><b>${h.num_stripes}</b></div>
    <div class="kv"><span>Total Figures</span><b>${h.total_figures.toLocaleString()}</b></div>
    <div class="kv"><span>Rect / Para / Trap</span><b>${h.rectangles} / ${h.parallelograms} / ${h.trapezoids}</b></div>
    <div class="kv"><span>Extent</span><b>${(h.extent_au[0]*au).toFixed(3)} × ${(h.extent_au[1]*au).toFixed(3)} µm</b></div>
    <div class="kv"><span>Origin (AU)</span><b>(${h.origin_au[0]}, ${h.origin_au[1]})</b></div>
    <div class="kv"><span>Total Area</span><b>${(h.total_area_au2 * au * au).toFixed(4)} µm²</b></div>
    <div class="kv"><span>File Size</span><b>${h.file_bytes.toLocaleString()} B (${h.total_sectors} sectors)</b></div>
    ${data.truncated ? '<div class="status-warn" style="margin-top:6px;">⚠ 표시 한도(200,000 figures)로 일부만 렌더링됨</div>' : ''}
  `;

  switchMainView("viewer");
  fitView();
}

function loadJobDeckIntoViewer(data) {
  viewerState.mode = "job";
  viewerState.job = data;
  viewerState.mebes = null;
  viewerState.visiblePlacements = data.placements.map(() => true);

  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  data.placements.forEach(pl => {
    const pat = (pl.loaded && pl.pattern_index >= 0) ? data.patterns[pl.pattern_index] : null;
    const wUm = pat ? (pat.header.extent_au[0] * pat.header.address_unit_um) : 10;
    const hUm = pat ? (pat.header.extent_au[1] * pat.header.address_unit_um) : 10;
    const endX = pl.x_um + Math.max(0, pl.cols - 1) * (pl.pitch_x_um || 0) + wUm;
    const endY = pl.y_um + Math.max(0, pl.rows - 1) * (pl.pitch_y_um || 0) + hUm;
    minX = Math.min(minX, pl.x_um);
    minY = Math.min(minY, pl.y_um);
    maxX = Math.max(maxX, endX);
    maxY = Math.max(maxY, endY);
  });
  if (!isFinite(minX)) {
    const half = (data.plate_size_um || 152400) * 0.5;
    minX = -half; minY = -half; maxX = half; maxY = half;
  }
  viewerState.worldBBox = { minX, minY, maxX, maxY };

  document.getElementById("sidebarTitle").textContent = `Job Deck: ${data.title}`;
  document.getElementById("statusFile").textContent = `Job Deck "${data.title}" (${data.placements.length} placements)`;
  document.getElementById("legendBox").classList.add("hidden");
  document.getElementById("jobLayersBox").classList.remove("hidden");
  document.getElementById("jobRawBox").classList.remove("hidden");
  document.getElementById("jobRawPre").textContent = data.raw_text || "";

  document.getElementById("sidebarInfo").innerHTML = `
    <div class="kv"><span>Job Title</span><b>${esc(data.title)}</b></div>
    <div class="kv"><span>Plate Size</span><b>${(data.plate_size_um / 1000).toFixed(1)} mm</b></div>
    <div class="kv"><span>Directory</span><b>${esc(data.directory)}</b></div>
    <div class="kv"><span>Placements</span><b>${data.placements.length}</b></div>
    <div class="kv"><span>Loaded MEBES</span><b>${data.patterns.length}</b></div>`;

  document.getElementById("jobLayersList").innerHTML = data.placements.map((pl, idx) => {
    const col = LAYER_PALETTE[idx % LAYER_PALETTE.length];
    return `
      <label class="layer-item" style="cursor:pointer;">
        <input type="checkbox" checked onchange="viewerState.visiblePlacements[${idx}]=this.checked; renderCanvas();" />
        <div style="flex:1;">
          <div>
            <span class="swatch" style="background:${col};"></span>
            <b>${esc(pl.pattern_file)}</b>
            ${pl.valid_mebes_name ? '<span class="status-ok" style="font-size:10px;">[12.2]</span>' : ''}
          </div>
          <div class="muted">
            (${pl.x_um}, ${pl.y_um}) µm · ${pl.cols}×${pl.rows}
            ${pl.label ? '· ' + esc(pl.label) : ''}
            ${pl.loaded ? '' : ' · <span class="status-err">파일 없음</span>'}
          </div>
        </div>
      </label>`;
  }).join("");

  switchMainView("viewer");
  fitView();
}

async function openViewerById(id) {
  const resp = await fetch("/api/view?id=" + id);
  const data = await resp.json();
  if (!resp.ok) { alert("뷰어 로드 오류: " + data.error); return; }
  loadMebesIntoViewer(data);
}

async function openViewerLocalPath(kind) {
  const path = document.getElementById("viewerLocalPath").value.trim();
  if (!path) { alert("파일 경로를 입력하세요."); return; }
  const url = (kind === "job") ? "/api/view-job-path" : "/api/view-path";
  const resp = await fetch(url, { method: "POST", body: path });
  const data = await resp.json();
  if (!resp.ok) { alert("열기 오류: " + data.error); return; }
  if (kind === "job") loadJobDeckIntoViewer(data);
  else loadMebesIntoViewer(data);
}

// Canvas mouse pan & zoom
canvas.addEventListener("wheel", e => {
  e.preventDefault();
  const rect = canvas.getBoundingClientRect();
  zoomBy(e.deltaY < 0 ? 1.2 : 1 / 1.2, e.clientX - rect.left, e.clientY - rect.top);
}, { passive: false });

canvas.addEventListener("mousedown", e => {
  viewerState.dragging = true;
  viewerState.lastMx = e.clientX;
  viewerState.lastMy = e.clientY;
});
window.addEventListener("mouseup", () => { viewerState.dragging = false; });
canvas.addEventListener("mousemove", e => {
  const rect = canvas.getBoundingClientRect();
  const sx = e.clientX - rect.left, sy = e.clientY - rect.top;
  if (viewerState.dragging) {
    const dx = e.clientX - viewerState.lastMx;
    const dy = e.clientY - viewerState.lastMy;
    viewerState.lastMx = e.clientX;
    viewerState.lastMy = e.clientY;
    viewerState.camX -= dx / viewerState.scale;
    viewerState.camY += dy / viewerState.scale;
    renderCanvas();
  }
  const [wx, wy] = screenToWorld(sx, sy);
  let extra = "";
  if (viewerState.mode === "mebes" && viewerState.mebes) {
    const au = viewerState.mebes.header.address_unit_um || 0.001;
    extra = `  (${Math.round(wx / au)} AU, ${Math.round(wy / au)} AU)`;
  }
  document.getElementById("statusCursor").textContent = `X: ${wx.toFixed(3)} µm, Y: ${wy.toFixed(3)} µm${extra}`;
});

async function shutdownServer() {
  if (!confirm("GDS2MEBES GUI 서버를 종료할까요?")) return;
  await fetch("/api/shutdown", { method: "POST" }).catch(() => {});
  document.body.innerHTML = '<div style="padding:40px;text-align:center;"><h2>서버가 종료되었습니다. 이 창을 닫으셔도 됩니다.</h2></div>';
}

// File inputs & dropzones
const drop = document.getElementById("gdsDrop");
drop.addEventListener("dragover", e => { e.preventDefault(); drop.classList.add("dragover"); });
drop.addEventListener("dragleave", () => drop.classList.remove("dragover"));
drop.addEventListener("drop", e => {
  e.preventDefault(); drop.classList.remove("dragover");
  if (e.dataTransfer.files.length) uploadGdsFile(e.dataTransfer.files[0]);
});
document.getElementById("gdsFileInput").addEventListener("change", e => {
  if (e.target.files.length) uploadGdsFile(e.target.files[0]);
});
document.getElementById("batchFileInput").addEventListener("change", async e => {
  if (!e.target.files.length) return;
  const text = await e.target.files[0].text();
  document.getElementById("batchTextarea").value = text;
  await applyTextToTable();
});
document.getElementById("viewerMebesInput").addEventListener("change", async e => {
  if (!e.target.files.length) return;
  const f = e.target.files[0];
  const resp = await fetch("/api/view-mebes?name=" + encodeURIComponent(f.name), { method: "POST", body: f });
  const data = await resp.json();
  if (!resp.ok) { alert("MEBES 열기 오류: " + data.error); return; }
  loadMebesIntoViewer(data);
});
document.getElementById("viewerJobInput").addEventListener("change", async e => {
  if (!e.target.files.length) return;
  const text = await e.target.files[0].text();
  const dir = document.getElementById("outputDir").value.trim() || ".";
  const resp = await fetch("/api/view-job?dir=" + encodeURIComponent(dir), { method: "POST", body: text });
  const data = await resp.json();
  if (!resp.ok) { alert("Job Deck 열기 오류: " + data.error); return; }
  loadJobDeckIntoViewer(data);
});

// Check if launched via --view or --view-job
(async function init() {
  renderJobs();
  try {
    const resp = await fetch("/api/initial-state");
    const st = await resp.json();
    if (st.mode === "mebes" && st.data) loadMebesIntoViewer(st.data);
    else if (st.mode === "job" && st.data) loadJobDeckIntoViewer(st.data);
  } catch (_) {}
})();
</script>
</body>
</html>
)HTML";

} // namespace fracturing
