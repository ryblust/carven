import { articles, type ArticlePath } from '../generated/manifest';
import { localeOf, type Locale } from './i18n';

const groups = [
  ['language', '语言', 'Language'],
  ['library', '标准库指南', 'Standard library'],
  ['tools', '工具链', 'Toolchain'],
  ['interop', 'C++ 互操作', 'C++ integration'],
  ['development', '参与开发', 'Development'],
  ['api', 'API 参考', 'API reference'],
] as const;

function groupOf(path: string) {
  if (path.startsWith('standard/api/')) return 'api';
  if (path.startsWith('standard/')) return 'library';
  if (path.startsWith('toolchain/')) return 'tools';
  if (path.startsWith('interop/')) return 'interop';
  if (path.startsWith('development/') || path.startsWith('compiler/')) return 'development';
  return 'language';
}

const keywords: Record<string, string[]> = {
  'language/bindings.md': ['scope', 'let', 'var', '作用域'],
  'language/modules.md': ['import', 'export', 'private', 'using', '导入'],
  'language/text.md': ['characters', 'utf8', 'Unicode', '字节'],
  'language/ownership.md': ['Read', 'Write', 'Take', '借用'],
  'toolchain/diagnostics.md': ['format', 'lint', 'check', 'CV-', '格式化'],
};

export function referenceNavigationGroups(locale: Locale) {
  const paths = (Object.keys(articles) as ArticlePath[]).filter(
    (path) => articles[path].section === 'reference' && localeOf(path) === locale,
  );
  return groups.map(([id, zh, en]) => ({
    id,
    title: locale === 'zh' ? zh : en,
    entries: paths.flatMap((path) => {
      const source = articles[path].source.replace(/^docs\/(zh\/)?/, '');
      return groupOf(source) === id ? [{ path, keywords: keywords[source] ?? [] }] : [];
    }),
  }));
}
