import { mkdtemp, mkdir, realpath, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { describe, expect, it, vi } from 'vitest';
import { createServer, type ViteDevServer } from 'vite';
import { contentPlugin } from '../scripts/content/vite';

const article = (body: string) => `# Guide\n\n${body}\n`;

async function fixture(initialBody?: string) {
  const root = join(
    await realpath(await mkdtemp(join(tmpdir(), 'carven-content-vite-'))),
    'website',
  );
  await mkdir(root);
  await mkdir(join(root, '../docs/zh'), { recursive: true });

  const writePair = async (name: string, body: string) => {
    await Promise.all(
      ['', 'zh/'].map((prefix) =>
        writeFile(join(root, '../docs', `${prefix}${name}.md`), article(body)),
      ),
    );
  };

  if (initialBody !== undefined) await writePair('guide', initialBody);
  const server = await createServer({
    root,
    configFile: false,
    plugins: [contentPlugin()],
    server: { middlewareMode: true, watch: null, ws: false },
    optimizeDeps: { noDiscovery: true, include: [] },
  });
  let readId = 0;

  const html = async (name: string) => {
    const file = join(
      root,
      'src/generated/articles',
      name.startsWith('zh/') ? 'zh/reference' : 'reference',
      `${name.split('/').at(-1)}.ts`,
    );
    const module = await import(/* @vite-ignore */ `${pathToFileURL(file).href}?read=${++readId}`);
    return module.default as string;
  };

  return { root, server, writePair, html };
}

async function change(server: ViteDevServer, event: string, file: string) {
  let message: unknown;
  const send = vi.spyOn(server.hot, 'send').mockImplementation((payload) => {
    message = payload;
  });
  try {
    server.watcher.emit('all', event, file);
    return await vi.waitFor(
      () => {
        expect(message).toBeDefined();
        return message;
      },
      { timeout: 5000 },
    );
  } finally {
    send.mockRestore();
  }
}

describe('content development output', { timeout: 15_000 }, () => {
  it('publishes current content on startup and regenerates it after a server restart', async () => {
    const { root, server, writePair, html } = await fixture('Content before startup.');
    let restarted: ViteDevServer | undefined;
    try {
      expect(await html('guide')).toContain('Content before startup.');
      expect(await html('zh/guide')).toContain('Content before startup.');
      await server.close();
      await writePair('guide', 'Current content before restart.');
      restarted = await createServer({
        root,
        configFile: false,
        plugins: [contentPlugin()],
        server: { middlewareMode: true, watch: null, ws: false },
        optimizeDeps: { noDiscovery: true, include: [] },
      });
      expect(await html('guide')).toContain('Current content before restart.');
      expect(await html('guide')).not.toContain('Content before startup.');
      expect(await html('zh/guide')).toContain('Current content before restart.');
    } finally {
      await restarted?.close();
      await server.close();
      await rm(join(root, '..'), { recursive: true, force: true });
    }
  });

  it('publishes authored additions, changes and removals before requesting a reload', async () => {
    const { root, server, writePair, html } = await fixture();
    try {
      await writePair('guide', 'Initial guide.');
      expect(await change(server, 'add', join(root, '../docs/guide.md'))).toEqual({
        type: 'full-reload',
      });
      expect(await html('guide')).toContain('Initial guide.');
      expect(await html('zh/guide')).toContain('Initial guide.');

      await writePair('guide', 'Updated guide.');
      expect(await change(server, 'change', join(root, '../docs/guide.md'))).toEqual({
        type: 'full-reload',
      });
      expect(await html('guide')).toContain('Updated guide.');
      expect(await html('guide')).not.toContain('Initial guide.');

      await writePair('second', 'Second guide.');
      await change(server, 'add', join(root, '../docs/second.md'));
      await Promise.all(
        ['', 'zh/'].map((prefix) => rm(join(root, '../docs', `${prefix}guide.md`))),
      );
      expect(await change(server, 'unlink', join(root, '../docs/guide.md'))).toEqual({
        type: 'full-reload',
      });
      expect(await html('second')).toContain('Second guide.');
      const { articles } = await import(
        /* @vite-ignore */ pathToFileURL(join(root, 'src/generated/manifest.ts')).href
      );
      expect(Object.keys(articles)).toEqual(
        expect.arrayContaining(['/reference/second/', '/zh/reference/second/']),
      );
      expect(articles).not.toHaveProperty('/reference/guide/');
      expect(articles).not.toHaveProperty('/zh/reference/guide/');
    } finally {
      await server.close();
      await rm(join(root, '..'), { recursive: true, force: true });
    }
  });

  it('reports an authored error without replacing content and reloads after a correction', async () => {
    const { root, server, writePair, html } = await fixture();
    const errors = vi.spyOn(server.config.logger, 'error').mockImplementation(() => {});
    try {
      await writePair('guide', 'Published guide.');
      await change(server, 'add', join(root, '../docs/guide.md'));
      await writeFile(join(root, '../docs/guide.md'), 'Missing title');
      expect(await change(server, 'change', join(root, '../docs/guide.md'))).toMatchObject({
        type: 'error',
        err: { message: expect.stringContaining('Missing title') },
      });
      expect(await html('guide')).toContain('Published guide.');

      await writePair('guide', 'Corrected guide.');
      expect(await change(server, 'change', join(root, '../docs/guide.md'))).toEqual({
        type: 'full-reload',
      });
      expect(await html('guide')).toContain('Corrected guide.');
    } finally {
      errors.mockRestore();
      await server.close();
      await rm(join(root, '..'), { recursive: true, force: true });
    }
  });
});
