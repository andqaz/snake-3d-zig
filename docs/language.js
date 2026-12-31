/** Выпадающий список языков. Синхронизирует выбор с каталогом сайта и поддерживает управление клавиатурой. */
import { icon } from "./icons.js";
/** Связывает кнопку и панель с переводами. Возвращает функцию обновления текущего языка. */
export function languages(dictionary, change) {
  const trigger = document.querySelector("#language"),
    list = document.querySelector("#languages");
  const options = Object.entries(dictionary).map(([code, locale]) => {
    const item = document.createElement("button");
    item.type = "button";
    item.lang = code;
    item.role = "option";
    item.tabIndex = -1;
    const tag = document.createElement("small");
    tag.textContent = code.toUpperCase();
    const name = document.createElement("span");
    name.dir = "auto";
    name.textContent = locale.name;
    item.append(tag, name, icon("check"));
    list.append(item);
    item.onclick = () => {
      close();
      change(code);
    };
    return item;
  });
  function close() {
    list.hidden = true;
    trigger.setAttribute("aria-expanded", "false");
    trigger.focus({ preventScroll: true });
  }
  function open() {
    list.hidden = false;
    trigger.setAttribute("aria-expanded", "true");
    list.querySelector("[aria-selected=true]").focus({ preventScroll: true });
    list.scrollTop =
      document.activeElement.offsetTop -
      list.clientHeight / 2 +
      document.activeElement.offsetHeight / 2;
  }
  trigger.onclick = () => (list.hidden ? open() : close());
  trigger.onkeydown = (e) => {
    if (["ArrowDown", "ArrowUp"].includes(e.key)) {
      e.preventDefault();
      open();
    }
  };
  list.onkeydown = (e) => {
    const i = options.indexOf(document.activeElement);
    const index = {
      ArrowDown: (i + 1) % options.length,
      ArrowUp: (i + options.length - 1) % options.length,
      Home: 0,
      End: options.length - 1,
    }[e.key];
    if (e.key === "Escape") {
      e.preventDefault();
      close();
    }
    if (e.key === "Tab") close();
    if (index !== undefined) {
      e.preventDefault();
      options[index].focus();
    }
  };
  document.addEventListener("pointerdown", (e) => {
    if (!list.hidden && !e.target.closest(".language")) close();
  });
  return (code) => {
    const label = dictionary[code];
    trigger.querySelector("span").textContent = label.name;
    trigger.setAttribute("aria-label", label.Language + " · " + label.name);
    list.setAttribute("aria-label", label.Language);
    options.forEach((item) =>
      item.setAttribute("aria-selected", item.lang === code),
    );
  };
}
