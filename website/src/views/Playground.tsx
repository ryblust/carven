import {
  lazy,
  Suspense,
  useEffect,
  useEffectEvent,
  useRef,
  useState,
  type ComponentProps,
} from 'react';
import { Link, useHydrated, useLocation, useNavigate } from '@tanstack/react-router';
import {
  AlignLeft,
  Check,
  ChevronDown,
  CircleAlert,
  CircleCheck,
  CircleDashed,
  CodeXml,
  FolderTree,
  List,
  LoaderCircle,
  Network,
  Play,
  RotateCcw,
  Square,
} from 'lucide-react';
import { UIIcon } from '../components/UIIcon';
import CopyCodeButton from '../components/CopyCodeButton';
import PlaygroundWorkspace from '../components/PlaygroundWorkspace';
import PlaygroundDiagnostics from '../components/PlaygroundDiagnostics';
import type { PlaygroundEditorHandle } from '../components/PlaygroundEditor';
import { localizedPath, translate, type Locale } from '../lib/i18n';
import {
  playgroundExamples as examples,
  playgroundProjects,
  projectGroups,
} from '../playground/examples';
import { ExecutionSession, PlaygroundError, type Progress } from '../playground/client';
import { href, sourceLink } from '../lib/site';
import type { Action, ExecutionInput, ExecutionResult } from '../playground/protocol';
import {
  conflictingSourcePath,
  nextFileName,
  presetWorkspace,
  programArguments,
  restoreProjectDraft,
  validFilePath,
} from '../playground/workspace';
import type { WorkspacePreset } from '../playground/workspace-examples';
import PlaygroundPreview, { readQuote, type Quote } from '../components/PlaygroundPreview';
import PlaygroundFiles from '../components/PlaygroundFiles';
import PlaygroundProjectTree from '../components/PlaygroundProjectTree';
import type { DiagnosticLocation } from '../playground/diagnostics';
import { LatestTask } from '../playground/latest-task';
import PlaygroundScene from '../components/PlaygroundScene';
import { readOrbit, readScene, type Orbit, type Scene } from '../playground/scene';
import '../styles/playground.css';
import '../styles/scene.css';

const PlaygroundEditor = lazy(() => import('../components/PlaygroundEditor'));

const assetsBase = href('/playground-assets/');
const initialExample = playgroundProjects[0]!;
const activeExampleKey = 'carven.playground.v1.active';
const draftKey = (id: string) => `carven.playground.v2.${id}`;

interface PreviewRequest {
  files: Record<string, string>;
  stdin: string;
  entry: string;
  call: NonNullable<ExecutionInput['call']>;
  apply: boolean;
  project: number;
}

function PlaygroundSelect(props: ComponentProps<'select'>) {
  return (
    <span className="playground-select">
      <select {...props} />
      <UIIcon icon={ChevronDown} />
    </span>
  );
}

function readDraft(id: string, fallback: string) {
  try {
    const stored = localStorage.getItem(draftKey(id));
    if (!stored) return fallback;
    const draft: unknown = JSON.parse(stored);

    // A draft belongs to the preset it was edited from. Old source must not
    // silently replace a newer example after a compiler or website update.
    return typeof draft === 'object' &&
      draft !== null &&
      'base' in draft &&
      draft.base === fallback &&
      'source' in draft &&
      typeof draft.source === 'string'
      ? draft.source
      : fallback;
  } catch {
    return fallback;
  }
}

export default function Playground({ locale }: { locale: Locale }) {
  if (import.meta.env.MODE !== 'reader') return <PlaygroundSession locale={locale} />;
  const t = translate(locale);
  return (
    <div className="error-page container">
      <h1>Playground</h1>
      <p>
        {t(
          '这是文档阅读预览，未包含浏览器编译器。你可以复制示例，在本机运行。',
          'This reading preview has no browser compiler. Copy an example to run it locally.',
        )}
      </p>
      <Link className="button button-primary" to={localizedPath('/learn/first-program/', locale)}>
        {t('运行第一个程序', 'Run your first program')}
      </Link>
    </div>
  );
}

