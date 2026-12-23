import { useState } from 'react';
import { translate, type Locale } from '../lib/i18n';

export default function PlaygroundFiles({
  locale,
  files,
  stdout,
}: {
  locale: Locale;
  files: { path: string; content: string }[];
  stdout?: string;
}) {
  const t = translate(locale);
  const [selected, setSelected] = useState('');
  const file = files.find((item) => item.path === selected) ?? files[0];
  function download() {
    if (!file) return;
    const url = URL.createObjectURL(new Blob([file.content], { type: 'text/plain;charset=utf-8' }));
    const link = document.createElement('a');
    link.href = url;
    link.download = file.path.split('/').at(-1)!;
    link.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
  }
  return (
    <>
      <p className="playground-files-note">
        {t(
          '文件暂存在内存中。请在下次运行前下载要保留的文件。',
          'Files stay in memory. Download any files you want to keep before the next run.',
        )}
      </p>
      {file ? (
        <>
          <div className="playground-artifact-toolbar">
            <label className="sr-only" htmlFor="playground-file-output">
              {t('生成的文件', 'Generated file')}
            </label>
            <select
              id="playground-file-output"
              value={file.path}
              onChange={(event) => setSelected(event.target.value)}
            >
              {files.map((item) => (
                <option key={item.path}>{item.path}</option>
              ))}
            </select>
            <button onClick={download}>{t('下载', 'Download')}</button>
          </div>
          <pre tabIndex={0} aria-label={file.path}>
            {file.content}
          </pre>
        </>
      ) : (
        <div className="playground-files-empty">
          <h2>{t('暂无生成的文件', 'No files yet')}</h2>
          <p>
            {t(
              '点击「运行」，在这里查看程序创建或修改的文本文件。',
              'Click Run to see the text files your program creates or changes.',
            )}
          </p>
        </div>
      )}
      {stdout && <div className="playground-file-stdout">{stdout}</div>}
    </>
  );
}
