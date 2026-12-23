import { createFileRoute } from '@tanstack/react-router';
import { pageHead } from '../lib/head';
import Home from '../views/Home';

export const Route = createFileRoute('/zh/')({
  head: () =>
    pageHead(
      undefined,
      '直接运行 Carven 脚本，构建原生程序，或生成 C++20 代码接入现有项目。',
      '/zh/',
    ),
  component: () => <Home locale="zh" />,
});
