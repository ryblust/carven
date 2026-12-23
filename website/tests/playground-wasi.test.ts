import { readFile } from 'node:fs/promises';
import { beforeAll, describe, expect, it, vi } from 'vitest';
import { playgroundExamples, playgroundProjects } from '../src/playground/examples';
import heroSource from '../src/content/hero.cv?raw';
import type { WorkspacePreset } from '../src/playground/workspace-examples';
import { programArguments } from '../src/playground/workspace';
import {
  executeWasi,
  parseCrafts,
  loadCompilerAssets,
  type CompilerAssets,
} from '../src/playground/wasi';

const root = new URL('../public/playground-assets/', import.meta.url);
const presetOutput = {
  'toml-summary': 'api: 2\nweb: 1\naccepted: 3\n',
  'async-pipeline': 'Orders: 3\nTotal (cents): 5400\n',
  'audio-mixer': expect.stringContaining('Mixed 9 samples; clipped: 1'),
  'log-analyzer': expect.stringContaining('"accepted":4,"rejected":1'),
  'config-inspector': '{"width":1920,"height":720,"fullscreen":true,"title":"Carven"}\n',
  registry: 'hp 81\npoint 255 1\n',
};

describe('Playground compiler assets', () => {
  it('loads the compiler and Crafts beneath the deployment prefix', async () => {
    const [wasm, crafts] = await Promise.all([
      readFile(new URL('carven.wasm', root)),
      readFile(new URL('crafts.json', root), 'utf8'),
    ]);
    const base = new URL('https://example.test/project/playground-assets/');
    const fetchAsset = vi.fn(async (url: URL) => {
      if (url.pathname === new URL('carven.wasm', base).pathname) return new Response(wasm);
      if (url.pathname === new URL('crafts.json', base).pathname) return new Response(crafts);
      return new Response(null, { status: 404 });
    });
    vi.stubGlobal('fetch', fetchAsset);
    vi.stubEnv('COMPILER_REVISION', 'release-commit');

    try {
      const assets = await loadCompilerAssets(base);
      expect(fetchAsset.mock.calls.map(([url]) => url.searchParams.get('v'))).toEqual([
        'release-commit',
        'release-commit',
      ]);
      const result = await executeWasi(assets, 'println("你好");', 'run');
      expect(result.exitCode).toBe(0);
      expect(result.stdout).toBe('你好\n');
    } finally {
      vi.unstubAllGlobals();
      vi.unstubAllEnvs();
    }
  });
});

