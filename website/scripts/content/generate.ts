import { Effect } from 'effect';
import { Lexer } from 'marked';
import { readFile } from 'node:fs/promises';
import { ContentRepository } from './ContentRepository.ts';
import { renderCatalog, renderDiagnostics } from './catalog.ts';
import { Markdown } from './Markdown.ts';
import { articleLink, ContentError, parseArticle, route } from './model.ts';

export const generateContent = Effect.fn('generateContent')(function* (root: string) {
  const repository = yield* ContentRepository;
  const markdown = yield* Markdown;
  const { sources, catalog } = yield* repository.read(root);
  const pages = sources.flatMap((source) =>
    source.file.startsWith('standard/api/')
      ? [source, { ...source, file: 'zh/' + source.file }]
      : [source],
  );
  const lessons = new Map<string, { number: number; group: string; label: string }>();
  const numbers = new Map<string, number>();
  for (const { file, text } of pages) {
    if (!file.endsWith('learn/README.md')) continue;
    let group = '';
    for (const token of Lexer.lex(text)) {
      if (token.type === 'heading' && token.depth === 2) group = token.text;
      if (token.type !== 'list' || !token.ordered) continue;
      let number = Number(token.start);
      for (const item of token.items) {
        const link = Lexer.lexInline(item.text)[0];
        if (link?.type !== 'link' || !group)
          return yield* new ContentError({
            file,
            operation: 'metadata',
            cause: 'Expected a lesson link under a heading',
          });
        const path = articleLink(link.href, file);
        if (lessons.has(path))
          return yield* new ContentError({
            file,
            operation: 'metadata',
            cause: `Duplicate lesson: ${path}`,
          });
        lessons.set(path, { number: number++, group, label: link.text });
      }
    }
  }
  const articles = yield* Effect.forEach(
    pages,
    (source) =>
      Effect.gen(function* () {
        const { file, path, section } = route(source.file);
        const key = path.replace(/^\/zh\//, '/');
        if (!numbers.has(key) && section === 'reference') numbers.set(key, numbers.size);
        const chapter = lessons.get(path);
        const lesson = chapter?.number ?? numbers.get(key) ?? 0;
        const { metadata, markdown: body } = yield* parseArticle(
          source.file,
          source.text,
          lesson,
          chapter,
        );
        const original = source.file.replace(/^zh\/standard\/api\//, 'standard/api/');
        const module = /^standard\/api\/(.+)\.md$/.exec(original)?.[1];
        const entries = module && catalog.modules.get(module);
        if (module && !entries)
          return yield* new ContentError({
            file,
            operation: 'metadata',
            cause: 'Missing SDK module ' + module,
          });
        let html = entries
          ? renderCatalog(source.file, entries)
          : yield* markdown.render(original, body);
        if (key === '/reference/diagnostics/')
          html += renderDiagnostics(path.startsWith('/zh/'), catalog.diagnostics);
        return { ...metadata, source: 'docs/' + original, file, path, html };
      }),
    { concurrency: 4 },
  );
  const paths = new Set<string>();

  for (const article of articles) {
    if (
      [
        '/',
        '/404/',
        '/playground/',
        '/design/',
        '/zh/',
        '/zh/404/',
        '/zh/playground/',
        '/zh/design/',
      ].includes(article.path)
    ) {
      return yield* new ContentError({
        file: article.file,
        operation: 'metadata',
        cause: `Reserved route: ${article.path}`,
      });
    }
    if (paths.has(article.path)) {
      return yield* new ContentError({
        file: article.file,
        operation: 'metadata',
        cause: `Duplicate route: ${article.path}`,
      });
    }

    paths.add(article.path);
  }

  // Every article must have a matching translation.
  for (const article of articles) {
    const counterpart = article.path.startsWith('/zh/')
      ? article.path.slice(3)
      : `/zh${article.path}`;
    const translated = articles.find((item) => item.path === counterpart);
    if (
      !translated ||
      translated.section !== article.section ||
      translated.source.replace('docs/zh/', 'docs/') !==
        article.source.replace('docs/zh/', 'docs/') ||
      ('lesson' in article && (!('lesson' in translated) || translated.lesson !== article.lesson))
    ) {
      return yield* new ContentError({
        file: article.file,
        operation: 'metadata',
        cause: `Missing or mismatched translation: ${counterpart}`,
      });
    }
  }

  for (const prefix of ['', '/zh'] as const) {
    for (const section of ['learn', 'reference'] as const) {
      const chapters = articles
        .filter((article) => 'lesson' in article)
        .filter(
          (article) =>
            article.section === section && article.path.startsWith(`${prefix}/${section}/`),
        )
        .sort((a, b) => a.lesson - b.lesson);
      for (const [index, article] of chapters.entries()) {
        if (article.lesson !== index) {
          return yield* new ContentError({
            file: article.file,
            operation: 'metadata',
            cause: `${section} chapter numbers must be unique and contiguous from zero`,
          });
        }
      }
    }
  }

  const hero = Object.fromEntries(
    yield* Effect.forEach(
      [
        ['main.cv', 'hero.cv'],
        ['build.cv', 'hero-build.cv'],
      ] as const,
      ([name, file]) =>
        Effect.gen(function* () {
          const source = yield* Effect.tryPromise({
            try: () => readFile(new URL(`../../src/content/${file}`, import.meta.url), 'utf8'),
            catch: (cause) => new ContentError({ file, operation: 'read', cause }),
          });
          return [name, yield* markdown.highlight(file, source.trimEnd())] as const;
        }),
      { concurrency: 2 },
    ),
  );
  yield* repository.publish(root, articles, hero, catalog);
  yield* Effect.logInfo(`Prepared ${articles.length} articles.`);

  return articles.map((article) => article.path);
});
