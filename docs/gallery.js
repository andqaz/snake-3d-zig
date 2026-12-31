/** Галерея игровых полей. Привязывает полноэкранный просмотр к текущему миру и локали сайта. */
import { icon } from "./icons.js";
/** Создаёт карточки и связывает стрелки, касания и клавиатуру с выбором сцены. */
export function gallery(select) {
  const grid = document.querySelector("#gallery"),
    viewer = document.querySelector("#viewer");
  const [prev, next, close] = viewer.querySelectorAll("button");
  let current = 0,
    startX;
  function open(i) {
    select(i);
    viewer.showModal();
  }
  document.querySelector("#zoom").onclick = () => open(current);
  prev.onclick = () => select(current - 1);
  next.onclick = () => select(current + 1);
  close.onclick = () => viewer.close();
  viewer.onkeydown = (e) => {
    if (["ArrowRight", "ArrowLeft"].includes(e.key)) {
      e.preventDefault();
      select(
        current +
          ((e.key === "ArrowRight") !== (document.dir === "rtl") ? 1 : -1),
      );
    }
  };
  viewer.ontouchstart = (e) => (startX = e.touches[0].clientX);
  viewer.ontouchend = (e) => {
    const delta = e.changedTouches[0].clientX - startX;
    if (Math.abs(delta) > 42)
      select(
        current + (delta < 0 ? 1 : -1) * (document.dir === "rtl" ? -1 : 1),
      );
  };
  const cards = Array.from({ length: 5 }, (_, i) => {
    const b = document.createElement("button"),
      img = new Image(),
      name = document.createElement("span");
    img.loading = "lazy";
    img.src = "assets/board" + i + ".webp";
    img.alt = "";
    b.append(img, name, icon("expand"));
    b.onclick = () => open(i);
    grid.append(b);
    return b;
  });
  return (i, locale) => {
    current = i;
    const names = locale.worlds;
    cards.forEach((b, j) => {
      b.querySelector("span").textContent = names[j];
      b.setAttribute("aria-current", j === i);
    });
    viewer.querySelector("strong").textContent = names[i];
    const image = viewer.querySelector("img");
    image.src = "assets/board" + i + ".webp";
    image.alt = names[i];
    prev.setAttribute("aria-label", names[(i + 4) % 5]);
    next.setAttribute("aria-label", names[(i + 1) % 5]);
    close.setAttribute("aria-label", locale.Back);
  };
}
