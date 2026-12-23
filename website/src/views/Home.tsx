import { useEffect, useState } from 'react';
import { Link } from '@tanstack/react-router';
import {
  ArrowRight,
  AppWindow,
  Boxes,
  GitBranch,
  ScanLine,
  FlaskConical,
  Sparkles,
} from 'lucide-react';
import { localizedPath, type Locale } from '../lib/i18n';
import { ExecutionSession } from '../playground/client';
import { HomeOrbit, Greeting } from '../components/HomeExamples';
import { Wordmark } from '../components/Brand';
import { Sketch } from '../components/Sketch';
import { LocaleText } from '../components/LocaleText';
import { UIIcon } from '../components/UIIcon';
import { repository } from '../lib/site';
import '../styles/home.css';

export default function Home({ locale }: { locale: Locale }) {
  const t = (zh: string, en: string) => <LocaleText locale={locale} zh={zh} en={en} />;

  // The examples share a compiled module. Only an execution starts a worker.
  const [session] = useState(() =>
    import.meta.env.MODE === 'reader' ? undefined : new ExecutionSession(),
  );
  const [greetingBusy, setGreetingBusy] = useState(false);
  useEffect(() => () => session?.close(), [session]);

  return (
    <div className="home-page">
      <section className="container home-intro" aria-labelledby="home-heading">
        <div className="home-hero-copy">
          <p className="eyebrow">
            <a href={`${repository}/releases`}>{t('Carven 发行版', 'Carven releases')}</a>
          </p>
          <h1 id="home-heading">
            <span className="sr-only">Carven</span>
            <Wordmark priority />
          </h1>
          <p className="home-tagline">
            The power of C++,
            <br />
            in the palm of your hand.
          </p>
          <p className="home-lead">
            {t(
              '你可以直接运行 Carven 脚本，也可以构建原生程序，或生成 C++20 代码接入现有项目。',
              'Run a Carven script directly, build a native program, or generate C++20 for an existing project.',
            )}
          </p>
          <div className="home-actions">
            <Link
              className="button button-primary"
              to={localizedPath('/learn/first-program/', locale)}
            >
              {t('开始学习', 'Start learning')}
            </Link>
            <Link className="text-link" to={localizedPath('/playground/', locale)}>
              {session ? t('在线体验', 'Try the Playground') : t('浏览示例', 'Browse examples')}{' '}
              <UIIcon icon={ArrowRight} />
            </Link>
          </div>
        </div>
        <Sketch
          locale={locale}
          actions={
            session && <Greeting locale={locale} session={session} onBusy={setGreetingBusy} />
          }
        />
      </section>

      {session && <HomeOrbit locale={locale} session={session} paused={greetingBusy} />}

      <section className="container home-story" id="language" aria-labelledby="story-heading">
        <header className="home-section-head">
          <p className="eyebrow">{t('语言与工具', 'Language and tools')}</p>
          <h2 id="story-heading">{t('用 Carven 编程', 'Programming in Carven')}</h2>
          <p>
            {t(
              '函数能修改传入的值吗？调用失败了怎么办？无论是运行脚本还是构建原生程序，Carven 都按同一套规则检查代码。',
              'Can a function change its inputs? What happens if it fails? Carven checks the same rules whether you run a script or build a native program.',
            )}
          </p>
        </header>
        <div className="home-principles">
          {[
            {
              icon: ScanLine,
              title: ['谁拥有数据？', 'Who owns the data?'],
              description: [
                '传入 &value，函数就能修改这个值。传入 &&value，函数就接管它的所有权。',
                'Pass &value to let a function modify a value you own. Pass &&value to transfer ownership.',
              ],
              link: ['访问与所有权', 'Access and ownership'],
              path: '/reference/ownership/',
            },
            {
              icon: GitBranch,
              title: ['异步任务失败了怎么办？', 'What if a task fails?'],
              description: [
                '用 await 等待任务时，可以就地处理失败，也可以把失败传给调用者。',
                'When you await a task, you can handle a failure there or pass it on to the caller.',
              ],
              link: ['异步任务', 'Async tasks'],
              path: '/reference/async/',
            },
            {
              icon: Sparkles,
              title: ['哪些计算可以提前做？', 'When does the code run?'],
              description: [
                '用 const fn 写一个求和函数。编译时，用它算出一组价格的总和。程序运行时，用它计算新价格的总和。',
                'Write a const fn to add up prices. Call it at compile time for a fixed price list and at runtime for new prices.',
              ],
              link: ['编译期执行', 'Compile-time execution'],
              path: '/features/compile-time/',
            },
            {
              icon: FlaskConical,
              title: ['测试写在哪里？', 'Where do tests go?'],
              description: [
                '把测试写在被测函数旁边。在 build.cv 中定义项目后，用 carven test 运行项目里的测试。',
                'Write tests alongside the functions they exercise. Define your project in build.cv and run the tests with carven test.',
              ],
              link: ['构建与内联测试', 'Builds and inline tests'],
              path: '/learn/build/',
            },
            {
              icon: Boxes,
              title: ['已有的 C++ 库还能用吗？', 'Can I use my C++ libraries?'],
              description: [
                '可以在 Carven 里调用 C++ 函数，也可以导出 Carven 函数，供 C++ 应用调用。',
                'Call C++ functions from Carven, or export a Carven function for a C++ application to call.',
              ],
              link: ['C++ 互操作', 'C++ interoperability'],
              path: '/reference/interop/',
            },
            {
              icon: AppWindow,
              title: ['怎样在应用中运行脚本？', 'Can my app run scripts?'],
              description: [
                '应用可以在同一个会话里加载脚本、调用函数、替换代码，并决定脚本能使用哪些资源。',
                'Your app can load a script, call its functions, and replace the code in the same session. The app controls which resources the script can use.',
              ],
              link: ['执行与宿主服务', 'Execution and host services'],
              path: '/internals/runtime-boundary/',
            },
          ].map(({ icon, title, description, link, path }) => (
            <article className="home-principle" key={path}>
              <UIIcon icon={icon} className="home-principle-icon" />
              <h3>{t(title[0]!, title[1]!)}</h3>
              <p>{t(description[0]!, description[1]!)}</p>
              <Link className="text-link" to={localizedPath(path, locale)}>
                {t(link[0]!, link[1]!)} <UIIcon icon={ArrowRight} />
              </Link>
            </article>
          ))}
        </div>
      </section>

      <section className="container home-start" aria-labelledby="start-heading">
        <div>
          <p className="eyebrow">{t('本地开发', 'Local development')}</p>
          <h2 id="start-heading">{t('在本机运行 Carven', 'Run Carven on your computer')}</h2>
          <p>
            {t(
              '安装工具链，编译并运行你的第一个原生程序。',
              'Install the toolchain, then compile and run your first native program.',
            )}
          </p>
        </div>
        <div className="home-actions">
          <Link className="button button-primary" to={localizedPath('/reference/install/', locale)}>
            {t('安装 Carven', 'Install Carven')}
          </Link>
        </div>
      </section>
    </div>
  );
}
