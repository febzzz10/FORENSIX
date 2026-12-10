/* FORENSIX v1.1-gui — Zero-Dependency Frontend Controller
 * Every forensic value is fetched live from GUI\SERVER.PY -> DOSBox Staging 0.83.0.
 */

const state = {
  images: [],
  activeImage: null,
  activeSize: 0,
  lastHexOffset: 0,
  busy: false,
};

const $ = (id) => document.getElementById(id);

function esc(str) {
  return String(str ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function setBusy(on, msg = "Executing 16-bit BUILD\\FORENSIX.EXE inside DOSBox Staging 0.83.0...") {
  state.busy = on;
  $("busyBar").classList.toggle("hidden", !on);
  $("busyText").textContent = msg;
  document.querySelectorAll(".btn-primary").forEach((b) => {
    if (b.id === "btnRunPipeline") {
      b.disabled = on || !state.activeImage;
    } else {
      b.disabled = on;
    }
  });
}

function updateConsole(consoleObj) {
  if (!consoleObj) return;
  $("consoleMeta").textContent =
    `${consoleObj.command} | exit=${consoleObj.returncode} | ${consoleObj.elapsed_ms} ms`;
  $("consoleBody").textContent =
    `$ ${consoleObj.dosbox_cmd}\n> ${consoleObj.command}\n\n${consoleObj.raw_stdout || "(no stdout)"}`;
}

function updateIntegritySeal(integrityObj) {
  if (!integrityObj) return;
  const pill = $("integritySealPill");
  const ok = !!integrityObj.preserved;
  pill.classList.remove("ok", "bad");
  pill.classList.add(ok ? "ok" : "bad");
  $("integritySealText").textContent = ok
    ? `SHA-256 Seal: UNMODIFIED (${integrityObj.sha256_after.slice(0, 10)}...)`
    : "SHA-256 Seal: MODIFIED!";

  $("sealBox").classList.remove("hidden");
  $("shaBefore").textContent = integrityObj.sha256_before;
  $("shaAfter").textContent = integrityObj.sha256_after;
  $("shaStatus").textContent = ok
    ? "VERIFIED: Source evidence SHA-256 is 100% identical before & after DOSBox execution."
    : "WARNING: Source evidence SHA-256 changed!";
  $("shaStatus").className = "seal-status " + (ok ? "text-emerald" : "text-rose");
}

async function apiPost(url, payload, busyMsg) {
  setBusy(true, busyMsg);
  try {
    const resp = await fetch(url, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload || {}),
    });
    const data = await resp.json();
    if (data.console) updateConsole(data.console);
    if (data.integrity && data.integrity.sha256_after) {
      updateIntegritySeal(data.integrity);
    }
    if (!resp.ok || !data.ok) {
      throw new Error(data.error || `HTTP ${resp.status}`);
    }
    return data;
  } finally {
    setBusy(false);
  }
}

function switchView(viewName) {
  document.querySelectorAll(".nav-item").forEach((el) => {
    el.classList.toggle("active", el.dataset.view === viewName);
  });
  document.querySelectorAll(".view").forEach((el) => {
    el.classList.toggle("active", el.id === `view-${viewName}`);
  });
}

function renderImages() {
  const list = $("imageList");
  const selA = $("cmpFileA");
  const selB = $("cmpFileB");
  list.innerHTML = "";
  selA.innerHTML = "";
  selB.innerHTML = "";

  state.images.forEach((img) => {
    const row = document.createElement("div");
    row.className = "img-row" + (state.activeImage === img.name ? " selected" : "");
    row.innerHTML = `
      <div>
        <div class="img-name">
          ${esc(img.name)}
          ${img.is_demo ? '<span class="badge b-cyan">UNIFIED DEMO</span>' : ""}
        </div>
        <div class="img-meta">${img.size.toLocaleString()} bytes &bull; SHA256 ${esc(img.sha256.slice(0, 12))}...</div>
      </div>
      <button class="btn btn-secondary btn-sm">Load Image</button>
    `;
    row.querySelector("button").addEventListener("click", () => loadImage(img.name));
    list.appendChild(row);

    const optA = new Option(`${img.name} (${img.size.toLocaleString()} B)`, img.name);
    const optB = new Option(`${img.name} (${img.size.toLocaleString()} B)`, img.name);
    selA.add(optA);
    selB.add(optB);
  });

  if (state.images.some((i) => i.name === "EVTEST.BIN")) selA.value = "EVTEST.BIN";
  if (state.images.some((i) => i.name === "EVMOD.BIN")) selB.value = "EVMOD.BIN";
}

