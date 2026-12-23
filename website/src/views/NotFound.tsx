import { localeOf, localizedPath, translate } from '../lib/i18n';
import { Link, useLocation } from '@tanstack/react-router';

export default function NotFound() {
  const pathname = useLocation({
    select: (location) => location.pathname,
  });
  const locale = localeOf(pathname);
  const t = translate(locale);

  return (
    <div className="error-page container">
      <p className="intro-label">404</p>
      <h1>{t('找不到这个页面', 'Page not found')}</h1>
      <p>
        {t(
          '请检查网址。你也可以返回首页或直接打开 Carven 教程。',
          'Check the address, return home, or open the Carven tutorial.',
        )}
      </p>
      <div className="hero-actions">
        <Link className="button button-primary" to={localizedPath('/', locale)}>
          {t('返回首页', 'Return home')}
        </Link>
        <Link className="text-link" to={localizedPath('/learn/', locale)}>
          {t('打开教程 →', 'Open tutorial →')}
        </Link>
      </div>
    </div>
  );
}
