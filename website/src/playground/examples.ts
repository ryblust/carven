import { tour } from '../generated/examples.ts';
import { languageExamples } from './language-examples.ts';
import { extraExamples } from './extra-examples.ts';
import { workspaceExamples } from './workspace-examples.ts';

export const playgroundExamples = [
  ...workspaceExamples,
  {
    id: 'toml-summary',
    entry: 'src/main.cv',
    title: { en: 'Slow requests by service', zh: '按服务统计慢请求' },
    description: {
      en: 'Change the time limit or the list of ignored services in the TOML file. Run the program again to compare the counts.',
      zh: '修改 TOML 文件中的耗时阈值或忽略列表，再次运行，比较各服务的慢请求数。',
    },
    defaultView: 'output',
    source: `import std::fs using read_text;
import std::toml using TOMLValue;
import .summary using summarize;

let settings = read_text("data/settings.toml")?;
let config = TOMLValue::parse(settings.as_str())?;
let requests = read_text("data/requests.log")?;
let report = summarize(config, requests.as_str())?;

for entry in report.counts.entries() {
    println(f"{entry.key}: {entry.value}");
}

println(f"accepted: {report.accepted}");
`,
    files: {
      'src/summary.cv': extraExamples.requestSummary,
      'data/settings.toml': 'minimum_ms = 20\nignored = ["health"]\n',
      'data/requests.log': 'api 25\nhealth 100\napi 35\nweb 18\nweb 40\n',
    },
    selectedFile: 'src/summary.cv',
  },
  {
    id: 'async-pipeline',
    entry: 'src/main.cv',
    title: { en: 'Order queue', zh: '订单队列' },
    description: {
      en: 'Edit data/orders.txt and run the program. A bounded channel passes orders to a task that adds up the amounts.',
      zh: '修改 data/orders.txt 中的金额，再运行程序。订单通过有界通道传给另一个任务，由它计算总金额。',
    },
    defaultView: 'output',
    source: `import std::fs using { read_text, FileError }
import std::utf using { lines, UTF8Error }
import std::core using NumberParseError;
import .pipeline using process;

async fn main() throw FileError + UTF8Error + NumberParseError {
    let text = read_text("data/orders.txt")?;
    let result = await process(&&lines(text.as_str()))?;
    println("Orders:", result.orders);
    println("Total (cents):", result.total);
}
`,
    files: {
      'src/pipeline.cv': extraExamples.orderPipeline,
      'data/orders.txt': '1200\n1800\n2400\n',
    },
    selectedFile: 'src/pipeline.cv',
  },
  {
    id: 'closure-policy',
    title: { en: 'Fees and closures', zh: '用闭包记录手续费' },
    description: {
      en: 'Change the fee and compare the two quotes. The original closure still uses the fee it captured.',
      zh: '修改手续费，比较两次报价。原来的闭包仍会使用创建时记录的金额。',
    },
    defaultView: 'output',
    source: languageExamples.closurePolicy,
  },
  {
    id: 'channel-pipeline',
    title: { en: 'A one-message channel', zh: '单条消息通道' },
    description: {
      en: 'A full ByteChannel pauses the sender. When the sender closes the channel, the receiver can still read the last message.',
      zh: 'ByteChannel 只能容纳一条消息，满了就会暂停发送。发送方关闭通道后，接收方仍能读完剩下的消息。',
    },
    defaultView: 'output',
    source: extraExamples.channelPipeline,
  },
  {
    id: 'file-report',
    producesFiles: true,
    title: { en: 'Release report', zh: '生成发布报告' },
    description: {
      en: 'The program writes a TOML manifest, adds up the file sizes and saves a report. Download it before the next run.',
      zh: '程序会写入 TOML 清单，计算文件总大小并生成报告。请在下次运行前下载报告。',
    },
    defaultView: 'output',
    source: extraExamples.fileReport,
  },
  {
    id: 'async-tests',
    title: { en: 'Async tests', zh: '异步测试' },
    description: {
      en: 'Run the tests to check batch totals and how child tasks finish. A compile-time test checks the same calculation.',
      zh: '运行测试，检查每批数据的合计值和子任务的清理过程。编译期测试也会验证同一个求和函数。',
    },
    defaultView: 'tests',
    source: extraExamples.asyncTests,
  },
  {
    id: 'json-config',
    title: { en: 'JSON defaults', zh: 'JSON 默认配置' },
    description: {
      en: 'Parse the defaults at compile time. Change a copy at runtime and compare it with the original.',
      zh: '在编译期解析默认配置。运行时修改副本，再与原配置比较。',
    },
    defaultView: 'output',
    source: languageExamples.configuration,
  },
  {
    id: 'log-analysis',
    title: { en: 'Log records', zh: '逐行读取日志' },
    description: {
      en: 'Read the latency and message from each line. If a line is malformed, report it and continue.',
      zh: '逐行读取耗时和消息。遇到格式错误的行时，报告错误并继续处理下一行。',
    },
    defaultView: 'output',
    source: languageExamples.logAnalysis,
  },
  {
    id: 'async-workflow',
    title: { en: 'Concurrent batches', zh: '并发处理两批数据' },
    description: {
      en: 'Sum two batches concurrently, skipping negative numbers. Then choose a total that meets the target.',
      zh: '同时计算两批数据的总和，跳过负数，再选出达到目标的结果。',
    },
    defaultView: 'output',
    source: languageExamples.asyncWorkflow,
  },
  {
    id: 'async-scope',
    title: { en: 'Async at compile time', zh: '编译期异步任务' },
    description: {
      en: 'Run the same async function at compile time and at runtime. Compare the counters after cancelling the child task.',
      zh: '分别在编译期和运行时执行同一个异步函数。取消子任务后，比较两次的计数结果。',
    },
    defaultView: 'output',
    source: languageExamples.asyncScope,
  },
  {
    ...tour.audio_mixer,
    id: 'audio-mixer',
    title: { en: 'Audio mixer', zh: '音频混音' },
    description: {
      en: 'Run the compile-time preset, then enter 0.25 as the gain and run again. Compare the last sample and the number of clipped samples.',
      zh: '先运行编译期算好的预设，再在程序参数里输入增益 0.25，重新运行。比较最后一个采样值和发生削波的采样数。',
    },
    defaultView: 'output',
    argumentText: '',
  },
  {
    ...tour.log_analyzer,
    id: 'log-analyzer',
    title: { en: 'Log analyzer', zh: '日志分析' },
    description: {
      en: 'Run the analyzer on two log files. Fix the invalid number in application.log and check how the counts change.',
      zh: '运行程序，查看两份日志的统计结果。把 application.log 里的 nope 改成数字，再看看统计结果有什么变化。',
    },
    defaultView: 'output',
    argumentText: '--files\nlog_analyzer/samples/application.log\nlog_analyzer/samples/gateway.log',
  },
  {
    ...tour.config_inspector,
    id: 'config-inspector',
    title: { en: 'Config inspector', zh: '配置检查' },
    description: {
      en: 'Change the window settings and run the program. Replace the arguments with --help to see the options generated from the Graphics fields.',
      zh: '修改窗口参数，运行程序查看配置。把全部参数换成 --help，看看程序如何根据 Graphics 的字段生成选项。',
    },
    defaultView: 'output',
    argumentText: 'width=1920\nfullscreen=true',
  },
  {
    ...tour.registry,
    id: 'registry',
    title: { en: 'Component registry', zh: '组件注册表' },
    description: {
      en: 'Decode a JSON scene and a binary message. Change hp to 101 or replace the hex input with 10 and compare the results.',
      zh: '解码 JSON 场景和二进制消息。把 hp 改成 101，或把第二行的十六进制数换成 10，再对比结果。',
    },
    defaultView: 'output',
    argumentText: '{"v":2,"type":"hp","hp":81}\na3ff01',
  },
  {
    id: 'hello',
    title: { en: 'Hello, Carven', zh: '你好，Carven' },
    description: {
      en: 'Change the numbers and run the program to print their sum.',
      zh: '试着改一改这两个数，再运行程序查看它们的和。',
    },
    defaultView: 'output',
    source: languageExamples.quickstart,
  },
  {
    id: 'structured-output',
    title: { en: 'Print an order', zh: '打印订单' },
    description: {
      en: 'Change the order status or the list of items and see how Carven prints the whole order.',
      zh: '修改订单状态或商品列表，看看 Carven 如何打印整份订单。',
    },
    defaultView: 'output',
    source: languageExamples.display,
  },
  {
    id: 'typed-failures',
    title: { en: 'Handle configuration errors', zh: '处理配置错误' },
    description: {
      en: 'Read a port number and handle each failure separately, from a missing key to an invalid number.',
      zh: '读取端口号，分别处理配置项缺失、没有访问权限和数字格式错误等情况。',
    },
    defaultView: 'output',
    source: languageExamples.failures,
  },
  {
    id: 'static-text',
    title: { en: 'Compile-time help text', zh: '生成帮助文本' },
    description: {
      en: 'Build a help message at compile time and check it with a static test.',
      zh: '在编译期生成帮助文本，用静态测试验证内容。',
    },
    defaultView: 'output',
    source: languageExamples.constants,
  },
  {
    id: 'specialization',
    title: { en: 'Invoice numbers', zh: '检查发票编号' },
    description: {
      en: 'The compiler prepares the INV-DDDD pattern. Try changing the invoice number to see which inputs match.',
      zh: '编译时确定编号格式 INV-DDDD，其中每个 D 代表一位数字。试着修改发票编号，看看哪些写法能通过检查。',
    },
    defaultView: 'output',
    source: languageExamples.specialization,
  },
  {
    id: 'simd-bytes',
    title: { en: 'SIMD byte scanning', zh: 'SIMD 字节扫描' },
    description: {
      en: 'Count separators in groups of 32 bytes. A mask excludes the padding in the last group.',
      zh: '每次读取 32 个字节，统计分隔符数量。最后一组不足 32 字节时，用掩码跳过补位的字节。',
    },
    defaultView: 'output',
    source: languageExamples.simd,
  },
  {
    id: 'native-json',
    entry: 'src/main.cv',
    title: { en: 'Call a C++ library', zh: '调用 C++ 库' },
    description: {
      en: 'Merge JSON settings with nlohmann/json. Generate C++ here and run it on your computer.',
      zh: '用 nlohmann/json 合并 JSON 配置。在这里生成 C++ 代码，再到本机编译运行。',
    },
    defaultView: 'cpp',
    source: languageExamples.native,
  },
] as const;

export const projectGroups = [
  {
    label: { en: 'Live previews', zh: '实时预览' },
    ids: ['component-studio', 'orbit', 'pricing-preview'],
  },
  {
    label: { en: 'Repository examples', zh: '仓库示例' },
    ids: ['audio-mixer', 'log-analyzer', 'config-inspector', 'registry'],
  },
  {
    label: { en: 'More examples', zh: '其他示例' },
    ids: ['hello', 'workspace-report', 'toml-summary', 'async-pipeline', 'native-json'],
  },
].map(({ label, ids }) => ({
  label,
  projects: ids.map((id) => playgroundExamples.find((example) => example.id === id)!),
}));

export const playgroundProjects = projectGroups.flatMap((group) => group.projects);
