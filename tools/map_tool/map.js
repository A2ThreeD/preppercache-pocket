/*
 * PrepperCache Pocket Map Exporter
 * Copyright (c) 2026 Aaron Morris / A2ThreeD.
 * SPDX-License-Identifier: MIT
 */
"use strict";

const $ = (id) => document.getElementById(id);
const einkKey = "preppercache.saved-maps.v1";
const colorKey = "preppercache.color-region.v1";
let target = "color";
const storageKey = () => target === "color" ? colorKey : einkKey;
const maxMaps = 16;
const map = L.map("map", {maxBounds: [[-85, -180], [85, 180]], maxBoundsViscosity: 1})
  .setView([45.64, -121.97], 10);
const streetLayer = L.tileLayer("https://tile.openstreetmap.org/{z}/{x}/{y}.png", {
  attribution: '© <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors',
  maxZoom: 19, noWrap: true,
}).addTo(map);
const topoLayer = L.tileLayer("https://basemap.nationalmap.gov/arcgis/rest/services/USGSTopo/MapServer/tile/{z}/{y}/{x}", {
  attribution: '<a href="https://www.usgs.gov/programs/national-geospatial-program/national-map">USGS The National Map</a>',
  maxZoom: 19, noWrap: true,
});
const frame = L.rectangle([[0, 0], [0, 0]], {color: "#0c6e53", weight: 3, fillOpacity: .18});
const footprints = L.layerGroup().addTo(map);
const coords = ["west", "south", "east", "north"];
let kind = "street";
let bounds = null;
let corner = null;
let drawing = false;
let sheets = [];
let checked = new Set();
let busy = false;
let zoomHintRequest = 0;
let previewURL = null;
let saved = [];
let config = {minZoom: 5, vectorMaxZoom: 15, colorMaxZoom: 17, topoMinZoom: 5, topoMaxZoom: 17};
const sheetMode = () => target === "eink" && kind === "topo";
const colorEndpoint = () => kind === "topo" ? "color-topo" : "color-street";
const colorFilename = (entry) => entry?.kind === "topo" ? "PrepperCache-Color-Topo.zip" : "PrepperCache-Color-Street.zip";

function loadSaved() {
  try {
    const data = JSON.parse(localStorage.getItem(storageKey()) || "[]");
    const entries = Array.isArray(data) ? data : [];
    saved = entries.filter((item) => item && Array.isArray(item.bounds) && typeof item.name === "string");
    if (target === "color") saved = saved.filter((item) => ["street", "topo"].includes(item.kind)).slice(0, 1);
    else for (const entry of saved) delete entry.zooms;
  } catch {
    saved = [];
  }
}

function status(element, message, error = false) {
  element.textContent = message;
  element.toggleAttribute("data-error", error);
}

async function call(path, payload) {
  const response = await fetch(`/api/${path}`, {
    method: "POST", headers: {"Content-Type": "application/json"}, body: JSON.stringify(payload),
  });
  if (!response.ok) {
    const details = await response.json().catch(() => ({}));
    throw new Error(details.error || "The map exporter couldn’t complete the request.");
  }
  return response;
}

function asMapBounds([west, south, east, north]) {
  return [[south, west], [north, east]];
}

function selectionBox(region) {
  return [region.getWest(), region.getSouth(), region.getEast(), region.getNorth()];
}

function normalizedBounds(next) {
  const [west, south, east, north] = next;
  const area = [Math.max(-180, west), Math.max(-85, south), Math.min(180, east), Math.min(85, north)]
    .map((n) => Number(n.toFixed(6)));
  if (!(area[0] < area[2] && area[1] < area[3])) throw new Error("Select two corners that enclose an area.");
  return area;
}

function streetArea() {
  return bounds ?? normalizedBounds(selectionBox(map.getBounds()));
}

function zoomSummary(zooms) {
  const highest = zooms.at(-1);
  return zooms.length === 1 ? `1 device step · map zoom ${highest}` :
    `${zooms.length} device steps · map zoom ${zooms[0]}–${highest}`;
}