function PlaygroundSession({ locale }: { locale: Locale }) {
  const t = translate(locale);

  const [exampleId, setExampleId] = useState<string>(initialExample.id);
  const example = examples.find((item) => item.id === exampleId) ?? initialExample;
  const [files, setFiles] = useState<Record<string, string>>(presetWorkspace(initialExample).files);
  const [filename, setFilename] = useState((initialExample as WorkspacePreset).entry ?? 'main.cv');
  const [stdin, setStdin] = useState('');
  const [argumentText, setArgumentText] = useState('');
  const [newFile, setNewFile] = useState<string | undefined>();
  const [compact, setCompact] = useState(false);
  const [sourceActive, setSourceActive] = useState(true);
  const [wide, setWide] = useState(false);
  const [treeOverride, setTreeOverride] = useState<boolean>();
  const [fileError, setFileError] = useState('');
  const [price, setPrice] = useState(1200);
  const [percent, setPercent] = useState(25);
  const [level, setLevel] = useState(60);
  const [selectedNode, setSelectedNode] = useState(0);
  const [scene, setScene] = useState<{
    value: Scene | Orbit;
    sourceKey: string;
    hosting?: ExecutionResult['hosting'];
  }>();
  const [sceneError, setSceneError] = useState('');
  const [quote, setQuote] = useState<{
    value: Quote;
    sourceKey: string;
    hosting?: ExecutionResult['hosting'];
  }>();
  const [source, setSource] = useState<string>(initialExample.source);
  const hydrated = useHydrated();
  const supported = hydrated
    ? typeof Worker !== 'undefined' && typeof WebAssembly !== 'undefined'
    : undefined;
  const [projectReady, setProjectReady] = useState(false);
  const [progress, setProgress] = useState<Progress>('loading');
  const [busy, setBusy] = useState(false);
  const [result, setResult] = useState<ExecutionResult>();
  const [message, setMessage] = useState('');
  const [saved, setSaved] = useState(true);
  const [tab, setTab] = useState<
    'output' | 'tests' | 'diagnostics' | 'cpp' | 'ast' | 'tokens' | 'preview' | 'files'
  >('output');
  const [resultAction, setResultAction] = useState<Action>();
  const [session] = useState(() => new ExecutionSession());
  const editorRef = useRef<PlaygroundEditorHandle>(null);
  const pendingLocation = useRef<DiagnosticLocation | undefined>(undefined);
  const hash = useLocation({ select: (location) => location.hash });
  const navigate = useNavigate();
  const pricing = exampleId === 'pricing-preview';
  const orbit = exampleId === 'orbit';
  const studio = orbit || exampleId === 'component-studio';
  const live = pricing || studio;
  const liveSourceKey = studio ? JSON.stringify(files) : '';
  const preset: WorkspacePreset = example;
  const entryPath = preset.entry ?? 'main.cv';
  const showTree = treeOverride ?? (wide && entryPath.includes('/'));
  const showFiles =
    preset.producesFiles || (resultAction !== 'call' && (result?.artifacts.length ?? 0) > 0);
  const original =
    JSON.stringify(files) === JSON.stringify(presetWorkspace(preset).files) &&
    stdin === (preset.stdin ?? '') &&
    argumentText === (preset.argumentText ?? '');
  const activeExample = useRef<string | undefined>(undefined);
  const activeSources = useRef<Record<string, string> | undefined>(undefined);
  const lastReload = useRef<{ sourceKey: string; hosting: ExecutionResult['hosting'] } | undefined>(
    undefined,
  );
  const project = useRef(0);
  const [projectRevision, setProjectRevision] = useState(0);
  const pendingApply = useRef(false);
  const executing = useRef(false);
  const executionId = useRef(0);
  const [previewTasks] = useState(() => new LatestTask());

  function requestPreview(apply = false, delay = 40) {
    pendingApply.current ||= apply;
    const request: PreviewRequest = {
      files,
      stdin,
      entry: preset.previewEntry ?? entryPath,
      call: orbit
        ? { name: 'orbit', arguments: [level] }
        : studio
          ? { name: 'view', arguments: [level, selectedNode, locale === 'zh' ? 1 : 0] }
          : { name: 'quote', arguments: [price, percent] },
      apply: pendingApply.current,
      project: project.current,
    };
    previewTasks.schedule(async (current) => {
      pendingApply.current = false;
      await execute('call', request, current);
    }, delay);
  }
  const schedulePreview = useEffectEvent(() => {
    const changed = studio && liveSourceKey !== lastReload.current?.sourceKey;
    requestPreview(changed, changed && activeSources.current ? 300 : 40);
  });

  useEffect(() => {
    if (live && tab === 'preview' && supported && projectReady) schedulePreview();
    else previewTasks.cancel();
  }, [
    price,
    percent,
    level,
    selectedNode,
    locale,
    live,
    studio,
    liveSourceKey,
    tab,
    supported,
    projectReady,
    projectRevision,
    previewTasks,
  ]);

  useEffect(() => {
    return () => {
      previewTasks.cancel();
      project.current += 1;
      session.close();
    };
  }, [session]);

  useEffect(() => {
    const singlePane = window.matchMedia('(max-width: 960px)');
    const treeSpace = window.matchMedia('(min-width: 1600px)');
    const update = () => {
      setCompact(singlePane.matches);
      setWide(treeSpace.matches);
      setTreeOverride(undefined);
    };
    update();
    singlePane.addEventListener('change', update);
    treeSpace.addEventListener('change', update);
    return () => {
      singlePane.removeEventListener('change', update);
      treeSpace.removeEventListener('change', update);
    };
  }, []);

  useEffect(() => {
    if (pendingLocation.current && editorRef.current?.reveal(pendingLocation.current))
      pendingLocation.current = undefined;
  }, [filename, source, sourceActive]);

  useEffect(() => {
    let id = new URLSearchParams(hash.replace(/^#/, '')).get('example');
    // Section anchors and a removed hash should not discard the current draft.
    if (!id && activeExample.current) return;
    if (!id) {
      try {
        id = localStorage.getItem(activeExampleKey);
      } catch {
        /* Storage is optional. */
      }
    }

    const next = examples.find((item) => item.id === id) ?? initialExample;
    if (activeExample.current !== next.id) activateExample(next.id);
  }, [hash]);

  function persistWorkspace(
    nextFiles: Record<string, string>,
    nextStdin: string,
    nextArgs = argumentText,
  ) {
    try {
      const preset: WorkspacePreset = example;
      const base = presetWorkspace(preset);
      const key = `carven.playground.v3.${exampleId}`;
      if (
        JSON.stringify(nextFiles) === JSON.stringify(base.files) &&
        nextStdin === base.stdin &&
        nextArgs === base.argumentText
      )
        localStorage.removeItem(key);
      else
        localStorage.setItem(
          key,
          JSON.stringify({ base, files: nextFiles, stdin: nextStdin, argumentText: nextArgs }),
        );
      setSaved(true);
    } catch {
      setSaved(false);
    }
  }

  function invalidate(keepResult = false) {
    executionId.current += 1;
    executing.current = false;
    previewTasks.cancel();
    pendingApply.current = false;
    session.cancel();
    setBusy(false);
    if (!keepResult) setResult(undefined);
    setMessage('');
    if (tab === 'files' && !preset.producesFiles) setTab('output');
  }

  function edit(text: string) {
    invalidate(studio && tab === 'preview');
    setSource(text);
    const next = { ...files, [filename]: text };
    setFiles(next);
    persistWorkspace(next, stdin);
  }

  function selectFile(path: string) {
    if (busy && tab !== 'preview') invalidate();
    if (compact) setTreeOverride(false);
    setFilename(path);
    setSource(files[path]!);
    setFileError('');
  }

  function addFile() {
    const path = newFile?.trim() || nextFileName(files, entryPath);
    if (
      !validFilePath(path) ||
      files[path] !== undefined ||
      conflictingSourcePath(path, files) ||
      Object.keys(files).length >= 16 ||
      Object.keys(files).some((file) => file.startsWith(path + '/') || path.startsWith(file + '/'))
    ) {
      setFileError(
        t(
          '请使用未占用的相对路径与模块名，最多 16 个文件。',
          'Use an unused relative path and module name. A workspace can contain up to 16 files.',
        ),
      );
      return;
    }
    invalidate();
    const next = { ...files, [path]: '' };
    if (compact) setTreeOverride(false);
    setFiles(next);
    setFilename(path);
    setSource('');
    setNewFile(undefined);
    setFileError('');
    persistWorkspace(next, stdin);
  }

  function resetWorkspace() {
    project.current += 1;
    setProjectRevision(project.current);
    activeSources.current = undefined;
    lastReload.current = undefined;
    session.close();
    pendingLocation.current = undefined;
    setNewFile(undefined);
    setFileError('');
    const preset: WorkspacePreset = example;
    const next = presetWorkspace(preset).files;
    invalidate();
    setFiles(next);
    setFilename(preset.selectedFile ?? entryPath);
    setSource(next[preset.selectedFile ?? entryPath]!);
    setStdin(preset.stdin ?? '');
    setArgumentText(preset.argumentText ?? '');
    setQuote(undefined);
    setScene(undefined);
    setSceneError('');
    setLevel(60);
    setSelectedNode(0);
    persistWorkspace(next, preset.stdin ?? '', preset.argumentText ?? '');
  }

  function activateExample(id: string) {
    const next = examples.find((item) => item.id === id);
    if (!next) return;
    project.current += 1;
    setProjectRevision(project.current);
    activeSources.current = undefined;
    lastReload.current = undefined;
    session.close();
    pendingLocation.current = undefined;

    activeExample.current = id;
    invalidate();
    setExampleId(id);
    setTab(next.defaultView);
    setQuote(undefined);
    setScene(undefined);
    setSceneError('');
    setLevel(60);
    setSelectedNode(0);
    setNewFile(undefined);
    setFileError('');

    try {
      localStorage.setItem(activeExampleKey, id);
    } catch {
      setSaved(false);
    }

    const preset: WorkspacePreset = next;
    const entry = preset.entry ?? 'main.cv';
    const base = presetWorkspace(preset);
    setTreeOverride(undefined);
    setSourceActive(next.defaultView !== 'preview');
    let restored = base;
    try {
      const stored = JSON.parse(localStorage.getItem(`carven.playground.v3.${id}`) ?? 'null');
      const draft = restoreProjectDraft(stored, preset);
      if (draft) restored = draft;
      else if (!preset.files) {
        restored = { ...base, files: { [entry]: readDraft(id, next.source) } };
      }
    } catch {
      /* Storage is optional. */
    }
    const selected =
      preset.selectedFile && restored.files[preset.selectedFile] !== undefined
        ? preset.selectedFile
        : entry;
    setFiles(restored.files);
    setStdin(restored.stdin);
    setArgumentText(restored.argumentText);
    setFilename(selected);
    setSource(restored.files[selected]!);
    setProjectReady(true);
  }

  function loadExample(id: string) {
    activateExample(id);
    void navigate({
      hash: new URLSearchParams({ example: id }).toString(),
      replace: true,
      resetScroll: false,
    });
  }

  function run(action: Action) {
    if (action !== 'format') setSourceActive(false);
    if (action === 'call') {
      requestPreview(true, 0);
      return;
    }
    if (executing.current) invalidate();
    else previewTasks.cancel();
    return execute(action);
  }

  async function execute(
    action: Action,
    preview?: PreviewRequest,
    current: () => boolean = () => true,
  ) {
    if (!supported || executing.current) return;
    executing.current = true;
    const id = ++executionId.current;
    const applySource = !!preview && (preview.apply || !activeSources.current);
    const background = !!preview && (studio ? !!activeSources.current : !applySource);

    if (!background) {
      setBusy(true);
      setProgress('loading');
      if (action !== resultAction) setResult(undefined);
      setMessage('');
    }
    setResultAction(action);
    if (!background)
      setTab(
        action === 'call'
          ? 'preview'
          : action === 'run' && tab === 'files'
            ? 'files'
            : action === 'compile'
              ? 'cpp'
              : action === 'ast' || action === 'tokens'
                ? action
                : action === 'run'
                  ? 'output'
                  : action === 'test'
                    ? 'tests'
                    : 'diagnostics',
      );

    try {
      const entry =
        action === 'call'
          ? preview!.entry
          : ['format', 'ast', 'tokens'].includes(action)
            ? filename
            : entryPath;
      const executionFiles = preview
        ? applySource
          ? preview.files
          : (activeSources.current ?? preview.files)
        : files;
      const input: ExecutionInput = {
        entry,
        files: executionFiles,
        stdin: preview?.stdin ?? stdin,
        arguments: action === 'run' ? programArguments(argumentText) : undefined,
        ...(action === 'call'
          ? {
              call: preview!.call,
            }
          : {}),
      };
      let next = await session.run(
        assetsBase,
        executionFiles[entry] ?? '',
        action,
        background ? () => {} : setProgress,
        input,
      );
      if (!next) return;
      if (id !== executionId.current) return;
      if (preview) {
        if (preview.project !== project.current) return;
        if (applySource && next.hosting) {
          if (['loaded', 'reloaded', 'unchanged'].includes(next.hosting.status))
            activeSources.current = executionFiles;
          lastReload.current = { sourceKey: JSON.stringify(preview.files), hosting: next.hosting };
        } else if (
          lastReload.current?.sourceKey === JSON.stringify(preview.files) &&
          lastReload.current.hosting?.status === 'retained'
        ) {
          next = { ...next, hosting: lastReload.current.hosting };
        }
        if (!current()) return;
      }
      if (action === 'format' && next.formattedSource !== undefined) {
        edit(next.formattedSource);
      }
      // Parameter updates keep the existing status and controls in place.
      // Publish a new action result only when its outcome changes.
      if (
        !background ||
        applySource ||
        result?.exitCode !== next.exitCode ||
        resultAction !== 'call'
      )
        setResult(next);
      if (background && next.exitCode === 0) setMessage('');
      if (tab === 'files' && !preset.producesFiles && !next.artifacts.length) setTab('output');
      if (action === 'call' && studio) {
        const value = next.exitCode === 0 ? (orbit ? readOrbit(next) : readScene(next)) : undefined;
        if (value) {
          setScene({
            value,
            sourceKey: JSON.stringify(activeSources.current ?? executionFiles),
            hosting: next.hosting,
          });
          setSceneError('');
        } else {
          setSceneError(
            next.stderr ||
              (next.hosting?.diagnostics
                ? ''
                : orbit
                  ? t(
                      'orbit 应返回 3–720 个坐标在 −1000 到 1000 之间的点、1000–60000 毫秒的周期和 1–6 条光迹。',
                      'Return 3–720 points with coordinates from −1000 to 1000, a period of 1000–60000 ms and 1–6 trails.',
                    )
                  : t(
                      'view 必须返回包含 title、subtitle、columns 和有效 nodes 的 Scene。上一版画面已保留。',
                      'view must return a Scene with title, subtitle, columns and valid nodes. The previous view is kept.',
                    )),
          );
        }
      } else if (action === 'call' && next.exitCode === 0) {
        const value = readQuote(next);
        if (value)
          setQuote({
            value,
            sourceKey: JSON.stringify(activeSources.current ?? executionFiles),
            hosting: next.hosting,
          });
        else
          setMessage(
            t(
              '预览需要 quote 返回包含 subtotal、saved 和 total 整数字段的结构体。',
              'The preview expects quote to return a record with integer subtotal, saved, and total fields.',
            ),
          );
      }
      setBusy(false);
      if (next.exitCode !== 0 && next.stderr && action !== 'test' && action !== 'call') {
        if (action === 'format') setSourceActive(false);
        setTab('diagnostics');
      }
    } catch (error) {
      if (preview && (!current() || preview.project !== project.current)) return;
      setBusy(false);
      setMessage(
        error instanceof PlaygroundError && error.code === 'too-large'
          ? t(
              '文件超过 64 KiB 限制，请缩短源码。',
              'This file exceeds the 64 KiB limit. Please shorten the source.',
            )
          : error instanceof PlaygroundError && error.code === 'timeout'
            ? t(
                '任务已超时并停止。请简化程序后重试。',
                'The task timed out and was stopped. Simplify the program and try again.',
              )
            : error instanceof PlaygroundError && error.code === 'assets'
              ? t(
                  '编译器资源加载失败，请检查网络后重试。',
                  'Could not load the compiler. Check your connection and try again.',
                )
              : t(
                  '浏览器执行未完成，请重试。你的代码仍保存在编辑器中。',
                  'The browser could not finish this task. Your code is still in the editor. Try again.',
                ),
      );
    } finally {
      if (id === executionId.current) {
        executing.current = false;
        setBusy(false);
      }
    }
  }

  const artifact = result?.artifacts.find((file) => file.path === 'modules/main.cpp');
  const outputResult =
    resultAction === 'run' ||
    resultAction === 'test' ||
    resultAction === 'check' ||
    resultAction === 'compile'
      ? result
      : undefined;
  const primaryAction =
    tab === 'preview'
      ? 'call'
      : tab === 'files'
        ? 'run'
        : tab === 'output'
          ? 'run'
          : tab === 'tests'
            ? 'test'
            : tab === 'diagnostics'
              ? 'check'
              : tab === 'cpp'
                ? 'compile'
                : tab;
  const primaryActionLabel = {
    call: studio ? t('立即更新', 'Update now') : t('更新预览', 'Update preview'),
    run: t('运行', 'Run'),
    test: t('测试', 'Test'),
    check: t('检查', 'Check'),
    compile: t('生成 C++', 'Generate C++'),
    ast: t('查看 AST', 'Inspect AST'),
    tokens: t('查看 Tokens', 'Inspect Tokens'),
  }[primaryAction];
  const primaryActionIcon = {
    call: Play,
    run: Play,
    test: CircleCheck,
    check: Check,
    compile: CodeXml,
    ast: Network,
    tokens: List,
  }[primaryAction];
  const statusIcon = busy
    ? LoaderCircle
    : result
      ? result.hosting?.status === 'retained'
        ? CircleAlert
        : result.exitCode === 0
          ? CircleCheck
          : CircleAlert
      : message
        ? CircleAlert
        : CircleDashed;
  const status = busy
    ? progress === 'loading'
      ? t('正在加载…', 'Loading…')
      : t('正在执行…', 'Executing…')
    : result
      ? result.hosting?.status === 'retained'
        ? t('沿用上一版', 'Using the last valid version')
        : result.exitCode === 0
          ? t('完成', 'Completed')
          : t('执行失败', 'Failed')
      : message
        ? t('任务已结束', 'Task ended')
        : t('等待运行', 'Ready');

  return (
    <section
      className="playground container"
      aria-labelledby="playground-title"
      data-project-ready={projectReady}
      data-pane={sourceActive ? 'source' : tab === 'preview' ? 'preview' : 'results'}
    >
      <header className="playground-intro">
        <h1 id="playground-title">Playground</h1>
        <details className="playground-help">
          <summary>{t('使用说明', 'How to use')}</summary>
          <p>
            {t(
              '选择示例后，可以修改源码或标准输入。在结果菜单里选择想看的内容，再点击旁边的按钮，或按 ⌘ + Enter 或 Ctrl + Enter。',
              'Choose an example and edit the source or standard input. Select the result you want to see, then click the button next to the menu or press ⌘ + Enter or Ctrl + Enter.',
            )}
          </p>
          <p>
            {t(
              `运行和检查从 ${entryPath} 开始，包含它导入的模块。测试会检查项目中所有 .cv 文件。草稿保存在当前浏览器中。`,
              `Run and Check start at ${entryPath} and follow its imports. Test runs the tests in every .cv file in the project. This browser saves your drafts.`,
            )}
          </p>
          <p>
            {t(
              'Stream Collector 和 Live Gameplay 需要 C++ 宿主。',
              'Stream Collector and Live Gameplay require a C++ host. ',
            )}
            <a href={sourceLink('examples/README.md')}>
              {t('查看六个示例的本机运行步骤', 'Run all six examples locally')}
            </a>
            {' · '}
            <a href={href(locale === 'zh' ? '/zh/learn/build/' : '/learn/build/')}>
              {t('用 build.cv 构建项目', 'Build a project with build.cv')}
            </a>
          </p>
        </details>
      </header>
      <p className="playground-description">{example.description[locale]}</p>

      {supported === false && (
        <div className="playground-connection" role="status">
          <p>
            {t(
              '此浏览器无法运行 Playground，请换用其他浏览器。',
              'This browser cannot run the Playground. Try another browser.',
            )}
          </p>
        </div>
      )}

      <div className="playground-project">
        {!projectReady && (
          <p className="playground-opening" role="status">
            {t('正在打开项目…', 'Opening project…')}
          </p>
        )}
        <PlaygroundWorkspace
          locale={locale}
          editor={
            <div className="playground-pane" id="playground-source-pane">
              <div className="playground-pane-header playground-source-header">
                <div className="playground-example">
                  <label className="sr-only" htmlFor="playground-example">
                    {t('项目', 'Project')}
                  </label>
                  <PlaygroundSelect
                    id="playground-example"
                    value={exampleId}
                    onChange={(event) => loadExample(event.target.value)}
                  >
                    {!playgroundProjects.some((item) => item.id === exampleId) && (
                      <option value={exampleId}>{example.title[locale]}</option>
                    )}
                    {projectGroups.map(({ label, projects }) => (
                      <optgroup key={label.en} label={label[locale]}>
                        {projects.map((item) => (
                          <option key={item.id} value={item.id}>
                            {item.title[locale]}
                          </option>
                        ))}
                      </optgroup>
                    ))}
                  </PlaygroundSelect>
                </div>
                <div className="playground-source-actions">
                  <button
                    disabled={busy || !supported || !source.trim() || !filename.endsWith('.cv')}
                    onClick={() => void run('format')}
                    title={t('格式化 Carven 源码', 'Format Carven source')}
                  >
                    <UIIcon icon={AlignLeft} />
                    <span>{t('格式化', 'Format')}</span>
                  </button>
                  <button onClick={resetWorkspace} title={t('重置项目', 'Reset project')}>
                    <UIIcon icon={RotateCcw} />
                    <span>{t('重置', 'Reset')}</span>
                  </button>
                  <CopyCodeButton
                    key={exampleId}
                    source={source}
                    locale={locale}
                    onSelect={() => editorRef.current?.selectAll() ?? false}
                  />
                </div>
              </div>
              <div className="playground-source-body">
                <div
                  className="playground-file-tabs"
                  role="group"
                  aria-label={t('项目文件', 'Project files')}
                >
                  <button
                    className="playground-tree-toggle"
                    aria-label={t('文件树', 'File tree')}
                    aria-expanded={showTree}
                    onClick={() => setTreeOverride(!showTree)}
                  >
                    <UIIcon icon={FolderTree} />
                  </button>
                  {Object.keys(files).map((path) => (
                    <button
                      key={path}
                      aria-pressed={filename === path}
                      onClick={() => selectFile(path)}
                    >
                      {path}
                    </button>
                  ))}
                  <button
                    className="playground-add-file"
                    onClick={() =>
                      setNewFile(newFile === undefined ? nextFileName(files, entryPath) : undefined)
                    }
                    disabled={Object.keys(files).length >= 16}
                    aria-label={t('添加文件', 'Add file')}
                  >
                    +
                  </button>
                </div>
                {newFile !== undefined && (
                  <form
                    className="playground-file-form"
                    onSubmit={(event) => {
                      event.preventDefault();
                      addFile();
                    }}
                  >
                    <input
                      autoFocus
                      aria-label={t('新文件路径', 'New file path')}
                      onFocus={(event) => event.target.select()}
                      value={newFile}
                      onChange={(event) => setNewFile(event.target.value)}
                    />
                    <button type="submit">{t('添加', 'Add')}</button>
                    <button
                      type="button"
                      onClick={() => {
                        setNewFile(undefined);
                        setFileError('');
                      }}
                    >
                      {t('取消', 'Cancel')}
                    </button>
                  </form>
                )}
                {fileError && (
                  <p className="playground-file-error" role="alert">
                    {fileError}
                  </p>
                )}
                <div className="playground-code-area">
                  {showTree && (
                    <PlaygroundProjectTree
                      files={files}
                      entry={entryPath}
                      selected={filename}
                      onSelect={selectFile}
                      locale={locale}
                    />
                  )}
                  <div className="playground-editor">
                    {!filename.endsWith('.cv') ? (
                      <textarea
                        className="playground-data-editor"
                        aria-label={t(`${filename} 文件内容`, `${filename} file contents`)}
                        value={source}
                        onChange={(event) => edit(event.target.value)}
                        spellCheck={false}
                      />
                    ) : (
                      <Suspense
                        fallback={<pre className="playground-editor-placeholder">{source}</pre>}
                      >
                        {supported === undefined ? (
                          <pre className="playground-editor-placeholder">{source}</pre>
                        ) : (
                          <PlaygroundEditor
                            key={`${exampleId}:${filename}`}
                            ref={editorRef}
                            filename={filename}
                            source={source}
                            locale={locale}
                            onChange={edit}
                            onRun={() => void run(primaryAction)}
                          />
                        )}
                      </Suspense>
                    )}
                  </div>
                </div>
                {preset.argumentText !== undefined && (
                  <details
                    className="playground-input"
                    key={`${exampleId}-args`}
                    name="playground-input"
                    open
                  >
                    <summary>
                      {t('程序参数 · 每行一个', 'Program arguments · one per line')}
                      <span>main(args)</span>
                    </summary>
                    <textarea
                      aria-label={t('程序参数', 'Program arguments')}
                      placeholder={t('留空使用默认值', 'Leave blank to use the defaults')}
                      value={argumentText}
                      onChange={(event) => {
                        invalidate();
                        setArgumentText(event.target.value);
                        persistWorkspace(files, stdin, event.target.value);
                      }}
                      spellCheck={false}
                    />
                  </details>
                )}
                <details
                  className="playground-input"
                  key={exampleId}
                  name="playground-input"
                  open={exampleId === 'workspace-report' ? true : undefined}
                >
                  <summary>
                    {t('标准输入', 'Standard input')}{' '}
                    <span>{new TextEncoder().encode(stdin).byteLength} B</span>
                  </summary>
                  <textarea
                    aria-label={t('标准输入内容', 'Standard input contents')}
                    placeholder={t(
                      '程序从 stdin 读取的文本',
                      'Text for your program to read from stdin',
                    )}
                    value={stdin}
                    onChange={(event) => {
                      invalidate();
                      setStdin(event.target.value);
                      persistWorkspace(files, event.target.value);
                    }}
                    spellCheck={false}
                  />
                </details>
              </div>
              <div className="playground-pane-footer" id="playground-editor-help">
                <span>
                  {original
                    ? t('原始示例', 'Original example')
                    : saved
                      ? t('已修改 · 草稿保存在此浏览器', 'Edited · Draft saved in this browser')
                      : t(
                          '浏览器无法保存草稿，请复制源码保存',
                          'Browser storage unavailable; copy to keep your source',
                        )}
                </span>
                <span className="sr-only">
                  {t('Tab 缩进 · Esc 后 Tab 离开', 'Tab to indent · Esc then Tab to leave')} · ⌘ /
                  Ctrl + Enter
                </span>
              </div>
            </div>
          }
          results={
            <div
              className="playground-pane playground-results"
              id="playground-results-pane"
              aria-busy={busy}
            >
              <div
                className="playground-pane-header playground-result-header"
                role="group"
                aria-label={t('结果视图', 'Result view')}
              >
                {compact && (
                  <>
                    <button
                      className="playground-switch"
                      aria-pressed={sourceActive}
                      aria-controls="playground-source-pane"
                      onClick={() => setSourceActive(true)}
                    >
                      {t('源码', 'Source')}
                    </button>
                    {live && (
                      <button
                        className="playground-switch"
                        aria-pressed={!sourceActive && tab === 'preview'}
                        aria-controls="playground-results-pane"
                        onClick={() => {
                          setTab('preview');
                          setSourceActive(false);
                        }}
                      >
                        {t('预览', 'Preview')}
                      </button>
                    )}
                  </>
                )}
                <div className="playground-view">
                  <label className="sr-only" htmlFor="playground-result-view">
                    {t('结果视图', 'Result view')}
                  </label>
                  <PlaygroundSelect
                    id="playground-result-view"
                    value={compact && (sourceActive || tab === 'preview') ? '' : tab}
                    onChange={(event) => {
                      const value = event.target.value;
                      if (
                        value === 'output' ||
                        value === 'tests' ||
                        value === 'diagnostics' ||
                        value === 'cpp' ||
                        value === 'ast' ||
                        value === 'tokens' ||
                        value === 'preview' ||
                        value === 'files'
                      ) {
                        setTab(value);
                        setSourceActive(false);
                      }
                    }}
                  >
                    {compact && (
                      <option value="" disabled hidden>
                        {t('结果', 'Results')}
                      </option>
                    )}
                    {live && !compact && (
                      <option value="preview">{t('交互预览', 'Live preview')}</option>
                    )}
                    {showFiles && <option value="files">{t('生成的文件', 'Files')}</option>}
                    <option value="output">{t('输出', 'Output')}</option>
                    <option value="tests">{t('测试结果', 'Tests')}</option>
                    <option value="diagnostics">{t('诊断', 'Diagnostics')}</option>
                    <option value="cpp">C++</option>
                    <option value="ast">AST</option>
                    <option value="tokens">Tokens</option>
                  </PlaygroundSelect>
                </div>
                <div className="playground-actions">
                  {busy ? (
                    <button
                      className="button button-primary"
                      onClick={() => {
                        invalidate();
                        setMessage(t('已取消本次任务。', 'This task was cancelled.'));
                      }}
                    >
                      <UIIcon icon={Square} />
                      {t('停止', 'Stop')}
                    </button>
                  ) : (
                    <button
                      className="button button-primary"
                      disabled={
                        !supported ||
                        ((primaryAction === 'ast' || primaryAction === 'tokens') &&
                          !filename.endsWith('.cv'))
                      }
                      onClick={() => void run(primaryAction)}
                      title={`${primaryActionLabel} (⌘ / Ctrl + Enter)`}
                    >
                      <UIIcon icon={primaryActionIcon} />
                      {primaryActionLabel}
                    </button>
                  )}
                </div>
              </div>
              <div className="playground-result-body">
                {tab === 'preview' && studio ? (
                  <PlaygroundScene
                    locale={locale}
                    scene={scene?.value}
                    orbit={orbit}
                    level={level}
                    onLevel={setLevel}
                    selected={selectedNode}
                    onSelect={setSelectedNode}
                    hosting={
                      resultAction === 'call' ? (result?.hosting ?? scene?.hosting) : scene?.hosting
                    }
                    pendingSource={!!scene && scene.sourceKey !== JSON.stringify(files)}
                    error={sceneError}
                  />
                ) : tab === 'preview' ? (
                  <PlaygroundPreview
                    locale={locale}
                    price={price}
                    percent={percent}
                    onPrice={(value) => {
                      setPrice(value);
                    }}
                    onPercent={(value) => {
                      setPercent(value);
                    }}
                    quote={quote?.value}
                    hosting={
                      resultAction === 'call' ? (result?.hosting ?? quote?.hosting) : quote?.hosting
                    }
                    pendingSource={!!quote && quote.sourceKey !== JSON.stringify(files)}
                    busy={busy}
                    error={resultAction === 'call' ? result?.stderr : undefined}
                  />
                ) : tab === 'files' ? (
                  <PlaygroundFiles
                    locale={locale}
                    files={result?.artifacts ?? []}
                    stdout={result?.stdout}
                  />
                ) : tab === 'cpp' && artifact ? (
                  <pre tabIndex={0} aria-label={artifact.path}>
                    {artifact.content}
                  </pre>
                ) : (tab === 'diagnostics' || (tab === 'tests' && resultAction === 'test')) &&
                  result &&
                  (result.stderr || outputResult?.stdout) ? (
                  <PlaygroundDiagnostics
                    text={result.stderr}
                    stdout={outputResult?.stdout}
                    source={source}
                    files={files}
                    defaultFile={entryPath}
                    locale={locale}
                    onSelect={(location) => {
                      const file = location.file ?? entryPath;
                      setSourceActive(true);
                      if (compact) setTreeOverride(false);
                      if (file === filename && (!compact || sourceActive))
                        editorRef.current?.reveal(location);
                      else {
                        pendingLocation.current = location;
                        selectFile(file);
                      }
                    }}
                  />
                ) : (
                  <pre tabIndex={0}>
                    {tab === 'ast' || tab === 'tokens'
                      ? result && resultAction === tab
                        ? result.stdout || t('没有语法输出。', 'No syntax output.')
                        : t(
                            tab === 'ast'
                              ? '点击「查看 AST」，生成当前文件的语法树。'
                              : '点击「查看 Tokens」，列出当前文件中的词法单元。',
                            tab === 'ast'
                              ? 'Choose Inspect AST to see the syntax tree for this file.'
                              : 'Choose Inspect Tokens to list the tokens in this file.',
                          )
                      : tab === 'output'
                        ? outputResult?.stdout ||
                          (outputResult
                            ? t(
                                '本次操作没有标准输出。',
                                'This action produced no standard output.',
                              )
                            : t(
                                '运行程序，输出会出现在这里。',
                                'Run your program to see its output here.',
                              ))
                        : tab === 'tests'
                          ? t(
                              '点击「测试」运行项目中的 test 和 async test。编译器会在分析时执行 const test。要测试原生程序，请在本机运行 carven test。',
                              'Choose “Test” to run the test and async test blocks in this project. The compiler runs const test blocks during analysis. For native tests, run carven test locally.',
                            )
                          : tab === 'diagnostics'
                            ? result?.stderr ||
                              (result
                                ? t('没有诊断信息。', 'No diagnostics.')
                                : t(
                                    '点击「检查」查看编译器报告的问题。',
                                    'Choose Check to see any problems the compiler finds.',
                                  ))
                            : t(
                                '点击「生成 C++」查看生成的 modules/main.cpp。',
                                'Choose Generate C++ to see the generated modules/main.cpp file.',
                              )}
                  </pre>
                )}
              </div>
              <div className="playground-pane-footer" role="status">
                <span className="playground-status">
                  <UIIcon icon={statusIcon} className={busy ? 'icon-spinning' : undefined} />
                  {status}
                </span>
                {result && (
                  <span>
                    {t('退出码', 'Exit')} {result.exitCode} ·{' '}
                    {(result.durationMs / 1000).toFixed(2)}s
                  </span>
                )}
              </div>
            </div>
          }
        />
      </div>
      {message && (
        <p className="playground-notice" role="status">
          {message}
        </p>
      )}
      {result?.truncated && (
        <p className="playground-notice" role="status">
          {t(
            '输出已达到大小限制，显示的内容不完整。',
            'The output limit was reached; the displayed output is incomplete.',
          )}
        </p>
      )}
    </section>
  );
}
