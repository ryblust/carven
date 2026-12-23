import assert from 'node:assert/strict';
import { spawn, spawnSync } from 'node:child_process';
import {
    access,
    copyFile,
    mkdir,
    mkdtemp,
    readFile,
    readdir,
    realpath,
    rm,
    writeFile,
} from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('../', import.meta.url));
const defaults = {
    darwin: '/Applications/Visual Studio Code.app/Contents/MacOS/Code',
    linux: '/usr/share/code/code',
    win32: join(process.env.LOCALAPPDATA ?? '', 'Programs/Microsoft VS Code/Code.exe'),
};
const configured = process.env.VSCODE_EXECUTABLE ?? defaults[process.platform];
assert(configured, 'Set VSCODE_EXECUTABLE to the VS Code desktop executable');
const vscode = await realpath(configured);
const cli = resolve(
    dirname(vscode),
    process.platform === 'darwin' ? '../Resources/app/out/cli.js' : 'resources/app/out/cli.js',
);
await access(cli).catch(() => {
    throw new Error(
        'Set VSCODE_EXECUTABLE to the VS Code desktop executable, for example ' +
            defaults[process.platform],
    );
});
const profile = await realpath(await mkdtemp(join(tmpdir(), 'carven-vscode-')));
const extensions = join(profile, 'extensions');
const workspace = join(profile, 'workspace');
const driver = join(profile, 'test-driver');
const result = join(profile, 'result.json');
const xmakePath = join(profile, 'legacy-xmake');
const manifest = JSON.parse(await readFile(join(root, 'package.json'), 'utf8'));
const vsix = resolve(
    process.env.CARVEN_VSIX ??
        join(root, '../../build/editor-extension/packages', `${manifest.name}-${manifest.version}.vsix`),
);

await mkdir(join(profile, 'User'));
await mkdir(workspace);
await mkdir(driver);
await copyFile(join(root, 'tests/integration.cjs'), join(driver, 'integration.cjs'));
await copyFile(join(root, 'tests/references.cv.fixture'), join(workspace, 'references.cv'));
await writeFile(
    join(profile, 'User/settings.json'),
    JSON.stringify({
        'carven.serverPath': process.env.CARVEN_LSP,
        'carven.xmakePath': xmakePath,
        'carven.trace.server': 'verbose',
        'security.workspace.trust.enabled': false,
        'workbench.startupEditor': 'none',
        'window.restoreWindows': 'none',
    }),
);
await writeFile(
    join(driver, 'package.json'),
    JSON.stringify({
        name: 'carven-test-driver',
        publisher: 'carven-lang',
        version: '0.0.0',
        engines: { vscode: manifest.engines.vscode },
    }),
);
await writeFile(
    join(workspace, 'build.cv'),
    'import std::build using project;\nproject({ targets: [{ name: "sample", sources: ["main.cv", "reference_entry.cv"], options: { native: { include_dirs: ["navigation/native"], ... }, ... }, ... }], ... })?;\n',
);
const navigation = join(workspace, 'navigation');
await mkdir(navigation);
await mkdir(join(navigation, 'native'));
await writeFile(join(navigation, 'native', 'selected.hpp'), '#error the navigator only locates this header\n');
const headerDirectory = join(navigation, 'header-7ujvvzv1', '中文');
await mkdir(headerDirectory, { recursive: true });
for (const name of ['token', 'other']) {
    await writeFile(join(navigation, `${name}.cv`), `fn value() -> usize => ${name === 'token' ? 3 : 7};\n`);
}
await writeFile(join(navigation, 'quoted.hpp'), '#pragma once\n');
await writeFile(join(headerDirectory, 'absolute.hpp'), '#pragma once\n');
await writeFile(join(workspace, 'quoted.hpp'), '#error shadow_header\n');
const absoluteHeader = join(headerDirectory, 'absolute.hpp').replaceAll('\\', '/');
await writeFile(join(navigation, 'view.cv'), [
    'import .token using value;',
    'import std::utf using starts_with;',
    'import "quoted.hpp";',
    `import <${absoluteHeader}>;`,
    'import <string_view>;',
    'import "missing.hpp";',
    'import std:: // path comment',
    '    utf using ends_with;',
    'import <selected.hpp>;',
    'fn value_from_import() -> usize => value();',
    '',
].join('\n'));
const standard = join(workspace, 'crafts/carven/std');
await mkdir(standard, { recursive: true });
await writeFile(join(standard, 'core.cv'), 'export enum NumberParseError { Invalid }\n');
await writeFile(join(standard, 'utf.cv'),
    'import .core using workspace_value;\nexport fn value() -> usize => workspace_value();\n');
