/* FORENSIX v1.2 — Desktop Forensic IDE Workbench Controller
 * Zero third-party dependencies. All forensic data comes live from
 * GUI\SERVER.PY -> GUI\DOS_BRIDGE.PY -> 16-bit BUILD\FORENSIX.EXE / BENCH.EXE.
 */

const state = {
  port: 8765,
  images: [],
  reports: [],
  recoveredList: [],
  activeImage: null,
  metadata: null,
  integrity: null,
  hexRows: [],
  hexBytesFlat: [],     // [{ offset, val, hex, ch }]
  selectedIdx: -1,
  hexBaseOffset: 0,
  hexHistory: [],
  scan: null,
  carve: null,
  crc: null,
  fat: null,
  fatFilter: "all",
  benchmark: null,
  report: null,
  warnings: [],
  consoleEntries: [],
  previewZoom: "fit",
  selectedArtifact: null,
  busy: false,
};

const $ = (id) => document.getElementById(id);

function esc(s) {
  return String(s ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function fmtHex8(n) {
  return "0x" + (n >>> 0).toString(16).toUpperCase().padStart(8, "0");
}

function fmtHex2(n) {
  return (n & 0xff).toString(16).toUpperCase().padStart(2, "0");
}

function fmtBin8(n) {
  const b = (n & 0xff).toString(2).padStart(8, "0");
  return b.slice(0, 4) + " " + b.slice(4);
}

function setBusy(on) {
  state.busy = on;
  $("progressBar").classList.toggle("active", on);
  const hasEv = !!state.activeImage;
  $("btnOpenImg").disabled = on;
  $("btnAcquireUsb").disabled = on;
  $("btnFullRun").disabled = on || !hasEv;
  $("btnTopBench").disabled = on;
  $("btnTopExport").disabled = on || !hasEv;
  $("btnScanOnly").disabled = on || !hasEv;
  $("btnCarveOnly").disabled = on || !hasEv;
  $("btnFatRun").disabled = on || !hasEv;
  $("btnCrcRun").disabled = on || !hasEv;
  $("btnReportGen").disabled = on || !hasEv;
  $("btnBenchRun").disabled = on;
  $("btnCompareRun").disabled = on;
}

function logConsole(cObj) {
  if (!cObj) return;
  const stamp = new Date().toTimeString().slice(0, 8);
  const block = `[${stamp}] $ ${cObj.dosbox_cmd}\n> ${cObj.command}  (exit=${cObj.returncode}, ${cObj.elapsed_ms} ms)\n${cObj.raw_stdout || ""}\n`;
  state.consoleEntries.push(block);
  if (state.consoleEntries.length > 25) state.consoleEntries.shift();
  $("btab-console").textContent = state.consoleEntries.join("\n-----------------------------------------------------------------------------\n");
  $("btab-console").scrollTop = $("btab-console").scrollHeight;
  $("consoleLastMeta").textContent = `${cObj.command} | exit ${cObj.returncode} | ${cObj.elapsed_ms} ms`;
  $("sbLatency").textContent = `LAST DOSBOX RUN: ${cObj.elapsed_ms} ms`;
}

function updateIntegrity(intObj) {
  if (!intObj || !intObj.sha256_after) return;
  state.integrity = intObj;
  const ok = !!intObj.preserved;
  const btn = $("btnShaSeal");
  btn.classList.remove("ok", "err");
  btn.classList.add(ok ? "ok" : "err");
  $("sealLabel").textContent = ok
    ? `SHA-256: UNMODIFIED (${intObj.sha256_after.slice(0, 8)})`
    : "SHA-256: MODIFIED";
  $("sbSha").textContent = ok ? "SHA-256: VERIFIED UNMODIFIED" : "SHA-256: MISMATCH";
  $("sbSha").className = ok ? "sb-ok" : "sb-err";
  renderIntegrityTable();
}

async function apiPost(url, payload) {
  setBusy(true);
  try {
    const resp = await fetch(url, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload || {}),
    });
    const data = await resp.json();
    if (data.console) logConsole(data.console);
    if (data.integrity && data.integrity.sha256_after) updateIntegrity(data.integrity);
    if (!resp.ok || !data.ok) {
      const msg = data.error || `HTTP ${resp.status}`;
      logConsole({ dosbox_cmd: url, command: "ERROR", returncode: resp.status, elapsed_ms: 0, raw_stdout: msg });
      $("consoleLastMeta").textContent = `ERROR: ${msg}`;
      throw new Error(msg);
    }
    return data;
  } finally {
    setBusy(false);
  }
}

// ---------------------------------------------------------------------------
// Tabs & Bottom Panel
// ---------------------------------------------------------------------------

function switchTab(name) {
  document.querySelectorAll(".tab").forEach((t) => t.classList.toggle("active", t.dataset.tab === name));
  document.querySelectorAll(".tab-pane").forEach((p) => p.classList.toggle("active", p.id === `tab-${name}`));
}

function switchBottomTab(name) {
  document.querySelectorAll(".btab").forEach((t) => t.classList.toggle("active", t.dataset.btab === name));
  $("btab-console").classList.toggle("active", name === "console");
  $("btab-warnings").classList.toggle("active", name === "warnings");
}

function toggleBottomPanel() {
  const bp = $("bottomPanel");
  const sp = $("splitBottom");
  const collapsed = bp.classList.toggle("collapsed");
  sp.classList.toggle("hidden", collapsed);
}

// ---------------------------------------------------------------------------
// Resizable Pane Splitters
// ---------------------------------------------------------------------------

function initSplitters() {
  function attachV(splitterEl, paneEl, invert) {
    let startX = 0, startW = 0;
    splitterEl.addEventListener("mousedown", (e) => {
      e.preventDefault();
      startX = e.clientX;
      startW = paneEl.getBoundingClientRect().width;
      splitterEl.classList.add("dragging");
      const onMove = (ev) => {
        const dx = invert ? (startX - ev.clientX) : (ev.clientX - startX);
        paneEl.style.width = `${Math.max(170, Math.min(460, startW + dx))}px`;
      };
      const onUp = () => {
        splitterEl.classList.remove("dragging");
        window.removeEventListener("mousemove", onMove);
        window.removeEventListener("mouseup", onUp);
      };
      window.addEventListener("mousemove", onMove);
      window.addEventListener("mouseup", onUp);
    });
  }
  attachV($("splitLeft"), $("paneLeft"), false);
  attachV($("splitRight"), $("paneRight"), true);

  const spH = $("splitBottom");
  const bp = $("bottomPanel");
  spH.addEventListener("mousedown", (e) => {
    e.preventDefault();
    const startY = e.clientY;
    const startH = bp.getBoundingClientRect().height;
    spH.classList.add("dragging");
    const onMove = (ev) => {
      bp.style.height = `${Math.max(90, Math.min(420, startH + (startY - ev.clientY)))}px`;
    };
    const onUp = () => {
      spH.classList.remove("dragging");
      window.removeEventListener("mousemove", onMove);
      window.removeEventListener("mouseup", onUp);
    };
    window.addEventListener("mousemove", onMove);
    window.addEventListener("mouseup", onUp);
  });
}

