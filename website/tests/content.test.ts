import { assert, describe, it } from '@effect/vitest';
import { Effect } from 'effect';
import { parseArticle, articleLink, route } from '../scripts/content/model.ts';

describe('documentation sources', () => {
  it.effect('reads the heading and body directly from GitHub Markdown', () =>
    Effect.gen(function* () {
      const article = yield* parseArticle('zh/learn/tokens.md', '# 分词\n\n第一步。第二步。\n', 14);
      assert.strictEqual(article.metadata.title, '分词');
      assert.strictEqual(article.metadata.description, '第一步。');
      assert.strictEqual(article.metadata.source, 'docs/zh/learn/tokens.md');
      assert.strictEqual(article.markdown, '第一步。第二步。');
    }),
  );
  it.effect(
    'omits repository navigation while keeping guide links and the original introduction',
    () =>
      Effect.gen(function* () {
        const intro = 'Start with [a program](first-program.md). Then change its input.';
        const chapter = yield* parseArticle(
          'learn/values.md',
          `# Values\n\n[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/values.md)\n\n${intro}`,
          2,
        );
        assert.strictEqual(chapter.markdown, intro);
        assert.strictEqual(chapter.metadata.description, 'Start with a program.');
        const guide =
          '[标准库](README.md) · [std::core](../../standard/api/core.md) · [English](../../standard/values.md)';
        const localized = yield* parseArticle(
          'zh/standard/values.md',
          `# 值\n\n${guide}\n\n示例。`,
          1,
        );
        assert.strictEqual(localized.markdown, `${guide}\n\n示例。`);
      }),
  );
  it('resolves localized guide links and shared declarations', () => {
    assert.strictEqual(
      articleLink('../../standard/api/core.md#vector', 'zh/standard/values.md'),
      '/zh/reference/api/core/#vector',
    );
    assert.strictEqual(
      route('standard/api/build.actions.md').path,
      '/reference/api/build-actions/',
    );
    assert.strictEqual(
      articleLink('../language/constants.md', 'learn/tokens.md'),
      '/reference/constants/',
    );
    assert.strictEqual(
      articleLink('../../src/carven.cv', 'compiler/README.md'),
      'https://github.com/ryblust/carven/blob/main/src/carven.cv',
    );
  });
});

it.effect('keeps blank lines inside code out of the page description', () =>
  Effect.gen(function* () {
    const result = yield* parseArticle(
      'learn/demo.md',
      '# Guide\n\n```carven\nlet n = 1;\n\nprintln(n);\n```\n\nTry this program.\n',
      1,
    );
    assert.strictEqual(result.metadata.description, 'Try this program.');
  }),
);