function colorSettings() {
  if ($("preset").value !== "custom") {
    const [minZoom, maxZoom] = $("preset").value.split(",").map(Number);
    return {minZoom, maxZoom};
  }
  return {minZoom: $("min-zoom").valueAsNumber, maxZoom: $("max-zoom").valueAsNumber};
}

function estimate(plan) {
  return `${plan.tileCount.toLocaleString()} tiles · ~${(plan.estimatedBytes / 1048576).toLocaleString(undefined, {maximumFractionDigits: 1})} MiB estimated JPEG data`;
}

async function streetPlan(bounds, details) {
  const response = await call("street", {bounds, details});
  return response.json();
}

async function updateZoomHint() {
  const request = ++zoomHintRequest;
  const hint = $("street-zoom-hint");
  hint.hidden = sheetMode();
  if (hint.hidden) return;
  try {
    if (target === "color") {
      const plan = await (await call(colorEndpoint(), {bounds: streetArea(), ...colorSettings()})).json();
      if (request !== zoomHintRequest) return;
      status(hint, zoomSummary(plan.zooms) + " · " + estimate(plan) +
        ". Actual size varies; SD allocation adds overhead." +
        (plan.zooms.at(-1) > plan.sourceMaxZoom ? " Highest levels redraw source data for larger display." : ""));
      return;
    }
    const {zooms, areaMaxZoom, sourceMaxZoom, maxDisplayZoom} =
      await streetPlan(streetArea(), Number($("details").value));
    if (request !== zoomHintRequest) return;
    const highest = zooms.at(-1);
    const scale = highest > sourceMaxZoom ? ` Uses street data from source zoom ${sourceMaxZoom}.` : "";
    const suggestion = highest < 15 && maxDisplayZoom >= 15 ?
      " Draw a smaller area to reach local street names." :
      areaMaxZoom < maxDisplayZoom ? " Select a smaller area to zoom in further." : "";
    status(hint, zoomSummary(zooms) + "." + scale + suggestion);
  } catch (error) {
    if (request === zoomHintRequest) status(hint, error.message, true);
  }
}

function setBounds(next, fit = false) {
  bounds = normalizedBounds(next);
  coords.forEach((id, index) => { $(id).value = bounds[index]; });
  frame.setBounds(asMapBounds(bounds)).addTo(map);
  if (fit) map.fitBounds(frame.getBounds(), {padding: [24, 24], maxZoom: 16});
  sheets = [];
  checked.clear();
  paintSheets();
  status($("selection-status"), sheetMode() ? "Area selected. Find matching US Topo sheets." : "Area selected.");
  setBusy(false);
  updateZoomHint();
}

function setDrawing(on) {
  if (!on && corner) {
    if (bounds) frame.setBounds(asMapBounds(bounds));
    else frame.remove();
  }
  drawing = on;
  corner = null;
  $("draw").setAttribute("aria-pressed", on);
  $("map").classList.toggle("drawing", on);
  $("map-help").textContent = on ? "Select the first corner, then the opposite corner." :
    !sheetMode() ? "Save uses the visible map unless you select an area." :
    "Draw an area or use the visible map to find US Topo sheets.";
  setBusy(busy);
}

function chooseMode(mode) {
  kind = mode;
  setDrawing(false);
  const topo = kind === "topo";
  $("street").setAttribute("aria-pressed", !topo);
  $("topo").setAttribute("aria-pressed", topo);
  $("detail-field").hidden = topo || target === "color";
  $("preset-field").hidden = target !== "color";
  $("min-field").hidden = $("max-field").hidden = target !== "color" || $("preset").value !== "custom";
  $("find").hidden = !sheetMode();
  $("save").textContent = sheetMode() ? "Save selected sheets" : topo ? "Save topo map" : "Save street map";
  updateColorLimits();
  updateInstallGuide();
  if (topo) {
    map.removeLayer(streetLayer);
    topoLayer.addTo(map);
  } else {
    map.removeLayer(topoLayer);
    streetLayer.addTo(map);
  }
  paintSheets();
  status($("selection-status"), "");
  setBusy(busy);
  updateZoomHint();
}

