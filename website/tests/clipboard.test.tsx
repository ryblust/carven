// @vitest-environment jsdom

import { act } from 'react';
import { createRoot, type Root } from 'react-dom/client';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import CopyCodeButton from '../src/components/CopyCodeButton';
import type { Locale } from '../src/lib/i18n';

let root: Root | undefined;
beforeEach(() => {
  vi.stubGlobal('IS_REACT_ACT_ENVIRONMENT', true);
});
afterEach(async () => {
  if (root) await act(() => root!.unmount());
  root = undefined;
  document.body.replaceChildren();
  window.getSelection()?.removeAllRanges();
  vi.useRealTimers();
  vi.unstubAllGlobals();
});

async function renderCopy(source: string, locale: Locale = 'en') {
  const host = document.createElement('div');
  document.body.append(host);
  root = createRoot(host);
  await act(() =>
    root!.render(
      <>
        <pre>{source}</pre>
        <CopyCodeButton
          source={source}
          locale={locale}
          onSelect={() => {
            const range = document.createRange();
            range.selectNodeContents(host.querySelector('pre')!);
            window.getSelection()!.removeAllRanges();
            window.getSelection()!.addRange(range);

            return true;
          }}
        />
      </>,
    ),
  );

  return host;
}

describe('copy code', () => {
  it('copies exact source and restores the localized button label', async () => {
    vi.useFakeTimers();
    let copied = '';
    vi.stubGlobal('navigator', {
      clipboard: {
        writeText: async (text: string) => {
          copied = text;
        },
      },
    });
    const source = 'fn main() {\n    println("你好");\n}\n';
    const host = await renderCopy(source, 'zh');
    const button = host.querySelector('button')!;
    await act(async () => button.click());
    expect(copied).toBe(source);
    expect(button.textContent).toBe('已复制');
    expect(host.querySelector('[role="status"]')?.textContent).toContain('代码已复制');
    await act(() => vi.runAllTimersAsync());
    expect(button.textContent).toBe('复制');
  });

  it('selects the source and explains manual copying when clipboard access is denied', async () => {
    vi.stubGlobal('navigator', {
      clipboard: {
        writeText: async () => {
          throw new Error('Permission denied');
        },
      },
    });
    const source = 'println("hello");\n';
    const host = await renderCopy(source);
    await act(async () => host.querySelector('button')!.click());
    expect(window.getSelection()?.toString()).toBe(source);
    expect(host.querySelector('button')?.textContent).toBe('Copy manually');
    expect(host.querySelector('[role="status"]')?.textContent).toBe(
      'Code selected. Copy it manually.',
    );
  });
});
