/** Главная страница ZIG. Синхронизирует язык, тему, галерею и ссылку на выбранный мир Unreal. */
import { icon } from "./icons.js";
import { atmosphere } from "./atmosphere.js";
import { languages } from "./language.js?v=4";
import { gallery } from "./gallery.js";
const $ = (s) => document.querySelector(s);
const dictionary = await fetch("i18n.json?v=6").then((r) => r.json());
const reduced = matchMedia("(prefers-reduced-motion: reduce)");
const colors = ["#bcf582", "#ffb374", "#a5e9ff", "#ffd181", "#ffe179"];
const backgrounds = ["#061915", "#21120f", "#071923", "#26190c", "#1a1c0d"];
const cycle = $("#cycle"),
  hero = $(".hero"),
  air = $("#air");
const draw = atmosphere(air),
  updateGallery = gallery(choose);
const updateLanguage = languages(dictionary, (code) => {
  language(code);
  const url = new URL(location.href);
  url.searchParams.set("lang", code);
  history.replaceState(null, "", url);
  try {
    localStorage.setItem("zig-language", code);
  } catch {
    /* Ссылка сохраняет выбор, если хранилище недоступно. */
  }
});
const menu = $("#site-menu");
const toggle = $("#menu-toggle");

function setMenu(open) {
  menu.hidden = !open;
  toggle.setAttribute("aria-expanded", String(open));
  sync();
}
toggle.onclick = () => setMenu(menu.hidden);
menu.onclick = (event) => {
  if (event.target.closest("a")) setMenu(false);
};
function closeOutside(event) {
  if (!menu.hidden && !menu.contains(event.target) && !toggle.contains(event.target))
    setMenu(false);
}
document.addEventListener("pointerdown", closeOutside);
document.addEventListener("focusin", closeOutside);
document.addEventListener("keydown", (event) => {
  if (event.key === "Escape" && !menu.hidden) {
    setMenu(false);
    toggle.focus({ preventScroll: true });
  }
});
const duration = 10000;
let locale,
  world = 0,
  elapsed = 0,
  time = 0,
  last = 0,
  frame,
  running = !reduced.matches,
  visible = true;
