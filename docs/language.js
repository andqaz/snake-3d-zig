/** Нативный выбор языка сайта. Названия и доступная подпись берутся из каталога ZIG. */

/** Заполняет список и передаёт смену языка сайту. Возвращает функцию синхронизации с текущим переводом. */
export function languages(dictionary, change) {
  const select = document.querySelector("#language");
  const options = Object.entries(dictionary).map(([code, locale]) => {
    const option = new Option(locale.name, code);
    option.lang = code;
    option.dir = "auto";
    return option;
  });
  select.replaceChildren(...options);
  select.addEventListener("change", () => change(select.value));
  return (code) => {
    select.value = code;
    select.lang = code;
    select.setAttribute("aria-label", dictionary[code].Language);
  };
}