// ---------------------------------------------------------------------------
// Case Explorer Tree (Left Pane)
// ---------------------------------------------------------------------------

function renderCaseTree() {
  const root = $("caseTree");
  const hits = state.scan ? state.scan.hits : [];
  const recs = state.carve ? state.carve.records : [];
  const recovered = recs.filter((r) => r.stage === "RECOVERED");
  const rejected = recs.filter((r) => r.stage === "REJECTED");

  let html = "";

  // Group 1: Evidence Image
  html += `<div class="tree-group">
    <div class="tree-group-hdr"><span>EVIDENCE IMAGE</span><span class="tree-count">${state.activeImage ? 1 : 0}</span></div>`;
  if (state.activeImage) {
    html += `<div class="tree-item" data-act="open-hex"><span class="tree-item-lbl mono">${esc(state.activeImage)}</span><span class="tag tag-muted">RO</span></div>`;
    html += `<div class="tree-item" data-act="open-crc"><span class="tree-item-lbl">Integrity (CRC-16/ARC)</span><span class="mono muted">${state.crc ? esc(state.crc.crc16) : "--"}</span></div>`;
  } else {
    html += `<div class="tree-item-muted">No image loaded</div>`;
  }
  html += `</div>`;

  // Group 2: Signature Hits
  html += `<div class="tree-group">
    <div class="tree-group-hdr"><span>SIGNATURE HITS (8086 MASM)</span><span class="tree-count">${hits.length}</span></div>`;
  if (hits.length) {
    hits.forEach((h) => {
      html += `<div class="tree-item" data-act="jump-hex" data-off="${esc(h.offset_hex)}">
        <span class="tree-item-lbl mono">${esc(h.offset_hex)}  ${esc(h.format)}</span>
        <span class="tag tag-warn">UNVAL</span>
      </div>`;
    });
  } else {
    html += `<div class="tree-item-muted">Run MASM scan (Opt 3)</div>`;
  }
  html += `</div>`;

  // Group 3: Carved Artifacts
  html += `<div class="tree-group">
    <div class="tree-group-hdr"><span>CARVED ARTIFACTS (RECOVER\\)</span><span class="tree-count">${recovered.length}</span></div>`;
  if (recovered.length) {
    recovered.forEach((r) => {
      html += `<div class="tree-item" data-act="inspect-rec" data-idx="${r.index}">
        <span class="tree-item-lbl mono">${esc(r.filename)}</span>
        <span class="tag tag-ok">${esc(r.format)}</span>
      </div>`;
    });
  }
  if (rejected.length) {
    html += `<div class="tree-item-muted">Rejected (${rejected.length})</div>`;
    rejected.forEach((r) => {
      html += `<div class="tree-item" data-act="jump-hex" data-off="${esc(r.offset_hex)}" style="padding-left:26px;">
        <span class="tree-item-lbl mono muted">${esc(r.offset_hex)} ${esc(r.output_or_reason)}</span>
      </div>`;
    });
  }
  if (!recovered.length && !rejected.length) {
    html += `<div class="tree-item-muted">No carved artifacts</div>`;
  }
  html += `</div>`;

  // Group 4: Filesystem
  html += `<div class="tree-group">
    <div class="tree-group-hdr"><span>FILESYSTEM (FAT12/FAT16)</span><span class="tree-count">${state.fat && state.fat.valid_fat ? state.fat.bpb.fat_type : "--"}</span></div>`;
  if (state.fat && state.fat.valid_fat) {
    html += `<div class="tree-item" data-act="open-fat" data-filter="all"><span class="tree-item-lbl">BPB Geometry (${state.fat.bpb.cluster_count} clus)</span><span class="tag tag-ok">${esc(state.fat.bpb.fat_type)}</span></div>`;
    state.fat.entries.forEach((e, i) => {
      const cls = !e.is_deleted ? "tag-muted" : (e.status_kind === "deleted_free" ? "tag-warn" : "tag-err");
      const lbl = !e.is_deleted ? "ACT" : (e.status_kind === "deleted_free" ? "FREE" : "OVWRT");
      html += `<div class="tree-item" data-act="inspect-fat" data-fidx="${i}">
        <span class="tree-item-lbl mono">${esc(e.name)}</span>
        <span class="tag ${cls}">${lbl}</span>
      </div>`;
    });
  } else if (state.fat && !state.fat.valid_fat) {
    html += `<div class="tree-item-muted">Non-FAT raw image</div>`;
  } else {
    html += `<div class="tree-item-muted">Not analyzed</div>`;
  }
  html += `</div>`;

  // Group 5: Reports & Benchmarks
  html += `<div class="tree-group">
    <div class="tree-group-hdr"><span>REPORTS &amp; BENCHMARKS</span><span class="tree-count">${state.reports.length}</span></div>
    <div class="tree-item" data-act="open-bench"><span class="tree-item-lbl">C vs. 8086 MASM Benchmark</span><span class="tag tag-accent">BIOS</span></div>`;
  state.reports.forEach((rp) => {
    html += `<div class="tree-item" data-act="open-report" data-rname="${esc(rp.name)}">
      <span class="tree-item-lbl mono">${esc(rp.name)}</span>
      <span class="mono muted">${rp.size} B</span>
    </div>`;
  });
  html += `</div>`;

  root.innerHTML = html;

  root.querySelectorAll(".tree-item").forEach((el) => {
    el.addEventListener("click", async () => {
      const act = el.dataset.act;
      if (act === "open-hex") switchTab("hex");
      else if (act === "open-crc") switchTab("integrity");
      else if (act === "open-bench") switchTab("benchmarks");
      else if (act === "open-fat") {
        switchTab("fat");
      } else if (act === "jump-hex") {
        await jumpToHexOffset(el.dataset.off, true);
      } else if (act === "inspect-rec") {
        const idx = parseInt(el.dataset.idx, 10);
        const rec = (state.carve?.records || []).find((r) => r.index === idx);
        if (rec) {
          switchTab("carving");
          selectArtifact(rec);
        }
      } else if (act === "inspect-fat") {
        const fi = parseInt(el.dataset.fidx, 10);
        const ent = state.fat?.entries?.[fi];
        if (ent) {
          switchTab("fat");
          renderFatInspector(ent);
        }
      } else if (act === "open-report") {
        await loadExistingReport(el.dataset.rname);
      }
    });
  });
}

// ---------------------------------------------------------------------------
// Hex Grid + Synchronized Byte Selection + ImHex Data Inspector
// ---------------------------------------------------------------------------