await writeFile(join(workspace, 'helper.cv'), 'fn provide() -> usize => 42;\n');
await writeFile(join(workspace, 'enum_members.cv'), [
    'enum Selection { Alpha(i32), Beta(String) }',
    'struct Product { a: i32, beta: i32, gamma: i32 }',
    '',
].join('\n'));
await writeFile(join(workspace, 'enum_completion.cv'), [
    'import .enum_members using { Selection as Foo2, Product as Foo1 };',
    'enum Other { Alibi }',
    'fn partial() { println("😀", Foo2::AlTAIL); }',
    'fn blank() { println(Foo2::); }',
    'fn remaining() { let beta = 2; let gammaLocal = 3; println("😀", Foo1 { a: 1,  }); }',
    'fn accept() { println("😀", Foo1 { a: 1, betTAIL, gamma: 3 }); }',
    'fn rhs() { let betaLocal = 2; println(Foo1 { a: 1, beta: betaLocal, gamma: 3 }); }',
    'fn access(rec: Foo1) { println("😀", rec.beTAIL); }',
    'fn context() { let selected: Foo2 = .; println(selected); }',
    'fn unrelated_one() -> i32 { return missing_function(); }',
    'fn unrelated_two() { let invalid: MissingType = 1; }',
    '',
].join('\r\n'));
await writeFile(join(workspace, 'operation_dependency.cv'), [
    'class Reading {',
    '    value: i32,',
    '    const fn tick(self) -> i32 => self.value;',
    '    fn touch(&self) { self.value = 2; }',
    '    fn consume(&&self) -> i32 => self.value;',
    '    private fn hidden(self) -> i32 => self.value;',
    '    fn zero() -> i32 => 0;',
    '}',
    'class Other { const fn tick(self) -> u16 => 7; }',
    'class StaticOnly { const fn zero() -> i32 => 0; }',
    '',
].join('\n'));
await writeFile(join(workspace, 'operations.cv'), [
    'import .operation_dependency using { Reading, Other, StaticOnly };',
    'fn watched(sample: Reading) -> i32 { println("😀"); return sample.tTAIL; }',
    'fn empty(sample: Reading) -> i32 => sample.;',
    'fn called(sample: Reading) -> i32 => sample.tTAIL();',
    'fn plain(sample: StaticOnly) -> i32 => sample.;',
    'fn different(sample: Other) -> u16 => sample.t;',
    'fn writable(&sample: Reading) -> i32 => sample.t;',
    '',
].join('\r\n'));
await writeFile(join(workspace, 'reference_entry.cv'),
    'import .reference_caller using caller;\nfn extra() -> usize => caller();\n');
await writeFile(join(workspace, 'reference_caller.cv'), [
    'import .helper using provide;',
    'fn caller() -> usize {',
    '    let marker = "😀"; let first = provide();',
    '    let provide = 7usize;',
    '    return first + provide;',
    '}',
    'struct Record { item: usize }',
    'struct Other { item: usize }',
    'fn sum(v: Record) -> usize => v.item + v.item;',
    'fn shadow(v: Other) -> usize => v.item;',
    '',
].join('\n'));
await writeFile(join(workspace, 'reference_unlisted.cv'),
    'import .helper using provide;\nfn unrelated() -> usize => provide();\n');
await writeFile(
    join(workspace, 'main.cv'),
    [
        'import .helper using provide;',
        'fn main() {',
        '    let values: Vector<usize> = [provide()];',
        '    let empty = values.is_empty();',
        '    println(empty);',
        '}',
        '',
    ].join('\n'),
);

await writeFile(join(workspace, 'unfinished.cv'), [
    'import std::meta using active_case;',
    'enum State { Ready, Done }',
    'struct Settings { width: u32 }',
    'fn show(e: State, s: Settings) {',
    '    println(s.width);',
    '    println(active_case(e).name);',
    '}',
    '',
].join('\n'));

await writeFile(join(workspace, 'constants.cv'), [
    'struct Configuration { options: u16 }',
    'private const options = ["😀", "test"];',
    'private const config = Configuration { options: 42 };',
    'private const chosen = config.options;',
    'fn use() { let marker = "😀"; for value in options { println(value); } }',
    '',
].join('\n'));

