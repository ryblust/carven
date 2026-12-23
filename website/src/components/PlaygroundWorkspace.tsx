import { useEffect, useRef, useState, type CSSProperties, type ReactNode } from 'react';
import { translate, type Locale } from '../lib/i18n';

const initialSplit = 58;

export default function PlaygroundWorkspace({
  locale,
  editor,
  results,
}: {
  locale: Locale;
  editor: ReactNode;
  results: ReactNode;
}) {
  const t = translate(locale);
  const [preferred, setPreferred] = useState(initialSplit);
  const [width, setWidth] = useState(Infinity);
  const [dragging, setDragging] = useState(false);
  const workspace = useRef<HTMLDivElement>(null);
  const drag = useRef<{ pointer: number; x: number; split: number } | null>(null);
  // Leave room for the editor with its file tree and for the results toolbar.
  const minimum = Math.min(initialSplit, Math.max(25, Math.ceil((480 / width) * 100)));
  const maximum = Math.max(initialSplit, Math.min(75, Math.floor(100 - (360 / width) * 100)));
  const clamp = (value: number) => Math.max(minimum, Math.min(maximum, value));
  const split = clamp(preferred);

  useEffect(() => {
    if (!workspace.current || typeof ResizeObserver === 'undefined') return;
    const observer = new ResizeObserver(([entry]) => {
      if (entry) setWidth(entry.contentRect.width);
    });
    observer.observe(workspace.current);
    return () => observer.disconnect();
  }, []);

  return (
    <div
      ref={workspace}
      className="playground-workspace"
      data-dragging={dragging || undefined}
      style={{ '--playground-split': `${split}%` } as CSSProperties}
    >
      {editor}
      <div
        className="playground-divider"
        role="separator"
        tabIndex={0}
        aria-label={t('调整源码和结果的宽度', 'Resize source and results')}
        aria-orientation="vertical"
        aria-controls="playground-source-pane playground-results-pane"
        aria-valuemin={minimum}
        aria-valuemax={maximum}
        aria-valuenow={Math.round(split)}
        aria-valuetext={t(`源码占 ${Math.round(split)}%`, `Source width ${Math.round(split)}%`)}
        title={t(
          '拖动分隔条或按左右键调整宽度，双击恢复默认宽度。',
          'Drag or use the arrow keys to resize. Double-click to reset.',
        )}
        onPointerDown={(event) => {
          if (event.button !== 0) return;
          event.preventDefault();
          event.currentTarget.focus();
          event.currentTarget.setPointerCapture(event.pointerId);
          drag.current = { pointer: event.pointerId, x: event.clientX, split };
          setDragging(true);
        }}
        onPointerMove={(event) => {
          const current = drag.current;
          const span = workspace.current?.clientWidth;
          if (current?.pointer !== event.pointerId || !span) return;
          setPreferred(clamp(current.split + ((event.clientX - current.x) / span) * 100));
        }}
        onPointerUp={(event) => {
          if (drag.current?.pointer !== event.pointerId) return;
          event.currentTarget.releasePointerCapture(event.pointerId);
          drag.current = null;
          setDragging(false);
        }}
        onLostPointerCapture={() => {
          drag.current = null;
          setDragging(false);
        }}
        onDoubleClick={() => setPreferred(initialSplit)}
        onKeyDown={(event) => {
          const step = event.shiftKey ? 10 : 2;
          const next = {
            ArrowLeft: split - step,
            ArrowRight: split + step,
            Home: minimum,
            End: maximum,
          }[event.key];
          if (next === undefined) return;
          event.preventDefault();
          setPreferred(clamp(next));
        }}
      />
      {results}
    </div>
  );
}
