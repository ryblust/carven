import { describe, expect, it } from 'vitest';
import { referenceSearchSections } from '../scripts/content/reference-search';
import { searchArticles } from '../src/lib/document-search';

describe('reference symbol extraction', () => {
  it('groups rendered code spellings and prose diagnostics under their actual headings', () => {
    const sections = referenceSearchSections(`
      <p><code>Value::parse</code> starts a tree. Ordinary prose stays out.</p>
      <h2 id="types">Public <code>Value</code> types</h2>
      <table><tr><td><code>UTF8ErrorKind</code></td><td><code>InvalidLead</code></td></tr></table>
      <h3 id="members">Array and object methods</h3>
      <pre><code><span>value</span><span>.</span><span>member_value_at</span>(index: usize)</code></pre>
      <p><code>value.member_value_at</code> is repeated.</p>
      <p>An invalid import reports CV-IMPORT-RESOLUTION.</p>
      <h2 id="next">Next section</h2>
      <p><code>finish</code></p>`);
    const members = sections.find((section) => section.id === 'members')!;
    expect(members.title).toBe('Array and object methods');
    expect(members.symbols.split(' ')).toEqual(
      expect.arrayContaining(['value.member_value_at', 'CV-IMPORT-RESOLUTION']),
    );
    expect(members.symbols).not.toContain('finish');
    expect(sections.find((section) => section.id === 'next')?.symbols).toContain('finish');
    expect(sections.flatMap((section) => section.symbols.split(' '))).not.toContain('Ordinary');
  });
});

it('lists matching SDK members separately and links to each exact declaration', () => {
  const vector = searchArticles('en', 'Vector');
  expect(vector[0]?.section).toMatchObject({ id: 'vector', title: 'Vector', kind: 'type' });
  expect(vector.map((result) => result.section?.title)).toContain('Vector.push');
  for (const query of ['Vector.push', 'Vector::push', 'std::core::Vector.push', 'vector.pus']) {
    expect(searchArticles('zh', query)[0]).toMatchObject({
      path: '/zh/reference/api/core/',
      section: { id: 'vector-push', title: 'Vector.push', kind: 'method' },
    });
  }
  expect(searchArticles('en', 'Vector::with_capacity')[0]?.section).toMatchObject({
    id: 'vector-with_capacity',
    kind: 'associated',
  });
  expect(searchArticles('en', 'Vector.no_such_method')).toEqual([]);
  expect(searchArticles('zh', 'Vector<T>::with_capacity')[0]?.section?.id).toBe(
    'vector-with_capacity',
  );
  expect(searchArticles('en', 'String::from_utf8()')[0]?.section?.id).toBe('string-from_utf8');
});

it('resolves case-sensitive SDK names to distinct headings and retains case-insensitive lookup', () => {
  for (const [name, id] of [
    ['io::Stdin', 'stdin'],
    ['io::stdin', 'stdin-1'],
    ['time.timeout', 'timeout'],
    ['time.Timeout', 'timeout-1'],
    ['TIME.TIMEOUT', 'timeout'],
    ['std::build.project::ResolvedProject::run', 'resolvedproject-run'],
  ] as const) {
    expect(searchArticles('en', name)[0]?.section?.id).toBe(id);
  }
});

it('keeps module and qualified prefixes local to the matching declarations', () => {
  expect(searchArticles('en', 'std::core')[0]?.path).toBe('/reference/api/core/');
  expect(searchArticles('en', 'std::core::Vector.pus')[0]?.section?.id).toBe('vector-push');
  expect(searchArticles('en', 'std::').length).toBeLessThan(100);
});

it('links diagnostics to their own rows before mentions in the text', () => {
  expect(searchArticles('zh', 'cv-address-required')[0]).toMatchObject({
    path: '/zh/reference/diagnostics/',
    section: { kind: 'diagnostic', id: 'cv-address-required' },
  });
  expect(searchArticles('en', 'CV-LINT')[0]?.section?.kind).toBe('diagnostic');
  expect(searchArticles('en', 'source-error')[0]?.section?.kind).toBe('diagnostic');
});

it('finds a diagnostic by the title in either language', () => {
  for (const query of ['类型不匹配', 'Type mismatch']) {
    expect(
      searchArticles('zh', query).find((row) => row.section?.kind === 'diagnostic')?.section,
    ).toMatchObject({ title: 'CV-TYPE-MISMATCH', description: '类型不匹配' });
  }
});
