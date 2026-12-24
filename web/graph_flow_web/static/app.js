import { drawChart, formatEnergy } from "./chart.js";
import { MAX_SIDE, SeedEditor } from "./seeds.js";

const $ = (id) => document.getElementById(id);
const canvas = $("view");
const context = canvas.getContext("2d");

const MODES = {
  shape: {
    url: "/jobs/shape-evolution",
    schema: "ShapeEvolutionParameters",
    main: ["shape", "h", "iterations", "radius", "vradius", "alpha", "beta"],
  },
  segmentation: {
    url: "/jobs/segmentation",
    schema: "SegmentationForm",
    main: ["iterations", "radius", "vradius", "alpha", "data_weight_candidate",
      "data_weight_validation", "curvature_weight_candidate", "curvature_weight_validation"],
  },
};
const LABELS = {
  h: "Grid step (h)", radius: "Balance radius", vradius: "Validation radius",
  alpha: "Length weight (α)", beta: "Curvature weight (β)", opt_band: "Optimization band",
  data_weight_candidate: "Data, candidate", data_weight_validation: "Data, validation",
  curvature_weight_candidate: "Curvature, candidate", curvature_weight_validation: "Curvature, validation",
  n_threads: "Threads", grabcut_iterations: "GrabCut iterations",
};
const NOT_PARAMETERS = ["image", "foreground", "background", "region"];

const newRun = () => ({ id: null, status: null, error: null, iterations: [], masks: [], current: 0, follow: true, events: null, submitting: false });
const state = { mode: "shape", view: "seeds", tool: "foreground", schemas: null, editor: null, playing: null,
  values: { shape: {}, segmentation: {} }, runs: { shape: newRun(), segmentation: newRun() } };
const run = () => state.runs[state.mode];
const isActive = (r) => r.submitting || r.status === "queued" || r.status === "running";
const isEditing = () => state.mode === "segmentation" && state.view === "seeds";

async function request(url, options) {
  const response = await fetch(url, options);
  const body = await response.json().catch(() => null);
  if (response.ok) return body;
  const detail = body?.detail;
  throw new Error(Array.isArray(detail)
    ? detail.map((d) => `${LABELS[d.loc.at(-1)] ?? d.loc.at(-1)}: ${d.msg}`).join("; ")
    : detail ?? `Error ${response.status}`);
}

function loadImage(url) {
  return new Promise((resolve, reject) => {
    const image = new Image();
    image.onload = () => resolve(image);
    image.onerror = () => reject(new Error("The image could not be loaded."));
    image.src = url;
  });
}

function showMessage(text, error = false) {
  $("message").textContent = text;
  $("message").classList.toggle("error", error);
}

// ---- Parameters: the controls come from the description of the API

function properties(mode) {
  return Object.entries(state.schemas[MODES[mode].schema].properties)
    .filter(([name]) => !NOT_PARAMETERS.includes(name));
}

function buildFields() {
  const { main } = MODES[state.mode];
  const values = state.values[state.mode];
  $("main-fields").replaceChildren();
  $("advanced-fields").replaceChildren();
  const all = properties(state.mode);
  const ordered = [...main.map((n) => all.find(([name]) => name === n)), ...all.filter(([n]) => !main.includes(n))];
  for (const [name, schema] of ordered) {
    const label = document.createElement("label");
    label.append(LABELS[name] ?? (name[0].toUpperCase() + name.slice(1)).replaceAll("_", " "));
    if (schema.description) label.title = schema.description;
    let input;
    if (schema.enum) {
      input = document.createElement("select");
      input.append(...schema.enum.map((v) => new Option(v, v)));
      if (schema.enum.some((v) => v.length > 14)) label.classList.add("wide");
    } else {
      input = document.createElement("input");
      input.type = "number";
      input.required = true;
      input.step = schema.type === "integer" ? 1 : "any";
      if (schema.minimum !== undefined) input.min = schema.minimum;
      if (schema.maximum !== undefined) input.max = schema.maximum;
    }
    input.name = name;
    input.value = values[name] ?? schema.default;
    const validate = () => {
      const valid = schema.exclusiveMinimum === undefined || Number(input.value) > schema.exclusiveMinimum;
      input.setCustomValidity(valid ? "" : `Must be greater than ${schema.exclusiveMinimum}.`);
    };
    validate();
    input.addEventListener("input", () => {
      values[name] = input.value;
      validate();
    });
    label.append(input);
    $(main.includes(name) ? "main-fields" : "advanced-fields").append(label);
  }
}

