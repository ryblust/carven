import { articles, type ArticlePath } from '../generated/manifest';
import { referenceSearch } from '../generated/reference-search';
import { symbolParts, type ReferenceSearchSection } from './reference-search';
import { chapterLabel } from './chapter-labels';
import { plainInlineText } from './inline-code';
import { localeOf, localizedPath, type Locale } from './i18n';
import { referenceNavigationGroups } from './reference-navigation';
import { designReadingGroups } from './design-readings';

interface SearchEntry {
  path: ArticlePath;
  visible: string;
  terms: Array<{ text: string; normalized: string }>;
  sections: Array<ReferenceSearchSection & { tokens: string[] }>;
}

// Published metadata is immutable. Prepare each locale once, when first searched.
const indexes: Partial<Record<Locale, SearchEntry[]>> = {};

function searchIndex(locale: Locale) {
  if (indexes[locale]) return indexes[locale];

  const keywords = new Map<ArticlePath, readonly string[]>([
    ...referenceNavigationGroups(locale).flatMap((group) =>
      group.entries.map((entry) => [entry.path, entry.keywords] as const),
    ),
    ...designReadingGroups.flatMap((group) =>
      group.readings.map(
        (entry) =>
          [
            localizedPath(entry.path, locale) as ArticlePath,
            [entry.topic[locale], group.title[locale]],
          ] as const,
      ),
    ),
  ]);

  return (indexes[locale] = (Object.keys(articles) as ArticlePath[]).flatMap((path) => {
    const article = articles[path];
    if (localeOf(path) !== locale) return [];

    const visible = `${article.title} ${plainInlineText(article.description)}`.toLocaleLowerCase();
    const terms = [...new Set([chapterLabel(path), ...(keywords.get(path) ?? [])])].map((text) => ({
      text,
      normalized: text.toLocaleLowerCase(),
    }));
    const indexPath = path.replace(/^\/zh\/reference\/api\//, '/reference/api/');
    const sections = (referenceSearch[indexPath] ?? []).map((section) => ({
      ...section,
      tokens: [...new Set(section.symbols.split(' ').flatMap(symbolParts))],
    }));

    return [{ path, visible, terms, sections }];
  }));
}

export interface DocumentSearchMatch {
  path: ArticlePath;
  matchedTerms: string[];
  section?: Pick<ReferenceSearchSection, 'id' | 'title' | 'kind' | 'description'>;
}

export function searchArticles(locale: Locale, query: string): DocumentSearchMatch[] {
  // Accept names pasted from a call without trying to parse arbitrary expressions.
  const symbol = query
    .trim()
    .replace(/\(\s*\)$/, '')
    .replace(/<[^<>]+>(?=::|\.|$)/g, '');
  const normalized = symbol.toLocaleLowerCase();
  const parts = symbolParts(normalized);
  const suffix = symbol.split(/::|\./).filter(Boolean).join('::');
  const parent = parts.slice(0, -1).join('::');
  const folded = parts.join('::');
  const declarations: Array<{ score: number; match: DocumentSearchMatch }> = [];
  const topics: DocumentSearchMatch[] = [];
  const symbols: DocumentSearchMatch[] = [];

  for (const { path, visible, terms, sections } of searchIndex(locale)) {
    const api = path.includes('/reference/api/');
    if (path.endsWith('/reference/diagnostics/') && normalized.length >= 2) {
      for (const { id, title, kind, description, symbols } of sections) {
        if (kind !== 'diagnostic') continue;
        const label = description?.toLowerCase();
        if (
          !id.startsWith(normalized) &&
          !label?.includes(normalized) &&
          !symbols.toLowerCase().includes(normalized)
        )
          continue;
        declarations.push({
          score: id === normalized || label === normalized ? 0 : 5,
          match: { path, matchedTerms: [], section: { id, title, kind, description } },
        });
      }
    }
    if (api && folded) {
      const count = declarations.length;
      const module = articles[path].title.replaceAll('.', '::').toLowerCase();
      if (module === folded || module.endsWith('::' + folded)) {
        topics.unshift({ path, matchedTerms: [] });
      }
      for (const { id, title, kind, symbols } of sections) {
        const name = symbols.replaceAll('.', '::');
        const key = name.toLowerCase();
        const member = title.includes('.') || title.includes('::');
        const exact = key === folded || key.endsWith('::' + folded);
        const owner = key.slice(0, key.lastIndexOf('::'));
        const fromType = member && (owner === folded || owner.endsWith('::' + folded));
        // Match a declaration prefix, never every item in a matching module.
        const partial =
          parts.length > 1
            ? (owner === parent || owner.endsWith('::' + parent)) &&
              key.slice(owner.length + 2).startsWith(parts.at(-1)!)
            : folded.length >= 2 && title.toLowerCase().split(/::|\./).at(-1)!.startsWith(folded);
        if (!exact && !fromType && !partial) continue;
        const score = exact
          ? (name === suffix || name.endsWith('::' + suffix) ? 0 : 2) + Number(member)
          : fromType
            ? 4
            : 5;
        declarations.push({
          score,
          match: { path, matchedTerms: [], section: { id, title, kind } },
        });
      }
      if (declarations.length !== count || module === folded || module.endsWith('::' + folded))
        continue;
    }
    const matchedTerms =
      normalized && !visible.includes(normalized)
        ? terms
            .filter((term) => term.normalized.includes(normalized))
            .slice(0, 3)
            .map((term) => term.text)
        : [];

    if (visible.includes(normalized) || matchedTerms.length) {
      topics.push({ path, matchedTerms });
      continue;
    }

    if (api) continue;
    const section = sections.find(
      (section) =>
        !section.kind &&
        parts.length &&
        parts.every((part) => section.tokens.some((token) => token.includes(part))),
    );
    if (section) {
      symbols.push({
        path,
        matchedTerms: section.symbols
          .split(' ')
          .filter((symbol) => symbolParts(symbol).some((part) => part.includes(parts.at(-1)!)))
          .slice(0, 3),
        section: { id: section.id, title: section.title },
      });
    }
  }

  // Keep the rule's topic ahead of incidental uses in other pages' examples.
  const ranked = declarations.sort((a, b) => a.score - b.score);
  const exact = ranked.filter((d) => d.score < 5);
  const partial = ranked.filter((d) => d.score === 5);
  return [...exact.map((d) => d.match), ...topics, ...partial.map((d) => d.match), ...symbols];
}
