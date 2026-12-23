export const designReadingGroups = [
  {
    id: 'language',
    title: { zh: '语言设计', en: 'Language design' },
    readings: [
      {
        path: '/philosophy/',
        topic: { zh: '设计原则', en: 'Design principles' },
      },
      {
        path: '/features/compile-time/',
        topic: { zh: '编译期执行', en: 'Compile-time execution' },
      },
    ],
  },
  {
    id: 'implementation',
    title: { zh: '编译器与运行时', en: 'Compiler and runtime' },
    readings: [
      {
        path: '/internals/compiler-architecture/',
        topic: { zh: '编译器架构', en: 'Compiler architecture' },
      },
      {
        path: '/internals/runtime-boundary/',
        topic: { zh: '执行与宿主服务', en: 'Execution and host services' },
      },
      {
        path: '/internals/optimization/',
        topic: { zh: '编译器优化', en: 'Compiler optimizations' },
      },
      {
        path: '/features/cpp-generation/',
        topic: { zh: '生成 C++', en: 'Generating C++' },
      },
    ],
  },
] as const;