// ---- Execution

async function start() {
  const mode = state.mode;
  const fields = new FormData($("parameters"));
  let body, headers;
  if (mode === "shape") {
    const values = Object.fromEntries(properties(mode).map(([name, schema]) =>
      [name, schema.enum ? fields.get(name) : Number(fields.get(name))]));
    body = JSON.stringify(values);
    headers = { "Content-Type": "application/json" };
  } else {
    if (!state.editor?.hasForeground()) {
      state.view = "seeds";
      refresh();
      showMessage("Paint part of the object first.", true);
      return;
    }
    body = fields;
  }

  stopPlaying();
  const r = (state.runs[mode] = newRun());
  r.submitting = true;
  // The seeds can change during the execution
  if (mode === "segmentation") r.image = state.editor.image;
  refresh();
  try {
    if (mode === "segmentation") await state.editor.addTo(fields);
    const job = await request(MODES[mode].url, { method: "POST", body, headers });
    r.id = job.id;
    r.status = job.status;
    follow(r);
  } catch (e) {
    r.status = "failed";
    r.error = e.message;
  }
  r.submitting = false;
  refresh();
}

function follow(r) {
  r.events = new EventSource(`/jobs/${r.id}/events`);
  r.events.addEventListener("iteration", (event) => {
    const iteration = JSON.parse(event.data);
    if (iteration.iteration < r.iterations.length) return; // sent again after a reconnection
    r.iterations.push(iteration);
    if (r.follow) r.current = r.iterations.length - 1;
    if (r === state.runs.segmentation && r.iterations.length === 1) state.view = "result";
    if (r === run()) refresh();
  });
  r.events.addEventListener("status", (event) => {
    const { status, error } = JSON.parse(event.data);
    r.status = status;
    r.error = error;
    if (!isActive(r)) r.events.close();
    if (r === run()) refresh();
  });
  r.events.onerror = () => {
    // Closed by the browser: the server restarted and does not know the job
    if (r.events.readyState !== EventSource.CLOSED) return;
    r.status = "failed";
    r.error = "Connection to the server lost.";
    if (r === run()) refresh();
  };
}

// ---- Drawing

function setCanvasSize(width, height) {
  if (canvas.width !== width || canvas.height !== height) {
    canvas.width = width;
    canvas.height = height;
  }
  const { clientWidth, clientHeight } = canvas.parentElement;
  const scale = Math.min((clientWidth - 20) / width, (clientHeight - 20) / height);
  canvas.style.width = `${width * scale}px`;
  canvas.style.height = `${height * scale}px`;
}

async function readMask(r, index) {
  r.masks[index] ??= loadImage(`/jobs/${r.id}/frames/${index}.png`).then((image) => {
    const { width, height } = image;
    const buffer = new OffscreenCanvas(width, height).getContext("2d");
    buffer.drawImage(image, 0, 0);
    const rgba = buffer.getImageData(0, 0, width, height).data;
    const inside = new Uint8Array(width * height);
    for (let i = 0; i < inside.length; ++i) inside[i] = rgba[4 * i] > 127;
    return { width, height, inside };
  });
  r.masks[index].catch(() => { delete r.masks[index]; });
  return r.masks[index];
}

function forEachContourPixel({ width, height, inside }, action) {
  for (let y = 0; y < height; ++y)
    for (let x = 0; x < width; ++x) {
      const i = y * width + x;
      if (inside[i] && (x === 0 || y === 0 || x === width - 1 || y === height - 1 ||
        !inside[i - 1] || !inside[i + 1] || !inside[i - width] || !inside[i + width])) action(i);
    }
}

