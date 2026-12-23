import { Effect, Schema } from 'effect';
import { Lexer } from 'marked';
import { posix } from 'node:path';
import { ArticleMetadata } from '../../src/content/schema.ts';

export class ContentError extends Schema.TaggedError<ContentError>()('ContentError', {
  file: Schema.String,
  operation: Schema.Literals(['read', 'metadata', 'render', 'publish']),
  cause: Schema.Defect(),
}) {}

const decodeMetadata = Schema.decodeUnknownEffect(ArticleMetadata);
const special: Record<string, [string, ArticleMetadata['section']]> = {
  'development/principles': ['philosophy', 'philosophy'],
  'guides/examples': ['use-cases', 'use-cases'],
  'guides/records': ['features/failure-contracts', 'failure-contracts'],
  'guides/stages': ['features/compile-time', 'compile-time'],
  'compiler/backend': ['features/cpp-generation', 'cpp-generation'],
  'compiler/README': ['internals/compiler-architecture', 'internals'],
  'compiler/optimization': ['internals/optimization', 'internals'],
  'compiler/execution': ['internals/runtime-boundary', 'internals'],
};

export function route(file: string) {
  const locale = file.startsWith('zh/') ? 'zh/' : '';
  const key = file.slice(locale.length).replace(/\.md$/, '');
  let [slug, section] = special[key] ?? ['', 'reference'];
  if (!slug) {
    if (key.startsWith('learn/')) {
      section = 'learn';
      slug = key;
    } else {
      const name =
        key === 'standard/README'
          ? 'library'
          : key
              .replace(/^language\/(?!README$)|^toolchain\/(?!README$)/, '')
              .replace(/^standard\/api\//, 'api/')
              .replaceAll('.', '-');
      slug = 'reference/' + name;
    }
  }
  const stem = locale + slug.replace(/\/README$/, '');
  return {
    section,
    path: '/' + stem + '/',
    file: stem + (key.endsWith('README') && !special[key] ? '/index' : '') + '.md',
  };
}

export const parseArticle = Effect.fn('parseArticle')(function* (
  file: string,
  text: string,
  lesson: number,
  chapter?: { group: string; label: string },
) {
  const title = /^# (.+)\r?\n/.exec(text)?.[1]?.trim().replaceAll('\x60', '');
  if (!title)
    return yield* new ContentError({ file, operation: 'metadata', cause: 'Missing title' });
  const { section } = route(file);
  const body = text.slice(text.indexOf('\n') + 1).trim();
  const paragraphs = Lexer.lex(body);
  // The website supplies the documentation index, chapter list and language switcher.
  // Keep authored navigation (for example, links to the modules covered by a guide).
  const first = paragraphs[0];
  const markdown =
    first?.type === 'paragraph' && isRepositoryNavigation(first.raw.trim(), file)
      ? body.slice(first.raw.length).trimStart()
      : body;
  const intro = paragraphs.find(
    (token) => token.type === 'paragraph' && /^[\p{Letter}]/u.test(token.raw),
  )?.raw;
  const description = intro
    ?.replace(/\[([^\]]+)\]\([^)]+\)/g, '$1')
    .replace(/\s+/g, ' ')
    .split(/(?<=。)|(?<=\.) (?=[A-Z])/)[0]
    ?.trim();
  const metadata = yield* decodeMetadata({
    title,
    section,
    lesson,
    chapter,
    source: 'docs/' + file,
    description:
      description && description.length <= 200 && !file.includes('/api/')
        ? description
        : file.includes('/api/')
          ? 'Standard library · 标准库'
          : title,
  }).pipe(Effect.mapError((cause) => new ContentError({ file, operation: 'metadata', cause })));
  return { metadata, markdown };
});

function isRepositoryNavigation(line: string, file: string) {
  const chinese = file.startsWith('zh/');
  const translation = posix.relative(posix.dirname(file), chinese ? file.slice(3) : `zh/${file}`);
  const index = chinese ? '[文档](../README.md)' : '[Documentation](../README.md)';
  const section = chinese ? '[本节目录](README.md)' : '[Contents](README.md)';
  const language = chinese ? `[English](${translation})` : `[中文](${translation})`;
  return line === `${index} · ${language}` || line === `${index} · ${section} · ${language}`;
}

// Resolve links at their Markdown origin. The two locales share the same API files.
export function articleLink(href: string, file: string) {
  if (/^(?:[a-z]+:|\/|#)/i.test(href)) return href;
  const [target, fragment] = href.split('#');
  const path = posix.normalize(posix.join('docs', posix.dirname(file), target!));
  const suffix = fragment ? '#' + fragment : '';
  if (path.startsWith('docs/') && path.endsWith('.md')) {
    let doc = path.slice(5);
    if (doc.startsWith('standard/api/') && file.startsWith('zh/')) doc = 'zh/' + doc;
    return route(doc).path + suffix;
  }
  return (
    'https://github.com/ryblust/carven/' +
    (path.endsWith('/') ? 'tree' : 'blob') +
    '/main/' +
    path +
    suffix
  );
}