function buildSignatureRangeMap() {
  const map = new Map();
  const sigLens = { BMP: 2, JPEG: 3, PDF: 5, PNG: 8, ZIP: 4 };
  const carveByOff = new Map();
  if (state.carve?.records) {
    state.carve.records.forEach((r) => carveByOff.set(r.offset_dec, r));
  }
  if (state.scan?.hits) {
    state.scan.hits.forEach((h) => {
      const len = sigLens[h.format] || 2;
      const cr = carveByOff.get(h.offset_dec);
      const cls = cr && cr.stage === "RECOVERED" ? "sig-ok" : "sig-hit";
      const tip = cr
        ? `${h.format} @ ${h.offset_hex} (${cr.stage}: ${cr.output_or_reason})`
        : `${h.format} @ ${h.offset_hex} (Signature Detected - Unvalidated)`;
      for (let k = 0; k < len; k++) {
        map.set(h.offset_dec + k, { cls, tip, fmt: h.format, base: h.offset_dec });
      }
    });
  }
  return map;
}

function renderHexGrid(rows, selectOffsetDec = null) {
  state.hexRows = rows || [];
  state.hexBytesFlat = [];
  const grid = $("hexGrid");
  if (!state.hexRows.length) {
    grid.innerHTML = `<div class="empty-msg">No bytes at requested offset (empty file or EOF).</div>`;
    return;
  }

  const sigMap = buildSignatureRangeMap();
  let flatIdx = 0;
  let targetIdx = 0;

  const html = state.hexRows.map((row) => {
    let bytesHtml = "";
    let ascHtml = "";
    for (let i = 0; i < 16; i++) {
      if (i < row.bytes.length) {
        const off = row.offset_dec + i;
        const hex = row.bytes[i];
        const val = parseInt(hex, 16);
        const ch = row.ascii[i] || ".";
        const isNull = val === 0;
        const sig = sigMap.get(off);
        const gapCls = i === 7 ? " gap" : "";
        const bCls = `hx-byte${gapCls}${isNull ? " null" : ""}${sig ? " " + sig.cls : ""}`;
        const aCls = `hx-asc${isNull ? " null" : ""}`;
        const tipAttr = sig ? ` title="${esc(sig.tip)}"` : "";
        bytesHtml += `<span class="${bCls}" data-fi="${flatIdx}"${tipAttr}>${hex}</span>`;
        ascHtml += `<span class="${aCls}" data-fi="${flatIdx}">${esc(ch)}</span>`;
        state.hexBytesFlat.push({ offset: off, val, hex, ch });
        if (selectOffsetDec !== null && off === selectOffsetDec) targetIdx = flatIdx;
        flatIdx++;
      } else {
        bytesHtml += `<span class="hx-byte${i === 7 ? " gap" : ""}">  </span>`;
        ascHtml += `<span class="hx-asc"> </span>`;
      }
    }
    return `<div class="hx-row"><span class="hx-col-off">${esc(row.offset_hex)}</span><span class="hx-col-bytes">${bytesHtml}</span><span class="hx-col-asc">${ascHtml}</span></div>`;
  }).join("");

  grid.innerHTML = html;

  grid.querySelectorAll("[data-fi]").forEach((el) => {
    const fi = parseInt(el.dataset.fi, 10);
    el.addEventListener("mouseenter", () => togglePairClass(fi, "hover", true));
    el.addEventListener("mouseleave", () => togglePairClass(fi, "hover", false));
    el.addEventListener("click", () => selectHexByte(fi));
  });

  if (state.hexBytesFlat.length > 0) selectHexByte(targetIdx);
}

function togglePairClass(fi, cls, on) {
  $("hexGrid").querySelectorAll(`[data-fi="${fi}"]`).forEach((n) => n.classList.toggle(cls, on));
}

function detectStructureField(off) {
  if (state.fat?.valid_fat && off < 512) {
    if (off <= 2) return "FAT BS_jmpBoot (Jump Instruction)";
    if (off >= 3 && off <= 10) return "FAT BS_OEMName";
    if (off >= 11 && off <= 12) return "FAT BPB_BytsPerSec (UInt16 LE)";
    if (off === 13) return "FAT BPB_SecPerClus (UInt8)";
    if (off >= 14 && off <= 15) return "FAT BPB_RsvdSecCnt (UInt16 LE)";
    if (off === 16) return "FAT BPB_NumFATs (UInt8)";
    if (off >= 17 && off <= 18) return "FAT BPB_RootEntCnt (UInt16 LE)";
    if (off >= 19 && off <= 20) return "FAT BPB_TotSec16 (UInt16 LE)";
    if (off >= 22 && off <= 23) return "FAT BPB_FATSz16 (UInt16 LE)";
    if (off >= 54 && off <= 61) return "FAT BS_FilSysType (ASCII Label — Ignored)";
    if (off >= 510 && off <= 511) return "FAT Boot Signature (0x55 0xAA)";
  }
  if (state.scan?.hits) {
    for (const h of state.scan.hits) {
      const rel = off - h.offset_dec;
      if (h.format === "BMP" && rel >= 0 && rel < 54) {
        if (rel < 2) return "BMP bfType ('BM')";
        if (rel < 6) return "BMP bfSize (UInt32 LE)";
        if (rel >= 10 && rel < 14) return "BMP bfOffBits (UInt32 LE)";
        if (rel >= 14 && rel < 18) return "BMP DIB biSize (UInt32 LE)";
        if (rel >= 18 && rel < 22) return "BMP DIB biWidth (UInt32 LE)";
        if (rel >= 22 && rel < 26) return "BMP DIB biHeight (UInt32 LE)";
        if (rel >= 28 && rel < 30) return "BMP DIB biBitCount (UInt16 LE)";
        return "BMP 54-Byte Header";
      }
      if (h.format === "JPEG" && rel >= 0 && rel < 4) return "JPEG SOI / Marker Header";
      if (h.format === "PDF" && rel >= 0 && rel < 8) return "PDF Version Header (%PDF-x.y)";
    }
  }
  return "Raw Binary Data";
}