function setBusy(value) {
  busy = value;
  $("save").disabled = busy || drawing || (target === "color" && saved.length > 0) || (sheetMode() && (!bounds || !checked.size));
  $("find").disabled = busy || !bounds;
  $("export").disabled = busy || saved.length === 0;
  for (const id of ["street", "draw", "viewport", "name", "details", "target", "preset", "min-zoom", "max-zoom"]) $(id).disabled = busy;
  $("topo").disabled = busy;
  $("vector-export").hidden = target !== "color";
  $("vector-download").disabled = busy || drawing;
  $("vector-format").disabled = $("vector-min").disabled = $("vector-max").disabled = busy;
  for (const input of document.querySelectorAll("#coordinates input, #coordinates button, #sheets input, #saved button")) {
    input.disabled = busy;
  }
}

function paintSheets() {
  footprints.clearLayers();
  $("sheets").replaceChildren();
  $("sheet-panel").hidden = !sheetMode() || !sheets.length;
  if ($("sheet-panel").hidden) return;
  for (const sheet of sheets) {
    const outline = L.rectangle(asMapBounds(sheet.bounds), {color: "#446a87", weight: 1, fill: false, interactive: false})
      .addTo(footprints);
    const label = document.createElement("label");
    label.className = "sheet";
    const input = document.createElement("input");
    input.type = "checkbox";
    input.checked = checked.has(sheet.id);
    outline.setStyle({weight: input.checked ? 2 : 1, dashArray: input.checked ? null : "4 4"});
    input.addEventListener("change", () => {
      if (input.checked) checked.add(sheet.id);
      else checked.delete(sheet.id);
      outline.setStyle({weight: input.checked ? 2 : 1, dashArray: input.checked ? null : "4 4"});
      setBusy(busy);
    });
    label.append(input, document.createTextNode(`${sheet.name}, ${sheet.state}${sheet.date ? " · " + sheet.date.slice(0, 4) : ""}`));
    $("sheets").append(label);
  }
}

function saveList() {
  try {
    localStorage.setItem(storageKey(), JSON.stringify(saved));
  } catch {
    status($("export-status"), "Browser storage is unavailable. Download your ZIP before closing this tool.", true);
  }
}

function itemButton(text, action) {
  const button = document.createElement("button");
  button.type = "button";
  button.textContent = text;
  button.addEventListener("click", action);
  return button;
}

function updateColorLimits() {
  const topo = target === "color" && kind === "topo";
  for (const id of ["min-zoom", "max-zoom"]) {
    $(id).min = topo ? config.topoMinZoom : config.minZoom;
    $(id).max = topo ? config.topoMaxZoom : config.colorMaxZoom;
  }
}

function updateInstallGuide() {
  const topo = (saved[0]?.kind ?? kind) === "topo";
  $("color-install").hidden = target !== "color" || topo;
  $("topo-install").hidden = target !== "color" || !topo;
}

function paintSaved() {
  updateInstallGuide();
  $("saved").replaceChildren();
  $("count").textContent = saved.length;
  $("empty").hidden = Boolean(saved.length);
  saved.forEach((entry, index) => {
    const row = document.createElement("li");
    const title = document.createElement("h3");
    title.textContent = entry.name;
    const hint = document.createElement("p");
    hint.textContent = target === "color" ? `Color ${entry.kind === "topo" ? "topo" : "street"} · zoom ${entry.minZoom}–${entry.maxZoom}${entry.tileCount ? " · " + estimate(entry) : ""}` : entry.kind === "street" ? (entry.zooms ? `Street map · ${zoomSummary(entry.zooms)}` :
      `Street map · up to ${entry.details} device step${entry.details === 1 ? "" : "s"}`) :
      `US Topo · ${entry.sheets.length} sheet${entry.sheets.length === 1 ? "" : "s"}`;
    const actions = document.createElement("div");
    actions.className = "item-actions";
    actions.append(
      itemButton("Show area", () => {
        if (target === "color") {
          $("preset").value = "custom";
          $("min-zoom").value = entry.minZoom;
          $("max-zoom").value = entry.maxZoom;
        }
        chooseMode(entry.kind); setBounds(entry.bounds, true);
      }),
      itemButton("Preview", () => preview(entry)),
      itemButton("Remove", () => { saved.splice(index, 1); saveList(); paintSaved(); }),
    );
    row.append(title, hint, actions);
    $("saved").append(row);
  });
  setBusy(busy);
}

