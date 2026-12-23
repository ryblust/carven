import { createFileRoute } from '@tanstack/react-router';
import { pageHead } from '../lib/head';
import Design from '../views/Design';

export const Route = createFileRoute('/zh/design')({
  head: () =>
    pageHead(
      '设计与原理',
      '了解 Carven 的设计原则，看看编译器如何检查程序、执行代码和生成 C++。',
      '/zh/design/',
    ),
  component: () => <Design locale="zh" />,
});