function selectHexByte(fi) {
  if (fi < 0 || fi >= state.hexBytesFlat.length) return;
  if (state.selectedIdx >= 0) togglePairClass(state.selectedIdx, "selected", false);
  state.selectedIdx = fi;
  togglePairClass(fi, "selected", true);

  const cur = state.hexBytesFlat[fi];
  const b0 = cur.val;
  const b1 = fi + 1 < state.hexBytesFlat.length ? state.hexBytesFlat[fi + 1].val : null;
  const b2 = fi + 2 < state.hexBytesFlat.length ? state.hexBytesFlat[fi + 2].val : null;
  const b3 = fi + 3 < state.hexBytesFlat.length ? state.hexBytesFlat[fi + 3].val : null;

  const int8 = b0 > 127 ? b0 - 256 : b0;
  const u16le = b1 !== null ? (b0 | (b1 << 8)) : null;
  const u16be = b1 !== null ? ((b0 << 8) | b1) : null;
  const u32le = b3 !== null ? ((b0 | (b1 << 8) | (b2 << 16) | (b3 << 24)) >>> 0) : null;
  const u32be = b3 !== null ? (((b0 << 24) | (b1 << 16) | (b2 << 8) | b3) >>> 0) : null;
  const printable = b0 >= 0x20 && b0 <= 0x7e ? `'${String.fromCharCode(b0)}'` : "Non-printable";
  const structMatch = detectStructureField(cur.offset);

  $("sbOffset").textContent = `OFFSET: ${fmtHex8(cur.offset)} (${cur.offset})`;
  $("sbByte").textContent = `BYTE: 0x${cur.hex} (${printable})`;

  $("inspectorTitle").textContent = "DATA INSPECTOR";
  $("inspectorSub").textContent = fmtHex8(cur.offset);
  $("inspectorBody").innerHTML = `
    <table class="insp-table">
      <tr><td class="insp-k">Offset (Hex)</td><td class="insp-v">${fmtHex8(cur.offset)}</td></tr>
      <tr><td class="insp-k">Offset (Dec)</td><td class="insp-v">${cur.offset.toLocaleString()}</td></tr>
      <tr><td class="insp-k">Binary (8-bit)</td><td class="insp-v">${fmtBin8(b0)}</td></tr>
      <tr><td class="insp-k">UInt8 / Int8</td><td class="insp-v">${b0} / ${int8} (0x${cur.hex})</td></tr>
      <tr><td class="insp-k">UInt16 (LE)</td><td class="insp-v">${u16le !== null ? `${u16le} (0x${u16le.toString(16).toUpperCase().padStart(4, "0")})` : "--"}</td></tr>
      <tr><td class="insp-k">UInt16 (BE)</td><td class="insp-v">${u16be !== null ? `${u16be} (0x${u16be.toString(16).toUpperCase().padStart(4, "0")})` : "--"}</td></tr>
      <tr><td class="insp-k">UInt32 (LE)</td><td class="insp-v">${u32le !== null ? `${u32le.toLocaleString()} (${fmtHex8(u32le)})` : "--"}</td></tr>
      <tr><td class="insp-k">UInt32 (BE)</td><td class="insp-v">${u32be !== null ? `${u32be.toLocaleString()} (${fmtHex8(u32be)})` : "--"}</td></tr>
      <tr><td class="insp-k">ASCII</td><td class="insp-v">${esc(printable)}</td></tr>
      <tr><td class="insp-k">Structure</td><td class="insp-v" style="color:var(--accent);">${esc(structMatch)}</td></tr>
    </table>
  `;
}

// ---------------------------------------------------------------------------
// Carving, Artifact Preview, FAT, Integrity, Warnings, Benchmarks, Report
// ---------------------------------------------------------------------------

function renderCarvingTab() {
  const tbody = $("carveTbody");
  const hits = state.scan?.hits || [];
  const recs = state.carve?.records || [];

  $("tcCarving").textContent = recs.length || hits.length;

  if (state.carve) {
    $("carveMetrics").textContent =
      `Candidates: ${state.carve.candidates} | Validated: ${state.carve.validated} | Recovered: ${state.carve.recovered} | Rejected: ${state.carve.rejected}`;
  } else {
    $("carveMetrics").textContent = `MASM Signature Hits: ${hits.length} (Unvalidated — Click Validate & Carve)`;
  }

  const rowsToRender = recs.length ? recs : hits.map((h) => ({
    index: h.index,
    format: h.format,
    offset_hex: h.offset_hex,
    offset_dec: h.offset_dec,
    size: 0,
    stage: "UNVALIDATED",
    output_or_reason: "Signature Detected (Unvalidated)",
    crc16_masm: null,
  }));

  if (!rowsToRender.length) {
    tbody.innerHTML = `<tr><td colspan="8" class="empty-cell">No signatures detected.</td></tr>`;
    return;
  }

  tbody.innerHTML = rowsToRender.map((r) => {
    let badge = `<span class="tag tag-warn">SIGNATURE DETECTED</span>`;
    if (r.stage === "RECOVERED") badge = `<span class="tag tag-ok">RECOVERED</span>`;
    else if (r.stage === "REJECTED") badge = `<span class="tag tag-err">REJECTED</span>`;
    return `
      <tr data-ridx="${r.index}">
        <td class="num">${r.index}</td>
        <td class="mono">${esc(r.format)}</td>
        <td class="num">${esc(r.offset_hex)}</td>
        <td class="num">${r.size ? r.size.toLocaleString() : "--"}</td>
        <td>${badge}</td>
        <td class="mono">${esc(r.output_or_reason)}</td>
        <td class="num">${r.crc16_masm ? esc(r.crc16_masm) : "--"}</td>
        <td>
          <button class="ctrl btn btn-xs act-hex" data-off="${esc(r.offset_hex)}">Hex</button>
          ${r.stage === "RECOVERED" ? `<button class="ctrl btn btn-xs act-insp" data-ridx="${r.index}">Inspect</button>` : ""}
        </td>
      </tr>
    `;
  }).join("");

  tbody.querySelectorAll(".act-hex").forEach((b) => {
    b.addEventListener("click", (e) => {
      e.stopPropagation();
      jumpToHexOffset(b.dataset.off, true);
    });
  });

  tbody.querySelectorAll("tr[data-ridx]").forEach((tr) => {
    tr.addEventListener("click", () => {
      const idx = parseInt(tr.dataset.ridx, 10);
      const rec = recs.find((x) => x.index === idx);
      if (rec) {
        tbody.querySelectorAll("tr").forEach((x) => x.classList.remove("row-sel"));
        tr.classList.add("row-sel");
        selectArtifact(rec);
      }
    });
  });

  // Auto-select first recovered artifact if present
  const firstRec = recs.find((r) => r.stage === "RECOVERED");
  if (firstRec) selectArtifact(firstRec);
}