function formatBytes(bytes) {
  return bytes >= 1048576 ? `${(bytes / 1048576).toFixed(1)} MiB` : `${Math.round(bytes / 1024)} KiB`;
}

function showProgress(prefix, stage, completed, total, unit, sourceBytes = 0) {
  $(`${prefix}-stage`).textContent = stage;
  const bar = $(`${prefix}-bar`);
  const details = [];
  if (Number.isFinite(total) && total > 0 && Number.isFinite(completed)) {
    bar.max = total;
    bar.value = completed;
    const counts = unit === "bytes" ? `${formatBytes(completed)} / ${formatBytes(total)}` :
      `${completed.toLocaleString()} / ${total.toLocaleString()} ${unit || ""}`;
    details.push(`${counts} (${Math.floor(100 * completed / total)}%)`);
  } else {
    bar.removeAttribute("value");
  }
  if (sourceBytes > 0) details.push(`${formatBytes(sourceBytes)} source data received`);
  $(`${prefix}-detail`).textContent = details.join(" · ");
}

async function generateWithProgress(endpoint, payload) {
  const prefix = endpoint;
  const progressId = crypto.randomUUID();
  const start = Date.now();
  const elapsed = () => {
    const seconds = Math.floor((Date.now() - start) / 1000);
    $(`${prefix}-elapsed`).textContent = `${Math.floor(seconds / 60)}:${String(seconds % 60).padStart(2, "0")}`;
  };
  $(`${prefix}-progress`).hidden = false;
  showProgress(prefix, "Preparing map selection");
  elapsed();
  let polling = true;
  let pending = false;
  const timer = setInterval(async () => {
    elapsed();
    if (!polling || pending) return;
    pending = true;
    try {
      const response = await fetch(`/api/progress/${progressId}`, {cache: "no-store"});
      const data = response.ok ? await response.json() : {};
      if (polling && data.stage) {
        showProgress(prefix, data.stage, data.completed, data.total, data.unit, data.sourceBytes);
      }
    } catch {
      // A temporary polling failure does not interrupt the export request.
    } finally {
      pending = false;
    }
  }, 750);
  try {
    const response = await call(endpoint, {...payload, progressId});
    polling = false;
    const stage = endpoint === "export" ? "Receiving ZIP in browser" : "Receiving preview";
    const total = Number(response.headers.get("Content-Length"));
    showProgress(prefix, stage, 0, total, "bytes");
    let blob;
    if (response.body && total > 0) {
      const reader = response.body.getReader();
      const chunks = [];
      let received = 0;
      for (;;) {
        const {done, value} = await reader.read();
        if (done) break;
        chunks.push(value);
        received += value.byteLength;
        showProgress(prefix, stage, received, total, "bytes");
      }
      if (received !== total) throw new Error("The download was incomplete. Please try again.");
      blob = new Blob(chunks, {type: response.headers.get("Content-Type")});
    } else {
      blob = await response.blob();
    }
    showProgress(prefix, endpoint === "export" ? "ZIP generated" : "Preview ready", blob.size, blob.size, "bytes");
    return blob;
  } catch (error) {
    $(`${prefix}-progress`).hidden = true;
    throw error;
  } finally {
    polling = false;
    clearInterval(timer);
    elapsed();
  }
}

