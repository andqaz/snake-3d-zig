/**
 * Загрузка проверенных частей игры из HTTP-кеша или сети.
 * При публикации Pages встраивает этот код в загрузчик и мобильный Service Worker.
 */

let zigStorage;

/** Читает только короткие записи игры. Медленное хранилище отключается до следующего запуска. */
async function zigCachedBytes(url) {
  if (zigStorage === null || !self.caches) return;
  let timer;
  try {
    zigStorage ??= caches.open('zig-ios-blocks-' + new URL('.', self.location.href).pathname);
    const read = zigStorage.then(cache => cache.match(url)).then(hit => hit?.arrayBuffer());
    return await Promise.race([read, new Promise((_, reject) => {
      timer = setTimeout(() => reject(new Error('Cache timeout')), 1500);
    })]);
  } catch (error) {
    zigStorage = null;
    console.warn('ZIG: using network instead of storage', error);
  } finally {
    clearTimeout(timer);
  }
}

/** Проверяет распакованные байты блока по таблице сборки. Ошибки передаются вызывающему коду. */
async function zigReadBlock(part, signal, retry) {
  const url = new URL('edge/' + part.digest + '.bin', self.location.href).href;
  const cached = !retry && await zigCachedBytes(url);
  let packed = cached;
  if (!packed) {
    const response = await fetch(url, {
      mode: 'same-origin', signal, cache: retry ? 'reload' : 'force-cache'
    });
    if (!response.ok) throw new Error('HTTP ' + response.status);
    packed = await response.arrayBuffer();
  }
  if (packed.byteLength !== part.packed) throw new Error('Incomplete compressed data');
  const stream = new Response(packed).body.pipeThrough(new DecompressionStream('gzip'));
  const bytes = await new Response(stream).arrayBuffer();
  if (bytes.byteLength !== part.length) throw new Error('Incomplete game data');
  const hash = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes));
  if (Array.from(hash, n => n.toString(16).padStart(2, '0')).join('') !== part.digest)
    throw new Error('Game data mismatch');
  // Не задерживаем запуск при нехватке места или медленной записи.
  if (!cached && zigStorage && !signal.aborted) {
    zigStorage.then(cache => cache.put(url, new Response(packed))).catch(error => {
      zigStorage = null;
      console.warn('ZIG: block storage unavailable', error);
    });
  }
  return new Uint8Array(bytes);
}

/** Возвращает проверенный блок. Повторяет сбои без кеша, учитывая отмену со стороны движка. */
async function zigBlock(part, signal) {
  const attempts = 3;
  const timeoutMs = 20000;
  for (let attempt = 0; attempt < attempts; attempt++) {
    const controller = new AbortController();
    const cancel = () => controller.abort();
    let timer;
    try {
      if (signal?.aborted) throw new DOMException('Aborted', 'AbortError');
      signal?.addEventListener('abort', cancel, {once: true});
      // AbortController сам по себе не прерывает зависшую распаковку уже полученного ответа.
      const deadline = new Promise((_, reject) => {
        controller.signal.addEventListener('abort', () => reject(
          new DOMException('Block download cancelled or timed out', 'AbortError')
        ), {once: true});
        timer = setTimeout(cancel, timeoutMs);
      });
      return await Promise.race([
        zigReadBlock(part, controller.signal, attempt > 0), deadline
      ]);
    } catch (error) {
      if (signal?.aborted || attempt === attempts - 1) throw error;
      console.warn('ZIG: retrying game download', attempt + 1, error);
    } finally {
      clearTimeout(timer);
      signal?.removeEventListener('abort', cancel);
    }
  }
}