function renderMetadata(meta) {
  if (!meta || !meta.file_path) {
    $("metadataPanel").innerHTML = `<div class="empty-state">No metadata returned.</div>`;
    return;
  }
  state.activeSize = meta.file_size || 0;
  $("metadataPanel").innerHTML = `
    <div class="meta-grid">
      <div class="meta-kv"><div class="meta-k">Evidence Path</div><div class="meta-v">${esc(meta.file_path)}</div></div>
      <div class="meta-kv"><div class="meta-k">Access Mode</div><div class="meta-v text-emerald">${esc(meta.access_mode)}</div></div>
      <div class="meta-kv"><div class="meta-k">32-Bit Size</div><div class="meta-v">${meta.file_size.toLocaleString()} B (${esc(meta.file_size_hex)})</div></div>
      <div class="meta-kv"><div class="meta-k">4 KB Chunks</div><div class="meta-v">${meta.chunks_4kb} chunks</div></div>
    </div>
  `;
}

function renderHex(rows) {
  if (!rows || rows.length === 0) {
    $("hexOutput").innerHTML = `<div class="empty-state">No bytes returned (file may be empty or offset at/past EOF).</div>`;
    return;
  }
  const header = `Offset    00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F |0123456789ABCDEF|\n` +
                 `-----------------------------------------------------------------------------\n`;
  const body = rows.map((r) => {
    let hexStr = "";
    for (let i = 0; i < 16; i++) {
      hexStr += i < r.bytes.length ? r.bytes[i] + " " : "   ";
      if (i === 7) hexStr += " ";
    }
    const asc = esc(r.ascii.padEnd(16, " "));
    return `<span class="hex-off">${esc(r.offset_hex)}:</span> ${hexStr}|<span class="hex-asc">${asc}</span>|`;
  }).join("\n");
  $("hexOutput").innerHTML = `<pre class="hex-pre">${header}${body}</pre>`;
}

function renderScan(scan) {
  $("scanHeader").textContent = `Detected Signatures (${scan.count}) — Engine: ${scan.engine}`;
  if (!scan.hits || scan.hits.length === 0) {
    $("scanOutput").innerHTML = `<div class="empty-state">No known file signatures detected in this evidence image.</div>`;
    return;
  }
  const rows = scan.hits.map((h) => `
    <tr>
      <td class="mono">${h.index}</td>
      <td><span class="badge b-cyan">${esc(h.format)}</span></td>
      <td class="mono">${esc(h.offset_hex)}</td>
      <td class="mono">${h.offset_dec.toLocaleString()}</td>
      <td><span class="badge b-amber">${esc(h.status)}</span></td>
      <td><button class="btn btn-secondary btn-sm jump-hex" data-off="${esc(h.offset_hex)}">Inspect in Hex</button></td>
    </tr>
  `).join("");
  $("scanOutput").innerHTML = `
    <table>
      <thead><tr><th>#</th><th>Format</th><th>Hex Offset</th><th>Dec Offset</th><th>Classification</th><th>Action</th></tr></thead>
      <tbody>${rows}</tbody>
    </table>
  `;
  $("scanOutput").querySelectorAll(".jump-hex").forEach((btn) => {
    btn.addEventListener("click", async () => {
      $("hexOffset").value = btn.dataset.off;
      switchView("hex");
      await runHexDump();
    });
  });
}

