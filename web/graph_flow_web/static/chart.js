// Line chart of the energy, with a crosshair. A click selects an iteration.
const SVG = "http://www.w3.org/2000/svg";
const MARGIN = { top: 10, right: 16, bottom: 24, left: 62 };

function element(name, attributes, parent) {
  const e = document.createElementNS(SVG, name);
  for (const [k, v] of Object.entries(attributes)) e.setAttribute(k, v);
  parent.append(e);
  return e;
}

export const formatEnergy = (v) =>
  Number(v).toLocaleString("en", { maximumSignificantDigits: 7 });

function ticks(min, max, count) {
  const raw = (max - min) / count;
  const magnitude = 10 ** Math.floor(Math.log10(raw));
  const step = [1, 2, 5, 10].find((s) => s * magnitude >= raw) * magnitude;
  const result = [];
  for (let i = Math.ceil(min / step); i * step <= max; ++i) result.push(i * step);
  return result;
}

export function drawChart(container, iterations, current, onSelect) {
  container.replaceChildren();
  if (!iterations.length) return;
  const width = container.clientWidth, height = container.clientHeight;
  const svg = element("svg", { viewBox: `0 0 ${width} ${height}`, role: "img",
    "aria-label": "Energy of the shape at each iteration" }, container);

  const energies = iterations.map((i) => i.energy);
  let min = Math.min(...energies), max = Math.max(...energies);
  const padding = (max - min || Math.abs(max) || 1) * 0.08;
  min -= padding; max += padding;
  const last = Math.max(1, iterations.length - 1);
  const x = (i) => MARGIN.left + (i / last) * (width - MARGIN.left - MARGIN.right);
  const y = (v) => height - MARGIN.bottom -
    ((v - min) / (max - min)) * (height - MARGIN.top - MARGIN.bottom);

  for (const t of ticks(min, max, 4)) {
    element("line", { class: "grid", x1: MARGIN.left, x2: width - MARGIN.right, y1: y(t), y2: y(t) }, svg);
    element("text", { x: MARGIN.left - 8, y: y(t) + 4, "text-anchor": "end" }, svg).textContent = formatEnergy(t);
  }
  for (const t of ticks(0, last, Math.min(10, last)).filter(Number.isInteger)) {
    element("text", { x: x(t), y: height - 6, "text-anchor": "middle" }, svg).textContent = t;
  }

  element("polyline", { class: "series", points: energies.map((e, i) => `${x(i)},${y(e)}`).join(" ") }, svg);
  const cross = element("line", { class: "cross", y1: MARGIN.top, y2: height - MARGIN.bottom, visibility: "hidden" }, svg);
  if (iterations[current])
    element("circle", { class: "point", r: 6, cx: x(current), cy: y(energies[current]) }, svg);

  const tooltip = document.createElement("div");
  tooltip.className = "tooltip";
  tooltip.hidden = true;
  const value = document.createElement("b"), label = document.createElement("span");
  tooltip.append(value, label);
  container.append(tooltip);

  const nearest = (event) => {
    const position = event.clientX - svg.getBoundingClientRect().left;
    const i = Math.round(((position - MARGIN.left) / (width - MARGIN.left - MARGIN.right)) * last);
    return Math.min(iterations.length - 1, Math.max(0, i));
  };
  const hit = element("rect", { class: "hit", x: 0, y: 0, width, height }, svg);
  hit.addEventListener("pointermove", (event) => {
    const i = nearest(event);
    cross.setAttribute("x1", x(i));
    cross.setAttribute("x2", x(i));
    cross.setAttribute("visibility", "visible");
    value.textContent = formatEnergy(energies[i]);
    label.textContent = `Iteration ${i}`;
    tooltip.hidden = false;
    const left = x(i) + 10;
    tooltip.style.left = `${left + tooltip.offsetWidth > width ? x(i) - 10 - tooltip.offsetWidth : left}px`;
  });
  hit.addEventListener("pointerleave", () => {
    tooltip.hidden = true;
    cross.setAttribute("visibility", "hidden");
  });
  hit.addEventListener("click", (event) => onSelect(nearest(event)));
}
