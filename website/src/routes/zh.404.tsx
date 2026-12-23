import { createFileRoute } from '@tanstack/react-router';
import Page from '../views/NotFound';
import { pageHead } from '../lib/head';

export const Route = createFileRoute('/zh/404')({
  head: () => pageHead('找不到这个页面', '返回 Carven 首页或打开入门教程。'),
  component: Page,
});
