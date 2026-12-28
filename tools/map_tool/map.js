/*
 * PrepperCache Pocket Map Exporter
 * Copyright (c) 2026 Aaron Morris / A2ThreeD.
 * SPDX-License-Identifier: MIT
 */
"use strict";

const $ = (id) => document.getElementById(id);
const key = "preppercache.saved-maps.v1";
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
let saved;
try {
  const data = JSON.parse(localStorage.getItem(key) || "[]");
  const entries = Array.isArray(data) ? data : [];
  saved = entries.filter((item) => item && Array.isArray(item.bounds) && typeof item.name === "string");
  // Stored selections retain their requested count. Calculate the zooms with the current exporter.
  for (const entry of saved) delete entry.zooms;
} catch {
  saved = [];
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

async function streetPlan(bounds, details) {
  const response = await call("street", {bounds, details});
  return response.json();
}

async function updateZoomHint() {
  const request = ++zoomHintRequest;
  const hint = $("street-zoom-hint");
  hint.hidden = kind !== "street";
  if (hint.hidden) return;
  try {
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
  status($("selection-status"), kind === "topo" ? "Area selected. Find matching US Topo sheets." : "Area selected.");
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
    kind === "street" ? "Save uses the visible map unless you select an area." :
    "Draw an area or use the visible map to find US Topo sheets.";
  setBusy(busy);
}

function chooseMode(mode) {
  kind = mode;
  setDrawing(false);
  const topo = kind === "topo";
  $("street").setAttribute("aria-pressed", !topo);
  $("topo").setAttribute("aria-pressed", topo);
  $("detail-field").hidden = topo;
  $("find").hidden = !topo;
  $("save").textContent = topo ? "Save selected sheets" : "Save street map";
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
  $("save").disabled = busy || drawing || (kind === "topo" && (!bounds || !checked.size));
  $("find").disabled = busy || !bounds;
  $("export").disabled = busy || saved.length === 0;
  for (const id of ["street", "topo", "draw", "viewport", "name", "details"]) $(id).disabled = busy;
  for (const input of document.querySelectorAll("#coordinates input, #coordinates button, #sheets input, #saved button")) {
    input.disabled = busy;
  }
}

function paintSheets() {
  footprints.clearLayers();
  $("sheets").replaceChildren();
  $("sheet-panel").hidden = kind !== "topo" || !sheets.length;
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
    localStorage.setItem(key, JSON.stringify(saved));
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

function paintSaved() {
  $("saved").replaceChildren();
  $("count").textContent = saved.length;
  $("empty").hidden = Boolean(saved.length);
  saved.forEach((entry, index) => {
    const row = document.createElement("li");
    const title = document.createElement("h3");
    title.textContent = entry.name;
    const hint = document.createElement("p");
    hint.textContent = entry.kind === "street" ? (entry.zooms ? `Street map · ${zoomSummary(entry.zooms)}` :
      `Street map · up to ${entry.details} device step${entry.details === 1 ? "" : "s"}`) :
      `US Topo · ${entry.sheets.length} sheet${entry.sheets.length === 1 ? "" : "s"}`;
    const actions = document.createElement("div");
    actions.className = "item-actions";
    actions.append(
      itemButton("Show area", () => { chooseMode(entry.kind); setBounds(entry.bounds, true); }),
      itemButton("Preview", () => preview(entry)),
      itemButton("Remove", () => { saved.splice(index, 1); saveList(); paintSaved(); }),
    );
    row.append(title, hint, actions);
    $("saved").append(row);
  });
  setBusy(busy);
}

async function preview(entry) {
  const dialog = $("preview-dialog");
  $("preview-title").textContent = entry.name;
  $("preview-image").hidden = true;
  status($("preview-status"), "Generating a black-and-white preview…");
  dialog.showModal();
  setBusy(true);
  try {
    const response = await call("preview", {entries: [entry]});
    if (dialog.open) {
      if (previewURL) URL.revokeObjectURL(previewURL);
      previewURL = URL.createObjectURL(await response.blob());
      $("preview-image").src = previewURL;
      $("preview-image").hidden = false;
      if (entry.kind === "street") {
        status($("preview-status"), "Center of the map at its highest zoom.");
      } else {
        status($("preview-status"), entry.sheets.length > 1 ? "Preview of the first selected sheet." : "");
      }
    }
  } catch (error) {
    status($("preview-status"), error.message, true);
  } finally {
    setBusy(false);
  }
}

$("preview-dialog").addEventListener("close", () => {
  if (previewURL) URL.revokeObjectURL(previewURL);
  previewURL = null;
  $("preview-image").removeAttribute("src");
});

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
  const total = saved.reduce((n, item) => n + (item.kind === "topo" ? item.sheets.length : 1), 0);
  if (total + (kind === "topo" ? checked.size : 1) > maxMaps) {
    status($("selection-status"), "The list can hold up to 16 maps or sheets.", true);
    return;
  }

  setDrawing(false);
  setBusy(true);
  try {
    const area = kind === "street" ? streetArea() : bounds;
    const entry = {kind, name, bounds: area};
    if (kind === "street") {
      entry.details = Number($("details").value);
      ({zooms: entry.zooms} = await streetPlan(area, entry.details));
    } else {
      entry.sheets = sheets.filter((sheet) => checked.has(sheet.id)).map((sheet) => sheet.id);
    }
    saved.push(entry);
    saveList();
    paintSaved();
    status($("selection-status"), `Saved ${name}.`);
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
    const response = await call("export", {entries: saved});
    const url = URL.createObjectURL(await response.blob());
    const link = document.createElement("a");
    link.href = url;
    link.download = "PrepperCache-Maps.zip";
    link.click();
    setTimeout(() => URL.revokeObjectURL(url), 30_000);
    status($("export-status"), "ZIP ready. Check your browser’s downloads.");
  } catch (error) {
    status($("export-status"), error.message, true);
  } finally {
    setBusy(false);
  }
});

paintSaved();
Promise.allSettled(saved.filter((entry) => entry.kind === "street").map(async (entry) => {
  ({zooms: entry.zooms} = await streetPlan(entry.bounds, entry.details));
})).then(paintSaved);
updateZoomHint();
fetch("/api/config").then((response) => response.json()).then((config) => {
  if (config.coverage) {
    L.rectangle(asMapBounds(config.coverage), {color: "#526b8b", weight: 1, fill: false, dashArray: "4 4"})
      .bindTooltip("Local street archive coverage").addTo(map);
    map.fitBounds(asMapBounds(config.coverage), {padding: [30, 30], maxZoom: 12});
  }
  setBusy(busy);
}).catch(() => status($("selection-status"), "Couldn’t reach the exporter service.", true));