function renderCarve(carve) {
  $("kpiCand").textContent = carve.candidates;
  $("kpiVal").textContent = carve.validated;
  $("kpiRec").textContent = carve.recovered;
  $("kpiRej").textContent = carve.rejected;

  if (!carve.records || carve.records.length === 0) {
    $("carveTable").innerHTML = `<div class="empty-state">No signature candidates found to carve.</div>`;
    $("previewGrid").innerHTML = `<div class="empty-state">No files recovered.</div>`;
    return;
  }

  const rows = carve.records.map((r) => {
    const isRec = r.stage === "RECOVERED";
    const stageBadge = isRec
      ? `<span class="badge b-emerald">VALIDATED &amp; RECOVERED</span>`
      : `<span class="badge b-rose">REJECTED (${esc(r.output_or_reason)})</span>`;
    return `
      <tr>
        <td class="mono">${r.index}</td>
        <td><span class="badge b-cyan">${esc(r.format)}</span></td>
        <td class="mono">${esc(r.offset_hex)}</td>
        <td class="mono">${r.size.toLocaleString()} B</td>
        <td>${stageBadge}</td>
        <td class="mono">${esc(r.output_or_reason)}</td>
        <td class="mono">${r.crc16_masm ? esc(r.crc16_masm) : "-"}</td>
      </tr>
    `;
  }).join("");

  $("carveTable").innerHTML = `
    <table>
      <thead><tr><th>#</th><th>Fmt</th><th>Offset</th><th>Size</th><th>Status</th><th>Output / Reason</th><th>MASM CRC-16</th></tr></thead>
      <tbody>${rows}</tbody>
    </table>
  `;

  const recItems = carve.records.filter((r) => r.stage === "RECOVERED" && r.preview_url);
  if (recItems.length === 0) {
    $("previewGrid").innerHTML = `<div class="empty-state">All candidates were rejected by structural validation. Zero false files written to RECOVER\\.</div>`;
    return;
  }

  const ts = Date.now();
  $("previewGrid").innerHTML = recItems.map((r) => {
    const url = `${r.preview_url}?t=${ts}`;
    const dl = `${r.preview_url}?download=1`;
    let media = `<a class="btn btn-secondary btn-sm" href="${url}" target="_blank">Open File</a>`;
    if (r.format === "BMP" || r.format === "JPEG") {
      media = `<img src="${url}" alt="${esc(r.filename)}" />`;
    } else if (r.format === "PDF") {
      media = `<iframe src="${url}" title="${esc(r.filename)}"></iframe>`;
    }
    return `
      <div class="preview-card">
        <div class="preview-box">${media}</div>
        <div><strong>${esc(r.filename)}</strong> <span class="badge b-emerald">${esc(r.format)}</span></div>
        <div class="mono-sm">Size: ${r.size.toLocaleString()} B &bull; Offset: ${esc(r.offset_hex)}</div>
        <div class="mono-sm">8086 MASM CRC-16/ARC: <span class="text-cyan">${esc(r.crc16_masm || "N/A")}</span></div>
        <div style="display:flex;gap:8px;margin-top:4px;">
          <a class="btn btn-secondary btn-sm" href="${url}" target="_blank">Open</a>
          <a class="btn btn-primary btn-sm" href="${dl}" download>Download</a>
        </div>
      </div>
    `;
  }).join("");
}

function renderCrc(crc) {
  if (!crc || !crc.crc16) {
    $("crcResultPanel").innerHTML = `<div class="empty-state">No CRC-16 result available.</div>`;
    return;
  }
  $("crcResultPanel").innerHTML = `
    <div class="meta-grid">
      <div class="meta-kv"><div class="meta-k">Target Evidence</div><div class="meta-v">${esc(crc.target)}</div></div>
      <div class="meta-kv"><div class="meta-k">CRC-16/ARC Value</div><div class="meta-v text-cyan">${esc(crc.crc16)}</div></div>
      <div class="meta-kv"><div class="meta-k">Engine</div><div class="meta-v">${esc(crc.engine)}</div></div>
      <div class="meta-kv"><div class="meta-k">Specification</div><div class="meta-v" style="font-size:12px;">Poly 0x8005 / Ref 0xA001</div></div>
    </div>
  `;
}

