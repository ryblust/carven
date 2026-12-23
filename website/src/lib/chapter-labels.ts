import { articles, type ArticlePath } from '../generated/manifest';

export function chapterLabel(path: ArticlePath): string {
  const article = articles[path];
  return 'chapter' in article ? article.chapter.label : article.title;
}
