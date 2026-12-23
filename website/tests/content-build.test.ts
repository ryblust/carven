import { assert, describe, it } from '@effect/vitest';
import { NodeFileSystem } from '@effect/platform-node';
import { Effect, FileSystem } from 'effect';
import { pathToFileURL } from 'node:url';
import { generateContent } from '../scripts/content/generate.ts';
import { ContentLive } from '../scripts/content/live.ts';

const chapter = (section: 'learn' | 'reference', number: number, prefix = '') => {
  const lesson = prefix ? '## 入门\n\n1. [值](values.md)' : '## Basics\n\n1. [Values](values.md)';
  return `# Chapter ${number}\n\n## Body ${number}\n\n${section === 'learn' && !number ? lesson : ''}`;
};

const importGenerated = (file: string) =>
  Effect.promise(() => import(/* @vite-ignore */ pathToFileURL(file).href));

describe('content build', { timeout: 15_000 }, () => {
  it.effect('renders bilingual articles with separate tutorial and reference navigation', () =>
    Effect.gen(function* () {
      const fs = yield* FileSystem.FileSystem;
      const root = (yield* fs.makeTempDirectoryScoped()) + '/website';
      yield* fs.makeDirectory(root);

      for (const prefix of ['', '/zh']) {
        for (const section of ['learn', 'reference'] as const) {
          yield* fs.makeDirectory(
            `${root}/../docs${prefix}/${section === 'learn' ? 'learn' : ''}`,
            { recursive: true },
          );
          yield* fs.writeFileString(
            `${root}/../docs${prefix}/${section === 'learn' ? 'learn' : ''}/README.md`,
            chapter(section, 0, prefix),
          );
          yield* fs.writeFileString(
            `${root}/../docs${prefix}/${section === 'learn' ? 'learn' : ''}/values.md`,
            chapter(section, 1),
          );
        }
      }

      yield* generateContent(root).pipe(Effect.provide(ContentLive));
      const { articles, lessonPaths, referencePaths } = yield* importGenerated(
        `${root}/src/generated/manifest.ts`,
      );
      const { referenceSearch } = yield* importGenerated(
        `${root}/src/generated/reference-search.ts`,
      );
      assert.deepStrictEqual(articles['/learn/values/'].chapter, {
        group: 'Basics',
        label: 'Values',
      });
      assert.deepStrictEqual(articles['/zh/learn/values/'].chapter, { group: '入门', label: '值' });
      assert.deepStrictEqual(Object.keys(referenceSearch).sort(), [
        '/reference/',
        '/reference/values/',
        '/zh/reference/',
        '/zh/reference/values/',
      ]);

      for (const section of ['learn', 'reference']) {
        const navigation = section === 'learn' ? lessonPaths : referencePaths;
        for (const prefix of ['', '/zh']) {
          assert.deepStrictEqual(
            navigation.filter((path: string) => path.startsWith(`${prefix}/${section}/`)),
            [`${prefix}/${section}/`, `${prefix}/${section}/values/`],
          );
          assert.strictEqual(articles[`${prefix}/${section}/values/`].title, 'Chapter 1');
          const overview = yield* importGenerated(
            `${root}/src/generated/articles${prefix}/${section}/index.ts`,
          );
          const values = yield* importGenerated(
            `${root}/src/generated/articles${prefix}/${section}/values.ts`,
          );
          assert.include(overview.default, 'Body 0');
          assert.include(values.default, 'Body 1');
        }
      }
    }).pipe(Effect.provide(NodeFileSystem.layer)),
  );

  it.effect('preserves literal article URLs including router token names', () =>
    Effect.gen(function* () {
      const fs = yield* FileSystem.FileSystem;
      const root = (yield* fs.makeTempDirectoryScoped()) + '/website';
      yield* fs.makeDirectory(root);
      const files = ['guide.md', 'guide/route.md', 'guide/route/child.md', 'guide/lazy.md'];

      for (const prefix of ['', '/zh']) {
        yield* fs.makeDirectory(`${root}/../docs${prefix}/guide/route`, { recursive: true });
        for (const file of files) {
          yield* fs.writeFileString(`${root}/../docs${prefix}/${file}`, '# Guide\n\nGuide body.\n');
        }
      }

      yield* generateContent(root).pipe(Effect.provide(ContentLive));
      const { articleRoutes } = yield* importGenerated(`${root}/src/generated/article-routes.ts`);
      assert.deepStrictEqual(articleRoutes.map((route: { path: string }) => route.path).sort(), [
        '/reference/guide',
        '/reference/guide/lazy',
        '/reference/guide/route',
        '/reference/guide/route/child',
        '/zh/reference/guide',
        '/zh/reference/guide/lazy',
        '/zh/reference/guide/route',
        '/zh/reference/guide/route/child',
      ]);
    }).pipe(Effect.provide(NodeFileSystem.layer)),
  );
});