describe('packaged Carven compiler through the browser WASI host', () => {
  let assets: CompilerAssets;
  beforeAll(async () => {
    const [wasm, crafts] = await Promise.all([
      readFile(new URL('carven.wasm', root)),
      readFile(new URL('crafts.json', root)),
    ]);
    assets = {
      module: await WebAssembly.compile(wasm),
      files: parseCrafts(JSON.parse(crafts.toString('utf8'))),
    };
  });

  it('runs the homepage greeting and its inline test', async () => {
    const program = await executeWasi(assets, heroSource, 'run');
    expect(program.exitCode).toBe(0);
    expect(program.stdout).toBe('Hello, World!\n');
    const tests = await executeWasi(assets, heroSource, 'test');
    expect(tests.exitCode).toBe(0);
    expect(tests.stdout).toBe('');
  });

  it('counts each executed test once and keeps assertion details', async () => {
    const result = await executeWasi(
      assets,
      `
const test "static" { assert(true); }
test "multiple checks" { check(false); check(false); }
test "stop" { assert(false, "stop here"); }
test "unreached" { println("unexpected"); }
`,
      'test',
    );
    expect(result.exitCode).toBe(1);
    expect(result.stderr).toContain('0 passed; 2 failed');
    expect(result.stderr).toContain('1 static');
    expect(result.stderr).toContain('stop here');
    expect(result.stdout).toBe('');
  });

  for (const [id, output] of Object.entries(presetOutput)) {
    const example = playgroundProjects.find((item) => item.id === id)!;
    it(`runs the ${id} project with its packaged sources and inputs`, async () => {
      const preset: WorkspacePreset = example;
      const input = {
        entry: preset.entry,
        files: preset.files,
        stdin: preset.stdin,
        arguments: programArguments(preset.argumentText ?? ''),
      };
      const result = await executeWasi(assets, example.source, 'run', undefined, input);
      expect(result.exitCode, result.stderr).toBe(0);
      expect(result.stdout).toEqual(output);
      expect(result.artifacts).toEqual([]);
      if (preset.argumentText !== undefined) {
        const tests = await executeWasi(assets, example.source, 'test', undefined, input);
        expect(tests.exitCode, tests.stderr).toBe(0);
      }
    });
  }

  it('uses the WASI host clock for static and interpreted timer operations', async () => {
    const result = await executeWasi(
      assets,
      `
import std::time using { TimePoint, sleep, TimeRangeError }
const { await sleep(1ms)?; }
async fn main() throw TimeRangeError {
    let before = TimePoint::now();
    await sleep(1ms)?;
    assert(!TimePoint::now().is_before(before));
    println("timer complete");
}
`,
      'run',
    );
    expect(result.stderr).toBe('');
    expect(result.exitCode).toBe(0);
    expect(result.stdout).toBe('timer complete\n');
  });

  it('observes the empty browser input stream as EOF', async () => {
    const result = await executeWasi(
      assets,
      `
import std::io using { stdin, InputTooLarge, StdinError }
import std::utf using UTF8Error;
const {
    assert(match await stdin().read_line()? {
        .End => true,
        .Data(_) => false,
    });
}
async fn main() throw StdinError + InputTooLarge + UTF8Error {
    let input = stdin();
    match await input.read_line()? {
        .End => println("end of input"),
        .Data(_) => println("unexpected input"),
    }
}
`,
      'run',
    );
    expect(result.stderr).toBe('');
    expect(result.exitCode).toBe(0);
    expect(result.stdout).toBe('end of input\n');
  });

  it('executes awaited output through the browser sink', async () => {
    const result = await executeWasi(
      assets,
      'import std::io using { write_stdout_async, StdoutError }\nasync fn main() throw StdoutError { await write_stdout_async(&&[97u8, 115u8, 121u8, 110u8, 99u8, 10u8])?; }',
      'run',
    );
    expect(result.exitCode).toBe(0);
    expect(result.stderr).toBe('');
    expect(result.stdout).toBe('async\n');
  });

  it('generates the native JSON preset while reporting the browser execution boundary', async () => {
    const example = playgroundExamples.find((item) => item.id === 'native-json')!;
    const compiled = await executeWasi(assets, example.source, 'compile');
    expect(compiled.exitCode).toBe(0);
    expect(compiled.stderr).toBe('');
    const cpp = compiled.artifacts.find(
      (artifact) => artifact.path === 'modules/main.cpp',
    )!.content;
    expect(cpp).toContain('#include <nlohmann/json.hpp>');
    const interpreted = await executeWasi(assets, example.source, 'run');
    expect(interpreted.exitCode).toBe(1);
    expect(interpreted.stderr).toContain('CV-INTERPRET-ADMISSION');
    expect(interpreted.stdout).toBe('');
  });

  it('dumps tokens without parsing or executing source', async () => {
    const result = await executeWasi(assets, 'let value = ;', 'tokens');
    expect(result.exitCode).toBe(0);
    expect(result.stdout).toContain('Let');
    expect(result.stdout).toContain('Semicolon');
    expect(result.stderr).toBe('');
    expect(result.artifacts).toEqual([]);
  });

  it('dumps syntax without resolving names or executing source', async () => {
    const result = await executeWasi(assets, 'println(missing);', 'ast');
    expect(result.exitCode).toBe(0);
    expect(result.stdout).toContain('missing');
    expect(result.stdout).toContain('println');
    expect(result.stderr).toBe('');
    expect(result.artifacts).toEqual([]);
  });

  it('formats source with the formatter while preserving comments, literals, and syntax-only names', async () => {
    const source = '// 保留注释\nlet   value=missing(  "你好  世界" ,2);\nprintln( value );';
    const result = await executeWasi(assets, source, 'format');
    expect(result.exitCode).toBe(0);
    expect(result.formattedSource).toBe(
      '// 保留注释\nlet value=missing("你好  世界", 2);\nprintln(value);\n',
    );
    expect(result.stderr).toBe('');
    expect(result.artifacts).toEqual([]);
  });

  it('returns no replacement source when the formatter rejects malformed syntax', async () => {
    const result = await executeWasi(assets, 'let value = ;', 'format');
    expect(result.exitCode).toBe(2);
    expect(result.stderr).toContain('CV-SYNTAX');
    expect(result.formattedSource).toBeUndefined();
    expect(result.stdout).toBe('');
  });

  it('returns no replacement source when formatted output is truncated', async () => {
    const result = await executeWasi(assets, 'let   value=1;', 'format', 8);
    expect(result.exitCode).toBe(125);
    expect(result.truncated).toBe(true);
    expect(result.formattedSource).toBeUndefined();
  });

  it('returns actual generated C++ files separately from compile-time stdout', async () => {
    const result = await executeWasi(
      assets,
      'const { println("==> fake.hpp <=="); }\nprintln("real");',
      'compile',
    );
    expect(result.exitCode).toBe(0);
    expect(result.stdout).toBe('==> fake.hpp <==\n');
    expect(result.artifacts.some((file) => file.path === 'fake.hpp')).toBe(false);
    const main = result.artifacts.find((file) => file.path === 'modules/main.cpp');
    expect(main?.content).toContain('real');
    expect(main?.content).toContain('#include');
  });

  it('reports compiler type errors and publishes no artifacts', async () => {
    const result = await executeWasi(
      assets,
      'let value: i32 = "oops";\nprintln(value);',
      'compile',
    );
    expect(result.exitCode).toBe(1);
    expect(result.stderr).toContain('CV-TYPE-MISMATCH');
    expect(result.stderr).not.toContain('\u001b[');
    expect(result.artifacts).toEqual([]);
  });

  it('limits interpreted loops and preserves output before the limit', async () => {
    const result = await executeWasi(assets, 'println("start");\nwhile true {}', 'run');
    expect(result.exitCode).toBe(1);
    expect(result.stderr).toContain('CV-INTERPRET-LIMIT');
    expect(result.stdout).toBe('start\n');
  });

  it('stops WASM execution when the host output budget is exceeded', async () => {
    const result = await executeWasi(assets, 'println("123456789");', 'run', 8);
    expect(result.exitCode).toBe(125);
    expect(result.stdout).toBe('12345678');
    expect(result.truncated).toBe(true);
  });
});
