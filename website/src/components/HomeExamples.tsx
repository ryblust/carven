import { Link } from '@tanstack/react-router';
import { ArrowRight, FlaskConical, Play, RotateCcw, Square } from 'lucide-react';
import { useEffect, useRef, useState } from 'react';
import greeting from '../content/hero.cv?raw';
import { localizedPath, translate, type Locale } from '../lib/i18n';
import { href } from '../lib/site';
import type { ExecutionSession } from '../playground/client';
import { LatestTask } from '../playground/latest-task';
import { orbitExample, orbitProgram, pointSource } from '../playground/orbit-example';
import { readOrbit, type Orbit } from '../playground/scene';
import OrbitView from './OrbitView';
import { UIIcon } from './UIIcon';
import '../styles/scene.css';

type Props = { locale: Locale; session: ExecutionSession };
const assets = href('/playground-assets/');

export function Greeting({ locale, session, onBusy }: Props & { onBusy: (busy: boolean) => void }) {
  const t = translate(locale);
  const [running, setRunning] = useState<'run' | 'test'>();
  const [output, setOutput] = useState('');

  async function execute(action: 'run' | 'test') {
    if (running) {
      session.cancel();
      return;
    }
    onBusy(true);
    setRunning(action);
    setOutput(t('正在加载编译器…', 'Loading compiler…'));
    try {
      const result = await session.run(assets, greeting, action, (phase) => {
        if (phase === 'running') setOutput(t('正在运行…', 'Running…'));
      });
      if (!result) setOutput(t('已停止', 'Stopped'));
      else if (result.exitCode !== 0)
        setOutput(result.stderr.trim() || t('运行失败', 'Execution failed'));
      else
        setOutput(
          action === 'test' ? t('greeting 测试通过', 'greeting passed') : result.stdout.trimEnd(),
        );
    } catch {
      setOutput(t('示例运行失败，请重试。', 'Could not run the example. Try again.'));
    } finally {
      onBusy(false);
      setRunning(undefined);
    }
  }

  return (
    <>
      <div className="greeting-actions">
        {(['run', 'test'] as const).map((action) => (
          <button
            key={action}
            type="button"
            disabled={!!running && action !== running}
            onClick={() => void execute(action)}
          >
            <UIIcon icon={running === action ? Square : action === 'run' ? Play : FlaskConical} />
            {running === action
              ? t('停止', 'Stop')
              : action === 'run'
                ? t('运行', 'Run')
                : t('测试', 'Test')}
          </button>
        ))}
      </div>
      <samp role="status">
        {output ||
          t(
            '在浏览器里运行 main.cv，或执行名为 greeting 的测试。',
            'Run main.cv or run the greeting test in your browser.',
          )}
      </samp>
    </>
  );
}

export function HomeOrbit({ locale, session, paused }: Props & { paused: boolean }) {
  const t = translate(locale);
  const stage = useRef<HTMLDivElement>(null);
  const [tasks] = useState(() => new LatestTask());
  const [requested, setRequested] = useState(false);
  const [formula, setFormula] = useState(pointSource);
  const [strength, setStrength] = useState(60);
  const [orbit, setOrbit] = useState<Orbit>();
  const [error, setError] = useState('');

  useEffect(() => {
    if (
      requested ||
      orbit ||
      error ||
      !stage.current ||
      typeof IntersectionObserver === 'undefined'
    )
      return;
    const observer = new IntersectionObserver(
      ([entry]) => {
        if (entry?.isIntersecting && entry.intersectionRatio >= 0.5) setRequested(true);
      },
      { threshold: 0.5 },
    );
    observer.observe(stage.current);
    return () => observer.disconnect();
  }, [requested, orbit, error]);

  useEffect(() => {
    // An explicit Run or Test takes priority over a scheduled preview.
    if (!requested || paused) return;
    tasks.schedule(async (current) => {
      const source = orbitProgram(formula);
      try {
        const result = await session.run(assets, source, 'call', undefined, {
          entry: orbitExample.previewEntry,
          call: { name: 'orbit', arguments: [strength] },
        });
        if (!current() || !result) return;
        setRequested(false);
        const value = result.exitCode === 0 ? readOrbit(result) : undefined;
        if (value) setOrbit(value);

        setError(
          result.hosting?.diagnostics ||
            result.stderr ||
            (value
              ? ''
              : t(
                  '请检查坐标是否在 −1000 到 1000 之间。',
                  'Check that coordinates stay between −1000 and 1000.',
                )),
        );
      } catch {
        if (current()) {
          setRequested(false);
          setError(t('无法运行轨迹示例，请重试。', 'Could not run the example. Try again.'));
        }
      }
    }, 120);
    return () => tasks.cancel();
  }, [requested, paused, formula, strength, locale, session, tasks]);

  return (
    <section className="container home-orbit" aria-labelledby="orbit-title">
      <header className="home-section-head">
        <p className="eyebrow">{t('实时示例', 'Live example')}</p>
        <h2 id="orbit-title">{t('用代码画出运动轨迹', 'Draw a curve with code')}</h2>
        <p>
          {t(
            '拖动滑块调整振幅，或把 y 坐标公式中的减号改成加号。Carven 会重新计算轨迹，动画从当前进度继续播放。',
            'Drag the slider to change the amplitude, or replace - with + in the line that computes y. Carven recalculates the curve without restarting the animation.',
          )}
        </p>
      </header>
      <div className="orbit-editor">
        <div className="orbit-editor-head">
          <label htmlFor="home-point">orbit.cv · point</label>
          <button
            type="button"
            onClick={() => {
              setFormula(pointSource);
              setStrength(60);
              setRequested(true);
            }}
          >
            <UIIcon icon={RotateCcw} />
            {t('重置', 'Reset')}
          </button>
        </div>
        <textarea
          id="home-point"
          rows={9}
          spellCheck={false}
          autoCapitalize="none"
          autoCorrect="off"
          value={formula}
          onChange={(e) => {
            setFormula(e.target.value);
            setRequested(true);
          }}
        />
      </div>
      <div className="orbit-stage" ref={stage}>
        {orbit ? (
          <OrbitView locale={locale} orbit={orbit} />
        ) : (
          <div className="orbit orbit-wait">
            {requested && !error ? (
              <span role="status">{t('正在计算轨迹…', 'Calculating the curve…')}</span>
            ) : (
              <button
                type="button"
                className="button"
                onClick={() => {
                  setError('');
                  setRequested(true);
                }}
              >
                <UIIcon icon={Play} />
                {t('绘制轨迹', 'Draw the curve')}
              </button>
            )}
          </div>
        )}
        <label className="scene-input">
          <span>
            {t('振幅', 'Amplitude')}
            <output>{strength}%</output>
          </span>
          <input
            type="range"
            min={0}
            max={100}
            value={strength}
            onChange={(e) => {
              setStrength(Number(e.target.value));
              setRequested(true);
            }}
          />
        </label>
      </div>
      {error && (
        <div className="home-orbit-error" role="status">
          {orbit && t('画面仍显示上一次的轨迹。', 'The previous curve is still visible.')}
          <pre>{error}</pre>
        </div>
      )}
      <Link
        className="text-link"
        to={localizedPath('/playground/', locale)}
        hash={`example=${orbitExample.id}`}
      >
        {t('在 Playground 中打开原始示例', 'Open the original example in the Playground')}{' '}
        <UIIcon icon={ArrowRight} />
      </Link>
    </section>
  );
}
