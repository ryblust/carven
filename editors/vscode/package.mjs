import { createVSIX } from '@vscode/vsce';
import { cp, mkdir, mkdtemp, readFile, rename, rm, writeFile } from 'node:fs/promises';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = dirname(fileURLToPath(import.meta.url));
await import('./build.mjs');

const manifest = JSON.parse(await readFile(join(root, 'package.json'), 'utf8'));
const output = join(root, '../../build/editor-extension/packages');
await mkdir(output, { recursive: true });
const stage = await mkdtemp(join(output, 'vsix-'));
const extension = join(stage, 'extension');
const name = `${manifest.name}-${manifest.version}.vsix`;

try {
    for (const entry of manifest.files) {
        await mkdir(dirname(join(extension, entry)), { recursive: true });
        await cp(join(root, entry), join(extension, entry), { recursive: true });
    }

    // The JS bundle owns the client dependencies. The server is a separate installation.
    delete manifest.scripts;
    delete manifest.dependencies;
    delete manifest.devDependencies;
    delete manifest.packageManager;
    await writeFile(join(extension, 'package.json'), JSON.stringify(manifest, null, 2) + '\n');

    process.env.SOURCE_DATE_EPOCH ??= '946684800';
    process.env.TZ = 'UTC';
    await createVSIX({
        cwd: extension,
        allowMissingRepository: true,
        dependencies: false,
        packagePath: join(stage, name),
    });
    const path = join(output, name);
    await rename(join(stage, name), path);
    console.log(path);
} finally {
    await rm(stage, { recursive: true, force: true });
}
