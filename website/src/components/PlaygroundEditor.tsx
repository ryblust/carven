import { useEffectEvent, useImperativeHandle, useLayoutEffect, useRef, type Ref } from 'react';
import { EditorView, keymap } from '@codemirror/view';
import { isolateHistory } from '@codemirror/commands';
import { Annotation, Prec } from '@codemirror/state';
import { sourceEditorState } from '../playground/editor';
import { translate, type Locale } from '../lib/i18n';
import { diagnosticSelection, type DiagnosticLocation } from '../playground/diagnostics';

const externalSource = Annotation.define<boolean>();

export interface PlaygroundEditorHandle {
  reveal: (location: DiagnosticLocation) => boolean;
  selectAll: () => boolean;
}

export default function PlaygroundEditor({
  source,
  filename = 'main.cv',
  locale,
  onChange,
  onRun,
  ref,
}: {
  source: string;
  filename?: string;
  locale: Locale;
  onChange: (source: string) => void;
  onRun: () => void;
  ref?: Ref<PlaygroundEditorHandle>;
}) {
  const host = useRef<HTMLDivElement>(null);
  const view = useRef<EditorView | null>(null);
  const currentSource = useRef(source);
  const changed = useEffectEvent(onChange);
  const run = useEffectEvent(onRun);

  useLayoutEffect(() => {
    currentSource.current = source;
  }, [source]);

  useImperativeHandle(
    ref,
    () => ({
      selectAll() {
        const instance = view.current;
        if (!instance) return false;
        instance.dispatch({ selection: { anchor: 0, head: instance.state.doc.length } });
        instance.focus();

        return true;
      },
      reveal(location) {
        const instance = view.current;
        if (!instance) return false;
        if (instance.state.doc.toString() !== currentSource.current.replace(/\r\n?/g, '\n')) {
          return false;
        }
        const selection = diagnosticSelection(currentSource.current, location);
        if (!selection || selection.head > instance.state.doc.length) return false;
        instance.dispatch({
          selection,
          effects: EditorView.scrollIntoView(selection.anchor, { y: 'center' }),
        });
        instance.focus();

        return true;
      },
    }),
    [],
  );

  useLayoutEffect(() => {
    if (!host.current) return;
    const t = translate(locale);
    const instance = new EditorView({
      parent: host.current,
      state: sourceEditorState(currentSource.current, [
        EditorView.lineWrapping,
        EditorView.contentAttributes.of({
          id: 'playground-source',
          'aria-label': t(`${filename} 源码编辑器`, `${filename} source editor`),
          'aria-describedby': 'playground-editor-help',
          spellcheck: 'false',
          autocapitalize: 'off',
          autocorrect: 'off',
        }),
        Prec.highest(
          keymap.of([
            {
              key: 'Mod-Enter',
              run: () => {
                run();
                return true;
              },
            },
          ]),
        ),
        EditorView.updateListener.of((update) => {
          if (
            update.transactions.some(
              (transaction) => transaction.docChanged && !transaction.annotation(externalSource),
            )
          )
            changed(update.state.doc.toString());
        }),
      ]),
    });
    view.current = instance;

    return () => {
      instance.destroy();
      view.current = null;
    };
  }, [locale, filename]);

  useLayoutEffect(() => {
    const instance = view.current;
    if (instance && instance.state.doc.toString() !== source.replace(/\r\n?/g, '\n')) {
      // An explicit reset is an undoable edit. Ordinary typing already lives in
      // CodeMirror's state and must not replace the document or its history.
      instance.dispatch({
        changes: { from: 0, to: instance.state.doc.length, insert: source },
        selection: { anchor: 0 },
        scrollIntoView: true,
        annotations: [isolateHistory.of('full'), externalSource.of(true)],
      });
    }
  }, [source]);

  return <div ref={host} className="playground-code-editor" />;
}