function renderCompare(cmp) {
  const cls = cmp.match ? "banner-emerald" : "banner-rose";
  const badge = cmp.match
    ? `<span class="badge b-emerald">MATCH</span>`
    : `<span class="badge b-rose">MISMATCH</span>`;
  $("compareResultPanel").innerHTML = `
    <div class="banner ${cls}" style="margin-bottom:10px;">
      ${badge} &nbsp; ${esc(cmp.result_text)}
    </div>
    <div class="mono-sm">File A: ${esc(cmp.file_a)} &rarr; <strong>${esc(cmp.crc_a)}</strong></div>
    <div class="mono-sm">File B: ${esc(cmp.file_b)} &rarr; <strong>${esc(cmp.crc_b)}</strong></div>
  `;
}

function renderFat(fat) {
  if (!fat.valid_fat) {
    $("fatNotice").classList.add("hidden");
    $("fatBpbPanel").innerHTML = `<div class="banner banner-amber">${esc(fat.message || "Not a valid FAT12/FAT16 image.")}</div>`;
    $("fatEntriesPanel").innerHTML = `<div class="empty-state">No FAT root directory available for non-FAT evidence.</div>`;
    return;
  }

  $("fatNotice").classList.remove("hidden");
  const b = fat.bpb;
  $("fatBpbPanel").innerHTML = `
    <div class="meta-grid" style="grid-template-columns:repeat(4,1fr);">
      <div class="meta-kv"><div class="meta-k">FAT Type (Cluster Rule)</div><div class="meta-v text-emerald">${esc(b.fat_type)}</div></div>
      <div class="meta-kv"><div class="meta-k">Data Clusters</div><div class="meta-v text-cyan">${b.cluster_count.toLocaleString()}</div></div>
      <div class="meta-kv"><div class="meta-k">OEM Name</div><div class="meta-v">"${esc(b.oem_name)}"</div></div>
      <div class="meta-kv"><div class="meta-k">Bytes / Sector</div><div class="meta-v">${b.bytes_per_sector}</div></div>
      <div class="meta-kv"><div class="meta-k">Sectors / Cluster</div><div class="meta-v">${b.sectors_per_cluster}</div></div>
      <div class="meta-kv"><div class="meta-k">FATs / Sec per FAT</div><div class="meta-v">${b.num_fats} / ${b.sectors_per_fat}</div></div>
      <div class="meta-kv"><div class="meta-k">Root Entries</div><div class="meta-v">${b.root_entries} (${b.root_sectors} sec)</div></div>
      <div class="meta-kv"><div class="meta-k">First Data Sector</div><div class="meta-v">${b.first_data_sector} / ${b.total_sectors}</div></div>
    </div>
  `;

  if (!fat.entries || fat.entries.length === 0) {
    $("fatEntriesPanel").innerHTML = `<div class="empty-state">Root directory contains 0 active or deleted entries.</div>`;
    return;
  }

  const rows = fat.entries.map((e) => {
    let badge = `<span class="badge b-cyan">ACTIVE</span>`;
    if (e.status_kind === "deleted_free") {
      badge = `<span class="badge b-amber">DEL(E5) FREE — POTENTIALLY RECOVERABLE</span>`;
    } else if (e.status_kind === "deleted_overwritten") {
      badge = `<span class="badge b-rose">DEL(E5) LIKELY OVERWRITTEN</span>`;
    } else if (e.is_deleted) {
      badge = `<span class="badge b-rose">DEL(E5) INVALID CLUSTER</span>`;
    }
    return `
      <tr>
        <td class="mono"><strong>${esc(e.name)}</strong></td>
        <td>${badge}</td>
        <td class="mono">${e.start_cluster}</td>
        <td class="mono">${e.file_size.toLocaleString()} B</td>
        <td class="mono-sm">${esc(e.cluster_status)}</td>
      </tr>
    `;
  }).join("");

  $("fatEntriesPanel").innerHTML = `
    <table>
      <thead><tr><th>8.3 Name</th><th>Forensic Status</th><th>Start Clus</th><th>Size</th><th>FAT Cluster Table</th></tr></thead>
      <tbody>${rows}</tbody>
    </table>
  `;
}

