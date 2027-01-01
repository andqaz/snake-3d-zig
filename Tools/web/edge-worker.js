/**
 * Обслуживает файлы Unreal на iOS и обеспечивает изоляцию страницы для потоков Wasm.
 * Pages встраивает манифест и zigBlock. Постоянное хранение частей ведёт HTTP-кеш
 * браузера, а в памяти остаются только последние прочитанные части контейнеров.
 */
const assets = new Map(__ZIG_ASSETS__.map(file => [
  new URL(file.url, self.registration.scope).href, file
]));
const recent = new Map();
const pending = new Map();
const maxRecentBlocks = 5;

self.addEventListener('install', event => event.waitUntil(self.skipWaiting()));
self.addEventListener('activate', event => event.waitUntil(self.clients.claim()));

function readPart(part) {
  const key = part.digest;
  if (recent.has(key)) {
    const bytes = recent.get(key);
    recent.delete(key);
    recent.set(key, bytes);
    return bytes;
  }
  if (!pending.has(key)) {
    pending.set(key, zigBlock(part).then(bytes => {
      recent.set(key, bytes);
      if (recent.size > maxRecentBlocks) recent.delete(recent.keys().next().value);
      return bytes;
    }).finally(() => pending.delete(key)));
  }
  return pending.get(key);
}

async function prefetch(client, tier) {
  for (const [url, file] of assets) {
    if (file.tier !== tier) continue;
    let loaded = 0;
    for (const part of file.blocks) {
      loaded += (await readPart(part)).length;
      client.postMessage({type: 'progress', url, loaded});
    }
  }
}

self.addEventListener('message', event => {
  const {type, tier} = event.data || {};
  if (type === 'claim') event.waitUntil(self.clients.claim());
  if (type === 'prefetch' || type === 'prefetch-tier')
    event.waitUntil(prefetch(event.source, tier).catch(error => console.warn('ZIG prefetch', error)));
});

// IoStore запрашивает диапазоны, в том числе пересекающие границу двух блоков.
function serveAsset(request, file) {
  const range = request.headers.get('range');
  const match = range && /^bytes=(\d*)-(\d*)$/i.exec(range);
  const start = match ? (match[1] ? Number(match[1]) : Math.max(0, file.size - Number(match[2]))) : 0;
  const end = match?.[1] && match[2] ? Math.min(file.size, Number(match[2]) + 1) : file.size;
  if (start >= end) return new Response(null, {
    status: 416, headers: {'Content-Range': 'bytes */' + file.size}
  });
  const headers = {
    'Content-Type': file.url.endsWith('.js') ? 'application/javascript' : 'application/octet-stream',
    'Content-Length': String(end - start),
    'Accept-Ranges': 'bytes',
    'Cross-Origin-Embedder-Policy': 'require-corp',
    'Cross-Origin-Resource-Policy': 'same-origin'
  };
  if (match) headers['Content-Range'] = 'bytes ' + start + '-' + (end - 1) + '/' + file.size;
  let offset = start;
  const blockSize = file.blocks[0].length;
  const body = request.method === 'HEAD' ? null : new ReadableStream({
    async pull(controller) {
      const bytes = await readPart(file.blocks[Math.floor(offset / blockSize)]);
      const from = offset % blockSize;
      const chunk = bytes.slice(from, from + end - offset);
      controller.enqueue(chunk);
      offset += chunk.length;
      if (offset === end) controller.close();
    }
  });
  return new Response(body, {status: match ? 206 : 200, headers});
}

async function isolatedPage(request) {
  const response = await fetch(request);
  const headers = new Headers(response.headers);
  headers.set('Cross-Origin-Opener-Policy', 'same-origin');
  headers.set('Cross-Origin-Embedder-Policy', 'require-corp');
  headers.set('Cross-Origin-Resource-Policy', 'same-origin');
  return new Response(response.body, {status: response.status, headers});
}

self.addEventListener('fetch', event => {
  const request = event.request;
  if (!['GET', 'HEAD'].includes(request.method)) return;
  const url = new URL(request.url);
  if (url.origin !== self.location.origin) return;
  url.search = '';
  url.pathname = url.pathname.replace(/\/{2,}/g, '/');
  const file = assets.get(url.href);
  if (file) event.respondWith(serveAsset(request, file));
  else if (request.mode === 'navigate' || ['worker', 'sharedworker'].includes(request.destination))
    event.respondWith(isolatedPage(request));
});
