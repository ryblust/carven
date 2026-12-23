import { createFileRoute } from '@tanstack/react-router';
import { pageHead } from '../lib/head';
import Playground from '../views/Playground';

export const Route = createFileRoute('/zh/playground')({
  head: () =>
    pageHead(
      'Playground',
      '在浏览器中运行和测试 Carven 程序。修改代码，实时查看动画和图表的变化，或试试不同的计价规则。',
      '/zh/playground/',
    ),
  component: () => <Playground locale="zh" />,
});
