import { readFile } from 'node:fs/promises';
import { beforeAll, describe, expect, it } from 'vitest';
import {
  executeWasi,
  parseCrafts,
  validateExecutionInput,
  type CompilerAssets,
  WasiHostingSession,
} from '../src/playground/wasi';
import { nextFileName, conflictingSourcePath } from '../src/playground/workspace';
import { pricingSource, workspaceExamples } from '../src/playground/workspace-examples';
import { readQuote } from '../src/components/PlaygroundPreview';

let assets: CompilerAssets;
beforeAll(async () => {
  const root = new URL('../public/playground-assets/', import.meta.url);
  assets = {
    module: await WebAssembly.compile(await readFile(new URL('carven.wasm', root))),
    files: parseCrafts(JSON.parse(await readFile(new URL('crafts.json', root), 'utf8'))),
  };
});

describe('Playground workspaces and hosted calls', () => {
  it('selects the entry’s imports for program actions and all project sources for tests', async () => {
    const source = 'import model using answer; println(answer());';
    const input = {
      entry: 'src/main.cv',
      files: { 'src/model.cv': 'fn answer() -> i32 => 42;', 'src/unrelated.cv': 'invalid source' },
    };
    const run = await executeWasi(assets, source, 'run', undefined, input);
    expect(run.exitCode, run.stderr).toBe(0);
    expect(run.stdout).toBe('42\n');
    for (const action of ['check', 'compile'] as const) {
      const result = await executeWasi(assets, source, action, undefined, input);
      expect(result.exitCode, result.stderr).toBe(0);
    }
    const tests = await executeWasi(assets, source, 'test', undefined, input);
    expect(tests.exitCode).not.toBe(0);
    expect(tests.stderr).toContain('unrelated.cv');
  });

  it('passes empty and UTF-8 entry arguments across suspension without splitting embedded newlines', async () => {
    const result = await executeWasi(
      assets,
      `import std::async using yield_once;
async fn main(args) {
    await yield_once();
    println(args.length());
    for argument in args { println(f"[{argument}]"); }
}`,
      'run',
      undefined,
      { entry: 'src/main.cv', arguments: ['--help', '', '中文', 'two\nlines', ''] },
    );
    expect(result.exitCode, result.stderr).toBe(0);
    expect(result.stdout).toBe('5\n[--help]\n[]\n[中文]\n[two\nlines]\n[]\n');
  });

  it('suggests sources beside the entry without creating a flat/src module conflict', () => {
    expect(nextFileName({ 'helper.cv': '', 'src/helper2.cv': '' }, 'src/main.cv')).toBe(
      'src/helper3.cv',
    );
    expect(conflictingSourcePath('src/model.cv', { 'model.cv': '' })).toBe(true);
    expect(conflictingSourcePath('data/model.txt', { 'model.cv': '' })).toBe(false);
  });

  it('does not run a program entry or inline tests when calling a function', async () => {
    const result = await executeWasi(
      assets,
      `${pricingSource}\nprintln("entry must not run");\ntest "not selected" { check(false); }`,
      'call',
      undefined,
      {
        call: { name: 'quote', arguments: [1200, 25] },
      },
    );
    expect(result.exitCode).toBe(0);
    expect(result.stdout).toBe('');
    expect(result.stderr).toBe('');
  });

  it('reads supplied input and a virtual file, and exposes only generated user files', async () => {
    const example = workspaceExamples[1];
    const result = await executeWasi(assets, example.source, 'run', undefined, {
      entry: example.entry,
      stdin: 'Edited title\n',
      files: {
        ...example.files,
        'data/release.toml': `[release]
name = "docs"
budget = 1000

[[artifact]]
path = "guide.html"
bytes = 320
`,
      },
    });
    expect(result.stderr).toBe('');
    expect(result.exitCode).toBe(0);
    expect(result.stdout).toBe('Saved report.txt\n');
    expect(result.artifacts).toEqual([
      {
        path: 'report.txt',
        content: 'Edited title\nRelease docs\nguide.html: 320 bytes\nTotal: 320 / 1000 bytes\n',
      },
    ]);
    const isolated = await executeWasi(
      assets,
      'import std::fs using { status, PathKind }\nprintln(status("report.txt")? != PathKind::Missing);',
      'run',
    );
    expect(isolated.exitCode).toBe(0);
    expect(isolated.stdout).toBe('false\n');
  });

  it('runs a helper module’s inline test without executing the entry or creating its report', async () => {
    const example = workspaceExamples[1];
    const result = await executeWasi(assets, example.source, 'test', undefined, {
      entry: example.entry,
      files: example.files,
    });
    expect(result.exitCode, result.stderr).toBe(0);
    expect(result.stderr).toContain('1 passed; 0 failed');
    expect(result.stdout).toBe('');
    expect(result.artifacts).toEqual([]);
  });

  it('rejects files outside the workspace and input beyond the execution budget', () => {
    expect(() => validateExecutionInput({ files: { '../main.cv': '' } })).toThrow();
    expect(() => validateExecutionInput({ stdin: 'x'.repeat(65537) })).toThrow();
  });
});