async function preview(entry) {
  const dialog = $("preview-dialog");
  $("preview-title").textContent = entry.name;
  $("preview-image").hidden = true;
  status($("preview-status"), target === "color" ? "Generating a color preview…" : "Generating a black-and-white preview…");
  dialog.showModal();
  setBusy(true);
  try {
    const blob = await generateWithProgress("preview", {target, entries: [entry]});
    if (dialog.open) {
      if (previewURL) URL.revokeObjectURL(previewURL);
      previewURL = URL.createObjectURL(blob);
      $("preview-image").src = previewURL;
      $("preview-image").hidden = false;
      if (target === "color" || entry.kind === "street") {
        status($("preview-status"), "Center of the map at its highest zoom.");
      } else {
        status($("preview-status"), entry.sheets.length > 1 ? "Preview of the first selected sheet." : "");
      }
    }
  } catch (error) {
    status($("preview-status"), error.message, true);
  } finally {
    $("preview-progress").hidden = true;
    setBusy(false);
  }
}

$("preview-dialog").addEventListener("close", () => {
  if (previewURL) URL.revokeObjectURL(previewURL);
  previewURL = null;
  $("preview-image").removeAttribute("src");
});

function switchTarget() {
  target = $("target").value;
  loadSaved();
  $("target-help").textContent = target === "color" ?
    "Color street and USGS topographic maps with GPS positioning." :
    "Monochrome street maps and US Topo sheets for the e-ink reader.";
  $("empty").textContent = target === "color" ?
    "Save one street or topographic region to build a color export." : "Save street regions or US Topo sheets to build an export.";
  updateInstallGuide();
  $("eink-install").hidden = target !== "eink";
  $("export-progress").hidden = true;
  status($("export-status"), "");
  chooseMode(saved[0]?.kind ?? "street");
  paintSaved();
}
$("target").addEventListener("change", switchTarget);
$("preset").addEventListener("change", () => {
  $("min-field").hidden = $("max-field").hidden = $("preset").value !== "custom";
  updateZoomHint();
});
for (const id of ["min-zoom", "max-zoom"]) $(id).addEventListener("input", updateZoomHint);

$("street").addEventListener("click", () => chooseMode("street"));
$("topo").addEventListener("click", () => chooseMode("topo"));
$("details").addEventListener("change", updateZoomHint);
map.on("moveend", () => {
  if (!bounds) updateZoomHint();
});
$("draw").addEventListener("click", () => setDrawing(!drawing));
$("viewport").addEventListener("click", () => {
  setDrawing(false);
  try {
    setBounds(selectionBox(map.getBounds()));
  } catch (error) {
    status($("selection-status"), error.message, true);
  }
});
map.on("click", ({latlng}) => {
  if (!drawing || busy) return;
  if (!corner) {
    corner = latlng;
    $("map-help").textContent = "Now select the opposite corner.";
    return;
  }
  try {
    setBounds(selectionBox(L.latLngBounds(corner, latlng)));
  } catch (error) {
    status($("selection-status"), error.message, true);
  }
  setDrawing(false);
});
map.on("mousemove", ({latlng}) => {
  if (drawing && corner) frame.setBounds(L.latLngBounds(corner, latlng)).addTo(map);
});
$("coordinates").addEventListener("submit", (event) => {
  event.preventDefault();
  try {
    setDrawing(false);
    setBounds(coords.map((id) => Number($(id).value)), true);
  } catch (error) {
    status($("selection-status"), error.message, true);
  }
});

$("find").addEventListener("click", async () => {
  setDrawing(false);
  setBusy(true);
  status($("selection-status"), "Looking for USGS sheets…");
  try {
    const response = await call("sheets", {bounds});
    ({sheets} = await response.json());
    checked = new Set(sheets.length <= 6 ? sheets.map((sheet) => sheet.id) : []);
    paintSheets();
    status($("selection-status"), sheets.length ? `${sheets.length} sheet${sheets.length === 1 ? "" : "s"} found.` :
      "No US Topo sheets found here. Try another area within the United States.");
  } catch (error) {
    status($("selection-status"), error.message, true);
  } finally {
    setBusy(false);
  }
});

