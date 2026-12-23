// @vitest-environment jsdom
import {
  createMemoryHistory,
  createRootRoute,
  createRouter,
  RouterProvider,
} from '@tanstack/react-router';
import { act } from 'react';
import { createRoot, type Root } from 'react-dom/client';
import { afterEach, expect, it, vi } from 'vitest';
import Home from '../src/views/Home';
import { ExecutionSession } from '../src/playground/client';
import type { ExecutionResult } from '../src/playground/protocol';
import greeting from '../src/content/hero.cv?raw';
import { orbitSource } from '../src/playground/orbit-example';

let root: Root;
async function mount() {
  vi.stubGlobal('IS_REACT_ACT_ENVIRONMENT', true);
  vi.spyOn(window, 'scrollTo').mockImplementation(() => {});
  const router = createRouter({
    routeTree: createRootRoute({ component: () => <Home locale="en" /> }),
    history: createMemoryHistory(),
    trailingSlash: 'always',
  });
  await router.load();
  const host = document.createElement('div');
  document.body.append(host);
  root = createRoot(host);
  await act(() => root.render(<RouterProvider router={router} />));
  return host;
}

afterEach(async () => {
  await act(() => root.unmount());
  document.body.replaceChildren();
  vi.restoreAllMocks();
  vi.unstubAllGlobals();
});

it('links to the lesson, installer and Playground without starting the compiler', async () => {
  const run = vi.spyOn(ExecutionSession.prototype, 'run');
  const host = await mount();
  expect(host.querySelector('.home-intro .button')?.getAttribute('href')).toBe(
    '/learn/first-program/',
  );
  expect(host.querySelector('.home-start .button')?.getAttribute('href')).toBe(
    '/reference/install/',
  );
  expect(host.querySelector('.home-intro .text-link')?.getAttribute('href')).toBe('/playground/');
  expect(host.querySelector('#hero-main code')?.textContent).toBe(greeting.trimEnd());
  expect(run).not.toHaveBeenCalled();
  if (import.meta.env.MODE === 'reader') {
    expect(host.querySelector('.greeting-actions')).toBeNull();
    expect(host.querySelector('.language-workflow')).not.toBeNull();
  }
});

it.skipIf(import.meta.env.MODE === 'reader')(
  'lets an explicit run finish before sampling the orbit',
  async () => {
    const reply = Promise.withResolvers<ExecutionResult>();
    const run = vi
      .spyOn(ExecutionSession.prototype, 'run')
      .mockReturnValueOnce(reply.promise)
      .mockRejectedValue(new Error('offline'));
    const host = await mount();
    expect(host.querySelector('.home-orbit a')?.getAttribute('href')).toBe(
      '/playground/#example=orbit',
    );
    const click = (selector: string) =>
      act(() => host.querySelector<HTMLButtonElement>(selector)!.click());
    await click('.greeting-actions button');
    await click('.orbit-wait button');
    await act(async () => {
      await new Promise((resolve) => setTimeout(resolve, 160));
    });
    expect(run).toHaveBeenCalledTimes(1);
    expect(run.mock.calls[0]?.slice(1, 3)).toEqual([greeting, 'run']);
    await act(() =>
      reply.resolve({
        stdout: 'Hello, World!\n',
        stderr: '',
        exitCode: 0,
        durationMs: 1,
        truncated: false,
        artifacts: [],
      }),
    );
    expect(host.querySelector('.language-actions samp')?.textContent).toBe('Hello, World!');
    await vi.waitFor(async () => {
      await act(async () => {});
      expect(host.querySelector('.home-orbit-error')?.textContent).toContain('Try again');
    });
    expect(run.mock.calls[1]?.slice(1, 3)).toEqual([orbitSource, 'call']);
    expect(host.querySelector('.orbit-wait button')).not.toBeNull();
  },
);