function drawMask(r, mask, initial) {
  const { width, height, inside } = mask;
  setCanvasSize(width, height);
  let pixels;
  if (r.image) {
    context.drawImage(r.image, 0, 0);
    pixels = context.getImageData(0, 0, width, height);
    for (let i = 0; i < inside.length; ++i)
      if (!inside[i]) for (let c = 0; c < 3; ++c) pixels.data[4 * i + c] *= 0.35;
  } else {
    pixels = context.createImageData(width, height);
    for (let i = 0; i < inside.length; ++i)
      pixels.data.set(inside[i] ? [51, 140, 237, 255] : [28, 30, 33, 255], 4 * i);
    forEachContourPixel(initial, (i) => pixels.data.set([255, 255, 255, 255], 4 * i));
  }
  if (r.image) forEachContourPixel(mask, (i) => pixels.data.set([255, 230, 0, 255], 4 * i));
  context.putImageData(pixels, 0, 0);
}

let drawing = 0;
async function drawView() {
  const token = ++drawing;
  const r = run();
  let placeholder = "";
  canvas.classList.toggle("editing", isEditing());
  if (isEditing()) {
    if (state.editor) {
      setCanvasSize(state.editor.width, state.editor.height);
      state.editor.draw(context);
    } else placeholder = "Loading image…";
  } else if (r.iterations.length) {
    try {
      const [mask, initial] = await Promise.all([readMask(r, r.current), readMask(r, 0)]);
      if (token !== drawing) return; // something else was requested meanwhile
      drawMask(r, mask, initial);
    } catch {
      if (token === drawing) placeholder = "This iteration is no longer available.";
    }
  } else placeholder = isActive(r) ? "Computing…" : "Press Run to start.";
  if (token !== drawing) return;
  canvas.hidden = Boolean(placeholder);
  $("placeholder").textContent = placeholder;
}

function refresh() {
  const r = run();
  const segmentation = state.mode === "segmentation";
  for (const [attribute, value] of [["mode", state.mode], ["view", state.view], ["tool", state.tool]])
    for (const b of document.querySelectorAll(`button[data-${attribute}]`))
      b.setAttribute("aria-pressed", b.dataset[attribute] === value);
  $("image-controls").hidden = $("seed-tools").hidden = !segmentation;
  $("brushes").hidden = !isEditing();

  const count = r.iterations.length;
  $("run").textContent = isActive(r) ? "Cancel" : "Run";
  $("run").classList.toggle("primary", !isActive(r));
  $("run").disabled = r.submitting;
  $("play").disabled = count < 2;
  $("play").textContent = state.playing ? "Pause" : "Play";
  $("timeline").disabled = count < 2;
  $("timeline").max = Math.max(0, count - 1);
  $("timeline").value = r.current;
  const shown = r.iterations[r.current];
  $("position").textContent = shown
    ? `Iteration ${r.current} · energy ${formatEnergy(shown.energy)}` : "No iterations yet";
  $("download").hidden = !shown;
  if (shown) {
    $("download").href = `/jobs/${r.id}/frames/${r.current}.png`;
    $("download").download = `${state.mode}-${String(r.current).padStart(4, "0")}.png`;
  }

  const texts = { queued: "Waiting for another job…", running: "Running…", done: "Done.", cancelled: "Cancelled." };
  showMessage(r.status === "failed" ? r.error ?? "Failed." : texts[r.status] ?? "", r.status === "failed");

  $("energy").hidden = !count;
  drawChart($("chart"), r.iterations, r.current, select);
  $("table").replaceChildren(...r.iterations.map((it) => {
    const row = document.createElement("tr");
    for (const v of [it.iteration, formatEnergy(it.energy), it.pixels.toLocaleString("en")])
      row.insertCell().textContent = v;
    return row;
  }));
  drawView();
}

// ---- Navigation between iterations

function select(index) {
  const r = run();
  r.current = index;
  r.follow = index === r.iterations.length - 1;
  if (state.mode === "segmentation") state.view = "result";
  refresh();
}

function stopPlaying() {
  clearInterval(state.playing);
  state.playing = null;
}

$("play").addEventListener("click", () => {
  if (state.playing) {
    stopPlaying();
    refresh();
    return;
  }
  const r = run();
  state.playing = setInterval(() => {
    if (r.current >= r.iterations.length - 1) {
      stopPlaying();
      refresh();
    } else select(r.current + 1);
  }, 200);
  select(r.current >= r.iterations.length - 1 ? 0 : r.current);
});
$("timeline").addEventListener("input", (event) => {
  stopPlaying();
  select(Number(event.target.value));
});