it('keeps a real hosting session, reloads valid source, and computes new inputs with the old implementation after rejection', async () => {
  const session = new WasiHostingSession(assets);
  const source = 'const { print("loaded;"); }\n' + pricingSource;
  const run = (text: string, price = 1200) =>
    session.run(text, { entry: 'src/pricing.cv', call: { name: 'quote', arguments: [price, 25] } });
  try {
    const first = await run(source);
    expect(first.exitCode).toBe(0);
    expect(first.stdout).toBe('loaded;');
    expect(first.hosting).toMatchObject({ status: 'loaded', revision: 1 });
    const second = await run(source, 2400);
    expect(second.stdout).toBe('');
    expect(second.hosting).toMatchObject({ status: 'unchanged', revision: 1 });
    expect(readQuote(second)?.total).toBe(1800);
    const changed = source.replace('price * (100 - percent) / 100', 'price - percent');
    expect((await run(changed)).hosting).toMatchObject({ status: 'reloaded', revision: 2 });
    const broken = changed.replace('total: total', 'total: "invalid"');
    const rejected = await run(broken, 3000);
    expect(rejected.exitCode).toBe(0);
    expect(rejected.hosting).toMatchObject({ status: 'retained', revision: 2 });
    expect(rejected.hosting?.diagnostics).toContain('pricing.cv:');
    expect(readQuote(rejected)?.total).toBe(2975);
    const nextInput = await run(broken, 5000);
    expect(nextInput.stdout).toBe('');
    expect(readQuote(nextInput)?.total).toBe(4975);
    expect(nextInput.hosting?.revision).toBe(2);
    const repaired = await run(source, 4000);
    expect(readQuote(repaired)?.total).toBe(3000);
    expect(repaired.hosting).toMatchObject({ status: 'reloaded', revision: 3 });
  } finally {
    session.close();
  }
});

it('recovers from an invalid first load and rejects a removed entry without losing the active code', async () => {
  const session = new WasiHostingSession(assets);
  const run = (source: string) =>
    session.run(source, {
      entry: 'src/pricing.cv',
      call: { name: 'quote', arguments: [1200, 25] },
    });
  try {
    expect((await run('fn broken(')).hosting).toMatchObject({ status: 'unavailable', revision: 0 });
    expect((await run(pricingSource)).hosting).toMatchObject({ status: 'loaded', revision: 1 });
    const hidden = await run(pricingSource.replace('fn quote(', 'private fn quote('));
    expect(hidden.hosting).toMatchObject({ status: 'retained', revision: 1 });
    expect(readQuote(hidden)?.total).toBe(900);
    session.close();
    expect((await run(pricingSource)).hosting).toMatchObject({ status: 'loaded', revision: 1 });
  } finally {
    session.close();
  }
});
