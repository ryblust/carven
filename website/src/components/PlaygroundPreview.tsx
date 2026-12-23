import { translate, type Locale } from '../lib/i18n';
import type { ExecutionResult } from '../playground/protocol';

export interface Quote {
  subtotal: number;
  saved: number;
  total: number;
}

export function readQuote(result: ExecutionResult): Quote | undefined {
  const file = result.artifacts.find((item) => item.path === 'host-result.json');
  if (!file) return;
  try {
    const value: unknown = JSON.parse(file.content);
    if (
      typeof value === 'object' &&
      value !== null &&
      ['subtotal', 'saved', 'total'].every(
        (key) => key in value && Number.isSafeInteger((value as Record<string, unknown>)[key]),
      )
    )
      return value as Quote;
  } catch {
    /* An incompatible function result is not an order quote. */
  }
}

export default function PlaygroundPreview({
  locale,
  price,
  percent,
  onPrice,
  onPercent,
  quote,
  busy,
  error,
  hosting,
  pendingSource = false,
}: {
  locale: Locale;
  price: number;
  percent: number;
  onPrice: (value: number) => void;
  onPercent: (value: number) => void;
  quote?: Quote;
  busy: boolean;
  error?: string;
  hosting?: ExecutionResult['hosting'];
  pendingSource?: boolean;
}) {
  const t = translate(locale);
  const amount = (value: number) => (value / 100).toFixed(2);
  return (
    <div className="playground-preview">
      <div className="playground-preview-heading">
        <h2>{t('订单明细', 'Order summary')}</h2>
        <p>
          {t(
            '调整金额或折扣即可查看新价格。修改代码后，点击「更新预览」应用新规则。',
            'The total updates as you change the amount or discount. After editing the code, choose Update preview to apply your changes.',
          )}
        </p>
      </div>
      <div className="playground-order-inputs">
        <label>
          {t('订单金额（分）', 'Order amount (cents)')}
          <input
            type="number"
            min="0"
            max="1000000"
            step="100"
            value={price}
            onChange={(event) => {
              const value = event.target.valueAsNumber;
              if (Number.isInteger(value) && value >= 0 && value <= 1000000) onPrice(value);
            }}
          />
        </label>
        <label>
          {t('折扣', 'Discount')} <span>{percent}%</span>
          <input
            type="range"
            min="0"
            max="100"
            step="5"
            value={percent}
            onChange={(event) => onPercent(Number(event.target.value))}
          />
        </label>
      </div>
      <div className="playground-receipt" aria-live="polite" aria-busy={busy}>
        <div>
          <span>{t('原价', 'Subtotal')}</span>
          <strong>{quote ? amount(quote.subtotal) : '—'}</strong>
        </div>
        <div>
          <span>{t('优惠', 'Savings')}</span>
          <strong>{quote ? amount(quote.saved) : '—'}</strong>
        </div>
        <div className="playground-order-total">
          <span>{t('应付', 'Total')}</span>
          <strong>{quote ? amount(quote.total) : '—'}</strong>
        </div>
        <p>
          {quote
            ? hosting?.status === 'retained'
              ? t(
                  `仍按上一版规则计算 · 版本 ${hosting.revision}`,
                  `Using the previous rule · version ${hosting.revision}`,
                )
              : pendingSource
                ? t(
                    `尚未应用新规则 · 版本 ${hosting?.revision ?? 1}`,
                    `Source changes not applied · version ${hosting?.revision ?? 1}`,
                  )
                : t(
                    `由 pricing.cv 中的 quote 返回 · 版本 ${hosting?.revision ?? 1}`,
                    `Returned by quote in pricing.cv · version ${hosting?.revision ?? 1}`,
                  )
            : t('正在计算价格…', 'Calculating the total…')}
        </p>
      </div>
      <p className="playground-preview-contract">
        <code>quote(price, percent) → Quote</code>
      </p>
      <p className="playground-preview-tip">
        {t(
          '选择「测试结果」，点击「测试」，看看新的计算规则能否通过测试。',
          'To check your rule, choose Tests and click Test.',
        )}
      </p>
      {error && (
        <pre className="playground-preview-error" role="alert">
          {error}
        </pre>
      )}
      {hosting?.diagnostics && (
        <div className="playground-reload-error" role="status">
          <strong>
            {hosting.status === 'unavailable'
              ? t('暂时无法计算价格', 'Cannot calculate the total yet')
              : t(
                  '新规则未通过检查。调整金额或折扣时，仍按上一版规则计算。',
                  'The new rule failed its checks. The previous rule still applies when you change the inputs.',
                )}
          </strong>
          <pre>{hosting.diagnostics}</pre>
        </div>
      )}
    </div>
  );
}
