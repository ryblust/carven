import { renderToStaticMarkup } from 'react-dom/server';
import { describe, expect, it } from 'vitest';
import { ChapterIcon } from '../src/components/ChapterIcon';
import { lessonPaths, referencePaths } from '../src/generated/manifest';
import { designReadingGroups } from '../src/lib/design-readings';

const sections = [
  ['Learn', lessonPaths.filter((path) => !path.startsWith('/zh/'))],
  ['Reference', referencePaths.filter((path) => !path.startsWith('/zh/'))],
  [
    'Design',
    ['/design/', ...designReadingGroups.flatMap((group) => group.readings.map(({ path }) => path))],
  ],
] as const;

const icon = (path: string) => renderToStaticMarkup(<ChapterIcon path={path} />);

describe('chapter icons', () => {
  it.each(sections)('gives every %s navigation topic a distinct sketch', (_, paths) => {
    const topics = paths.map((path) => ({ path, sketch: icon(path) }));
    const fallback = icon('/reference/');
    expect(
      topics
        .filter(({ path, sketch }) => path !== '/reference/' && sketch === fallback)
        .map(({ path }) => path),
    ).toEqual([]);
    const repeated = topics.filter((topic, index) =>
      topics.slice(0, index).some(({ sketch }) => sketch === topic.sketch),
    );
    expect(repeated.map(({ path }) => path)).toEqual([]);
  });
});
