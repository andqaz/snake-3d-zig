/**
 * Браузерная мини-игра для страницы ZIG. Поле 15×15, управление с клавиатуры
 * и жестами. Один цикл анимации на открытое окно, без сетевых запросов.
 */
import { icon } from "./icons.js";
const vectors = { Left: [-1, 0], Up: [0, -1], Right: [1, 0], Down: [0, 1] };
const keys = { KeyA: "Left", KeyW: "Up", KeyD: "Right", KeyS: "Down" };
const dialog = document.querySelector("#game");
const canvas = dialog.querySelector("canvas"),
  ctx = canvas.getContext("2d");
const button = dialog.querySelector("#pause");
const side = 15,
  unit = canvas.width / side;
const same = (a, b) => a[0] === b[0] && a[1] === b[1];
const pixel = (v) => (v + 0.5) * unit;
const rgb = ["#18362a", "#573322", "#253e52", "#79502a", "#4a4622"];
function sphere(x, y, r, light, dark) {
  const g = ctx.createRadialGradient(x - r * 0.35, y - r * 0.46, 0, x, y, r);
  g.addColorStop(0, light);
  g.addColorStop(0.96, dark);
  ctx.fillStyle = g;
  ctx.beginPath();
  ctx.arc(x, y, r, 0, 2 * Math.PI);
  ctx.fill();
}
function draw(body, food, t, world, tint) {
  ctx.fillStyle = rgb[world];
  ctx.fillRect(0, 0, 750, 750);
  for (let y = 0; y < side; y++)
    for (let x = 0; x < side; x++) {
      ctx.fillStyle = (x + y) % 2 ? "#ffffff09" : "#00000008";
      ctx.fillRect(x * unit, y * unit, unit - 1, unit - 1);
    }
  if (food) {
    const [x, y] = food.map(pixel);
    sphere(x, y + 4, 17 + Math.sin(t * 0.004), "#ffd489", "#c31229");
    ctx.fillStyle = "#b2dc51";
    ctx.beginPath();
    ctx.ellipse(x + 7, y - 15, 9, 4, -0.6, 0, 2 * Math.PI);
    ctx.fill();
  }
  const points = body.map((p) => p.map(pixel));
  const head = points[0],
    neck = points[1],
    angle = Math.atan2(head[1] - neck[1], head[0] - neck[0]);
  ctx.lineCap = ctx.lineJoin = "round";
  ctx.beginPath();
  ctx.moveTo(...head);
  for (let i = 1; i < points.length - 1; i++) {
    const a = points[i],
      b = points[i + 1];
    ctx.quadraticCurveTo(...a, (a[0] + b[0]) / 2, (a[1] + b[1]) / 2);
  }
  ctx.lineTo(...points.at(-1));
  for (const [width, color] of [
    [37, "#041c18"],
    [31, tint],
    [19, world === 3 ? "#834827" : "#267756"],
  ]) {
    ctx.lineWidth = width;
    ctx.strokeStyle = color;
    ctx.stroke();
  }
  ctx.setLineDash([5, 24]);
  ctx.strokeStyle = tint;
  ctx.lineWidth = 8;
  ctx.stroke();
  ctx.setLineDash([]);
  ctx.save();
  ctx.translate(...head);
  ctx.rotate(angle);
  ctx.scale(1.17, 1);
  sphere(0, 0, 20, tint, world === 3 ? "#996023" : "#155b38");
  if (world === 3) sphere(9, 0, 12, "#aa3731", "#290d0b");
  else
    for (const s of [-1, 1]) {
      sphere(6, s * 10, 5, "#fffcc0", "#ffc826");
      sphere(7, s * 10, 3, "#26281b", "#000");
    }
  ctx.restore();
}
/** Открывает раунд в выбранном мире. События удаляются при закрытии диалога. */
export function startGame(text, world, tint) {
  const controller = new AbortController(),
    options = { signal: controller.signal };
  let body, food, direction, queue, last, elapsed, mode, animation, drag;
  function reset() {
    body = [
      [6, 7],
      [5, 7],
      [4, 7],
      [3, 7],
    ];
    food = [10, 7];
    direction = vectors.Right;
    queue = [];
    elapsed = 0;
    mode = "ready";
  }
  function turn(k) {
    if (mode === "end") reset();
    const v = vectors[k],
      prev = queue.at(-1) || direction;
    if (!v || (prev[0] + v[0] === 0 && prev[1] + v[1] === 0)) return;
    if (mode !== "go") {
      mode = "go";
      elapsed = 0;
    }
    if (!same(prev, v) && queue.length < 2) queue.push(v);
  }
  function tick() {
    direction = queue.shift() || direction;
    const next = body[0].map((v, i) => v + direction[i]),
      eat = same(next, food);
    if (
      next.some((v) => v < 0 || v >= side) ||
      body.slice(0, -1).some((p) => same(next, p))
    ) {
      mode = "end";
      return;
    }
    body.unshift(next);
    if (!eat) {
      body.pop();
      return;
    }
    const free = Array.from({ length: 225 }, (_, i) => [
      i % side,
      Math.floor(i / side),
    ]).filter((p) => !body.some((b) => same(p, b)));
    food = free[Math.floor(Math.random() * free.length)];
    if (!food) mode = "end";
  }
  function frame(now) {
    if (mode === "go") {
      elapsed += Math.min(100, now - last);
      const interval = Math.max(140, 255 - 2 * (body.length - 4));
      if (elapsed >= interval) {
        elapsed -= interval;
        tick();
      }
    }
    last = now;
    draw(body, food, now, world, tint);
    dialog.querySelector("output").value = body.length - 4;
    const action = mode === "go" ? "pause" : mode === "end" ? "retry" : "play";
    if (button.dataset.action !== action) {
      button.dataset.action = action;
      button.replaceChildren(icon(action));
      button.setAttribute(
        "aria-label",
        text[
          action === "pause"
            ? "Pause"
            : action === "retry"
              ? "Play again"
              : "Resume"
        ],
      );
    }
    if (mode !== "go") {
      ctx.fillStyle = "#061612cf";
      ctx.fillRect(0, 485, 750, 95);
      ctx.textAlign = "center";
      ctx.fillStyle = "#fff";
      ctx.font = "bold 30px system-ui";
      ctx.fillText(
        mode === "end"
          ? text[food ? "Game over" : "Victory"]
          : mode === "ready"
            ? text.Controls + "   ·   W A S D"
            : text.Pause,
        375,
        542,
        680,
      );
    }
    animation = requestAnimationFrame(frame);
  }
  function toggle() {
    if (mode === "end") reset();
    mode = mode === "go" ? "pause" : "go";
  }
  delete button.dataset.action;
  dialog.querySelector("output").setAttribute("aria-label", text.Score);
  dialog
    .querySelectorAll("[data-key]")
    .forEach((b, i) =>
      b.setAttribute(
        "aria-label",
        text.Controls + " " + ["A", "W", "S", "D"][i],
      ),
    );
  reset();
  dialog.showModal();
  last = performance.now();
  frame(last);
  button.onclick = toggle;
  dialog.querySelector("#close").onclick = () => dialog.close();
  dialog
    .querySelectorAll("[data-key]")
    .forEach((b) => (b.onclick = () => turn(b.dataset.key)));
  window.addEventListener(
    "keydown",
    (e) => {
      const key = keys[e.code] || e.code.replace("Arrow", "");
      if (Object.hasOwn(vectors, key)) {
        e.preventDefault();
        turn(key);
      }
      if (e.code === "Space" || e.code === "KeyP") {
        e.preventDefault();
        if (!e.repeat) toggle();
      }
    },
    options,
  );
  canvas.onpointerdown = (e) => {
    drag = [e.clientX, e.clientY];
    canvas.setPointerCapture(e.pointerId);
  };
  canvas.onpointerup = (e) => {
    if (!drag) return;
    const x = e.clientX - drag[0],
      y = e.clientY - drag[1];
    drag = null;
    if (Math.max(Math.abs(x), Math.abs(y)) < 12) toggle();
    else
      turn(
        Math.abs(x) > Math.abs(y)
          ? x > 0
            ? "Right"
            : "Left"
          : y > 0
            ? "Down"
            : "Up",
      );
  };
  document.addEventListener(
    "visibilitychange",
    () => {
      if (document.hidden && mode === "go") mode = "pause";
    },
    options,
  );
  dialog.onclose = () => {
    controller.abort();
    cancelAnimationFrame(animation);
  };
}
