import { Cause, Effect, Exit, ManagedRuntime, Semaphore } from 'effect';
import { relative, resolve } from 'node:path';
import type { Plugin } from 'vite';
import { generateContent } from './generate.ts';
import { ContentLive } from './live.ts';

export function contentPlugin(): Plugin {
  let dispose: (() => Promise<void>) | undefined;
  return {
    name: 'carven-content',
    apply: 'serve',
    async configureServer(server) {
      const runtime = ManagedRuntime.make(ContentLive);
      const serial = Semaphore.makeUnsafe(1);
      const controller = new AbortController();
      const contentDirectory = resolve(server.config.root, '../docs');
      const heroDirectory = resolve(server.config.root, 'src/content');
      const exampleDirectory = resolve(server.config.root, '../examples');

      const changed = (event: string, file: string) => {
        const path = relative(contentDirectory, file);
        if (
          !['add', 'change', 'unlink'].includes(event) ||
          ((path.startsWith('..') || (!path.endsWith('.md') && !path.endsWith('symbols.json'))) &&
            !['hero.cv', 'hero-build.cv'].includes(relative(heroDirectory, file)) &&
            (relative(exampleDirectory, file).startsWith('..') || !/\.(cv|log)$/.test(file)))
        )
          return;

        void runtime
          .runPromiseExit(
            generateContent(server.config.root).pipe(
              serial.withPermit,
              Effect.tap(() => Effect.sync(() => server.hot.send({ type: 'full-reload' }))),
            ),
            { signal: controller.signal },
          )
          .then((exit) => {
            if (Exit.isSuccess(exit) || Cause.hasInterruptsOnly(exit.cause)) return;
            const message = Cause.pretty(exit.cause);
            server.config.logger.error(message);
            if (!controller.signal.aborted) {
              server.hot.send({
                type: 'error',
                err: { message, stack: message, plugin: 'carven-content' },
              });
            }
          });
      };

      server.watcher.add([contentDirectory, heroDirectory, exampleDirectory]);
      server.watcher.on('all', changed);
      dispose = () => {
        server.watcher.off('all', changed);
        controller.abort();
        return runtime.dispose();
      };

      // Publish the current articles and hero source before serving.
      try {
        await runtime.runPromise(generateContent(server.config.root).pipe(serial.withPermit), {
          signal: controller.signal,
        });
      } catch (error) {
        const cleanup = dispose;
        dispose = undefined;
        await cleanup();
        throw error;
      }
    },
    async closeServer() {
      const cleanup = dispose;
      dispose = undefined;
      await cleanup?.();
    },
  };
}
