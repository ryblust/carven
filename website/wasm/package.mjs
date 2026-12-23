import { createHash } from 'node:crypto';
import { copyFile, mkdir, readFile, readdir, writeFile } from 'node:fs/promises';
import { join, sep } from 'node:path';

const [reactor, sdk, wasi, output] = process.argv.slice(2);
const notices = new URL('../src/playground/third-party-notices.txt', import.meta.url);
const versions = await readFile(join(wasi, 'VERSION'), 'utf8');
const text = await readFile(notices, 'utf8');
if (versions.split(/\r?\n/)[0] !== '34.0') throw Error('Expected WASI SDK 34.0');
for (const dependency of ['llvm', 'wasi-libc']) {
  const revision = versions.match(new RegExp('^' + dependency + ': (\\w+)', 'm'))?.[1];
  if (!revision || !text.includes(revision)) throw Error('Check the notices for ' + dependency);
}

const files = {};
for (const path of (await readdir(sdk, { recursive: true })).sort()) {
  if (!path.endsWith('.cv')) continue;
  files['crafts/carven/' + path.split(sep).join('/')] = await readFile(join(sdk, path), 'utf8');
}

const wasm = await readFile(reactor);
const crafts = JSON.stringify({ files });
const digest = (value) => createHash('sha256').update(value).digest('hex');
const snapshot = digest(digest(wasm) + digest(crafts));

await mkdir(output, { recursive: true });
await writeFile(join(output, 'carven.wasm'), wasm);
await writeFile(join(output, 'crafts.json'), crafts);
await copyFile(new URL('../../LICENSE', import.meta.url), join(output, 'LICENSE.txt'));
await copyFile(notices, join(output, 'THIRD-PARTY-NOTICES.txt'));
await writeFile(join(output, 'compiler-revision.txt'), snapshot + '\n');
console.log('CARVEN_SNAPSHOT=' + snapshot);
