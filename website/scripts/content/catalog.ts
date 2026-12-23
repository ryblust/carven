import { Schema } from 'effect';
import { kinds, type ReferenceSearchSection } from '../../src/lib/reference-search.ts';
import { articleLink } from './model.ts';

const Name = Schema.String.check(Schema.isPattern(/^[a-zA-Z_][a-zA-Z_0-9]*$/));
const Declaration = Schema.Struct({
  module: Schema.String.check(Schema.isPattern(/^[a-z][a-z0-9_]*(\.[a-z][a-z0-9_]*)*$/)),
  container: Schema.Union([Name, Schema.Literal('')]),
  name: Name,
  kind: Schema.Literals([
    'type',
    'struct',
    'enum',
    'class',
    'fn',
    'const',
    'method',
    'associated',
    'field',
    'case',
  ]),
  signature: Schema.NonEmptyString,
  documentation: Schema.String,
  default_available: Schema.Boolean,
  builtin: Schema.Boolean,
  declared_failures: Schema.Int,
  guide: Name,
});

interface Entry extends ReferenceSearchSection {
  readonly translated?: string;
  readonly declaration: typeof Declaration.Type;
  readonly kind: keyof typeof kinds;
}
const Diagnostic = Schema.Struct({
  code: Schema.String.check(Schema.isPattern(/^[a-zA-Z0-9-]+$/)),
  title: Schema.NonEmptyString,
  category: Schema.Literals(['Error', 'Warning', 'Lint']),
});
const Index = Schema.Struct({
  declarations: Schema.Array(Declaration),
  diagnostics: Schema.Array(Diagnostic),
});
export type Catalog = {
  modules: Map<string, Entry[]>;
  diagnostics: readonly (typeof Diagnostic.Type & { translated?: string })[];
};

// Preserve the GitHub heading anchors, including case collisions such as Stdin and stdin.
export function catalogFrom(text: string, translations = '{}'): Catalog {
  // A changed SDK note falls back to its current wording until the translation catches up.
  const zh = new Map(
    Object.entries(
      Schema.decodeUnknownSync(Schema.Record(Schema.String, Schema.NonEmptyString))(
        JSON.parse(translations),
      ),
    ),
  );
  const { declarations: rows, diagnostics } = Schema.decodeUnknownSync(Index)(JSON.parse(text));
  if (new Set(diagnostics.map((d) => d.code.toLowerCase())).size !== diagnostics.length)
    throw new Error('Duplicate diagnostic code');
  const modules: Catalog['modules'] = new Map();
  const ids = new Map<string, Set<string>>();
  for (const row of rows) {
    const entries = modules.get(row.module) ?? [];
    const used = ids.get(row.module) ?? new Set<string>();
    const owner =
      row.container && entries.find((e) => !e.declaration.container && e.title === row.container);
    if (row.container && !owner) throw new Error(`Missing owner for ${row.container}.${row.name}`);
    const base = (owner ? owner.id + '-' : '') + row.name.toLowerCase();
    let id = base;
    for (let suffix = 1; used.has(id); suffix++) id = base + '-' + suffix;
    used.add(id);
    ids.set(row.module, used);
    const { kind } = row;
    const separator = kind === 'field' || kind === 'method' ? '.' : '::';
    const title = owner ? row.container + separator + row.name : row.name;
    entries.push({
      id,
      title,
      kind,
      symbols: 'std::' + row.module + '::' + title,
      translated: zh.get(row.documentation),
      declaration: row,
    });
    modules.set(row.module, entries);
  }
  return {
    modules,
    diagnostics: diagnostics.map((rule) => ({ ...rule, translated: zh.get(rule.title) })),
  };
}

function escapeText(text: string) {
  return text.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;');
}

export function renderDiagnostics(zh: boolean, diagnostics: Catalog['diagnostics']): string {
  if (!diagnostics.length) return '';
  const categories = zh
    ? { Error: '错误', Warning: '警告', Lint: '代码建议' }
    : { Error: 'Error', Warning: 'Warning', Lint: 'Lint' };
  const rows = diagnostics.map(({ code, title, category, translated }) => {
    const id = code.toLowerCase();
    return `<div class="rule-row" id="${id}"><dt><a href="#${id}"><code>${code}</code></a></dt><dd><span>${categories[category]}</span> ${escapeText(zh && translated ? translated : title)}</dd></div>`;
  });
  const tip = zh
    ? '在终端里运行 <code>carven doc CV-TYPE-MISMATCH</code> 可以查看对应的英文标题。点击下方的诊断码可定位到该条目。'
    : 'Look up a code in the terminal with <code>carven doc CV-TYPE-MISMATCH</code>. Select a code below to link to it.';
  return `<h2 id="diagnostic-codes">${zh ? '诊断码索引' : 'Diagnostic codes'}</h2><p>${tip}</p><dl class="rules">${rows.join('')}</dl>`;
}

export function renderCatalog(file: string, entries: readonly Entry[]): string {
  const zh = file.startsWith('zh/');
  const first = entries[0]!.declaration;
  const links = [
    [articleLink('../' + first.guide + '.md', file), zh ? '使用指南' : 'Guide'],
    [articleLink('../README.md', file), zh ? '全部模块' : 'All modules'],
  ];
  if (entries.some((e) => !e.declaration.builtin)) {
    const source = '../../../crafts/carven/std/' + first.module.replaceAll('.', '/') + '.cv';
    links.push([articleLink(source, file.replace(/^zh\//, '')), zh ? '源码 ↗' : 'Source ↗']);
  }
  const nav = links.map(([url, label]) => `<a href="${url}">${label}</a>`).join('');
  const signature = ({ declaration: row, title, translated }: Entry) => {
    const label = (zh ? '复制签名 ' : 'Copy signature ') + title;
    const failures =
      row.declared_failures > 0
        ? `<span class="api-failures">${zh ? row.declared_failures + ' 种失败' : row.declared_failures + (row.declared_failures === 1 ? ' failure' : ' failures')}</span>`
        : '';
    // Offer breaks between tokens without adding characters to copied source.
    const text = escapeText(row.signature.trim()).replace(/::|\(/g, '$&<wbr>');
    const localized = zh && translated;
    const note = row.documentation
      ? `<p class="api-note" lang="${localized ? 'zh' : 'en'}">${escapeText(localized || row.documentation).replace(/`([^`\n]+)`/g, '<code>$1</code>')}</p>`
      : '';
    return `<div class="code-wrap" data-copy-label="${label}"><pre><code>${text}</code></pre><div class="code-head">${failures}</div></div>${note}`;
  };
  const groups = entries
    .filter((e) => !e.declaration.container)
    .map((entry) => {
      const row = entry.declaration;
      const labels: string[] = [kinds[entry.kind][zh ? 1 : 0]];
      if (row.builtin) labels.push(zh ? '内置' : 'Built-in');
      if (row.default_available) labels.push(zh ? '默认可见' : 'Available by default');
      const members = entries
        .filter((e) => e.declaration.container === entry.title)
        .map(
          (child) =>
            `<div class="api-member" id="${child.id}"><a href="#${child.id}" aria-label="${child.title}">#</a><div>${signature(child)}</div></div>`,
        )
        .join('');
      return `<section class="api-entry"><div class="api-heading"><h2 id="${entry.id}"><a href="#${entry.id}">${entry.title}</a></h2><span>${labels.join(' · ')}</span></div>${signature(entry)}${members}</section>`;
    });
  return `<div class="api-catalog"><nav>${nav}</nav>${groups.join('')}</div>`;
}
