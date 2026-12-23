import { createFileRoute } from '@tanstack/react-router';
import Home from '../views/Home';
import { pageHead } from '../lib/head';
export const Route = createFileRoute('/')({
  head: () =>
    pageHead(
      undefined,
      'Run Carven scripts directly, build native programs, and generate C++20 code for your existing projects.',
      '/',
    ),
  component: () => <Home locale="en" />,
});
