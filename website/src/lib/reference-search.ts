export const kinds = {
  diagnostic: ['Diagnostic', '诊断码'],
  type: ['Type', '类型'],
  struct: ['Struct', '结构体'],
  enum: ['Enum', '枚举'],
  class: ['Class', '类'],
  fn: ['Function', '函数'],
  const: ['Constant', '常量'],
  method: ['Method', '方法'],
  associated: ['Associated function', '关联函数'],
  field: ['Field', '字段'],
  case: ['Case', '枚举成员'],
} as const;
export type DeclarationKind = keyof typeof kinds;

export interface ReferenceSearchSection {
  readonly id: string;
  readonly title: string;
  readonly symbols: string;
  readonly description?: string;
  readonly kind?: DeclarationKind;
}

export function symbolParts(text: string) {
  return text.toLocaleLowerCase().split(/::|\./).filter(Boolean);
}
