/** Анимация окружения на прозрачном слое над кадрами Unreal.
 * Координаты частиц нормализованы. Время обновляет галерея только при видимой сцене. */
const palettes = [
  ["#b5d84a", "#ffdb74"],
  ["#ff8e37", "#ffda8e"],
  ["#f3ffff", "#bce4ff"],
  ["#ffe2a1", "#ffcb74"],
  ["#efcc74", "#fff5b8"],
];
const particles = Array.from({ length: 95 }, () =>
  Array.from({ length: 5 }, Math.random),
);
/** Отрисовывает листья, пыль, снежинки или травинки с учётом направления ветра и глубины. */
export function atmosphere(canvas) {
  const ctx = canvas.getContext("2d");
  let w, h;
  new ResizeObserver(() => {
    const scale = Math.min(1.5, devicePixelRatio);
    w = canvas.clientWidth;
    h = canvas.clientHeight;
    canvas.width = w * scale;
    canvas.height = h * scale;
    ctx.scale(scale, scale);
  }).observe(canvas);
  return (world, t) => {
    if (!w) return;
    ctx.clearRect(0, 0, w, h);
    const sand = world === 3,
      snow = world === 2;
    for (let i = 0; i < (w < 600 ? 44 : particles.length); i++) {
      const [x, y, z, phase, size] = particles[i],
        a = phase * 6.28 + t * (0.65 + z),
        speed = 0.4 + z;
      const leaf = (world === 0 || world === 4) && i % 10 === 0;
      const px =
        ((x + t * speed * (sand ? 0.16 : 0.028)) % 1) * (w + 80) -
        40 +
        Math.sin(a) * 18;
      const py =
        ((y +
          t * speed * (snow ? 0.084 : leaf ? 0.055 : sand ? 0.002 : -0.012) +
          10) %
          1) *
          (h + 40) -
        20 +
        Math.cos(a) * 14;
      const r = (leaf ? 7 : snow ? 1.8 : 1.4) * (0.35 + size);
      ctx.save();
      ctx.translate(px, py);
      ctx.globalAlpha =
        (leaf ? 0.84 : sand ? 0.33 : 0.55) * (0.68 + 0.32 * Math.sin(a * 2));
      ctx.fillStyle = palettes[world][i % 2];
      if (leaf) {
        ctx.rotate(a * 0.8);
        ctx.scale(r, r * (0.2 + 0.8 * Math.abs(Math.cos(a))));
        ctx.beginPath();
        ctx.moveTo(-1.5, 0);
        ctx.quadraticCurveTo(0, world === 4 ? 0.35 : 1.1, 1.5, 0);
        ctx.quadraticCurveTo(0, -0.8, -1.5, 0);
        ctx.fill();
        ctx.fillStyle = "#48260380";
        ctx.fillRect(-1.5, 0, 2.7, 0.09);
      } else {
        if (!sand && !snow && i % 3 === 0) {
          ctx.shadowColor = ctx.fillStyle;
          ctx.shadowBlur = 7;
        }
        ctx.beginPath();
        ctx.ellipse(
          0,
          0,
          sand ? 7 * r : r,
          sand ? 0.55 : r,
          -0.09,
          0,
          Math.PI * 2,
        );
        ctx.fill();
      }
      ctx.restore();
    }
  };
}
