// Image to segment and the seeds painted over it.
const COLORS = { foreground: "#00d26a", background: "#ff5a5a", region: "#ffc02e" };
export const MAX_SIDE = 640;

function newCanvas(width, height) {
  const canvas = document.createElement("canvas");
  canvas.width = width;
  canvas.height = height;
  return canvas;
}

export class SeedEditor {
  constructor(image) {
    const scale = Math.min(1, MAX_SIDE / Math.max(image.width, image.height));
    this.scaled = scale < 1;
    this.width = Math.max(1, Math.round(image.width * scale));
    this.height = Math.max(1, Math.round(image.height * scale));
    this.image = newCanvas(this.width, this.height);
    const context = this.image.getContext("2d");
    context.fillStyle = "white"; // behind transparent images
    context.fillRect(0, 0, this.width, this.height);
    context.drawImage(image, 0, 0, this.width, this.height);
    this.clear();
  }

  clear() {
    this.foreground = newCanvas(this.width, this.height);
    this.background = newCanvas(this.width, this.height);
    this.region = null;
  }

  load(foreground, background, region) {
    this.clear();
    this.#loadMask(this.foreground, foreground, COLORS.foreground);
    this.#loadMask(this.background, background, COLORS.background);
    this.region = region;
  }

  // Black and white mask to a colored layer
  #loadMask(layer, mask, color) {
    const context = layer.getContext("2d");
    context.drawImage(mask, 0, 0);
    const data = context.getImageData(0, 0, this.width, this.height);
    for (let i = 0; i < data.data.length; i += 4) data.data[i + 3] = data.data[i];
    context.putImageData(data, 0, 0);
    context.globalCompositeOperation = "source-in";
    context.fillStyle = color;
    context.fillRect(0, 0, this.width, this.height);
  }

  paint(tool, from, to, size) {
    for (const name of ["foreground", "background"]) {
      const context = this[name].getContext("2d");
      context.globalCompositeOperation = name === tool ? "source-over" : "destination-out";
      context.strokeStyle = COLORS[name];
      context.lineWidth = size;
      context.lineCap = "round";
      context.beginPath();
      context.moveTo(...from);
      context.lineTo(to[0] + 0.01, to[1]);
      context.stroke();
    }
  }

  setRegion([x0, y0], [x1, y1]) {
    const clamp = (v, max) => Math.min(max, Math.max(0, Math.round(v)));
    const [ax, bx] = [clamp(x0, this.width), clamp(x1, this.width)].sort((a, b) => a - b);
    const [ay, by] = [clamp(y0, this.height), clamp(y1, this.height)].sort((a, b) => a - b);
    this.region = bx - ax > 2 && by - ay > 2 ? [ax, ay, bx - ax, by - ay] : null;
  }

  hasForeground() {
    const { data } = this.foreground.getContext("2d").getImageData(0, 0, this.width, this.height);
    for (let i = 3; i < data.length; i += 4) if (data[i] > 127) return true;
    return false;
  }

  draw(context) {
    context.drawImage(this.image, 0, 0);
    context.globalAlpha = 0.75;
    context.drawImage(this.background, 0, 0);
    context.drawImage(this.foreground, 0, 0);
    context.globalAlpha = 1;
    if (this.region) {
      const [x, y, w, h] = this.region;
      context.strokeStyle = COLORS.region;
      context.lineWidth = 2;
      context.strokeRect(x + 1, y + 1, w - 2, h - 2);
    }
  }

  // The colors are bright, hence every painted pixel is part of the mask.
  async addTo(form) {
    const blob = (canvas) => new Promise((resolve) => canvas.toBlob(resolve, "image/png"));
    form.append("image", await blob(this.image), "image.png");
    form.append("foreground", await blob(this.foreground), "foreground.png");
    form.append("background", await blob(this.background), "background.png");
    if (this.region) form.append("region", this.region.join(","));
  }
}
