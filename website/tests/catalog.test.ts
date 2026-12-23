import { readFileSync } from 'node:fs';
import { htmlToDOM } from 'html-react-parser';
import { getElementsByTagName, textContent } from 'domutils';
import { it, expect } from 'vitest';
import { catalogFrom, renderCatalog, renderDiagnostics } from '../scripts/content/catalog';
import { articleHeadings } from '../src/lib/article-headings';

const index = readFileSync(
  new URL('../../docs/standard/api/symbols.json', import.meta.url),
  'utf8',
);
const { modules, diagnostics } = catalogFrom(index);

it('keeps the published Chinese notes and diagnostic titles in sync with the SDK', () => {
  const text = readFileSync(
    new URL('../../docs/zh/standard/symbols.json', import.meta.url),
    'utf8',
  );
  const notes = [...modules.values()].flat().map((entry) => entry.declaration.documentation);
  const titles = diagnostics.map((rule) => rule.title);
  expect(new Set(Object.keys(JSON.parse(text)))).toEqual(
    new Set([...notes.filter(Boolean), ...titles]),
  );
});

it('gives every public declaration a unique target and copies the SDK signature verbatim', () => {
  for (const [name, entries] of modules) {
    const html = renderCatalog('standard/api/' + name + '.md', entries);
    const dom = htmlToDOM(html);
    const targets = getElementsByTagName(() => true, dom)
      .map((node) => node.attribs.id)
      .filter(Boolean);
    expect(targets).toEqual(entries.map((row) => row.id));
    expect(new Set(targets).size).toBe(targets.length);
    expect(getElementsByTagName('pre', dom).map(textContent)).toEqual(
      entries.map((row) => row.declaration.signature.trim()),
    );
    expect(articleHeadings(html).map((h) => h.title)).toEqual(
      entries.filter((e) => !e.declaration.container).map((e) => e.title),
    );
  }
});

it('localizes module navigation, availability and failure contracts without changing the names', () => {
  const html = renderCatalog('zh/standard/api/core.md', modules.get('core')!);
  expect(html).toContain('href="/zh/reference/standard/values/"');
  expect(html).toContain('默认可见');
  expect(html).toContain('1 种失败');
  expect(html).toContain('复制签名 Vector.push');
  expect(html).toContain('id="vector-with_capacity"');
  expect(html).not.toContain('Guide');
});

it('uses the SDK call form even for opaque signatures, and treats authored notes as text', () => {
  const { modules } = catalogFrom(
    JSON.stringify({
      declarations: modulesForTest(),
      diagnostics: [],
    }),
  );
  const core = modules.get('core')!;
  expect(core.map((entry) => entry.title)).toEqual([
    'Vector',
    'Vector.push',
    'Vector::with_capacity',
  ]);
  const html = renderCatalog('standard/api/core.md', core);
  expect(html).toContain('&lt;not-html&gt;');
  expect(html).not.toContain('<not-html>');
});

function modulesForTest() {
  return modules
    .get('core')!
    .filter(({ id }) => ['vector', 'vector-push', 'vector-with_capacity'].includes(id))
    .map(({ declaration }) => ({
      ...declaration,
      signature: 'opaque',
      documentation: '<not-html>',
    }));
}

it('links every registered rule, including lint and the general source error', () => {
  const html = renderDiagnostics(true, diagnostics);
  for (const rule of diagnostics) expect(html).toContain(`href="#${rule.code.toLowerCase()}"`);
  expect(html).toContain('source-error');
  expect(html).toContain('CV-LINT-EXPRESSION-BODY');
});

it('translates prose by source text and falls back to the current note when it changes', () => {
  const sample = modulesForTest();
  const text = JSON.stringify({ declarations: sample, diagnostics });
  const { modules: translated, diagnostics: rules } = catalogFrom(
    text,
    JSON.stringify({ '<not-html>': '<译文>', 'Type mismatch': '类型不匹配' }),
  );
  const entries = translated.get('core')!;
  expect(renderCatalog('zh/standard/api/core.md', entries)).toContain('&lt;译文&gt;');
  expect(renderCatalog('standard/api/core.md', entries)).toContain('&lt;not-html&gt;');
  expect(renderDiagnostics(true, rules)).toContain('类型不匹配');
  const next = catalogFrom(text, JSON.stringify({ 'old wording': '旧译文' }));
  expect(renderCatalog('zh/standard/api/core.md', next.modules.get('core')!)).toContain(
    '&lt;not-html&gt;',
  );
});
