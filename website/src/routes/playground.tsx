import { createFileRoute } from '@tanstack/react-router';
import { pageHead } from '../lib/head';
import Playground from '../views/Playground';

export const Route = createFileRoute('/playground')({
  head: () =>
    pageHead(
      'Playground',
      'Run and test Carven programs in your browser. Edit the code to change an animation, update a chart, or try a different pricing rule.',
      '/playground/',
    ),
  component: () => <Playground locale="en" />,
});
