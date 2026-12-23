import { createHash } from 'node:crypto';
import { readFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import { maxWasmBytes, maxCraftsBytes, parseCrafts } from '../src/playground/wasi.ts';

const directory = resolve('public/playground-assets');
const snapshot = (await readFile(resolve(directory, 'compiler-revision.txt'), 'utf8')).trim();
if (process.env.CARVEN_SNAPSHOT && process.env.CARVEN_SNAPSHOT !== snapshot)
  throw new Error('Playground compiler snapshot mismatch.');

const [wasm, crafts, license, notices] = await Promise.all([
  readFile(resolve(directory, 'carven.wasm')),
  readFile(resolve(directory, 'crafts.json')),
  readFile(resolve(directory, 'LICENSE.txt'), 'utf8'),
  readFile(resolve(directory, 'THIRD-PARTY-NOTICES.txt'), 'utf8'),
]);
if (!license.trim() || !notices.trim()) throw new Error('Missing Playground license notices.');
if (wasm.length > maxWasmBytes || crafts.length > maxCraftsBytes)
  throw new Error('Playground assets exceed the browser download budget.');

// The reactor and virtual Craft tree form one snapshot. Hash the original bytes.
const digest = (value: string | Uint8Array) => createHash('sha256').update(value).digest('hex');
if (digest(digest(wasm) + digest(crafts)) !== snapshot)
  throw new Error('Playground compiler and Craft package do not match the requested snapshot.');

const module = await WebAssembly.compile(wasm);
const exported = new Map(WebAssembly.Module.exports(module).map(({ name, kind }) => [name, kind]));
if (
  exported.get('memory') !== 'memory' ||
  ['_initialize', 'carven_execute', 'carven_close'].some(
    (name) => exported.get(name) !== 'function',
  ) ||
  WebAssembly.Module.imports(module).some((entry) => entry.module !== 'wasi_snapshot_preview1')
)
  throw new Error('Unexpected Playground reactor interface.');

const files = parseCrafts(JSON.parse(crafts.toString('utf8')));
console.log(
  `Playground compiler ${snapshot} and ${Object.keys(files).length} Craft sources verified.`,
);
