import SceneCanvas from './SceneCanvas';
import { translate, type Locale } from '../lib/i18n';
import type { ExecutionResult } from '../playground/protocol';
import OrbitView from './OrbitView';
import type { Orbit, Scene } from '../playground/scene';

export default function PlaygroundScene({
  locale,
  scene,
  orbit,
  level,
  onLevel,
  selected,
  onSelect,
  hosting,
  pendingSource = false,
  error,
}: {
  locale: Locale;
  scene?: Scene | Orbit;
  orbit: boolean;
  level: number;
  onLevel: (value: number) => void;
  selected: number;
  onSelect: (id: number) => void;
  hosting?: ExecutionResult['hosting'];
  pendingSource?: boolean;
  error?: string;
}) {
  const t = translate(locale);
  return (
    <div className="playground-preview playground-scene">
      {!orbit && (
        <div className="playground-preview-heading">
          <p>
            {t(
              '拖动滑杆或点按图表，观察各组件如何响应。',
              'Move the slider or select the chart to see how the components respond.',
            )}
          </p>
        </div>
      )}

      <label className="scene-input">
        <span>
          {orbit ? t('振幅', 'Amplitude') : t('输入值', 'Input value')} <output>{level}%</output>
        </span>
        <input
          type="range"
          min="0"
          max="100"
          step="1"
          value={level}
          onChange={(event) => onLevel(Number(event.target.value))}
        />
      </label>

      {scene && 'points' in scene ? (
        <OrbitView locale={locale} orbit={scene} />
      ) : scene ? (
        <SceneCanvas locale={locale} scene={scene} selected={selected} onSelect={onSelect} />
      ) : (
        <p className="scene-empty">
          {orbit
            ? t('正在计算轨迹…', 'Sampling the orbit…')
            : t('正在加载组件…', 'Loading components…')}
        </p>
      )}

      <p className="scene-status" role="status">
        {pendingSource && !error && !hosting?.diagnostics
          ? t(
              '正在检查代码，仍可操作当前预览。',
              'You can use the preview while Carven checks your changes.',
            )
          : scene
            ? error
              ? t('保留上次有效画面', 'Keeping the last valid view')
              : hosting?.status === 'retained'
                ? t(
                    `正在显示上一版 · 版本 ${hosting.revision}`,
                    `Showing the previous version · version ${hosting.revision}`,
                  )
                : orbit && 'points' in scene
                  ? t(
                      `${scene.points.length} 个采样点 · 周期 ${scene.period_ms / 1000} 秒 · 版本 ${hosting?.revision ?? 1}`,
                      `${scene.points.length} samples · ${scene.period_ms / 1000} s per lap · version ${hosting?.revision ?? 1}`,
                    )
                  : t(
                      `组件已更新 · 版本 ${hosting?.revision ?? 1}`,
                      `Components updated · version ${hosting?.revision ?? 1}`,
                    )
            : orbit
              ? ''
              : t(
                  '选择组件，或调整输入值来探索预览。',
                  'Select a component or change the input value to explore the preview.',
                )}
      </p>
      <p className="playground-preview-tip">
        {orbit
          ? t(
              '试试把 y 坐标公式中的减号改成加号。曲线会变化，光点会从原来的进度继续运动。',
              'Change the minus sign in the formula for y to a plus. The curve updates without restarting the animation.',
            )
          : t(
              '试着修改组件顺序或列数，再选择「测试结果」运行内联测试。',
              'Reorder the components or change the column count. Choose Tests to run the inline tests.',
            )}
      </p>

      {error && (
        <div className="playground-reload-error" role="status">
          <strong>{t('视图未更新', 'View not updated')}</strong>
          <pre>{error}</pre>
        </div>
      )}
      {hosting?.diagnostics && (
        <div className="playground-reload-error" role="status">
          <strong>
            {hosting.status === 'unavailable'
              ? t('还没有可用的实现', 'No valid implementation yet')
              : t(
                  '代码未通过检查，预览仍显示上一版。',
                  'The code failed its checks. The preview still shows the previous version.',
                )}
          </strong>
          <pre>{hosting.diagnostics}</pre>
        </div>
      )}
    </div>
  );
}