function renderBenchmark(bench) {
  if (!bench || !bench.rows || bench.rows.length === 0) {
    $("benchChart").innerHTML = `<div class="empty-state">Benchmark failed to produce rows. Check DOSBox Console below.</div>`;
    return;
  }

  const pairs = [
    { title: "A1: Signature Scan (No-Match)", c: bench.rows[0], m: bench.rows[1], sp: bench.speedups[0] },
    { title: "A2: Signature Scan (Multi-Hit, 8/4KB)", c: bench.rows[2], m: bench.rows[3], sp: bench.speedups[1] },
    { title: "B: CRC-16/ARC (0xA001)", c: bench.rows[4], m: bench.rows[5], sp: bench.speedups[2] },
  ];

  $("benchChart").innerHTML = `
    <div class="banner banner-emerald" style="margin-bottom:14px;">
      <strong>${esc(bench.parity_line || "[PARITY OK]")}</strong> &mdash; Real 16-bit BIOS tick measurements inside DOSBox Staging 0.83.0
    </div>
    ${pairs.map((p) => {
      if (!p.c || !p.m) return "";
      const maxKbps = Math.max(p.c.kbps, p.m.kbps, 1);
      const wC = Math.max(4, Math.round((p.c.kbps / maxKbps) * 100));
      const wM = Math.max(4, Math.round((p.m.kbps / maxKbps) * 100));
      return `
        <div class="bar-group">
          <div class="bar-head">
            <strong>${esc(p.title)}</strong>
            <span class="badge b-emerald">${p.sp ? p.sp.ratio.toFixed(2) + "x MASM Speedup" : ""}</span>
          </div>
          <div class="bar-row">
            <span class="mono-sm">Turbo C 3.0</span>
            <div class="bar-track"><div class="bar-fill bar-c" style="width:${wC}%"></div></div>
            <span class="mono-sm">${p.c.kbps.toFixed(1)} KB/s (${p.c.ticks}t)</span>
          </div>
          <div class="bar-row">
            <span class="mono-sm text-cyan">8086 MASM</span>
            <div class="bar-track"><div class="bar-fill bar-masm" style="width:${wM}%"></div></div>
            <span class="mono-sm text-emerald">${p.m.kbps.toFixed(1)} KB/s (${p.m.ticks}t)</span>
          </div>
        </div>
      `;
    }).join("")}
  `;

  $("benchTable").innerHTML = `
    <table>
      <thead><tr><th>Benchmark</th><th>Iters</th><th>Total Bytes</th><th>BIOS Ticks</th><th>Seconds</th><th>Throughput (KB/s)</th></tr></thead>
      <tbody>
        ${bench.rows.map((r) => `
          <tr>
            <td class="mono">${esc(r.label)}</td>
            <td class="mono">${r.iters.toLocaleString()}</td>
            <td class="mono">${r.total_bytes.toLocaleString()}</td>
            <td class="mono">${r.ticks}</td>
            <td class="mono">${r.secs.toFixed(3)}</td>
            <td class="mono text-cyan">${r.kbps.toFixed(1)}</td>
          </tr>
        `).join("")}
      </tbody>
    </table>
  `;
}

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------