$("vector-download").addEventListener("click", async () => {
  setBusy(true);
  status($("export-status"), "Compiling vector map…");
  try {
    const blob = await generateWithProgress("export", {
      target:"vector", bounds:streetArea(), minZoom:$("vector-min").valueAsNumber,
      maxZoom:$("vector-max").valueAsNumber, indexed:$("vector-format").value === "indexed"
    });
    const url=URL.createObjectURL(blob), link=document.createElement("a");
    link.href=url;link.download="PrepperCache-Vector.zip";link.click();
    setTimeout(()=>URL.revokeObjectURL(url),60000);
    status($("export-status"), "Vector pack ready. Extract maps/vector onto the card, keeping street and topo folders.");
  } catch(error) { status($("export-status"),error.message,true); }
  finally { setBusy(false); }
});

$("save").addEventListener("click", async () => {
  const name = $("name").value.trim();
  if (!name || /[<>:"/\\|?*]/.test(name) || name.startsWith(".") || name.endsWith(".") ||
      /^(con|prn|aux|nul|com[1-9]|lpt[1-9])(?:\.|$)/i.test(name)) {
    status($("selection-status"), "Enter a map name that can be used as a microSD folder.", true);
    $("name").focus();
    return;
  }
  if (saved.some((entry) => entry.kind === kind && entry.name.toLowerCase() === name.toLowerCase())) {
    status($("selection-status"), "This map name is already saved for that map type.", true);
    return;
  }
  const total = saved.reduce((n, item) => n + (item.sheets?.length ?? 1), 0);
  if (total + (sheetMode() ? checked.size : 1) > maxMaps) {
    status($("selection-status"), "The list can hold up to 16 maps or sheets.", true);
    return;
  }

  setDrawing(false);
  setBusy(true);
  try {
    const area = sheetMode() ? bounds : streetArea();
    const entry = {kind, name, bounds: area};
    if (target === "color") {
      Object.assign(entry, colorSettings());
      Object.assign(entry, await (await call(colorEndpoint(), {bounds: area, ...colorSettings()})).json());
    } else if (kind === "street") {
      entry.details = Number($("details").value);
      ({zooms: entry.zooms} = await streetPlan(area, entry.details));
    } else {
      entry.sheets = sheets.filter((sheet) => checked.has(sheet.id)).map((sheet) => sheet.id);
    }
    saved.push(entry);
    saveList();
    paintSaved();
    status($("selection-status"), `Saved ${name}.` + (target === "color" ? " Remove this selection to choose a different region." : ""));
    $("name").value = "";
  } catch (error) {
    status($("selection-status"), error.message, true);
  } finally {
    setBusy(false);
  }
});

$("export").addEventListener("click", async () => {
  setDrawing(false);
  setBusy(true);
  status($("export-status"), "Downloading source maps and building the SD-card ZIP…");
  try {
    const blob = await generateWithProgress("export", {target, entries: saved});
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = target === "color" ? colorFilename(saved[0]) : "PrepperCache-Maps.zip";
    link.click();
    setTimeout(() => URL.revokeObjectURL(url), 30_000);
    status($("export-status"), "ZIP ready. Check your browser’s downloads, then follow the SD card instructions below.");
  } catch (error) {
    status($("export-status"), error.message, true);
  } finally {
    setBusy(false);
  }
});

switchTarget();
fetch("/api/config").then((response) => response.json()).then((result) => {
  config = result;
  for(const id of ["vector-min","vector-max"]) {
    const input=$(id);
    input.min=config.minZoom;input.max=config.vectorMaxZoom;
    input.value=Math.min(config.vectorMaxZoom,Math.max(config.minZoom,input.valueAsNumber));
  }
  updateColorLimits();
  updateZoomHint();
  if (config.coverage) {
    L.rectangle(asMapBounds(config.coverage), {color: "#526b8b", weight: 1, fill: false, dashArray: "4 4"})
      .bindTooltip("Local street archive coverage").addTo(map);
    map.fitBounds(asMapBounds(config.coverage), {padding: [30, 30], maxZoom: 12});
  }
  setBusy(busy);
}).catch(() => status($("selection-status"), "Couldn’t reach the exporter service.", true));
