import { join, relative, resolve, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { Context, Effect, FileSystem, Layer, Schema } from 'effect';
import type { ArticleDocument } from '../../src/content/schema.ts';
import { ContentError } from './model.ts';
import { articleRouteModule } from './routes.ts';
import { catalogFrom, type Catalog } from './catalog.ts';
import { referenceSearchModule } from './reference-search.ts';

interface Source {
  readonly file: string;
  readonly text: string;
}

const SourcePath = Schema.String.check(
  Schema.isPattern(/^(?:[a-z][a-z0-9-]*\/)*[A-Za-z][A-Za-z0-9.-]*\.md$/),
);
const decodeSourcePath = Schema.decodeUnknownEffect(SourcePath);

// Keep the same working directory as "carven run" in examples/, including the
// data paths used by inline tests. Only ship the files used by these programs.
const tour = {
  audio_mixer: [],
  log_analyzer: ['analysis.cv', 'sources.cv', 'samples/application.log', 'samples/gateway.log'],
  config_inspector: ['options.cv'],
  registry: ['catalog.cv', 'scene.cv', 'wire.cv'],
};

export class ContentRepository extends Context.Service<
  ContentRepository,
  {
    read(root: string): Effect.Effect<{ sources: Source[]; catalog: Catalog }, ContentError>;
    publish(
      root: string,
      articles: readonly ArticleDocument[],
      hero: Record<string, string>,
      catalog: Catalog,
    ): Effect.Effect<void, ContentError>;
  }
>()('carven-website/content/ContentRepository') {
  static readonly layer = Layer.effect(
    ContentRepository,
    Effect.gen(function* () {
      const fs = yield* FileSystem.FileSystem;
      const read = Effect.fn('ContentRepository.read')(function* (root: string) {
        const directory = resolve(root, '../docs');
        const names = yield* fs
          .readDirectory(directory, { recursive: true })
          .pipe(
            Effect.mapError(
              (cause) => new ContentError({ file: directory, operation: 'read', cause }),
            ),
          );
        const files = names
          .filter((name) => name.endsWith('.md'))
          .sort()
          .map((name) => join(directory, name));

        const sources = yield* Effect.forEach(
          files,
          (file) =>
            Effect.gen(function* () {
              const name = yield* decodeSourcePath(
                relative(directory, file).replaceAll('\\', '/'),
              ).pipe(
                Effect.mapError(
                  (cause) => new ContentError({ file, operation: 'metadata', cause }),
                ),
              );
              const text = yield* fs
                .readFileString(file)
                .pipe(
                  Effect.mapError((cause) => new ContentError({ file, operation: 'read', cause })),
                );

              return { file: name, text };
            }),
          { concurrency: 4 },
        );
        const index = join(directory, 'standard/api/symbols.json');
        const catalog: Catalog = sources.some((s) => s.file.startsWith('standard/api/'))
          ? yield* Effect.all([
              fs.readFileString(index),
              fs.readFileString(join(directory, 'zh/standard/symbols.json')),
            ]).pipe(
              Effect.flatMap(([text, translations]) =>
                Effect.try({ try: () => catalogFrom(text, translations), catch: (cause) => cause }),
              ),
              Effect.mapError(
                (cause) => new ContentError({ file: index, operation: 'metadata', cause }),
              ),
            )
          : { modules: new Map(), diagnostics: [] };
        return { sources, catalog };
      });

      const publish = Effect.fn('ContentRepository.publish')(function* (
        root: string,
        articles: readonly ArticleDocument[],
        hero: Record<string, string>,
        catalog: Catalog,
      ) {
        const output = resolve(root, 'src/generated');
        const manifest = Object.fromEntries(
          articles.map(({ html: _html, path, file: _file, ...metadata }) => [path, metadata]),
        );
        const chapterPaths = (section: 'learn' | 'reference') =>
          articles
            .filter((article) => 'lesson' in article)
            .filter((article) => article.section === section)
            .sort((a, b) => a.lesson - b.lesson)
            .map((article) => article.path);
        const lessonPaths = chapterPaths('learn');
        const referencePaths = chapterPaths('reference');
        const modules = new Map(
          articles.map((article) => [
            `articles/${article.file.replace(/\.md$/, '.ts')}`,
            `// Generated from ${article.source}.\nexport default ${JSON.stringify(article.html)};\n`,
          ]),
        );
        modules.set(
          'hero.ts',
          `// Generated from the homepage project in src/content/hero*.cv.\nexport const hero = ${JSON.stringify(hero)};\n`,
        );
        const projects = [];
        for (const [directory, paths] of Object.entries(tour)) {
          const read = (path: string) => {
            const file = fileURLToPath(new URL(`../../../examples/${path}`, import.meta.url));
            return fs
              .readFileString(file)
              .pipe(
                Effect.mapError((cause) => new ContentError({ file, operation: 'read', cause })),
              );
          };
          const entry = `${directory}/main.cv`;
          const files: Record<string, string> = {};
          for (const name of paths) {
            const path = `${directory}/${name}`;
            files[path] = yield* read(path);
          }
          projects.push([directory, { entry, source: yield* read(entry), files }]);
        }
        modules.set(
          'examples.ts',
          `// Generated from examples/.\nexport const tour = ${JSON.stringify(Object.fromEntries(projects))};\n`,
        );
        const index = resolve(root, '../docs/standard/api/symbols.json');
        const search = yield* Effect.try({
          try: () => referenceSearchModule(articles, catalog),
          catch: (cause) => new ContentError({ file: index, operation: 'metadata', cause }),
        });
        modules.set('reference-search.ts', search);
        const routes = articles.map(articleRouteModule);

        for (const route of routes) {
          modules.set(route.file, route.source);
        }
        modules.set(
          'article-routes.ts',
          `// Generated from docs/. Do not edit.\nexport const articleRoutes = ${JSON.stringify(
            routes.map((route) => route.definition),
            null,
            2,
          )} as const;\n`,
        );
        modules.set(
          'manifest.ts',
          [
            '// Generated from docs/. Do not edit.',
            "import type { ArticleMetadata } from '../content/schema.ts';",
            `export const articles = ${JSON.stringify(manifest, null, 2)} as const satisfies Record<string, ArticleMetadata>;`,
            'export type ArticlePath = keyof typeof articles;',
            `export const articlePaths = ${JSON.stringify(articles.map((article) => article.path))} as const satisfies readonly ArticlePath[];`,
            `export const lessonPaths = ${JSON.stringify(lessonPaths)} as const satisfies readonly ArticlePath[];`,
            `export const referencePaths = ${JSON.stringify(referencePaths)} as const satisfies readonly ArticlePath[];`,
            '',
          ].join('\n'),
        );

        yield* Effect.scoped(
          Effect.gen(function* () {
            yield* fs.makeDirectory(resolve(root, 'src'), { recursive: true });
            const staging = yield* fs.makeTempDirectoryScoped({
              directory: resolve(root, 'src'),
              prefix: '.content-',
            });
            const changes: Array<{ target: string; staged: string }> = [];

            // Prepare every changed module before replacing published files.
            for (const [name, text] of modules) {
              const target = join(output, name);
              if ((yield* fs.exists(target)) && (yield* fs.readFileString(target)) === text)
                continue;
              const staged = join(staging, name);
              yield* fs.makeDirectory(dirname(staged), { recursive: true });
              yield* fs.writeFileString(staged, text);
              changes.push({ target, staged });
            }

            // Generated output is disposable; a failed publication is rebuilt on the next run.
            for (const { target, staged } of changes) {
              yield* fs.makeDirectory(dirname(target), { recursive: true });
              yield* fs.rename(staged, target);
            }

            for (const name of yield* fs.readDirectory(output, { recursive: true })) {
              const target = join(output, name);
              if (
                !modules.has(name.replaceAll('\\', '/')) &&
                (yield* fs.stat(target)).type === 'File'
              ) {
                yield* fs.remove(target);
              }
            }
          }),
        ).pipe(
          Effect.mapError(
            (cause) => new ContentError({ file: output, operation: 'publish', cause }),
          ),
        );
      });

      return ContentRepository.of({ read, publish });
    }),
  );
}