function selectArtifact(rec) {
  state.selectedArtifact = rec;
  const stage = $("previewStage");
  const dl = $("btnPreviewDl");

  $("inspectorTitle").textContent = "ARTIFACT INSPECTOR";
  $("inspectorSub").textContent = rec.filename || rec.offset_hex;
  $("inspectorBody").innerHTML = `
    <table class="insp-table">
      <tr><td class="insp-k">Format</td><td class="insp-v">${esc(rec.format)}</td></tr>
      <tr><td class="insp-k">Start Offset</td><td class="insp-v">${esc(rec.offset_hex)} (${rec.offset_dec})</td></tr>
      <tr><td class="insp-k">Payload Size</td><td class="insp-v">${rec.size.toLocaleString()} bytes</td></tr>
      <tr><td class="insp-k">Outcome</td><td class="insp-v">${esc(rec.stage)}</td></tr>
      <tr><td class="insp-k">Path / Code</td><td class="insp-v">${esc(rec.output_or_reason)}</td></tr>
      <tr><td class="insp-k">MASM CRC-16</td><td class="insp-v">${esc(rec.crc16_masm || "--")}</td></tr>
    </table>
    <div style="padding:8px;display:flex;gap:6px;">
      <button class="ctrl btn" id="inspJumpBtn">Jump to Offset</button>
      ${rec.preview_url ? `<a class="ctrl btn btn-accent" href="${rec.preview_url}?download=1" download>Download</a>` : ""}
    </div>
  `;
  $("inspJumpBtn").addEventListener("click", () => jumpToHexOffset(rec.offset_hex, true));

  if (rec.stage !== "RECOVERED" || !rec.preview_url) {
    $("previewTitle").textContent = `REJECTED: ${rec.output_or_reason}`;
    stage.innerHTML = `<div class="empty-msg">Candidate at ${esc(rec.offset_hex)} failed validation (${esc(rec.output_or_reason)}). No file written to RECOVER\\.</div>`;
    $("previewMeta").textContent = "";
    dl.classList.add("hidden");
    return;
  }

  $("previewTitle").textContent = rec.filename;
  const url = `${rec.preview_url}?t=${Date.now()}`;
  dl.href = `${rec.preview_url}?download=1`;
  dl.classList.remove("hidden");

  if (rec.format === "BMP" || rec.format === "JPEG") {
    stage.innerHTML = `<img id="previewImg" class="${state.previewZoom === "fit" ? "fit" : "actual"}" src="${url}" alt="${esc(rec.filename)}" />`;
    const img = $("previewImg");
    img.addEventListener("load", () => {
      $("previewMeta").textContent = `${rec.filename} | ${img.naturalWidth}x${img.naturalHeight} px | ${rec.size} B | MASM CRC-16: ${rec.crc16_masm || "--"}`;
    });
  } else if (rec.format === "PDF") {
    stage.innerHTML = `<iframe src="${url}" title="${esc(rec.filename)}"></iframe>`;
    $("previewMeta").textContent = `${rec.filename} | PDF Contiguous Carve | ${rec.size} B | MASM CRC-16: ${rec.crc16_masm || "--"}`;
  }
}

function renderFatTab() {
  const bpbEl = $("fatBpbSection");
  const tbody = $("fatTbody");
  if (!state.fat) return;

  if (!state.fat.valid_fat) {
    $("fatFormulaLine").textContent = "BPB validation failed (non-FAT raw image)";
    bpbEl.innerHTML = `<div class="empty-msg">${esc(state.fat.message || "Not a valid FAT12/FAT16 volume.")}</div>`;
    tbody.innerHTML = `<tr><td colspan="5" class="empty-cell">No root directory available.</td></tr>`;
    return;
  }

  const b = state.fat.bpb;
  $("fatFormulaLine").textContent = `Cluster Rule: DataClusters = ${b.cluster_count} -> ${b.fat_type} (BPB ASCII label ignored)`;
  bpbEl.innerHTML = `
    <div class="prop-grid">
      <div class="prop-row"><span class="prop-k">Filesystem Type</span><span class="prop-v"><span class="tag tag-ok">${esc(b.fat_type)}</span></span></div>
      <div class="prop-row"><span class="prop-k">Data Clusters</span><span class="prop-v">${b.cluster_count.toLocaleString()}</span></div>
      <div class="prop-row"><span class="prop-k">OEM Name</span><span class="prop-v">"${esc(b.oem_name)}"</span></div>
      <div class="prop-row"><span class="prop-k">Bytes / Sector</span><span class="prop-v">${b.bytes_per_sector}</span></div>
      <div class="prop-row"><span class="prop-k">Sectors / Cluster</span><span class="prop-v">${b.sectors_per_cluster}</span></div>
      <div class="prop-row"><span class="prop-k">Reserved Sectors</span><span class="prop-v">${b.reserved_sectors}</span></div>
      <div class="prop-row"><span class="prop-k">FATs / Sectors per FAT</span><span class="prop-v">${b.num_fats} / ${b.sectors_per_fat}</span></div>
      <div class="prop-row"><span class="prop-k">Root Entries / Sectors</span><span class="prop-v">${b.root_entries} / ${b.root_sectors}</span></div>
      <div class="prop-row"><span class="prop-k">First Data Sector</span><span class="prop-v">${b.first_data_sector}</span></div>
      <div class="prop-row"><span class="prop-k">Total Sectors</span><span class="prop-v">${b.total_sectors.toLocaleString()}</span></div>
    </div>
  `;

  const filtered = state.fat.entries.filter((e) => {
    if (state.fatFilter === "active") return !e.is_deleted;
    if (state.fatFilter === "deleted") return e.is_deleted;
    return true;
  });

  if (!filtered.length) {
    tbody.innerHTML = `<tr><td colspan="5" class="empty-cell">No matching directory entries.</td></tr>`;
    return;
  }

  tbody.innerHTML = filtered.map((e, i) => {
    const tag = !e.is_deleted
      ? `<span class="tag tag-muted">ACTIVE</span>`
      : (e.status_kind === "deleted_free"
          ? `<span class="tag tag-warn">DEL(E5) FREE</span>`
          : `<span class="tag tag-err">DEL(E5) OVERWRITTEN</span>`);
    return `
      <tr data-fi="${i}">
        <td class="mono">${esc(e.name)}</td>
        <td>${tag}</td>
        <td class="num">${e.start_cluster}</td>
        <td class="num">${e.file_size.toLocaleString()}</td>
        <td class="mono">${esc(e.cluster_status)}</td>
      </tr>
    `;
  }).join("");

  tbody.querySelectorAll("tr[data-fi]").forEach((tr) => {
    tr.addEventListener("click", () => {
      const ent = filtered[parseInt(tr.dataset.fi, 10)];
      if (ent) renderFatInspector(ent);
    });
  });
}