async function loadImage(name) {
  try {
    const data = await apiPost("/api/load", { image: name }, `Loading TESTDATA\\${name} via FORENSIX.EXE...`);
    state.activeImage = data.image;
    $("evDot").className = "dot dot-emerald";
    $("activeEvidenceText").textContent = `TESTDATA\\${data.image} (${(data.metadata.file_size || 0).toLocaleString()} B)`;
    $("btnRunPipeline").disabled = false;
    renderImages();
    renderMetadata(data.metadata);
  } catch (err) {
    alert(`Failed to load image: ${err.message}`);
  }
}

async function runHexDump() {
  if (!state.activeImage) return alert("Load an evidence image first (Module 01).");
  try {
    const offStr = $("hexOffset").value.trim() || "0";
    const cnt = parseInt($("hexCount").value, 10) || 256;
    const data = await apiPost("/api/hex", { image: state.activeImage, offset: offStr, count: cnt },
      `Dumping ${cnt} bytes at ${offStr} via HEXVIEW.C...`);
    state.lastHexOffset = data.rows.length ? data.rows[0].offset_dec : 0;
    renderHex(data.rows);
  } catch (err) {
    alert(`Hex dump error: ${err.message}`);
  }
}

async function runFullPipeline() {
  if (!state.activeImage) return alert("Load an evidence image first.");
  try {
    const rptName = $("reportFilename").value.trim() || "GUI_DEMO.TXT";
    const data = await apiPost("/api/pipeline", { image: state.activeImage, report_name: rptName },
      `Running full 16-bit pipeline (Scan + Carve + CRC-16 + FAT + Report) on ${state.activeImage}...`);
    renderMetadata(data.metadata);
    renderScan(data.scan);
    renderCarve(data.carve);
    renderCrc(data.crc);
    renderFat(data.fat);
    $("reportPre").textContent = data.report.text;
    $("btnDownloadReport").href = `${data.report.download_url}?download=1`;
    $("btnDownloadReport").classList.remove("hidden");
  } catch (err) {
    alert(`Pipeline error: ${err.message}`);
  }
}

async function init() {
  try {
    const resp = await fetch("/api/status");
    const data = await resp.json();
    $("sysExe").textContent = data.forensix_exe ? "READY" : "MISSING";
    $("sysExe").className = "mono " + (data.forensix_exe ? "text-emerald" : "text-rose");
    $("sysBench").textContent = data.bench_exe ? "READY" : "AUTO-BUILD";
    $("sysBench").className = "mono " + (data.bench_exe ? "text-emerald" : "text-amber");
    $("sysDosbox").textContent = data.dosbox_ready ? "0.83.0" : "MISSING";
    $("sysDosbox").className = "mono " + (data.dosbox_ready ? "text-emerald" : "text-rose");
    state.images = data.images || [];
    renderImages();
  } catch (err) {
    $("imageList").innerHTML = `<div class="banner banner-rose">Server error: ${esc(err.message)}</div>`;
  }
}

// Event bindings
document.querySelectorAll(".nav-item").forEach((el) => {
  el.addEventListener("click", () => switchView(el.dataset.view));
});

document.querySelectorAll(".tab-btn").forEach((btn) => {
  btn.addEventListener("click", () => {
    document.querySelectorAll(".tab-btn").forEach((b) => b.classList.toggle("active", b === btn));
    document.querySelectorAll(".subtab").forEach((s) => s.classList.toggle("active", s.id === `subtab-${btn.dataset.subtab}`));
  });
});

$("consoleToggle").addEventListener("click", () => {
  const drawer = $("consoleDrawer");
  drawer.classList.toggle("collapsed");
  $("consoleChevron").textContent = drawer.classList.contains("collapsed") ? "▲ Expand" : "▼ Collapse";
});

$("btnRefreshImages").addEventListener("click", init);
$("btnRunPipeline").addEventListener("click", runFullPipeline);
$("btnHexDump").addEventListener("click", runHexDump);

