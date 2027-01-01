/**
 * Загрузка модуля Unreal по частям в Edge на iOS.
 * Pages подставляет таблицу проверенных блоков при публикации. Обходим только
 * поток модуля через Service Worker, оставляя изоляцию и данные игры движку.
 */
const zigParts = __ZIG_PARTS__;

/** Возвращает модуль для отдельной загрузки только при совпадении версии и возможностей браузера. */
function zigEdgeModule(files) {
  const ua = navigator.userAgent;
  const edge = /EdgiOS\//i.test(ua) || (/iPhone|iPad|iPod/.test(ua) && /Edg\//.test(ua));
  if (!edge || !window.DecompressionStream ||
      !crypto.subtle || query.get('wasmearly') === '0') return null;
  return files.find(f => f.sha1 === zigParts.sha1 && f.size === zigParts.size);
}

/** Загружает один блок с ограничением времени. Повторный запрос обходит неполный кеш. */
async function zigBlock(part, signal) {
  const attempts = 3;
  for (let attempt = 0; attempt < attempts; attempt++) {
    const controller = new AbortController();
    const cancel = () => controller.abort();
    signal?.addEventListener('abort', cancel, {once:true});
    const timer = setTimeout(cancel, 30000);
    try {
      if (signal?.aborted) throw new DOMException('Aborted','AbortError');
      const response = await fetch('edge/' + part.digest + '.bin', {
        mode: 'same-origin', signal: controller.signal,
        cache: attempt ? 'reload' : 'force-cache'
      });
      if (!response.ok || !response.body) throw new Error('HTTP ' + response.status);
      const stream = response.body.pipeThrough(new DecompressionStream('gzip'));
      const bytes = await new Response(stream).arrayBuffer();
      if (bytes.byteLength !== part.length) throw new Error('Incomplete game data');
      const hash = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes));
      if (Array.from(hash, n => n.toString(16).padStart(2,'0')).join('') !== part.digest)
        throw new Error('Game data mismatch');
      return new Uint8Array(bytes);
    } catch (error) {
      if (signal?.aborted || attempt === attempts - 1) throw error;
      console.warn('ZIG: retrying game download', attempt + 1, error);
    } finally {
      clearTimeout(timer);
      signal?.removeEventListener('abort', cancel);
    }
  }
}

/** Собирает блоки в единый буфер. После проверки передаёт его компилятору WebAssembly. */
async function zigCompile(signal, report) {
  const bytes = new Uint8Array(zigParts.size);
  let offset = 0;
  for (const part of zigParts.blocks) {
    const block = await zigBlock(part, signal);
    bytes.set(block, offset);
    offset += block.length;
    report(offset);
  }
  if (offset !== bytes.length) throw new Error('Incomplete game module');
  return WebAssembly.compile(bytes);
}
