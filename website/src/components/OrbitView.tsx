import { useEffect, useRef, useState } from 'react';
import { Pause, Play, RotateCcw } from 'lucide-react';
import { translate, type Locale } from '../lib/i18n';
import type { Orbit } from '../playground/scene';

const colors = ['#ffba75', '#7ff4db', '#c3afff', '#ff9dbe', '#9bcfff', '#fcf7ab'];

export default function OrbitView({ locale, orbit }: { locale: Locale; orbit: Orbit }) {
  const t = translate(locale);
  const [playing, setPlaying] = useState(
    () => !globalThis.matchMedia?.('(prefers-reduced-motion: reduce)').matches,
  );
  const viewport = useRef<HTMLDivElement>(null);
  const [visible, setVisible] = useState(typeof IntersectionObserver === 'undefined');
  const phase = useRef(0);
  const tracks = useRef<SVGGElement>(null);
  const slider = useRef<HTMLInputElement>(null);
  const { points, trails, period_ms } = orbit;

  function draw(progress: number) {
    phase.current = progress;
    if (slider.current) slider.current.value = String(Math.round(progress * 1000));
    const count = points.length;
    const position = (time: number) => {
      const offset = (time % 1) * count;
      const i = Math.floor(offset);
      const a = points[i]!;
      const b = points[(i + 1) % count]!;
      return [a.x + (b.x - a.x) * (offset - i), a.y + (b.y - a.y) * (offset - i)];
    };
    Array.from(tracks.current!.children).forEach((track, index) => {
      const time = 1 + progress + index / trails;
      const [x, y] = position(time);
      track.lastElementChild!.setAttribute('transform', `translate(${x} ${y})`);
      const tail = Array.from({ length: 22 }, (_, i) => position(time - i / 360).join(','));
      track.firstElementChild!.setAttribute('points', tail.join(' '));
    });
  }

  useEffect(() => {
    if (!viewport.current || typeof IntersectionObserver === 'undefined') return;
    const observer = new IntersectionObserver((entries) => {
      setVisible(!!entries.at(-1)?.isIntersecting);
    });
    observer.observe(viewport.current);
    return () => observer.disconnect();
  }, []);

  useEffect(() => {
    const preference = globalThis.matchMedia?.('(prefers-reduced-motion: reduce)');
    const pause = () => {
      if (preference?.matches) setPlaying(false);
    };
    preference?.addEventListener('change', pause);
    return () => preference?.removeEventListener('change', pause);
  }, []);

  useEffect(() => {
    draw(phase.current);
    if (!playing || !visible) return;
    let previous = performance.now();
    let frame: number;
    function tick(now: number) {
      const elapsed = Math.min(100, Math.max(0, now - previous));
      previous = now;
      draw((phase.current + elapsed / period_ms) % 1);
      frame = requestAnimationFrame(tick);
    }
    frame = requestAnimationFrame(tick);
    return () => cancelAnimationFrame(frame);
  }, [orbit, playing, visible]);

  return (
    <div className="orbit" ref={viewport}>
      <svg
        viewBox="-1.35 -1.1 2.7 2.2"
        role="img"
        aria-label={t(
          '由 Carven 计算的光点轨迹',
          'Path of the moving lights, calculated by Carven',
        )}
      >
        <g fill="none" stroke="#94b7ca" opacity=".22" strokeWidth=".004">
          {[0.25, 0.5, 0.75, 1].map((r) => (
            <circle key={r} r={r} strokeDasharray=".012 .023" />
          ))}
          <path d="M-1.17 0 H1.17 M0 -1.02 V1.02" />
        </g>
        <g transform="scale(1 -1)">
          <polygon
            points={points.map((p) => `${p.x},${p.y}`).join(' ')}
            fill="none"
            stroke="#8ac6d9"
            strokeWidth=".009"
            strokeLinejoin="round"
            opacity=".65"
          />
          <g ref={tracks}>
            {colors.slice(0, trails).map((color) => (
              <g key={color} fill={color}>
                <polyline
                  fill="none"
                  stroke={color}
                  opacity=".88"
                  strokeLinecap="round"
                  strokeLinejoin="round"
                  strokeWidth=".017"
                />
                <g>
                  <circle r=".115" opacity=".08" />
                  <circle r=".065" opacity=".24" />
                  <circle r=".032" />
                  <circle r=".016" fill="white" />
                </g>
              </g>
            ))}
          </g>
        </g>
      </svg>
      <div className="orbit-controls">
        <button
          type="button"
          onClick={() => setPlaying(!playing)}
          aria-label={playing ? t('暂停', 'Pause') : t('播放', 'Play')}
        >
          {playing ? <Pause size={17} /> : <Play size={17} />}
        </button>
        <input
          type="range"
          aria-label={t('播放位置', 'Playback position')}
          min={0}
          max={1000}
          defaultValue={0}
          ref={slider}
          onInput={(e) => {
            setPlaying(false);
            draw(Number(e.currentTarget.value) / 1000);
          }}
        />
        <button type="button" aria-label={t('回到起点', 'Rewind')} onClick={() => draw(0)}>
          <RotateCcw size={17} />
        </button>
      </div>
    </div>
  );
}
