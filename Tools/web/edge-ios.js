/**
 * Мобильный запуск Unreal на iOS. Загрузчик Pages встраивает таблицу модуля
 * и общий с Service Worker код проверки небольших частей игры.
 */
const zigParts = __ZIG_PARTS__;

/** Выбирает мобильный путь при наличии API проверки и распаковки. */
function zigIOS() {
  return /iPhone|iPad|iPod|EdgiOS/i.test(navigator.userAgent) &&
    !!window.DecompressionStream && !!crypto.subtle && query.get('wasmearly') !== '0';
}

/** Сопоставляет код с манифестом текущей публикации. */
function zigEdgeModule(files) {
  if (!zigIOS()) return null;
  return files.find(f => f.sha1 === zigParts.sha1 && f.size === zigParts.size);
}

/** Дожидается смены старого обработчика запросов перед отправкой команд движка. */
async function zigWaitForWorker(registration) {
  const expected = new URL(swUrl(), location.href).href;
  const deadline = performance.now() + 15000;
  while (navigator.serviceWorker.controller?.scriptURL !== expected) {
    if (performance.now() >= deadline) throw new Error('Game worker activation timed out');
    if (registration.active?.scriptURL === expected)
      registration.active.postMessage({type: 'claim'});
    await new Promise(resolve => setTimeout(resolve, 100));
  }
}

/** Передаёт проверенные части компилятору без дополнительного буфера размером со всю игру. */
async function zigCompile(signal, report) {
  if (zigRecovery || !WebAssembly.compileStreaming) {
    const bytes = new Uint8Array(zigParts.size);
    let written = 0;
    for (const part of zigParts.blocks) {
      const block = await zigBlock(part, signal);
      bytes.set(block, written);
      written += block.length;
      report(written);
    }
    return WebAssembly.compile(bytes);
  }
  let index = 0;
  let offset = 0;
  const stream = new ReadableStream({
    async pull(controller) {
      const block = await zigBlock(zigParts.blocks[index++], signal);
      controller.enqueue(block);
      offset += block.length;
      report(offset);
      if (index === zigParts.blocks.length) {
        if (offset !== zigParts.size) throw new Error('Incomplete game module');
        controller.close();
      }
    }
  });
  return WebAssembly.compileStreaming(new Response(stream, {
    headers: {'Content-Type': 'application/wasm'}
  }));
}

/** Повторяет только зависший запуск, один раз. Фоновые вкладки и начатая партия исключены. */
function zigWatchStartup() {
  const idleMs = 60000;
  let lastProgress = performance.now();
  const timer = setInterval(() => {
    if (ready || failed || loadsStopped || cover.hidden) {
      clearInterval(timer);
      if (zigRecovery) {
        const url = new URL(location.href);
        url.searchParams.delete('zigRetry');
        history.replaceState(history.state, '', url);
      }
      return;
    }
    if (document.hidden) lastProgress = performance.now();
    if (!zigRecovery && performance.now() - lastProgress > idleMs) {
      clearInterval(timer);
      const url = new URL(location.href);
      url.searchParams.set('zigRetry', '1');
      location.replace(url);
    }
  }, 2000);
  const touch = () => { lastProgress = performance.now(); };
  document.addEventListener('visibilitychange', touch);
  return touch;
}

const zigRecovery = zigIOS() && new URL(location.href).searchParams.get('zigRetry') === '1';
const zigProgress = zigIOS() ? zigWatchStartup() : null;
