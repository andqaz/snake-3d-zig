/** Векторные пиктограммы интерфейса ZIG. Все кнопки используют единый масштаб и цвет темы. */
const shapes = {
  play: '<path fill="currentColor" d="M6 4.7Q6 3 7.5 4l12 7q1.5 1 0 2l-12 7Q6 21 6 19.3Z"/>',
  pause:
    '<g fill="currentColor"><rect x="5" y="4" width="4" height="16" rx="1"/><rect x="15" y="4" width="4" height="16" rx="1"/></g>',
  retry: '<path d="M4 10a8 8 0 1 1 1 7M4 4v6h6"/>',
  prev: '<path d="m15 5-7 7 7 7"/>',
  next: '<path d="m9 5 7 7-7 7"/>',
  down: '<path d="m6 9 6 6 6-6"/>',
  close: '<path d="m6 6 12 12M18 6 6 18"/>',
  download: '<path d="M12 3v12m-5-5 5 5 5-5M3 15v4q0 2 2 2h14q2 0 2-2v-4"/>',
  globe:
    '<circle cx="12" cy="12" r="9.5"/><ellipse cx="12" cy="12" rx="4" ry="9.5"/><path d="M3 12h18"/>',
  check: '<path d="m4 12 5 5L20 6"/>',
  expand: '<path d="M4 9V4h5m6 0h5v5M4 15v5h5m6 0h5v-5"/>',
  external: '<path d="M6 18 18 6M7 6h11v11"/>',
  monitor:
    '<rect x="2" y="4" width="20" height="13" rx="2"/><path d="M12 17v4m-5 0h10"/>',
  windows:
    '<path fill="currentColor" stroke="none" d="M2 5l8-1.2V11H2zm10-1.5 10-1.4V11H12zM2 13h8v7.2L2 19zm10 0h10v8.9l-10-1.4z"/>',
  fruit:
    '<path d="M12 8c-10-5-11 8-4 13 2 1 3-1 4-1s2 2 4 1c7-5 6-18-4-13ZM12 8q0-4-3-6m4 4q4 0 5-4-5 0-5 4Z"/>',
};
for (const [i, key] of ["Right", "Down", "Left", "Up"].entries())
  shapes[key] =
    '<path transform="rotate(' +
    i * 90 +
    ' 12 12)" d="M4 12h16m-7-7 7 7-7 7"/>';
/** Создаёт декоративную иконку по внутреннему ключу. Подпись задаёт родительская кнопка. */
export function icon(key) {
  const svg = document.createElementNS("http://www.w3.org/2000/svg", "svg");
  svg.setAttribute("viewBox", "0 0 24 24");
  svg.setAttribute("aria-hidden", "true");
  svg.classList.add("icon");
  svg.innerHTML = shapes[key];
  return svg;
}
document
  .querySelectorAll("[data-icon]")
  .forEach((el) => el.prepend(icon(el.dataset.icon)));
