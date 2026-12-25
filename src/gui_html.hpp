#pragma once

namespace fracturing {

// Embedded single-page GUI application (HTML + CSS + JS) for gds2mebes
inline constexpr const char* kGuiIndexHtml = R"HTML(<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="UTF-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0" />
<title>GDS2MEBES Studio — GDSII → MEBES Fracturing Tool</title>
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
    display: flex; align-items: center; justify-content: space-between;
    padding: 16px 28px; background: #0b1120; border-bottom: 1px solid var(--border);
  }
  header h1 { margin: 0; font-size: 20px; font-weight: 700; display: flex; align-items: center; gap: 10px; }
  .badge {
    font-size: 11px; padding: 3px 8px; border-radius: 999px;
    background: rgba(56,189,248,0.15); color: var(--accent); font-weight: 600;
  }
  main { max-width: 1200px; margin: 24px auto; padding: 0 20px 60px; display: flex; flex-direction: column; gap: 20px; }
  .card {
    background: var(--card); border: 1px solid var(--border); border-radius: 12px;
    padding: 20px 24px;
  }
  .card-title {
    display: flex; align-items: center; justify-content: space-between;
    margin: 0 0 14px; font-size: 16px; font-weight: 700;
  }
  .step-num {
    display: inline-flex; align-items: center; justify-content: center;
    width: 24px; height: 24px; border-radius: 50%; background: var(--accent2);
    color: #fff; font-size: 13px; margin-right: 8px;
  }
  .dropzone {
    border: 2px dashed var(--border); border-radius: 10px; padding: 26px;
    text-align: center; cursor: pointer; transition: all .15s; background: rgba(15,23,42,0.4);
  }
  .dropzone:hover, .dropzone.dragover { border-color: var(--accent); background: rgba(56,189,248,0.08); }
  .row { display: flex; flex-wrap: wrap; gap: 12px; align-items: center; }
  .grid-4 { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 12px; }
  label.field { display: flex; flex-direction: column; gap: 4px; font-size: 12px; color: var(--muted); }
  input[type="text"], input[type="number"], select, textarea {
    background: #0f172a; color: var(--text); border: 1px solid var(--border);
    border-radius: 6px; padding: 8px 10px; font-size: 13px; font-family: inherit;
  }
  textarea { font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; width: 100%; min-height: 220px; resize: vertical; }
  button {
    background: var(--card2); color: var(--text); border: 1px solid var(--border);
    border-radius: 7px; padding: 8px 14px; font-size: 13px; font-weight: 600;
    cursor: pointer; transition: all .12s;
  }
  button:hover { border-color: var(--accent); }
  button.primary { background: var(--accent2); border-color: var(--accent2); color: #fff; }
  button.primary:hover { background: #0369a1; }
  button.danger { background: rgba(239,68,68,0.15); border-color: rgba(239,68,68,0.4); color: #fca5a5; }
  button.small { padding: 4px 10px; font-size: 12px; }
  button:disabled { opacity: 0.5; cursor: not-allowed; }
  .tabs { display: flex; gap: 6px; margin-bottom: 12px; border-bottom: 1px solid var(--border); padding-bottom: 8px; }
  .tab { background: transparent; border: 1px solid transparent; color: var(--muted); }
  .tab.active { background: rgba(56,189,248,0.15); border-color: rgba(56,189,248,0.35); color: var(--accent); }
  table { width: 100%; border-collapse: collapse; font-size: 13px; }
  th, td { padding: 8px 10px; border-bottom: 1px solid var(--border); text-align: left; }
  th { color: var(--muted); font-weight: 600; font-size: 12px; background: rgba(15,23,42,0.45); }
  td input[type="text"], td input[type="number"], td select { width: 100%; padding: 5px 7px; font-size: 12px; }
  .status-ok { color: var(--ok); font-weight: 700; }
  .status-err { color: var(--err); font-weight: 700; }
  .info-bar {
    display: flex; flex-wrap: wrap; gap: 16px; margin-top: 12px; padding: 10px 14px;
    background: rgba(56,189,248,0.08); border: 1px solid rgba(56,189,248,0.25);
    border-radius: 8px; font-size: 13px;
  }
  .hidden { display: none !important; }
  .muted { color: var(--muted); font-size: 12px; }
  .modal-bg {
    position: fixed; inset: 0; background: rgba(0,0,0,0.65); display: flex;
    align-items: center; justify-content: center; z-index: 100; padding: 20px;
  }
  .modal {
    background: var(--card); border: 1px solid var(--border); border-radius: 12px;
    max-width: 680px; width: 100%; max-height: 85vh; overflow: auto; padding: 20px 24px;
  }
  pre {
    background: #0b1120; padding: 12px; border-radius: 8px; overflow: auto;
    font-size: 12px; border: 1px solid var(--border);
  }
</style>
</head>
<body>
<header>
  <h1>
    <span>GDS2MEBES Studio</span>
    <span class="badge">Mode 4 / 5 · Batch · GUI</span>
  </h1>
  <div class="row">
    <button onclick="openMebesInspectUpload()">MEBES 파일 검사</button>
    <button class="danger small" onclick="shutdownServer()">종료</button>
  </div>
</header>

<main>
  <!-- STEP 1: GDS Input -->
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
      <input id="localGdsPath" type="text" placeholder="로컬 GDS 파일 경로 직접 입력 (예: C:\data\chip.gds 또는 /home/user/chip.gds)" style="flex:1;min-width:260px;" />
      <button onclick="scanLocalPath()">경로 스캔</button>
    </div>
    <div id="gdsInfo" class="info-bar hidden"></div>
  </section>

  <!-- STEP 2: Global Settings & Batch Jobs -->
  <section class="card">
    <div class="card-title">
      <span><span class="step-num">2</span>레이어별 MEBES 출력 설정 (Batch)</span>
      <div class="row">
        <button class="small" onclick="document.getElementById('batchFileInput').click()">batch.txt 불러오기</button>
        <input id="batchFileInput" type="file" accept=".txt,.csv,.cfg" class="hidden" />
        <button class="small" onclick="downloadBatchText()">batch.txt 저장</button>
      </div>
    </div>

    <div class="grid-4" style="margin-bottom:16px;">
      <label class="field">
        Top Cell
        <select id="topCell"><option value="">(자동 감지)</option></select>
      </label>
      <label class="field">
        출력 폴더 (Output Dir)
        <input id="outputDir" type="text" value="./mebes_out" />
      </label>
      <label class="field">
        기본 MEBES Mode
        <select id="defaultMode">
          <option value="5" selected>Mode 5 (32-bit 확장)</option>
          <option value="4">Mode 4 (16-bit 컴팩트)</option>
        </select>
      </label>
      <label class="field">
        기본 Address Unit (µm)
        <input id="defaultAu" type="number" step="0.0001" value="0.001" />
      </label>
      <label class="field">
        기본 Stripe Height (AU)
        <input id="defaultStripe" type="number" step="64" value="1024" />
      </label>
      <label class="field">
        인접 사다리꼴 병합
        <select id="mergeAdjacent">
          <option value="true" selected>사용 (권장)</option>
          <option value="false">사용 안 함</option>
        </select>
      </label>
    </div>

    <div class="tabs">
      <button id="tabTableBtn" class="tab active" onclick="switchTab('table')">표 편집기 (초보자 추천)</button>
      <button id="tabTextBtn" class="tab" onclick="switchTab('text')">Batch 텍스트 (batch.txt)</button>
    </div>

    <!-- Table Editor -->
    <div id="tabTable">
      <div class="row" style="margin-bottom:10px;justify-content:space-between;">
        <div class="row">
          <button class="small" onclick="addJobRow()">+ 레이어 작업 추가</button>
          <button class="small" onclick="toggleAllRows(true)">전체 선택</button>
          <button class="small" onclick="toggleAllRows(false)">전체 해제</button>
        </div>
        <span class="muted">레이어는 단일(<code>1:0</code>) 또는 다중 병합(<code>1:0+2:0</code>) 모두 가능합니다</span>
      </div>
      <div style="overflow-x:auto;">
        <table>
          <thead>
            <tr>
              <th style="width:36px;">선택</th>
              <th style="width:130px;">레이어 (L:DT)</th>
              <th>MEBES 출력 파일명 (유저 지정)</th>
              <th style="width:150px;">패턴 이름 (Header)</th>
              <th style="width:90px;">Mode</th>
              <th style="width:100px;">AU (µm)</th>
              <th style="width:95px;">Stripe</th>
              <th style="width:60px;">삭제</th>
            </tr>
          </thead>
          <tbody id="jobsBody"></tbody>
        </table>
      </div>
    </div>

    <!-- Batch Text Editor -->
    <div id="tabText" class="hidden">
      <div class="muted" style="margin-bottom:8px;">
        형식: <code>레이어[:DT], 출력파일명 [, 패턴이름] [, Mode] [, AU] [, Stripe]</code> (주석: <code>#</code>)
      </div>
      <textarea id="batchTextarea" spellcheck="false"></textarea>
      <div class="row" style="margin-top:8px;">
        <button onclick="applyTextToTable()">텍스트 → 표에 반영</button>
        <button onclick="syncTableToText()">표 → 텍스트 새로고침</button>
      </div>
    </div>
  </section>

  <!-- STEP 3: Run & Results -->
  <section class="card">
    <div class="card-title">
      <span><span class="step-num">3</span>일괄 Fracturing 실행 및 결과</span>
      <button id="runBtn" class="primary" onclick="runBatch()">일괄 Fracturing 실행</button>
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
</main>

<!-- Inspect Modal -->
<div id="inspectModal" class="modal-bg hidden" onclick="if(event.target===this) closeModal()">
  <div class="modal">
    <div class="card-title">
      <span>MEBES 파일 검사 결과</span>
      <button class="small" onclick="closeModal()">닫기</button>
    </div>
    <pre id="inspectContent"></pre>
  </div>
</div>
<input id="mebesInspectInput" type="file" accept=".mebes,.mbs,*" class="hidden" />

<script>
let currentGdsPath = "";
let jobs = [];

function esc(s) {
  return String(s ?? "").replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}

function renderJobs() {
  const tb = document.getElementById("jobsBody");
  if (!jobs.length) {
    tb.innerHTML = '<tr><td colspan="8" class="muted" style="text-align:center;padding:18px;">작업이 없습니다. GDS 파일을 불러오거나 "+ 레이어 작업 추가"를 클릭하세요.</td></tr>';
    return;
  }
  tb.innerHTML = jobs.map((j, idx) => `
    <tr>
      <td><input type="checkbox" ${j.enabled !== false ? 'checked' : ''} onchange="jobs[${idx}].enabled=this.checked" /></td>
      <td><input type="text" value="${esc(j.layer_spec)}" onchange="jobs[${idx}].layer_spec=this.value" placeholder="1:0" /></td>
      <td><input type="text" value="${esc(j.output_filename)}" onchange="jobs[${idx}].output_filename=this.value" placeholder="metal1.mebes" /></td>
      <td><input type="text" value="${esc(j.pattern_name)}" onchange="jobs[${idx}].pattern_name=this.value" placeholder="METAL1" /></td>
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
    </tr>
  `).join("");
}

function addJobRow() {
  jobs.push({ enabled: true, layer_spec: "1:0", output_filename: `layer_${jobs.length + 1}.mebes`, pattern_name: `L${jobs.length + 1}`, mode: "", au: "", stripe: "" });
  renderJobs();
}

function removeJob(idx) {
  jobs.splice(idx, 1);
  renderJobs();
}

function toggleAllRows(v) {
  jobs.forEach(j => j.enabled = v);
  renderJobs();
}

function buildBatchTextFromUI() {
  const lines = [
    "# GDSII to MEBES Batch Configuration",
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
  lines.push("# Jobs");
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

function syncTableToText() {
  document.getElementById("batchTextarea").value = buildBatchTextFromUI();
}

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
    enabled: true,
    layer_spec: j.layer_spec || "",
    output_filename: j.output_filename || "",
    pattern_name: j.pattern_name || "",
    mode: j.mode ? String(j.mode) : "",
    au: j.au ? String(j.au) : "",
    stripe: j.stripe ? String(j.stripe) : ""
  }));
  renderJobs();
  switchTab("table");
}

function switchTab(name) {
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
    <div><b>발견된 레이어:</b> ${(data.layers || []).length}개</div>
  `;

  const stem = (data.display_name || "mask").replace(/\.[^.]+$/, "");
  jobs = (data.layers || []).map(l => ({
    enabled: true,
    layer_spec: `${l.layer}:${l.datatype}`,
    output_filename: `${stem}_L${l.layer}_${l.datatype}.mebes`,
    pattern_name: `L${l.layer}_${l.datatype}`,
    mode: "", au: "", stripe: ""
  }));
  renderJobs();
  syncTableToText();
  document.getElementById("runStatus").textContent = `${jobs.length}개 레이어가 로드되었습니다. 출력 파일명을 확인하고 "일괄 Fracturing 실행"을 누르세요.`;
}

async function uploadGdsFile(file) {
  document.getElementById("runStatus").textContent = "GDS 파일 업로드 및 스캔 중...";
  const resp = await fetch("/api/upload-gds?name=" + encodeURIComponent(file.name), {
    method: "POST", body: file
  });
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
  if (!currentGdsPath && !batchText.includes("input =")) {
    alert("먼저 GDS 파일을 불러오세요."); return;
  }
  const btn = document.getElementById("runBtn");
  btn.disabled = true;
  document.getElementById("runStatus").textContent = "Fracturing 실행 중...";
  try {
    const resp = await fetch("/api/run-batch", { method: "POST", body: batchText });
    const data = await resp.json();
    if (!resp.ok) { alert("실행 오류: " + data.error); return; }

    const okCount = data.results.filter(r => r.success).length;
    document.getElementById("runStatus").textContent =
      `완료: 총 ${data.results.length}건 중 ${okCount}건 성공`;

    const wrap = document.getElementById("resultsWrap");
    wrap.classList.remove("hidden");
    document.getElementById("resultsBody").innerHTML = data.results.map(r => `
      <tr>
        <td>${r.success ? '<span class="status-ok">성공</span>' : '<span class="status-err">실패</span>'}</td>
        <td><code>${esc(r.layer_spec)}</code></td>
        <td>${esc(r.output_path)}</td>
        <td>${r.success ? `${r.total_figures} (${r.rectangles}/${r.parallelograms}/${r.trapezoids})` : esc(r.error)}</td>
        <td>${r.success ? r.stripes : '-'}</td>
        <td>${r.success ? (r.bytes.toLocaleString() + ' B') : '-'}</td>
        <td>
          ${r.success ? `
            <a href="/api/download?id=${r.download_id}" style="margin-right:6px;"><button class="small">다운로드</button></a>
            <button class="small" onclick="inspectById(${r.download_id})">검사</button>
          ` : '-'}
        </td>
      </tr>
    `).join("");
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

async function inspectById(id) {
  const resp = await fetch("/api/inspect?id=" + id);
  const data = await resp.json();
  if (!resp.ok) { alert("검사 오류: " + data.error); return; }
  document.getElementById("inspectContent").textContent = JSON.stringify(data, null, 2);
  document.getElementById("inspectModal").classList.remove("hidden");
}

function openMebesInspectUpload() {
  document.getElementById("mebesInspectInput").click();
}

function closeModal() {
  document.getElementById("inspectModal").classList.add("hidden");
}

async function shutdownServer() {
  if (!confirm("GDS2MEBES GUI 서버를 종료할까요?")) return;
  await fetch("/api/shutdown", { method: "POST" }).catch(() => {});
  document.body.innerHTML = '<div style="padding:40px;text-align:center;"><h2>서버가 종료되었습니다. 이 창을 닫으셔도 됩니다.</h2></div>';
}

// Event bindings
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
document.getElementById("mebesInspectInput").addEventListener("change", async e => {
  if (!e.target.files.length) return;
  const resp = await fetch("/api/inspect-mebes", { method: "POST", body: e.target.files[0] });
  const data = await resp.json();
  if (!resp.ok) { alert("MEBES 검사 오류: " + data.error); return; }
  document.getElementById("inspectContent").textContent = JSON.stringify(data, null, 2);
  document.getElementById("inspectModal").classList.remove("hidden");
});

renderJobs();
</script>
</body>
</html>
)HTML";

} // namespace fracturing
