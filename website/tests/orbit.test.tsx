// @vitest-environment jsdom

import { act } from 'react';
import { createRoot } from 'react-dom/client';
import { expect, it, vi } from 'vitest';
import OrbitView from '../src/components/OrbitView';

it('suspends the offscreen orbit without overriding the selected position or motion preference', async () => {
  const host = document.createElement('div');
  const root = createRoot(host);
  let viewport: (visible: boolean) => void;
  let frame: FrameRequestCallback | undefined;
  let now = 0;
  const preference = Object.assign(new EventTarget(), { matches: false });
  vi.stubGlobal('IS_REACT_ACT_ENVIRONMENT', true);
  vi.stubGlobal('matchMedia', () => preference);
  vi.stubGlobal(
    'IntersectionObserver',
    class {
      constructor(change: (entries: { isIntersecting: boolean }[]) => void) {
        viewport = (isIntersecting) => change([{ isIntersecting }]);
      }
      observe() {}
      disconnect() {}
    },
  );
  vi.stubGlobal('requestAnimationFrame', (callback: FrameRequestCallback) => {
    frame = callback;
    return 1;
  });
  vi.stubGlobal('cancelAnimationFrame', () => {
    frame = undefined;
  });
  vi.spyOn(performance, 'now').mockImplementation(() => now);
  const orbit = {
    points: [
      { x: 0, y: 0 },
      { x: 1, y: 0 },
      { x: 0, y: 1 },
    ],
    period_ms: 1000,
    trails: 1,
  };
  try {
    await act(() => root.render(<OrbitView locale="en" orbit={orbit} />));
    const position = host.querySelector('input')!;
    await act(() => viewport(true));
    frame!((now += 50));
    expect(position.value).toBe('50');
    await act(() => viewport(false));
    expect(frame).toBeUndefined();
    now += 1000;
    await act(() => viewport(true));
    frame!((now += 10));
    expect(position.value).toBe('60');

    await act(() => host.querySelector<HTMLButtonElement>('[aria-label="Pause"]')!.click());
    await act(() => viewport(false));
    await act(() => viewport(true));
    expect(frame).toBeUndefined();
    await act(() => host.querySelector<HTMLButtonElement>('[aria-label="Play"]')!.click());
    preference.matches = true;
    await act(() => {
      preference.dispatchEvent(new Event('change'));
    });
    expect(frame).toBeUndefined();
    expect(position.value).toBe('60');
  } finally {
    await act(() => root.unmount());
    vi.unstubAllGlobals();
    vi.restoreAllMocks();
  }
});
