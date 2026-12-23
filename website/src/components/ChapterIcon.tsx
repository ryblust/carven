import {
  BookCheck,
  Calculator,
  type LucideIcon,
  Tags,
  Wrench,
  ListChecks,
  Map,
  Handshake,
  Server,
  Languages,
  ChartColumn,
  CaseSensitive,
  Cpu,
  Orbit,
  ScanEye,
  ListOrdered,
  Columns3,
  Database,
  Hammer,
  Package,
  Search,
  Download,
  Folders,
  Play,
  ListMinus,
  Brush,
  SquareTerminal,
  FolderCog,
  HardDrive,
  Link,
  Route,
  Network,
  Blocks,
  Timer,
  Terminal,
  Workflow,
  Binary,
  ChartSpline,
  Scan,
  FileSearch,
  Clock,
  Type,
  Boxes,
  ArrowLeftRight,
  Hourglass,
  TestTube,
} from 'lucide-react';

const topics: Record<string, LucideIcon> = {
  'entry-testing': BookCheck,
  'standard/values': Calculator,
  tokens: Tags,
  development: Wrench,
  conventions: ListChecks,
  roadmap: Map,
  contracts: Handshake,
  hosting: Server,
  language: Languages,
  analysis: ChartColumn,
  ascii: CaseSensitive,
  compiler: Cpu,
  core: Orbit,
  meta: ScanEye,
  order: ListOrdered,
  parallel: Columns3,
  data: Database,
  tools: Hammer,
  artifacts: Package,
  inspect: Search,
  install: Download,
  projects: Folders,
  'build-actions': Play,
  'build-arguments': ListMinus,
  'build-clean': Brush,
  'build-command': SquareTerminal,
  'build-project': FolderCog,
  'compiler-installation': HardDrive,
  'compiler-link': Link,
  'compiler-path': Route,
  'compiler-paths': Network,
  'compiler-providers': Blocks,
  'compiler-timing': Timer,
  'io-terminal': Terminal,
  'process-jobs': Workflow,
  'simd-bytes': Binary,
  'simd-floats': ChartSpline,
  'simd-scan': Scan,
  'compiler/analysis': FileSearch,
  'standard/async': Clock,
  'standard/text': Type,
  'standard/collections': Boxes,
  'standard/io': ArrowLeftRight,
  'api/async': Hourglass,
  'api/testing': TestTube,
};

// Deliberately drawn curves and uneven endpoints keep these small pen sketches crisp.
// Shared subjects use the same mark in all three documentation sections.
const check =
  'M6.7 12.1q1.8 1.3 3.1 3.2Q14 10.8 17.5 7.9M20.9 8.7C17.8-1.1 3.1 1.2 2.6 11.4S15.4 25.6 20.4 17q1.7-2.8 1-5.8';
const terminal =
  'M3.1 4.5Q12 3.6 21 4.2l-.6 15.5q-9.2.9-17.5.1ZM3.2 8.8q9.1.5 17.4-.2M7 12.2l3.1 2.7-3.3 2.4m7.1.1 3.7-.2';
const failures =
  'M9.7 7.4l3.6-3.2c4.7-4.2 11 2.3 6.9 6.8l-4.1 4q-3.9 3.6-7-.4M14 16.3l-3.3 3.1C6.2 23.6-.2 17.2 4.2 13l4-3.8q3.9-3.5 7 .1';
const constants =
  'M11.7 2.2q1.7 7.4 9.6 9.6-7.7 2.1-9.2 10Q10.2 14 2.3 12q7.7-2.1 9.4-9.8ZM18.4 3.1l1.2-1m.5 4 1.8-.4';
