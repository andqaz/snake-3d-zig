/** Локализация сайта, переключение локаций и запуск браузерной партии. */
import { startGame } from "./play.js";
const $ = (s) => document.querySelector(s);
const dictionary = await fetch("i18n.json").then((r) => r.json());
const select = $("select");
const url = new URL(location.href);
const reduced = matchMedia("(prefers-reduced-motion:reduce)");
let locale,
  world = 0,
  timer,
  running = !reduced.matches;
const colors = ["#c2f66e", "#ffb173", "#89e0ff", "#ffcf69", "#ffda79"];
for (const [key, d] of Object.entries(dictionary))
  select.add(new Option(d.name, key));
for (const a of document.querySelectorAll("[data-file]")) {
  a.href =
    "https://github.com/andqaz/snake-3d-zig/releases/latest/download/" +
    a.dataset.file;
  a.dir = "ltr";
}
function habitat(i) {
  world = (i + 5) % 5;
  const picture = $("#vista");
  picture.src = "assets/hero" + world + ".webp";
  picture.classList.remove("live");
  if (running) {
    void picture.offsetWidth;
    picture.classList.add("live");
  }
  $("#board").src = "assets/board" + world + ".webp";
  $("#prev").setAttribute("aria-label", locale.worlds[(world + 4) % 5]);
  $("#next").setAttribute("aria-label", locale.worlds[(world + 1) % 5]);
  $("#board").alt = locale.worlds[world];
  document.documentElement.style.setProperty("--accent", colors[world]);
  $("#counter").textContent = "0" + (world + 1) + " / 05";
  $("#current").textContent = locale.worlds[world];
  [...$("#cards").children].forEach((b, j) =>
    b.setAttribute("aria-pressed", j === world),
  );
}
function rotate(on) {
  running = on;
  clearInterval(timer);
  if (on)
    timer = setInterval(() => {
      if (!document.hidden && !$("dialog").open && scrollY < innerHeight * 0.6)
        habitat(world + 1);
    }, 9000);
  else $("#vista").classList.remove("live");
  $("#cycle").textContent = on ? "Ⅱ" : "▶";
  $("#cycle").setAttribute(
    "aria-label",
    on ? locale.pauseRotation : locale.resumeRotation,
  );
}
function language(code) {
  select.value = code;
  locale = dictionary[code];
  document.documentElement.lang = code;
  document.documentElement.dir = ["ar", "ur"].includes(code) ? "rtl" : "ltr";
  document.querySelector('meta[name="description"]').content = locale.short;
  $("#close").setAttribute("aria-label", locale.Back);
  $("#pause").setAttribute("aria-label", locale.Pause);
  select.setAttribute("aria-label", locale.Language);
  document
    .querySelectorAll("[data-t]")
    .forEach((e) => (e.textContent = locale[e.dataset.t]));
  $("#cards").replaceChildren(
    ...locale.worlds.map((name, i) => {
      const button = document.createElement("button"),
        img = new Image(),
        title = document.createElement("span");
      img.src = "assets/hero" + i + ".webp";
      img.alt = "";
      title.textContent = name;
      button.append(img, title);
      button.onclick = () => {
        rotate(false);
        habitat(i);
        $("#top").scrollIntoView();
      };
      return button;
    }),
  );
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
    url.searchParams.get("lang"),
    stored,
    ...navigator.languages.map((x) => x.split("-")[0]),
    "en",
  ].find((k) => Object.hasOwn(dictionary, k)),
);
select.onchange = () => {
  language(select.value);
  url.searchParams.set("lang", select.value);
  url.hash = location.hash;
  history.replaceState(null, "", url);
  try {
    localStorage.setItem("zig-language", select.value);
  } catch {
    /* Выбор остаётся в ссылке. */
  }
};
$("#prev").onclick = () => {
  rotate(false);
  habitat(world - 1);
};
$("#next").onclick = () => {
  rotate(false);
  habitat(world + 1);
};
$("#cycle").onclick = () => rotate(!running);
$("#start").onclick = () => startGame(locale, world, colors[world]);
