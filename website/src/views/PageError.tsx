import { localeOf, localizedPath, translate } from '../lib/i18n';
import { Link, useLocation, type ErrorComponentProps } from '@tanstack/react-router';

export default function PageError({ reset }: ErrorComponentProps) {
  const pathname = useLocation({
    select: (location) => location.pathname,
  });
  const locale = localeOf(pathname);
  const t = translate(locale);

  return (
    <div className="error-page container">
      <h1>{t('页面加载失败', 'Could not load this page')}</h1>
      <p>
        {t(
          '请重试。如果页面仍然无法打开，可以先返回首页。',
          'Try again. If the problem persists, return to the home page.',
        )}
      </p>
      <div className="hero-actions">
        <button type="button" className="button button-primary" onClick={reset}>
          {t('重试', 'Try again')}
        </button>
        <Link className="text-link" to={localizedPath('/', locale)}>
          {t('返回首页 →', 'Return home →')}
        </Link>
      </div>
    </div>
  );
}