function renderFatInspector(ent) {
  const b = state.fat?.bpb;
  const clusterByteOff = (b && ent.start_cluster >= 2)
    ? (b.first_data_sector + (ent.start_cluster - 2) * b.sectors_per_cluster) * b.bytes_per_sector
    : null;
  $("inspectorTitle").textContent = "FAT ENTRY INSPECTOR";
  $("inspectorSub").textContent = ent.name;
  $("inspectorBody").innerHTML = `
    <table class="insp-table">
      <tr><td class="insp-k">8.3 Filename</td><td class="insp-v">${esc(ent.name)}</td></tr>
      <tr><td class="insp-k">Entry State</td><td class="insp-v">${esc(ent.state)}</td></tr>
      <tr><td class="insp-k">Start Cluster</td><td class="insp-v">${ent.start_cluster}</td></tr>
      <tr><td class="insp-k">Data Offset</td><td class="insp-v">${clusterByteOff !== null ? fmtHex8(clusterByteOff) : "--"}</td></tr>
      <tr><td class="insp-k">File Size</td><td class="insp-v">${ent.file_size.toLocaleString()} B</td></tr>
      <tr><td class="insp-k">FAT Status</td><td class="insp-v">${esc(ent.cluster_status)}</td></tr>
    </table>
    ${clusterByteOff !== null ? `<div style="padding:8px;"><button class="ctrl btn" id="fatJumpHex">Jump to Data Cluster in Hex</button></div>` : ""}
  `;
  if (clusterByteOff !== null) {
    $("fatJumpHex").addEventListener("click", () => jumpToHexOffset(fmtHex8(clusterByteOff), true));
  }
}

function renderIntegrityTable() {
  const tbody = $("integrityTbody");
  if (!state.activeImage) return;
  const rows = [
    ["Evidence Image", `TESTDATA\\${state.activeImage}`],
    ["8086 MASM CRC-16/ARC", state.crc ? `${state.crc.crc16}  (${state.crc.engine})` : "Not computed yet (Click Compute Evidence CRC-16)"],
    ["Host SHA-256 (Before)", state.integrity ? state.integrity.sha256_before : "--"],
    ["Host SHA-256 (After)", state.integrity ? state.integrity.sha256_after : "--"],
    ["Preservation Status", state.integrity ? (state.integrity.preserved ? "VERIFIED UNMODIFIED (Read-Only \"rb\")" : "MODIFIED") : "--"],
  ];
  tbody.innerHTML = rows.map(([k, v]) => `<tr><td class="insp-k" style="width:220px;">${esc(k)}</td><td class="mono">${esc(v)}</td></tr>`).join("");
}

function rebuildWarnings() {
  const list = [];
  if (state.carve?.records) {
    state.carve.records.filter((r) => r.stage === "REJECTED").forEach((r) => {
      list.push({
        sev: "WARN", mod: "CARVING.C", off: r.offset_hex, code: r.output_or_reason,
        detail: `${r.format} candidate rejected during structural validation (no false file written).`,
      });
    });
  }
  if (state.fat && !state.fat.valid_fat) {
    list.push({ sev: "INFO", mod: "FAT16.C", off: "0x00000000", code: "NON_FAT_IMAGE", detail: state.fat.message });
  }
  if (state.fat?.valid_fat) {
    state.fat.entries.filter((e) => e.is_deleted).forEach((e) => {
      list.push({
        sev: e.status_kind === "deleted_free" ? "WARN" : "ERR",
        mod: "FAT16.C", off: `Clus ${e.start_cluster}`, code: "FAT_DEL_0xE5",
        detail: `${e.name} — ${e.cluster_status} (recoverability not guaranteed).`,
      });
    });
  }
  state.warnings = list;
  $("tcWarn").textContent = list.length;
  const tbody = $("warningsTbody");
  if (!list.length) {
    tbody.innerHTML = `<tr><td colspan="5" class="empty-cell">No rejected artifacts or warnings recorded.</td></tr>`;
    return;
  }
  tbody.innerHTML = list.map((w) => {
    const cls = w.sev === "ERR" ? "tag-err" : (w.sev === "WARN" ? "tag-warn" : "tag-muted");
    return `<tr>
      <td><span class="tag ${cls}">${esc(w.sev)}</span></td>
      <td class="mono">${esc(w.mod)}</td>
      <td class="num">${esc(w.off)}</td>
      <td class="mono">${esc(w.code)}</td>
      <td>${esc(w.detail)}</td>
    </tr>`;
  }).join("");
}

function renderBenchmarks(bench) {
  state.benchmark = bench;
  $("benchParityLine").textContent = `${bench.parity_line} | Status: ${bench.status}`;

  // Clean minimal SVG horizontal bar chart (no gimmicks)
  const pairs = [
    { name: "A1: Scan No-Match", c: bench.rows[0], m: bench.rows[1], sp: bench.speedups[0] },
    { name: "A2: Scan Multi-Hit (8/4KB)", c: bench.rows[2], m: bench.rows[3], sp: bench.speedups[1] },
    { name: "B: CRC-16/ARC (0xA001)", c: bench.rows[4], m: bench.rows[5], sp: bench.speedups[2] },
  ];
  const svgW = 720, barX = 185, maxBarW = 390, rowH = 54;
  const svgH = pairs.length * rowH + 28;
  let svg = `<svg width="100%" viewBox="0 0 ${svgW} ${svgH}" style="max-width:760px;display:block;font-family:var(--font-mono);font-size:11px;">`;
  svg += `<rect x="${barX}" y="4" width="10" height="8" fill="#6E6E77"/><text x="${barX + 15}" y="12" fill="#A1A1AA">Turbo C 3.0 (-ms)</text>`;
  svg += `<rect x="${barX + 145}" y="4" width="10" height="8" fill="#4E8DF5"/><text x="${barX + 160}" y="12" fill="#E4E4E7">8086 MASM 6.11 (.8086)</text>`;

  pairs.forEach((p, idx) => {
    if (!p.c || !p.m) return;
    const y = 26 + idx * rowH;
    const mx = Math.max(p.c.kbps, p.m.kbps, 1);
    const wC = Math.max(4, Math.round((p.c.kbps / mx) * maxBarW));
    const wM = Math.max(4, Math.round((p.m.kbps / mx) * maxBarW));
    svg += `<text x="4" y="${y + 13}" fill="#E4E4E7">${esc(p.name)}</text>`;
    svg += `<text x="4" y="${y + 29}" fill="#3FB950">${p.sp ? p.sp.ratio.toFixed(2) + "x speedup" : ""}</text>`;
    svg += `<rect x="${barX}" y="${y + 2}" width="${wC}" height="12" fill="#6E6E77"/>`;
    svg += `<text x="${barX + wC + 6}" y="${y + 12}" fill="#A1A1AA">${p.c.kbps.toFixed(1)} KB/s (${p.c.ticks}t)</text>`;
    svg += `<rect x="${barX}" y="${y + 18}" width="${wM}" height="12" fill="#4E8DF5"/>`;
    svg += `<text x="${barX + wM + 6}" y="${y + 28}" fill="#E4E4E7">${p.m.kbps.toFixed(1)} KB/s (${p.m.ticks}t)</text>`;
  });
  svg += `</svg>`;
  $("benchSvgWrap").innerHTML = svg;

  $("benchTbody").innerHTML = bench.rows.map((r, i) => {
    const sp = i % 2 === 1 && bench.speedups[Math.floor(i / 2)] ? `${bench.speedups[Math.floor(i / 2)].ratio.toFixed(2)}x` : "--";
    return `<tr>
      <td class="mono">${esc(r.label)}</td>
      <td class="num">${r.iters.toLocaleString()}</td>
      <td class="num">${r.total_bytes.toLocaleString()}</td>
      <td class="num">${r.ticks}</td>
      <td class="num">${r.secs.toFixed(3)}</td>
      <td class="num">${r.kbps.toFixed(1)}</td>
      <td class="num">${sp !== "--" ? `<span class="tag tag-ok">${sp}</span>` : "--"}</td>
    </tr>`;
  }).join("");
}

