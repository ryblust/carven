import { createFileRoute } from '@tanstack/react-router';
import { pageHead } from '../lib/head';
import Design from '../views/Design';

export const Route = createFileRoute('/design')({
  head: () =>
    pageHead(
      'Design & principles',
      'Explore Carven’s design principles and see how the compiler checks programs, runs code, and generates C++.',
      '/design/',
    ),
  component: () => <Design locale="en" />,
});