const cards = colors.map((_, i) => {
  const button = document.createElement("button"),
    img = new Image(),
    name = document.createElement("span");
  img.src = "assets/hero" + i + ".webp";
  img.alt = "";
  button.append(img, name, icon("check"));
  button.onclick = () => choose(i);
  $("#cards").append(button);
  return button;
});
for (const a of document.querySelectorAll("[data-file]")) {
  a.href =
    "https://github.com/andqaz/snake-3d-zig/releases/latest/download/" +
    a.dataset.file;
  a.dir = "ltr";
  if (a.closest(".downloads")) a.prepend(icon("download"));
}
// Архитектуру выбирает посетитель. Не определяем процессор по строке браузера.
const systems = $("#systems");
function filterBuilds() {
  const arm = $(".arch input:checked").value === "arm64";
  for (const link of systems.querySelectorAll("[data-file]")) {
    link.hidden = arm !== /arm64|aarch64/i.test(link.dataset.file);
  }
}
$(".arch").onchange = filterBuilds;
filterBuilds();
function habitat(i) {
  const n = (i + 5) % 5;
  if (n !== world) {
    elapsed = 0;
    world = n;
    if (!reduced.matches) draw(world, time / 1000);
    const image = cards[n].querySelector("img").cloneNode();
    const scene = $("#landscape");
    image
      .decode()
      .then(() => {
        if (n !== world) return;
        const previous = scene.lastElementChild;
        scene.replaceChildren(previous, image);
        requestAnimationFrame(() =>
          requestAnimationFrame(() => image.classList.add("active")),
        );
      })
      .catch(() => {
        if (n === world)
          scene.lastElementChild.src = "assets/board" + n + ".webp";
      });
  }
  const query = new URLSearchParams({
    lang: document.documentElement.lang,
    world: String(n),
  });
  $("#start").href = "./play/?" + query;
  $("#menu-play").href = $("#start").href;
  // В атласе Unreal миры идут подряд, за исключением степи в четвёртом ряду.
  const tile = [1, 2, 3, 4, 25][n];
  menu.style.setProperty("--world-x", tile % 8);
  menu.style.setProperty("--world-y", Math.floor(tile / 8));
  const style = document.documentElement.style;
  style.setProperty("--accent", colors[n]);
  style.setProperty("--bg", backgrounds[n]);
  $("#board").src = "assets/board" + n + ".webp";
  $("#board").alt = locale.worlds[n];
  $("#prev").setAttribute("aria-label", locale.worlds[(n + 4) % 5]);
  $("#next").setAttribute("aria-label", locale.worlds[(n + 1) % 5]);
  $("#current").textContent = locale.worlds[n];
  cards.forEach((b, j) => {
    b.setAttribute("aria-pressed", j === n);
    b.querySelector("span").textContent = locale.worlds[j];
  });
  const strip = $("#cards"),
    box = cards[n].getBoundingClientRect();
  if (strip.scrollWidth > strip.clientWidth)
    strip.scrollBy({
      left: box.left + box.width / 2 - innerWidth / 2,
      behavior: reduced.matches ? "instant" : "smooth",
    });
  updateGallery(n, locale);
  progress();
}
function choose(i) {
  habitat(i);
  elapsed = 0;
  progress();
}
function progress() {
  $(".ring circle").style.strokeDashoffset = 1 - elapsed / duration;
}
const select = $("#language");
const supportsOpen = CSS.supports("selector(select:open)");
function languagePickerOpen() {
  return supportsOpen && select.matches(":open");
}
function tick(now) {
  frame = requestAnimationFrame(tick);
  if (now - last < 32) return;
  const delta = Math.min(80, now - last);
  last = now;
  // Нативное меню не перекрывает обработчики страницы. Не меняем выбранный мир при чтении списка.
  if (languagePickerOpen()) return;
  elapsed += delta;
  time += delta;
  if (elapsed >= duration) habitat(world + 1);
  if (!reduced.matches) draw(world, time / 1000);
  progress();
}
function sync() {
  cancelAnimationFrame(frame);
  const active =
    visible &&
    running &&
    menu.hidden &&
    !document.hidden &&
    !$("dialog[open]");
  hero.classList.toggle("moving", active && !reduced.matches);
  if (active) {
    last = performance.now();
    frame = requestAnimationFrame(tick);
  }
}
function rotate(on) {
  running = on;
  cycle.querySelector(".icon")?.remove();
  cycle.append(icon(on ? "pause" : "play"));
  cycle.setAttribute(
    "aria-label",
    on ? locale.pauseRotation : locale.resumeRotation,
  );
  sync();
}
function language(code) {
  locale = dictionary[code];
  document.documentElement.lang = code;
  document.dir = ["ar", "ur"].includes(code) ? "rtl" : "ltr";
  $('meta[name="description"]').content = locale.short;
  document
    .querySelectorAll("[data-t]")
    .forEach((el) => (el.textContent = locale[el.dataset.t]));
  toggle.setAttribute("aria-label", locale.menu);
  toggle.title = locale.menu;
  menu.dir = document.dir;
  updateLanguage(code);
  habitat(world);
  rotate(running);
}
let stored;
try {
  stored = localStorage.getItem("zig-language");
} catch {
  stored = null;
}
language(
  [
    new URL(location.href).searchParams.get("lang"),
    stored,
    ...navigator.languages.map((x) => x.split("-")[0]),
    "en",
  ].find((k) => Object.hasOwn(dictionary, k)),
);
$("#prev").onclick = () => choose(world - 1);
$("#next").onclick = () => choose(world + 1);
cycle.onclick = () => rotate(!running);
hero.onpointermove = (e) => {
  if (running && !reduced.matches && e.pointerType === "mouse") {
    hero.style.setProperty("--x", (e.clientX / innerWidth - 0.5) * 16 + "px");
    hero.style.setProperty("--y", (e.clientY / innerHeight - 0.5) * 12 + "px");
  }
};
new IntersectionObserver(([entry]) => {
  visible = entry.isIntersecting;
  sync();
}).observe(hero);
const observer = new MutationObserver(sync);
observer.observe($("#viewer"), { attributeFilter: ["open"] });
document.addEventListener("visibilitychange", sync);
reduced.onchange = () => rotate(!reduced.matches);
const reveal = new IntersectionObserver((entries) =>
  entries.forEach((e) => {
    if (e.isIntersecting) {
      e.target.classList.add("shown");
      reveal.unobserve(e.target);
    }
  }),
);
document.querySelectorAll(".block").forEach((el) => reveal.observe(el));