const profileArgs = ['--user-data-dir', profile, '--extensions-dir', extensions];
const hostEnv = {
    ...process.env,
    CARVEN_EDITOR_TEST_RESULT: result,
    CARVEN_EDITOR_TEST_VERSION: manifest.version,
    CARVEN_EDITOR_TEST_SCAN: resolve(root, '../../src/frontend/lexing/scan.cv'),
};
delete hostEnv.ELECTRON_RUN_AS_NODE;
if (process.platform === 'darwin') hostEnv.CXX = '/usr/bin/clang++';

function checkExit({ error, code, signal }) {
    if (error) throw error;
    assert.equal(code, 0, 'VS Code exited with ' + (code ?? signal));
}

function installVSIX() {
    const installed = spawnSync(
        vscode,
        [cli, '--install-extension', vsix, '--force', ...profileArgs],
        { env: { ...hostEnv, ELECTRON_RUN_AS_NODE: '1' }, stdio: 'inherit', timeout: 45000 },
    );
    checkExit({ ...installed, code: installed.status });
}

async function runHost(args) {
    const child = spawn(vscode, [...args, ...profileArgs], { env: hostEnv, stdio: 'inherit' });
    let status;
    const exited = new Promise((resolve) => {
        function finish(value) {
            status = value;
            resolve(value);
        }
        child.once('exit', (code, signal) => finish({ code, signal }));
        child.once('error', (error) => finish({ error }));
    });
    const deadline = performance.now() + 90000;
    try {
        for (;;) {
            let test;
            try {
                test = JSON.parse(await readFile(result, 'utf8'));
            } catch (error) {
                if (error.code !== 'ENOENT') throw error;
            }
            if (test) {
                // A hidden Electron window can finish its tests before the app exits.
                const natural =
                    status ?? (await Promise.race([exited, delay(3000, null, { ref: false })]));
                if (natural) checkExit(natural);
                return { test, desktopExit: natural ? 'natural' : 'reaped after receipt' };
            }
            if (status) {
                checkExit(status);
                throw new Error('VS Code exited before writing the test receipt');
            }
            if (performance.now() >= deadline)
                throw new Error('Timed out waiting for the VS Code test receipt');
            await delay(100);
        }
    } finally {
        if (!status) {
            child.kill();
            if (!(await Promise.race([exited, delay(1500, null, { ref: false })]))) {
                child.kill('SIGKILL');
                await exited;
            }
        }
    }
}

try {
    installVSIX();
    const { test, desktopExit } = await runHost([
        workspace,
        '--new-window',
        '--hidden-window',
        '--skip-welcome',
        '--skip-release-notes',
        '--disable-updates',
        '--log',
        'trace',
        '--extensionDevelopmentPath=' + driver,
        '--extensionTestsPath=' + join(driver, 'integration.cjs'),
    ]);
    assert.equal(test.status, 'passed', JSON.stringify(test));
    const logs = await readdir(join(profile, 'logs'), { recursive: true, withFileTypes: true });
    const clientLog = logs.find((entry) => entry.name === 'Carven.log');
    assert(clientLog, 'VS Code did not record the Carven client trace');
    const trace = await readFile(join(clientLog.parentPath, clientLog.name), 'utf8');
    assert(
        trace.includes('"xmakePath": ' + JSON.stringify(xmakePath)),
        'Client forwards xmakePath',
    );
    const messages = trace.split(/\n(?=\d{4}-\d\d-\d\d \d\d:)/);
    for (const method of ['textDocument/didOpen', 'textDocument/didClose']) {
        assert(
            messages.some(
                (message) =>
                    message.includes("Sending notification '" + method + "'") &&
                    message.includes('"uri": ' + JSON.stringify(test.untitled)),
            ),
            'Client forwards untitled ' + method,
        );
    }
    const receipt = JSON.stringify({ ...test, desktopExit }, null, 2) + '\n';
    if (process.env.CARVEN_EDITOR_TEST_RECEIPT) {
        const path = resolve(process.env.CARVEN_EDITOR_TEST_RECEIPT);
        await mkdir(dirname(path), { recursive: true });
        await writeFile(path, receipt);
    }
    console.log(receipt.trim());
} catch (error) {
    console.error('VS Code test profile:', profile);
    throw error;
}
await rm(profile, { recursive: true, force: true, maxRetries: 3 });