// ---- Seeds

let stroke = null;
function position(event) {
  const box = canvas.getBoundingClientRect();
  return [((event.clientX - box.left) / box.width) * canvas.width,
    ((event.clientY - box.top) / box.height) * canvas.height];
}
function extendStroke(event) {
  const to = position(event);
  if (state.tool === "region") state.editor.setRegion(stroke, to);
  else {
    state.editor.paint(state.tool, stroke, to, Number($("brush").value));
    stroke = to;
  }
  drawView();
}
canvas.addEventListener("pointerdown", (event) => {
  if (!isEditing() || !state.editor || event.button !== 0) return;
  canvas.setPointerCapture(event.pointerId);
  stroke = position(event);
  extendStroke(event);
});
canvas.addEventListener("pointermove", (event) => { if (stroke) extendStroke(event); });
for (const name of ["pointerup", "pointercancel"]) canvas.addEventListener(name, () => { stroke = null; });
$("clear").addEventListener("click", () => {
  state.editor?.clear();
  drawView();
});

let loading = 0;
async function setImage(load) {
  const token = ++loading;
  try {
    const editor = await load();
    if (token !== loading) return;
    state.editor = editor;
    state.view = "seeds";
    $("image-note").textContent = `${editor.width} × ${editor.height} pixels` +
      (editor.scaled ? `, reduced to ${MAX_SIDE} on the longest side` : "");
    refresh();
  } catch (e) {
    if (token === loading) showMessage(e.message, true);
  }
}
const loadSample = (name) => setImage(async () => {
  const base = `/samples/${encodeURIComponent(name)}`;
  const [image, seeds] = await Promise.all([loadImage(`${base}/image`), request(`${base}/seeds`)]);
  const [foreground, background] = await Promise.all([loadImage(seeds.foreground), loadImage(seeds.background)]);
  const editor = new SeedEditor(image);
  editor.load(foreground, background, seeds.region);
  return editor;
});
$("sample").addEventListener("change", (event) => {
  $("upload").value = "";
  if (event.target.value) loadSample(event.target.value);
});
$("upload").addEventListener("change", (event) => {
  const [file] = event.target.files;
  if (!file) return;
  $("sample").value = "";
  setImage(async () => {
    const url = URL.createObjectURL(file);
    try {
      return new SeedEditor(await loadImage(url));
    } finally {
      URL.revokeObjectURL(url);
    }
  });
});

// ---- Other controls

for (const [attribute, action] of [
  ["mode", (value) => { stopPlaying(); state.mode = value; buildFields(); }],
  ["view", (value) => { stopPlaying(); state.view = value; }],
  ["tool", (value) => { state.tool = value; }],
])
  for (const b of document.querySelectorAll(`button[data-${attribute}]`))
    b.addEventListener("click", () => { action(b.dataset[attribute]); refresh(); });

$("parameters").addEventListener("submit", (event) => {
  event.preventDefault();
  const r = run();
  if (!isActive(r)) start();
  else if (r.id) request(`/jobs/${r.id}`, { method: "DELETE" }).catch((e) => showMessage(e.message, true));
});
// An invalid field inside a closed section could not be shown to the user
$("parameters").addEventListener("invalid", (event) => {
  const details = event.target.closest("details");
  if (details) details.open = true;
}, true);
$("reset").addEventListener("click", () => {
  state.values[state.mode] = {};
  buildFields();
});
new ResizeObserver(() => { if (state.schemas) refresh(); }).observe(canvas.parentElement);

try {
  const [api, samples] = await Promise.all([request("/openapi.json"), request("/samples")]);
  state.schemas = api.components.schemas;
  $("sample").append(new Option("—", ""), ...samples.map((s) => new Option(s, s)));
  buildFields();
  refresh();
  if (samples.length) {
    $("sample").value = samples.includes("coala") ? "coala" : samples[0];
    loadSample($("sample").value);
  }
} catch (e) {
  showMessage(e.message, true);
}
