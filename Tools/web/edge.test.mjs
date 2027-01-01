/**
 * Проверяет восстановление мобильной загрузки и чтение диапазонов IoStore.
 * Использует API Node.js и имитирует недоступность хранилища без запуска Unreal.
 */
import assert from 'node:assert/strict';
import {webcrypto} from 'node:crypto';
import {readFileSync} from 'node:fs';
import {test} from 'node:test';
import {runInNewContext} from 'node:vm';
import {gzipSync} from 'node:zlib';

const source = name => readFileSync(new URL(name, import.meta.url), 'utf8');
const block = source('edge-block.js');
const worker = source('edge-worker.js').replace('__ZIG_ASSETS__', '[]');
const scope = 'https://example.org/play/';

function environment(storage, fetch) {
  const self = {
    registration: {scope}, location: new URL(scope), caches: storage,
    addEventListener() {}
  };
  return runInNewContext(block + '\n' + worker + '\n({serveAsset, zigBlock})', {
    self, caches: storage, fetch, crypto: webcrypto, console, Response, URL,
    AbortController, DOMException, DecompressionStream, ReadableStream,
    setTimeout: (fn, ms) => setTimeout(fn, ms === 1500 ? 10 : ms), clearTimeout
  });
}

async function describePart(bytes) {
  return {
    length: bytes.length, packed: gzipSync(bytes).length,
    digest: Buffer.from(await webcrypto.subtle.digest('SHA-256', bytes)).toString('hex')
  };
}

test('A corrupt cached block is replaced after verification', async () => {
  const bytes = Buffer.from('fruit');
  const part = await describePart(bytes);
  let replacement;
  const cache = {
    match: async () => new Response(gzipSync('wrong')),
    put: (_, response) => { replacement = response; }
  };
  const {zigBlock} = environment({open: async () => cache}, (_, options) => {
    assert.equal(options.cache, 'reload');
    return new Response(gzipSync(bytes));
  });
  assert.deepEqual(Buffer.from(await zigBlock(part)), bytes);
  assert.deepEqual(Buffer.from(await replacement.arrayBuffer()), gzipSync(bytes));
});

test('A stalled cache cannot block a range spanning two parts', async () => {
  const parts = [Buffer.from('1234'), Buffer.from('56')];
  const blocks = await Promise.all(parts.map(describePart));
  const file = {url: 'test.ucas', size: 6, blocks};
  const {serveAsset} = environment({open: () => new Promise(() => {})}, url => {
    const index = blocks.findIndex(part => url.includes(part.digest));
    return new Response(gzipSync(parts[index]));
  });
  const range = value => serveAsset(new Request(scope, {headers: {Range: value}}), file);
  const response = range('bytes=2-4');
  assert.equal(response.status, 206);
  assert.equal(response.headers.get('Content-Range'), 'bytes 2-4/6');
  assert.equal(await response.text(), '345');
  assert.equal(await range('bytes=-2').text(), '56');
  assert.equal(range('bytes=6-').status, 416);
});