function renderReportText(text, downloadUrl) {
  state.report = { text, downloadUrl };
  const lines = (text || "").replace(/\r\n/g, "\n").split("\n");
  $("reportEditor").innerHTML = lines
    .map((ln, i) => `<div class="rpt-line"><span class="rpt-ln">${i + 1}</span><span>${esc(ln)}</span></div>`)
    .join("");
  $("btnReportCopy").disabled = !text;
  if (downloadUrl) {
    $("btnReportDl").href = `${downloadUrl}?download=1`;
    $("btnReportDl").classList.remove("hidden");
  }
}

function populateSelectors() {
  const evSel = $("evidenceSelect");
  const prevEv = evSel.value;
  evSel.innerHTML = "";
  state.images.forEach((im) => evSel.add(new Option(`${im.name} (${im.size.toLocaleString()} B)`, im.name)));
  if (prevEv && state.images.some((i) => i.name === prevEv)) evSel.value = prevEv;
  else if (state.images.some((i) => i.name === "DEMO.IMG")) evSel.value = "DEMO.IMG";

  const cmpA = $("cmpSelA"), cmpB = $("cmpSelB");
  const allTargets = [
    ...state.images.map((i) => `TESTDATA\\${i.name}`),
    ...state.recoveredList.map((r) => `RECOVER\\${r.name}`),
  ];
  cmpA.innerHTML = "";
  cmpB.innerHTML = "";
  allTargets.forEach((t) => {
    cmpA.add(new Option(t, t));
    cmpB.add(new Option(t, t));
  });
  if (allTargets.includes("TESTDATA\\EVTEST.BIN")) cmpA.value = "TESTDATA\\EVTEST.BIN";
  if (allTargets.includes("TESTDATA\\EVMOD.BIN")) cmpB.value = "TESTDATA\\EVMOD.BIN";
}

// ---------------------------------------------------------------------------
// Real 16-Bit DOSBox Actions
// ---------------------------------------------------------------------------

async function refreshWorkspace() {
  const resp = await fetch("/api/status");
  const d = await resp.json();
  state.port = d.port || 8765;
  state.images = d.images || [];
  state.reports = d.reports || [];
  state.recoveredList = d.recovered || [];
  $("sbPort").textContent = `PORT: 127.0.0.1:${state.port}`;
  populateSelectors();
  renderCaseTree();
}

async function openEvidence(name) {
  const d = await apiPost("/api/load", { image: name });
  state.activeImage = d.image;
  state.metadata = d.metadata;
  state.scan = null;
  state.carve = null;
  state.crc = null;
  state.fat = null;
  state.hexHistory = [];
  $("btnHexBack").disabled = true;
  $("breadcrumb").textContent = `TESTDATA\\${d.image}  |  ${(d.metadata.file_size || 0).toLocaleString()} B  |  ${d.metadata.chunks_4kb || 0} chunks  |  RO "rb"`;
  setBusy(false);
  renderIntegrityTable();
  rebuildWarnings();
  renderCarvingTab();
  renderCaseTree();
  await jumpToHexOffset("0x00000000", false);
}

async function jumpToHexOffset(offStr, pushHistory) {
  if (!state.activeImage) return;
  if (pushHistory && state.hexRows.length) {
    state.hexHistory.push(fmtHex8(state.hexBaseOffset));
    $("btnHexBack").disabled = false;
  }
  const cleanOff = String(offStr).trim() || "0x00000000";
  const targetDec = cleanOff.toLowerCase().startsWith("0x") ? parseInt(cleanOff, 16) : parseInt(cleanOff, 10);
  const pageStart = Number.isFinite(targetDec) ? Math.max(0, targetDec & ~0xf) : 0;
  const pageSize = parseInt($("hexPageSize").value, 10) || 256;
  $("hexOffsetInput").value = fmtHex8(pageStart);
  state.hexBaseOffset = pageStart;
  switchTab("hex");
  const d = await apiPost("/api/hex", { image: state.activeImage, offset: fmtHex8(pageStart), count: pageSize });
  renderHexGrid(d.rows, Number.isFinite(targetDec) ? targetDec : null);
}

async function runFullAnalysis() {
  if (!state.activeImage) return;
  const rptName = $("reportNameInput").value.trim() || "GUI_DEMO.TXT";
  const d = await apiPost("/api/pipeline", { image: state.activeImage, report_name: rptName });
  state.metadata = d.metadata;
  state.scan = d.scan;
  state.carve = d.carve;
  state.crc = d.crc;
  state.fat = d.fat;
  renderCarvingTab();
  renderFatTab();
  renderIntegrityTable();
  renderReportText(d.report.text, d.report.download_url);
  rebuildWarnings();
  if (state.hexRows.length) renderHexGrid(state.hexRows, state.hexBytesFlat[state.selectedIdx]?.offset ?? null);
  await refreshWorkspace();
}

async function loadExistingReport(rname) {
  const resp = await fetch(`/api/reports/${encodeURIComponent(rname)}`);
  if (!resp.ok) return;
  const txt = await resp.text();
  $("reportNameInput").value = rname;
  renderReportText(txt, `/api/reports/${rname}`);
  switchTab("report");
}

// ---------------------------------------------------------------------------
// Wire UI Controls & Keyboard Shortcuts
// ---------------------------------------------------------------------------

document.querySelectorAll(".tab").forEach((t) => t.addEventListener("click", () => switchTab(t.dataset.tab)));
document.querySelectorAll(".btab").forEach((t) => t.addEventListener("click", () => switchBottomTab(t.dataset.btab)));

$("btnOpenImg").addEventListener("click", () => openEvidence($("evidenceSelect").value));
$("btnAcquireUsb").addEventListener("click", async () => {
  try {
    const d = await apiPost("/api/usb/acquire", { drive: "E", out_name: "USB01.IMG" });
    await refreshWorkspace();
    $("evidenceSelect").value = d.image;
    await openEvidence(d.image);
    await runFullAnalysis();
    switchTab("carving");
  } catch (err) {
    $("consoleLastMeta").textContent = `USB Acquire Error: ${err.message}`;
  }
});
$("btnFullRun").addEventListener("click", runFullAnalysis);
$("btnTopExport").addEventListener("click", async () => { await runFullAnalysis(); switchTab("report"); });
$("btnTopBench").addEventListener("click", async () => {
  switchTab("benchmarks");
  const d = await apiPost("/api/benchmark", {});
  renderBenchmarks(d.benchmark);
});
$("btnToggleRight").addEventListener("click", () => {
  $("paneRight").classList.toggle("collapsed");
  $("splitRight").classList.toggle("hidden", $("paneRight").classList.contains("collapsed"));
});
$("btnRefreshTree").addEventListener("click", refreshWorkspace);
$("btnShaSeal").addEventListener("click", () => switchTab("integrity"));

