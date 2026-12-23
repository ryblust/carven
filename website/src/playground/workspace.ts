import type { ExecutionInput } from './protocol';
import type { WorkspacePreset } from './workspace-examples';
const maxSourceBytes = 64 * 1024;
const record = (value: unknown): value is Record<string, unknown> =>
  typeof value === 'object' && value !== null && !Array.isArray(value);

export const maxWorkspaceBytes = 256 * 1024;

export function sourceModule(path: string): string | undefined {
  if (!path.endsWith('.cv')) return undefined;
  return path
    .replace(/^src\//, '')
    .slice(0, -3)
    .replaceAll('/', '.');
}

export function conflictingSourcePath(path: string, files: Record<string, string>): boolean {
  const module = sourceModule(path);
  return module !== undefined && Object.keys(files).some((file) => sourceModule(file) === module);
}

export function nextFileName(files: Record<string, string>, entry = 'main.cv'): string {
  const directory = entry.slice(0, entry.lastIndexOf('/') + 1);
  let number = 1;
  let path = `${directory}helper.cv`;
  while (
    conflictingSourcePath(path, files) ||
    Object.keys(files).some((file) => file === path || file.startsWith(path + '/'))
  ) {
    path = `${directory}helper${++number}.cv`;
  }
  return path;
}

export interface ProjectSnapshot {
  files: Record<string, string>;
  stdin: string;
  argumentText: string;
}

export function programArguments(text: string): string[] {
  return text.split(/\r?\n/).filter((line) => line.length > 0);
}

export function presetWorkspace(preset: WorkspacePreset): ProjectSnapshot {
  return {
    files: { [preset.entry ?? 'main.cv']: preset.source, ...preset.files },
    stdin: preset.stdin ?? '',
    argumentText: preset.argumentText ?? '',
  };
}

/** Preserve compatible drafts when a preset only moves sources and input files. */
export function restoreProjectDraft(
  value: unknown,
  preset: WorkspacePreset,
): ProjectSnapshot | undefined {
  if (!record(value) || !record(value.base) || !record(value.base.files) || !record(value.files))
    return undefined;
  const base = presetWorkspace(preset);
  const moves = new Map(
    Object.keys(base.files)
      .filter((path) => /^(src|data)\//.test(path))
      .map((path) => [path.replace(/^(src|data)\//, ''), path]),
  );
  const remap = (files: Record<string, unknown>) => {
    const result: Record<string, string> = {};
    for (const [path, content] of Object.entries(files)) {
      if (typeof content !== 'string') return undefined;
      const next = moves.get(path) ?? path;
      if (next in result) return undefined;
      result[next] = path.endsWith('.cv')
        ? [...moves].reduce(
            (text, [old, moved]) =>
              moved.startsWith('data/') ? text.replaceAll(`"${old}"`, `"${moved}"`) : text,
            content,
          )
        : content;
    }
    return result;
  };
  const sameFiles = (a: Record<string, unknown>, b: Record<string, string>) =>
    JSON.stringify(Object.entries(a).sort()) === JSON.stringify(Object.entries(b).sort());
  const current = sameFiles(value.base.files, base.files);
  const previousBase = current ? value.base.files : remap(value.base.files);
  if (
    !previousBase ||
    !sameFiles(previousBase, base.files) ||
    value.base.stdin !== base.stdin ||
    (value.base.argumentText ?? '') !== base.argumentText
  )
    return undefined;
  const files = current ? value.files : remap(value.files);
  const argumentText = value.argumentText ?? '';
  if (
    !files ||
    typeof files[preset.entry ?? 'main.cv'] !== 'string' ||
    typeof value.stdin !== 'string' ||
    typeof argumentText !== 'string'
  )
    return undefined;
  try {
    const validated = validateExecutionInput({
      entry: preset.entry,
      files,
      stdin: value.stdin,
      arguments: programArguments(argumentText),
    });
    return { files: validated.files!, stdin: validated.stdin!, argumentText };
  } catch {
    return undefined;
  }
}

export function validFilePath(path: string): boolean {
  return (
    path.length <= 160 &&
    /^(?:[A-Za-z0-9_][A-Za-z0-9_.-]*\/)*[A-Za-z0-9_][A-Za-z0-9_.-]*$/.test(path) &&
    !/^(?:crafts|bin|generated)(?:\/|$)/.test(path)
  );
}

export function validateExecutionInput(value: unknown = {}): ExecutionInput {
  if (!record(value)) throw new Error('Invalid workspace.');
  const entry = value.entry ?? 'main.cv';
  const files = value.files ?? {};
  const stdin = value.stdin ?? '';
  const arguments_ = value.arguments ?? [];
  if (
    typeof entry !== 'string' ||
    !validFilePath(entry) ||
    !entry.endsWith('.cv') ||
    !record(files) ||
    Object.keys(files).length > 16 ||
    typeof stdin !== 'string' ||
    stdin.includes('\0')
  ) {
    throw new Error('Invalid workspace.');
  }
  if (
    !Array.isArray(arguments_) ||
    arguments_.length > 256 ||
    !arguments_.every((argument) => typeof argument === 'string' && !argument.includes('\0'))
  )
    throw new Error('Invalid program arguments.');
  let bytes = new TextEncoder().encode(stdin).byteLength;
  const paths = [...new Set([entry, ...Object.keys(files)])];
  if (
    paths.length > 16 ||
    paths.some((path) => paths.some((other) => other.startsWith(path + '/')))
  )
    throw new Error('Conflicting workspace files.');
  if (bytes > maxSourceBytes) throw new Error('Input exceeds 64 KiB.');
  const argumentBytes = arguments_.reduce(
    (sum, argument) => sum + new TextEncoder().encode(argument).byteLength + 1,
    0,
  );
  if (argumentBytes > maxSourceBytes) throw new Error('Program arguments exceed 64 KiB.');
  bytes += argumentBytes;
  for (const [path, content] of Object.entries(files)) {
    if (!validFilePath(path) || typeof content !== 'string' || content.includes('\0'))
      throw new Error('Invalid workspace file.');
    bytes += new TextEncoder().encode(content).byteLength;
  }
  if (bytes > maxWorkspaceBytes) throw new Error('Workspace exceeds 256 KiB.');
  const call = value.call;
  if (
    call !== undefined &&
    (!record(call) ||
      typeof call.name !== 'string' ||
      !/^[A-Za-z_][A-Za-z0-9_]*$/.test(call.name) ||
      !Array.isArray(call.arguments) ||
      call.arguments.length > 8 ||
      !call.arguments.every(
        (arg) => Number.isInteger(arg) && arg >= -2147483648 && arg <= 2147483647,
      ))
  ) {
    throw new Error('Invalid function arguments.');
  }
  return {
    entry,
    files: files as Record<string, string>,
    stdin,
    ...(arguments_.length ? { arguments: arguments_ } : {}),
    ...(call ? { call: call as NonNullable<ExecutionInput['call']> } : {}),
  };
}