$("btnHexPrev").addEventListener("click", () => {
  const step = parseInt($("hexCount").value, 10) || 256;
  const nextOff = Math.max(0, state.lastHexOffset - step);
  $("hexOffset").value = "0x" + nextOff.toString(16).toUpperCase().padStart(8, "0");
  runHexDump();
});

$("btnHexNext").addEventListener("click", () => {
  const step = parseInt($("hexCount").value, 10) || 256;
  const nextOff = state.lastHexOffset + step;
  $("hexOffset").value = "0x" + nextOff.toString(16).toUpperCase().padStart(8, "0");
  runHexDump();
});

$("btnHexSearch").addEventListener("click", async () => {
  if (!state.activeImage) return alert("Load an evidence image first.");
  const pat = $("hexSearchPat").value.trim();
  if (!pat) return;
  try {
    const data = await apiPost("/api/hex/search", { image: state.activeImage, pattern: pat },
      `Searching for hex sequence "${pat}" via HEXVIEW.C...`);
    if (data.found) {
      $("hexSearchMsg").textContent = `Found at ${data.offset_hex} (${data.offset_dec})`;
      $("hexSearchMsg").className = "search-msg text-emerald";
      $("hexOffset").value = data.offset_hex;
      await runHexDump();
    } else {
      $("hexSearchMsg").textContent = "Pattern not found.";
      $("hexSearchMsg").className = "search-msg text-amber";
    }
  } catch (err) {
    alert(`Search error: ${err.message}`);
  }
});

$("btnRunScan").addEventListener("click", async () => {
  if (!state.activeImage) return alert("Load an evidence image first.");
  try {
    const data = await apiPost("/api/scan", { image: state.activeImage },
      `Running 8086 MASM SCANNER.ASM on ${state.activeImage}...`);
    renderScan(data.scan);
  } catch (err) { alert(`Scan error: ${err.message}`); }
});

$("btnRunCarve").addEventListener("click", async () => {
  if (!state.activeImage) return alert("Load an evidence image first.");
  try {
    const data = await apiPost("/api/carve", { image: state.activeImage },
      `Running contiguous BMP/JPEG/PDF carving + MASM CRC-16 on ${state.activeImage}...`);
    renderCarve(data.carve);
  } catch (err) { alert(`Carving error: ${err.message}`); }
});

$("btnRunCrc").addEventListener("click", async () => {
  if (!state.activeImage) return alert("Load an evidence image first.");
  try {
    const data = await apiPost("/api/crc", { image: state.activeImage },
      `Computing CRC-16/ARC via 8086 MASM CRC16.ASM on ${state.activeImage}...`);
    renderCrc(data.crc);
  } catch (err) { alert(`CRC error: ${err.message}`); }
});

$("btnRunCompare").addEventListener("click", async () => {
  const a = $("cmpFileA").value;
  const b = $("cmpFileB").value;
  if (!a || !b) return;
  try {
    const data = await apiPost("/api/crc/compare", { image_a: a, image_b: b },
      `Comparing ${a} vs ${b} via 8086 MASM CRC16.ASM...`);
    renderCompare(data.compare);
  } catch (err) { alert(`Compare error: ${err.message}`); }
});

$("btnRunFat").addEventListener("click", async () => {
  if (!state.activeImage) return alert("Load an evidence image first.");
  try {
    const data = await apiPost("/api/fat", { image: state.activeImage },
      `Parsing FAT12/FAT16 BPB & root directory via FAT16.C on ${state.activeImage}...`);
    renderFat(data.fat);
  } catch (err) { alert(`FAT analysis error: ${err.message}`); }
});

$("btnGenReport").addEventListener("click", runFullPipeline);

$("btnRunBench").addEventListener("click", async () => {
  try {
    const data = await apiPost("/api/benchmark", {},
      "Executing live 16-bit BUILD\\BENCH.EXE inside DOSBox Staging 0.83.0 (~35-50 seconds)...");
    renderBenchmark(data.benchmark);
  } catch (err) { alert(`Benchmark error: ${err.message}`); }
});

init();