const symbols: Record<string, string> = {
  reference:
    'M12 6.3Q8.5 3.5 2.8 4.8l.5 14.7q5-1.2 8.9 1.8 3.6-3.2 8.7-2.4l.3-14.8q-5.6-.6-9.2 2.2Zm0 0 .2 15M5.7 8.7l3.2.5m6.4-.4 3.1-.6',
  learn:
    'M2.5 8.6 12 3.4l9.5 5-9.4 5.2ZM6.1 11q-.5 3.3.3 6.3 5.5 4.1 11.2-.2l.1-6M21.4 8.6l-.2 9.1m-1.2 2 1.2-2 1.2 2.1',
  design:
    'M4.2 18.8 5.4 14 16.7 2.8l4.5 4.6L9.6 18.7l-5.4 1.1ZM5.6 14.3l3.8 4M14.7 5l4.2 4.1M3.7 22q7.9-.6 16.3-.2',
  library:
    'M3.4 4.3l4.1-.1-.2 16.4-4.4-.2ZM10 3.2l4.2.2-.1 17.1-4.2-.1ZM16.7 5.1l3.9-.7 2.2 15.7-4 .6ZM3.3 8.4l3.9.1m2.9-.8 3.8.2m3.6 1.3 3.5-.5',
  reflection:
    'M3.2 4.1l9.4.2-.2 12.1-9.3-.2ZM6.1 7.5l3.3.1m-3.4 3.2 3.2-.1M13.8 12.7a4.3 4.3 0 1 1 6.2 5.9 4.3 4.3 0 0 1-6.2-5.9Zm6.3 6.1 2.1 2.5',
  types: 'M3.5 5q8.4-.8 17-.2M11.7 5q.7 7.6.1 15.4M8.4 20.3l7.1-.4M3.4 4.4l.1 2.5m17-2.8-.2 2.5',
  lexical:
    'M7.6 5.3Q4.2 8.7 2.9 12l5.2 6.3M16.8 5.7l4.3 6.1q-2.2 3.5-5 6.7M14.3 3.6q-2.3 8.5-4.2 17',
  keywords:
    'M3.2 4.4l17.6-.2-.2 15.9-17.4.3ZM8.4 4.4l-.2 15.8M5.5 8.2l.1.2m-.1 3.6.1.2m-.1 3.7.1.2M11.2 8.1l6.5.2m-6.6 3.7 5.1-.2m-5 4 6.3.1',
  grammar:
    'M5.1 3.1l10.2.5 3.7 3.9-.4 13.2-13.9-.5ZM15.3 3.8l-.2 4.3 3.5-.4M8.1 10.6l7.3-.3m-7.5 4 6 .3m-6.2 3 4.2-.1',
  operators:
    'M3.7 7.2l6.9-.2M7 3.5l.2 7.1M14.3 7.2l6.5-.2M4.7 15.1l4.8 4.8m-.1-4.9-4.9 4.8M14.2 15.8l6.6-.2m-6.4 3.3 6.5.2',
  cli: terminal,
  toolchain:
    'M14.3 3.2q-5.3 1.1-3.5 6.6l-7.3 7.1q-2.2 3.6 1.5 4.1l8.2-8q5.8 1.4 7.6-4.2l-4.5 1-2.5-2.6 1-4ZM5.5 18.5l.1.1',
  diagnostics: 'M11.7 3.2Q7.2 10.3 2.3 20.6q9.1-.7 19.1.1Q17 11 12.9 4.5M12 9.1l-.3 5.5m.1 3.1.1.2',
  utf: 'M2.8 5.5q5.2.3 10.8-.3M8.2 2.7l.2 2.6M5.7 8.4q2.1 5.5 7.4 8.1M11.1 5.6Q9.7 12.9 2.9 17.8M13.5 21q2-6.4 4.6-12.2l4 12m-6.7-3.6 5.3-.4',
  simd: 'M3.2 5.3q8.5-.6 17.6.1l-.4 13.3q-8.3.7-17.1-.2ZM3.4 11.9l17.1.3M8.8 5.2l.2 13.4M14.7 5.3l-.1 13.5',
  slices:
    'M3.2 5.1q8.7-.7 17.5.3l-.3 13.4q-9.1.7-17.4-.1ZM8.7 5.4l.4 13M15 5.4q-.5 7 .2 13.1M5 3l3.1-.3m8.8 18.4 3.7-.2',
  'entry-testing': check,
  'first-program': 'M7.1 3.7q6.6 4.1 12.6 8.3L7.4 20.3q-.8-7.8-.3-16.6M4 7.3l-.3 8.7',
  values:
    'M3.1 11.7 11.8 3l8.4.5-.5 8.2-8.8 9.1Q6.1 16.3 3.1 11.7ZM15 7.8q-.2-1.6 1.3-1.5t1.1 1.5q-.6 1.1-1.8.6',
  control:
    'M6.2 3.2q-.7 8.6.1 17.4M6 11.4l7.5-.3q4.8-.1 4.6-5.2M3.6 3.5l5.2-.2M3.8 20.4l5.4.3M15.2 6.6l3-3.1 3 3.2',
  functions: 'M17 4.3q-2.6-2-4.6-.1C9.2 7 11.2 18.1 8 20.5q-1.5 1.1-3.2-.2M5.8 10.1q5.4-.5 11.1-.1',
  aggregates:
    'M11.8 2.6 21 7.4l-.6 10-8.8 4.3-8.4-5 .1-9.5ZM3.6 7.5l8.5 4.9 8.5-4.8M12.1 12.4l-.5 9.1',
  ownership:
    'M3 7.3q8.5-.6 17.5.1M16.7 3.5l4 3.7-4.4 3.5M21 16.8q-8.8.7-17.7-.2M7.3 13l-4 3.6 4.2 4',
  text: 'M3.8 4.7q8.2-.8 16.1-.2M4.1 9.1l11.4.4M3.7 14l8.2-.3M4.2 18.7l5.3.2M16.6 13.3l-.3 5.1q.1 3.7 3.4 2.7 2.2-.6 1.5-5.6',
  formatting: 'M4.6 5q3.3 3.3 6 7l-6.5 6.8M13.3 19.1q3.7-.5 7.6-.1',
  modules:
    'M8.8 2.9l6.5.3-.4 5.7-6.2-.2ZM2.8 16.1l6.1-.3.1 5.3-6.1.3Zm12.4-.2 6 .3-.4 5.3-5.9-.4ZM11.8 9.2l.3 3.8M5.9 15.6l.2-2.9 12.2.4-.2 2.6',
  failures,
  'failure-contracts': failures,
  closures: 'M2.3 12.9l4 .3 3-8.9q2.6 8.5 4.7 16.2l3.1-10.6 2.2 3.4 2.5-.2',
  testing: check,
  constants,
  'compile-time': constants,
  optimization:
    'M3.1 18.6a10 10 0 1 1 17.8-.2M6.1 15.8l-2.5-.3M7.4 8.2 5.7 6.4M12 6.1l.1-2.6m5.2 4.3 1.8-1.6M12 16.7l5-5.5m-6.3 6.7q1.3 1.4 2.5 0t-1.3-2.1q-2.1.4-1.2 2.1M5.8 21l12.6-.2',
  'compiler-architecture':
    'M3.1 3.4l7.2.2-.3 5.5-7.1-.3Zm10.6 11.4 7.1.4-.3 5.4-7.2-.2ZM6.4 9.3l-.1 8.2 7.1-.1m-3-2.9 3.2 3-3.3 2.7M13.8 6.2q3.5-.4 6.7.2m-2.5-2.8 2.8 2.7-2.9 2.8',
  'runtime-boundary':
    'M3.1 3.8l17.7.4-.3 16.4-17.7-.4ZM3.2 9.8l17.2-.2M8.7 4l-.1 16.3M13.6 13.4l4.4.2m-2.2-2.1 2.4 2.2-2.5 2.2',
  'cpp-generation':
    'M7.1 4.5Q2.9 7.6 2.6 12q1.7 4 5.2 6.8M16.7 5l4.7 7.2-5.1 6.1M10.2 9.4l-.1 5.4m-2.4-2.7 5.1.2M16.2 9.7l-.1 5.3m-2.4-2.7 5.1.1',
  philosophy:
    'M12 2.8q-8.8.3-9 8.7T12 21q8.7-.5 9-9T12 2.8ZM14.9 7.4l-2.1 5.5-4.2 3.8 2-5.7Zm-3.7 3.8 1.6 1.7',
  pointers: 'M5.2 3.1q-.7 8.7-.1 17.1l4.8-5.1 3.7 6.4 3.1-1.9-3.7-6.4 7-.2Q12.9 7.7 5.2 3.1Z',
  interop:
    'M3.1 6.7l6.4.4-.2 10.3-6.5-.6ZM14.6 6.9l6.6-.3-.4 10.5-6.2.3ZM8 11.9q4.3.4 8.6-.2m-2.5-2.1 2.7 2.1-2.5 2.3',
  project: 'M3.2 7.1l6.3.1 2.6-3.1 8.7.4-.5 15.3q-8.6.7-17.3-.1ZM3.5 9.5q8.9-.7 17-.2',
  workflow:
    'M3.4 4.1l4.7.2-.1 4.6-4.8-.2Zm12.4 11.3 4.7-.1.2 4.8-4.9.2ZM8.6 6.5l8.5-.2q3.3.1 3.1 3.6m-2.2-2 2.3 2.3 2-2.4M15.3 18l-8.5.2q-3.5-.1-3.2-3.7m-2.1 2 2.1-2.3 2.3 2.2',
  // Standard modules each have a concrete subject rather than a generic book.
  collections:
    'M3.2 3.9l5.3.2-.2 5.2-5.2-.1Zm12.1.3 5.4-.1-.2 5.3-5.2-.2ZM3.4 15l5.2-.1-.1 5.5-5.2-.3Zm12.1.2 5.1-.2.1 5.3-5.3.1M11.6 6.5l1.4.1m-1.3 11.1 1.4-.1M6 11.6l.1 1.5m12-1.4-.1 1.4',
  channel:
    'M2.6 6.4q9.3-.6 18.5-.1M2.8 18.2q8.9.5 18.5-.1M3.4 12.2l17-.3m-3.4-3 3.7 3-3.3 3.2M7.3 9.9l.1 4.4m4.1-4.5-.1 4.4',
  fs: 'M3.1 7.3l6.2-.2 2.4-3 9.1.3-.2 15.1-17.3.1ZM10.8 9.8l5.1.1 2.2 2.6-.1 5.2-7.3-.1Zm5.1.1-.1 2.7 2.3-.1',
  process:
    'M5.4 3.2l13.3.3-.2 17.1-13.1-.3ZM9.2 7.4l6 4.8-6 4.4ZM2.5 7l2.8.1m-2.7 5 2.7-.1m-2.8 5 2.8.1M18.8 7l2.7-.1m-2.8 5.2 2.7-.1m-2.8 5.1 2.8-.1',
  toml: 'M3.4 3.8l17.2.3-.2 16.5-17.2-.2ZM6.6 7.2l-.1 3.6 4.5.1.1-3.5M6.6 14.2l3.3.1m3.4-.2 4.1.2M6.5 17.6l3.5-.1m3.2.2 4.2-.1',
  build:
    'M3.1 6.9l6.4.1 3-3.5 4.2 3.7-3.1 3.4-6.2-.1ZM11 9l9.6 10.4-2.7 2.3L8.5 11.3M3.3 19.8l4.6-.2m-4.5-3.1 2.1.1',
  async:
    'M3.1 11.9l4.3-.1q1.7-7.5 6.8-7.3l5.9.1m-2.5-2.2 2.8 2.2-2.7 2.2M7.4 11.8q1.8 7.6 7 7.4l5.9-.1m-2.5-2.3 2.7 2.3-2.6 2.4M11.9 12l8.1-.2m-2.4-2.1 2.7 2.1-2.6 2.4',
  time: 'M11.8 3.1q-8.9.2-9 9T12 21q9-.3 9-9.2t-9.2-8.7ZM12 6.1l-.2 6.1 4.7 2.6M7 2.5 4.4 4.3m12.8-1.9 2.6 2',
  io: 'M9 3.1l-.2 17.6m-3-3.2 3 3.5 3.2-3.4M16.4 21l.2-17.7m-3.1 3 3.1-3.4 3.2 3.3M3.2 11.9l2.5.1m14.1.1 1.5-.1',
  json: 'M8.7 3.1q-4.4-.5-4.2 3.9l.1 2.5q.2 2.5-2.3 2.5 2.6.2 2.3 2.8l-.1 2.4q-.2 4.2 4.2 3.7M15.1 3.2q4.3-.5 4.1 3.8l-.1 2.6q-.2 2.4 2.3 2.5-2.5.1-2.3 2.7l.1 2.5q.2 4.1-4.1 3.7M10.4 9l.1.2m-.2 5.1.1.2m3.3-1.2-.8 3',
  net: 'M12 2.9q-9 .1-9 9.1t9.2 9q8.8-.3 8.8-9T12 2.9ZM12 3q-6.6 8.8.1 18M12 3q6.5 9 .1 18M3.5 9.1q8.4 1.2 17-.1M3.6 15q8.4-1.1 16.8.1',
  'data-pipeline':
    'M2.7 4.2l5.6.1-.1 5.5-5.5-.2Zm13 10.1 5.6.2-.2 5.5-5.5-.2ZM8.7 7l8.9.1-.1 7.1m-2.4-2.5 2.4 2.6 2.5-2.5M5.4 12.3l.1 5.2 7 .1m-2.3-2.4 2.6 2.4-2.6 2.4',
  lsp: 'M3.2 3.8l17.7.4-.3 13.5-9.9-.1-5.4 3.3.3-3.4-2.6-.1ZM8.6 7.6l-3.1 3.1 3 3m6.5-6 3.2 3-3.3 3.2M13 6.9l-2 7.6',
};
const aliases: Record<string, string> = {
  // Both chapters describe variable declarations and their values.
  bindings: 'values',
};

export function ChapterIcon({ path }: { path: string }) {
  const key = path.split('/').filter(Boolean).at(-1) ?? 'learn';
  const iconPath = path.replace(/^\/(?:zh\/)?reference\//, '').replace(/\/$/, '');
  const Topic = topics[iconPath] ?? topics[key];
  if (Topic) return <Topic className="chapter-icon" aria-hidden="true" focusable="false" />;
  return (
    <svg className="chapter-icon" viewBox="0 0 24 24" aria-hidden="true" focusable="false">
      <path d={symbols[aliases[key] ?? key] ?? symbols.reference} />
    </svg>
  );
}
