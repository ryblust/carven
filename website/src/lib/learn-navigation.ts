import { articles, lessonPaths, type ArticlePath } from '../generated/manifest';
import { localeOf, type Locale } from './i18n';

export function learnNavigationGroups(locale: Locale) {
  const groups: { id: string; title: string; entries: { path: ArticlePath }[] }[] = [];
  for (const path of lessonPaths) {
    const article = articles[path];
    if (localeOf(path) !== locale || !('chapter' in article)) continue;
    const title = article.chapter.group;
    const previous = groups.at(-1);
    if (previous?.title === title) previous.entries.push({ path });
    else groups.push({ id: path, title, entries: [{ path }] });
  }
  return groups;
}