// Hex controls
$("btnHexGo").addEventListener("click", () => jumpToHexOffset($("hexOffsetInput").value, true));
$("hexOffsetInput").addEventListener("keydown", (e) => { if (e.key === "Enter") jumpToHexOffset($("hexOffsetInput").value, true); });
$("btnHexPrev").addEventListener("click", () => {
  const step = parseInt($("hexPageSize").value, 10) || 256;
  jumpToHexOffset(fmtHex8(Math.max(0, state.hexBaseOffset - step)), true);
});
$("btnHexNext").addEventListener("click", () => {
  const step = parseInt($("hexPageSize").value, 10) || 256;
  jumpToHexOffset(fmtHex8(state.hexBaseOffset + step), true);
});
$("btnHexBack").addEventListener("click", () => {
  const prev = state.hexHistory.pop();
  $("btnHexBack").disabled = state.hexHistory.length === 0;
  if (prev) jumpToHexOffset(prev, false);
});
$("btnHexSearch").addEventListener("click", async () => {
  if (!state.activeImage) return;
  const pat = $("hexSearchInput").value.trim();
  if (!pat) return;
  const d = await apiPost("/api/hex/search", { image: state.activeImage, pattern: pat });
  if (d.found) {
    $("hexSearchStatus").textContent = `Match @ ${d.offset_hex}`;
    $("hexSearchStatus").style.color = "var(--status-ok)";
    await jumpToHexOffset(d.offset_hex, true);
  } else {
    $("hexSearchStatus").textContent = "Not found";
    $("hexSearchStatus").style.color = "var(--status-warn)";
  }
});

// Arrow-key navigation inside Hex Grid
$("hexGrid").addEventListener("keydown", (e) => {
  if (!state.hexBytesFlat.length) return;
  let next = state.selectedIdx;
  if (e.key === "ArrowRight") next = Math.min(state.hexBytesFlat.length - 1, next + 1);
  else if (e.key === "ArrowLeft") next = Math.max(0, next - 1);
  else if (e.key === "ArrowDown") next = Math.min(state.hexBytesFlat.length - 1, next + 16);
  else if (e.key === "ArrowUp") next = Math.max(0, next - 16);
  else return;
  e.preventDefault();
  selectHexByte(next);
});

// Individual module buttons
$("btnScanOnly").addEventListener("click", async () => {
  const d = await apiPost("/api/scan", { image: state.activeImage });
  state.scan = d.scan;
  renderCarvingTab();
  renderCaseTree();
  if (state.hexRows.length) renderHexGrid(state.hexRows, state.hexBytesFlat[state.selectedIdx]?.offset ?? null);
});
$("btnCarveOnly").addEventListener("click", async () => {
  const d = await apiPost("/api/carve", { image: state.activeImage });
  state.carve = d.carve;
  renderCarvingTab();
  rebuildWarnings();
  await refreshWorkspace();
});
$("btnZoomFit").addEventListener("click", () => {
  state.previewZoom = "fit";
  $("btnZoomFit").classList.add("active");
  $("btnZoom1x").classList.remove("active");
  if (state.selectedArtifact) selectArtifact(state.selectedArtifact);
});
$("btnZoom1x").addEventListener("click", () => {
  state.previewZoom = "actual";
  $("btnZoom1x").classList.add("active");
  $("btnZoomFit").classList.remove("active");
  if (state.selectedArtifact) selectArtifact(state.selectedArtifact);
});

$("btnFatRun").addEventListener("click", async () => {
  const d = await apiPost("/api/fat", { image: state.activeImage });
  state.fat = d.fat;
  renderFatTab();
  rebuildWarnings();
  renderCaseTree();
});
document.querySelectorAll("#fatFilterGroup .seg-btn").forEach((b) => {
  b.addEventListener("click", () => {
    document.querySelectorAll("#fatFilterGroup .seg-btn").forEach((x) => x.classList.toggle("active", x === b));
    state.fatFilter = b.dataset.filter;
    renderFatTab();
  });
});

$("btnCrcRun").addEventListener("click", async () => {
  const d = await apiPost("/api/crc", { image: state.activeImage });
  state.crc = d.crc;
  renderIntegrityTable();
  renderCaseTree();
});
$("btnCompareRun").addEventListener("click", async () => {
  const d = await apiPost("/api/crc/compare", { image_a: $("cmpSelA").value, image_b: $("cmpSelB").value });
  const c = d.compare;
  const tag = c.match ? `<span class="tag tag-ok">MATCH</span>` : `<span class="tag tag-err">MISMATCH</span>`;
  $("compareOut").innerHTML = `${tag} &nbsp; ${esc(c.result_text)}<br/>File A: ${esc(c.file_a)} &rarr; ${esc(c.crc_a)}<br/>File B: ${esc(c.file_b)} &rarr; ${esc(c.crc_b)}`;
});

$("btnBenchRun").addEventListener("click", async () => {
  const d = await apiPost("/api/benchmark", {});
  renderBenchmarks(d.benchmark);
});
$("btnReportGen").addEventListener("click", runFullAnalysis);
$("btnReportCopy").addEventListener("click", () => {
  if (state.report?.text) navigator.clipboard.writeText(state.report.text);
});

// Console actions
$("btnConsoleClear").addEventListener("click", () => {
  state.consoleEntries = [];
  $("btab-console").textContent = "";
});
$("btnConsoleCopy").addEventListener("click", () => navigator.clipboard.writeText($("btab-console").textContent));
$("btnConsoleClose").addEventListener("click", toggleBottomPanel);

// Desktop keyboard shortcuts
window.addEventListener("keydown", (e) => {
  if (e.key === "F5") {
    e.preventDefault();
    if (state.activeImage && !state.busy) runFullAnalysis();
  } else if (e.ctrlKey && e.key.toLowerCase() === "g") {
    e.preventDefault();
    switchTab("hex");
    $("hexOffsetInput").focus();
    $("hexOffsetInput").select();
  } else if (e.ctrlKey && e.key.toLowerCase() === "f") {
    e.preventDefault();
    switchTab("hex");
    $("hexSearchInput").focus();
    $("hexSearchInput").select();
  } else if (e.ctrlKey && e.key.toLowerCase() === "j") {
    e.preventDefault();
    toggleBottomPanel();
  }
});

initSplitters();
refreshWorkspace();
