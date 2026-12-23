# Grammar and precedence

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/language/grammar.md)

Use this appendix when you need the exact token order or want to resolve a parsing question. For ordinary programming examples, follow the topic pages linked from the [reference index](README.md). The grammar describes syntax; type, ownership, and failure rules decide which parsed programs are valid.

## 1. Notation

Productions use an ISO-style extended Backus-Naur form.

```text
production = term, term;
choice     = first | second;
optional   = [ element ];
repeated   = { element };
grouped    = ( first | second ), suffix;
```

The notation has the following meaning:

- quoted text denotes a terminal spelling;
- names in `UPPER_SNAKE_CASE` denote lexical tokens;
- names in `lower-kebab-case` denote syntactic nonterminals;
- `,` denotes concatenation;
- `|` denotes alternatives;
- `[ x ]` denotes zero or one occurrence of `x`;
- `{ x }` denotes zero or more occurrences of `x`;
- `( x )` groups terms;
- prose following `where` denotes a syntactic predicate that is not
  conveniently expressed in context-free EBNF.

Productions describe token sequences. Semantic analysis checks the validity of
parsed programs. Whitespace and comments are discarded by lexical analysis except
inside literals and opaque C++ source fragments.

## 2. Lexical Grammar

### 2.1 Source Text

All source text, including C++ source-fragment payloads, must be valid UTF-8.
C++ payload bytes are preserved without tokenizing their contents. The identifier
alphabet is ASCII-only. Unicode source characters may occur in comments, string
literals, C++ header names, and C++ source fragments, but not in identifiers.

```text
line-terminator = U+000A | U+000D, [ U+000A ];
horizontal-space = U+0020 | U+0009;
whitespace = horizontal-space | line-terminator;

line-comment = "//", { source-character - line-terminator },
               [ line-terminator ];
```

Block comments are not Carven tokens. Their byte spellings may occur inside an
opaque C++ source fragment because Carven does not tokenize its payload.

### 2.2 Identifiers and Keywords

```text
ASCII_LETTER = "A" | ... | "Z" | "a" | ... | "z";
DIGIT        = "0" | ... | "9";

IDENTIFIER = ( ASCII_LETTER | "_" ),
             { ASCII_LETTER | DIGIT | "_" };
```

The following spellings are reserved keywords and are not emitted as
`IDENTIFIER` tokens:

```text
reserved-keyword = "as" | "async" | "await" | "break" | "catch"
                 | "class" | "const" | "continue" | "else" | "enum" | "export"
                 | "false" | "fn" | "for" | "if" | "import" | "in" | "is"
                 | "let" | "match" | "nullptr" | "private" | "rethrow"
                 | "return" | "struct" | "test" | "throw" | "true" | "try"
                 | "using" | "var" | "while";

identifier-shaped-name = IDENTIFIER | reserved-keyword;
```

`as` participates in the cast-expression production. Spellings without a
language production, including `new` and `delete`, remain
ordinary identifiers.

Naming style conventions do not restrict syntactically valid identifiers.

The following classification distinguishes token recognition from name lookup.
`identifier-shaped-name` accepts either an `IDENTIFIER` token or a reserved
keyword token whose spelling matches the identifier alphabet. Accepting a keyword
in one name position does not change its token kind or make it a bare identifier.
There is no escaped-identifier syntax.

| Class                                                                              | Recognition layer                                      | Grammar role and legal positions                                                                                 | Reservation scope                                                         | Shadowing                                                                                       |
| ---------------------------------------------------------------------------------- | ------------------------------------------------------ | ---------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------- |
| Reserved keywords, including `async`, `await`, and `fn`                  | Lexical token classification                           | Their language productions; also identifier-shaped name positions below                                          | Bare declaration, binding, and expression names cannot use these tokens   | Cannot be shadowed as bare names                                                                |
| `self` and `cpp`                                                                   | Identifier token; contextual syntax or semantic checks | `self` is an untyped first class-operation receiver; `cpp` selects the native declaration form                   | Only those positions have special meaning                                 | Ordinary names elsewhere                                                                        |
| `ptr`                                                                              | Identifier token; structural type parsing              | `ptr<T>` and `ptr<&T>`                                                                                           | Module declarations, type parameters, and import local names are reserved | Runtime bindings do not change structural type syntax                                           |
| Provided type names, including `String`, `i32`, `Vector`, `Range`, and `Operation` | Identifier token; shared binding selection             | Named types, construction, and associated operations                                                             | No additional reservation                                                 | Type parameters and module bindings may shadow them; runtime locals shadow only expression uses |
| Provided callables, including `print`, `assert`, `addressof`, and `when_all`       | Identifier token; ordinary name lookup                 | Ordinary expression and call productions                                                                         | No lexical or module-name reservation                                     | Local bindings, module declarations, and imports may shadow them                                |
| Literal prefixes `c`, `r`, and `f`                                                 | Lexical recognition of an adjacent literal introducer  | C strings, raw strings, and interpolated strings under their literal productions                                 | Bare `c`, `r`, and `f` remain identifiers                                 | Ordinary names may use them; bindings do not alter adjacent prefix recognition                  |
| `#[cpp]`                                                                           | Exact lexical source-fragment introducer               | One complete `CPP_SOURCE_FRAGMENT` token at module scope                                                         | Bare `cpp` remains an identifier; no general attribute-name grammar       | Name lookup does not participate in fragment recognition                                        |
| Module path components                                                             | Identifier-shaped tokens; module-reference parsing     | Module and craft path components; `std::` selects the standard-library domain                                    | Paths do not reserve bare names                                           | Path selection follows module resolution                                                        |
| Qualified and member name components                                               | Identifier-shaped tokens; name-position parsing        | After expression `.`, `::`, or `->`; after type or pattern `::`; global C++ path roots; native header selections | Keywords are accepted only in these positions                             | Carven or C++ lookup determines the selected declaration                                        |
| Tuple positions                                                                    | Number token with syntax-checked decimal spelling      | After expression `.` or `->`; zero-based positional fields                                                       | Not names and not subject to name lookup                                  | Semantic analysis requires a tuple and an existing slot                                         |

Source declaration names, unqualified expression names, and source-module `using`
selections require `IDENTIFIER`. A global C++ path or a qualified/member name may
use keyword spellings: `::vendor::cancel`, `value.cancel()`, and `::vendor::async`
are parsed as names. Parsing does not prove that the selected declaration exists
or is accessible. Native name spellings must also pass Carven's C++ identifier
check; C++ validates the selected declarations and operations.

The adjacent prefix `c"` starts a `CStringLiteral` token. Its quoted payload
uses ordinary string decoding, but decoded NUL is rejected at the originating
character or escape. `c` by itself remains an identifier; `c "text"` is not
one literal. C strings admit neither raw forms nor implicit concatenation.

### 2.3 Numeric Literals

```text
HEX_DIGIT    = DIGIT | "a" | ... | "f" | "A" | ... | "F";
BINARY_DIGIT = "0" | "1";
OCTAL_DIGIT  = "0" | ... | "7";

decimal-exponent = ( "e" | "E" ), [ "+" | "-" ], DIGIT, { DIGIT };
decimal-digits = DIGIT, { DIGIT };

integer-suffix = "i8" | "i16" | "i32" | "i64"
               | "u8" | "u16" | "u32" | "u64"
               | "isize" | "usize"
               | "ns" | "us" | "ms" | "s";

floating-suffix = "f32" | "f64";

decimal-integer-literal = decimal-digits, [ integer-suffix ];

decimal-floating-core = decimal-digits, ".", decimal-digits,
                        [ decimal-exponent ]
                      | decimal-digits, decimal-exponent;

decimal-floating-literal = decimal-floating-core, [ floating-suffix ]
                         | decimal-digits, floating-suffix;

hexadecimal-literal = "0", ( "x" | "X" ), HEX_DIGIT, { HEX_DIGIT },
                      [ integer-suffix ];

binary-literal = "0", ( "b" | "B" ), BINARY_DIGIT, { BINARY_DIGIT },
                 [ integer-suffix ];

octal-literal = "0", ( "o" | "O" ), OCTAL_DIGIT, { OCTAL_DIGIT },
                [ integer-suffix ];

NUMBER_LITERAL = hexadecimal-literal
               | binary-literal
               | octal-literal
               | decimal-floating-literal
               | decimal-integer-literal;
```

Numeric signs are prefix operators and are not part of `NUMBER_LITERAL`.
Suffixes are contiguous with their literal. C++ suffix aliases such as `f`,
`l`, and `ul` are not Carven tokens.

A decimal spelling with a floating suffix is a `decimal-floating-literal` even
when its value portion contains neither a decimal point nor an exponent. Thus
`1f32` and `1f64` are floating literals, while `1` and `1i32` are integer
literals.

The integer suffixes `ns`, `us`, `ms`, and `s` construct standard `Duration`
values. Decimal, hexadecimal, binary, and octal integer spellings are admitted.
Scaling to signed 64-bit nanoseconds is checked during compilation, including
the minimum negative value. These suffixes do not apply to floating literals.
A duration literal directly selects the `Duration` declaration from `std::time` without
introducing that name into source scope. An explicit `Duration` type name still
requires an ordinary import.

### 2.4 Character and String Literals

```text
simple-escape = "\\'" | "\\\"" | "\\\\" | "\\n" | "\\t"
              | "\\r" | "\\0";

unicode-escape = "\\u{", HEX_DIGIT, { HEX_DIGIT }, "}"
                 where the hexadecimal digit count is at most six;

CHAR_LITERAL = "'",
               ( character-scalar | simple-escape | unicode-escape ),
               "'";

C_STRING_LITERAL = "c", single-line-string;  (* adjacent prefix; decoded NUL forbidden *)

single-line-string = "\"",
                 { string-scalar | simple-escape | unicode-escape },
                 "\"";

STRING_LITERAL = single-line-string | multiline-string | raw-string;
```

`multiline-string` opens with three quotes immediately followed by LF or CRLF.
Its closing triple quote starts on a separate line after optional spaces or tabs;
ordinary code may follow it. Decoding removes common body indentation and normalizes
physical line endings to LF.
`raw-string` starts with adjacent `r`, zero or more `#`, and one or three
quotes; its closing delimiter uses the same quote count followed by the same
number of `#`. Its body has no escapes or interpolation. The one-quote form is
single-line; the three-quote form uses multiline layout. These forms produce
the same `StringLiteral` token and decoded value as an ordinary literal.

`character-scalar` is one directly encoded UTF-8 Unicode scalar other than
`'`, `\`, or a line terminator. `string-scalar` is one directly encoded UTF-8
Unicode scalar other than `"`, `\`, or a line terminator. Character and
single-line string literals must terminate on the line on which they begin.

The decoded value of a character literal must contain exactly one Unicode
scalar. A Unicode escape must denote a scalar in `U+0000..U+10FFFF` excluding
the surrogate range `U+D800..U+DFFF`. The spellings `\xNN`, `\uXXXX`, and
`\UXXXXXXXX` are not accepted. Literal decoding performs no Unicode
normalization.

Interpolated strings are expressions with an adjacent `f"` prefix. A standalone
`f` remains an identifier. Their text uses the same escapes and UTF-8 rules:

```text
interpolated-string = 'f"', { interpolation-text | interpolation-hole }, '"'
                    | 'f"""', multiline-interpolation-body, '"""';
interpolation-hole = "{", expression, [ ":", format-specification ], "}";
format-specification = { format-text | interpolation-hole };
```

`interpolation-text` excludes unescaped quotes, braces, and line terminators;
`{{` and `}}` represent literal braces. `format-text` ends at a brace and uses
ordinary text escapes. Escaped scalars are decoded as text, without rescanning
for interpolation delimiters. Raw line terminators are allowed inside hole
expressions under ordinary expression rules. Parentheses, brackets, braces,
strings, and nested interpolation belong to the hole expression; only a
top-level `:` distinct from `::` starts its format specification. Empty holes
are invalid.

`multiline-interpolation-body` follows the shared multiline boundary and layout
rules. Individual double quotes and pairs of double quotes are ordinary text; an
unescaped triple quote is its closing delimiter. Escaped braces and holes
retain the rules above. Raw and interpolated prefixes cannot be combined.

Adjacent string literal tokens do not form one token and are not implicitly
concatenated by the Carven grammar.

### 2.5 C++ Header Names

```text
CPP_ANGLE_HEADER_NAME = "<", cpp-angle-header-content, ">";
CPP_QUOTE_HEADER_NAME = "\"", cpp-quote-header-content, "\"";
cpp-angle-header-content = cpp-angle-header-character,
                           { cpp-angle-header-character };
cpp-angle-header-character = source-character - ">" - line-terminator - U+0000;
cpp-quote-header-content = cpp-quote-header-character,
                           { cpp-quote-header-character };
cpp-quote-header-character = source-character - "\"" - line-terminator - U+0000;
```

Immediately after an `import` token and intervening whitespace or line comments,
`<` and `"` begin dedicated C++ header-name tokens. Their content is nonempty,
ends at the matching delimiter, and cannot contain a line terminator or NUL.
No Carven escape decoding or interpolation occurs. Outside that lexical context,
`<` is an operator token and `"` begins an ordinary Carven string literal.

### 2.6 C++ Source Fragments

```text
cpp-fence = "-", "-", "-", { "-" };

CPP_SOURCE_FRAGMENT = "#[cpp]",
                      horizontal-space, { horizontal-space },
                      cpp-fence, { horizontal-space }, line-terminator,
                      cpp-source-tail;
```

The exact introducer is `#[cpp]`; no whitespace is allowed inside it. It starts
a dedicated source-fragment token; there is no general attribute-name production. At least
one horizontal-space character separates it from an opening fence of at least
three `-` characters. Only horizontal space may follow that fence before the
required line terminator.

`cpp-source-tail` is scanned as bytes through the first matching closing fence
line. The closing fence uses exactly the same number of `-` characters as the
opening fence. It is the only non-horizontal-space content on its line and may
be indented. The payload is every byte before that closing line and may be
empty. A line terminator after the closing line is not part of the token. The
complete form, including both fences, is one `CPP_SOURCE_FRAGMENT` token and has
no terminating semicolon.

Scanning compares lines with the closing fence and treats other payload bytes
as opaque. A matching line ends the fragment even inside a C++ construct.
Choose a longer fence when the payload contains a matching line.

### 2.7 Punctuators

Lexical analysis uses maximal munch. The punctuator set is:

```text
( ) [ ] { } , . .. ... ..= : ;
+ - * / % ! ? = < > & | ^ ~
+= -= *= /= %= != == <= >= ++ --
&& || << >> &= |= ^= <<= >>=
-> => :: |>
```

## 3. Source Modules and Items

The source-module grammar describes the order and shape of source items.

```text
source-module = { import-declaration },
              { top-level-item };

top-level-item = module-item
               | cpp-import-function-declaration
               | cpp-export-function-definition
               | test-declaration
               | CPP_SOURCE_FRAGMENT
               | statement;

(* A top-level const binding is a module constant declaration;
   const test introduces a test, const { a const block,
   const if a conditional, const match a match, and const for a loop. *)
module-item = [ visibility-modifier ], module-declaration;

visibility-modifier = "private" | "export";

module-declaration = enum-declaration
                   | struct-declaration
                   | class-declaration
                   | function-definition
                   | module-constant-declaration;

cpp-import-function-declaration = [ visibility-modifier ],
                                  "import", "(", "cpp", ")",
                                  function-head, [ "=", cpp-function-target ], ";";

cpp-function-target = "::", cpp-name;

cpp-export-function-definition = [ "private" ], "export", "(", "cpp", ")",
                                 function-head, function-body;

module-constant-declaration = "const", declaration-name,
                              [ ":", type ],
                              "=", expression, ";";

declaration-name = IDENTIFIER
                   where the token spelling is not "_";
```

Imports form one contiguous prefix. A later `import-declaration` cannot occur
after a `top-level-item`.

Top-level `const` bindings use `module-constant-declaration`. Top-level `let` and
`var` bindings are statements in the implicit entry body. `const` blocks execute
during semantic analysis. Namespace blocks are unsupported.

### 3.1 Imports

```text
import-declaration = module-import-declaration
                   | cpp-header-import-declaration;

module-import-declaration = "import", module-reference,
                            "using", ( using-list | ( import-item | "*" ), ";" );

cpp-header-import-declaration = "import",
                                ( CPP_ANGLE_HEADER_NAME
                                | CPP_QUOTE_HEADER_NAME ),
                                ( ";"
                                | "using", cpp-using-list
                                | "using", cpp-name,
                                  ( [ import-alias ], ";"
                                  | "::", ( cpp-using-list | "*", ";" ) ) );

cpp-name = identifier-shaped-name, { "::", identifier-shaped-name };

cpp-import-item = identifier-shaped-name, [ import-alias ];

cpp-using-list = "{", cpp-import-item,
                 { ",", cpp-import-item }, [ "," ], "}";

module-reference = module-path
                 | ".", module-path
                 | module-component, "::", module-path;

module-component = IDENTIFIER | reserved-keyword;
module-path = module-component, { ".", module-component };

import-alias = "as", IDENTIFIER;
import-item = IDENTIFIER, [ import-alias ];

using-list = "{", import-item, { ",", import-item }, [ "," ], "}";
```

Module components accept every identifier-shaped spelling, including keywords.
C++ selection paths and lists also accept keyword spellings as original names.
Both module and native selections accept optional local aliases, which must be
identifiers. Lists contain simple names with optional aliases; qualified names,
nested lists, and wildcards are not list items. A shared C++ path precedes the
list: `import <print> using std::{ print, println as write_line }`.

List imports end with `}` and reject a following semicolon. Non-list imports
require a terminating semicolon. These rules apply to source modules and C++
headers; line breaks do not terminate imports.

For a batch supplying the named modules and native headers, imports have these forms:

```carven
import math using answer;
import .math using *;
import json::parser using parse;
import geometry.vector using { Point, length }
import <cstdint>;
import "native/provider.hpp";
```

Quoted strings, `/`, and `..` are not module-reference productions. `craft` is
an ordinary identifier.

### 3.2 Enumerations

```text
enum-declaration = "enum", IDENTIFIER, [ type-parameter-clause ],
                   [ ":", type ],
                   "{", enum-case-list, "}";

enum-case-list = enum-case, { ",", enum-case }, [ "," ];

enum-case = IDENTIFIER, [ enum-payload | "=", expression ];

enum-payload = "(", type, { ",", type }, [ "," ], ")";
```

An enum declaration has at least one case and has no trailing semicolon.
Payload syntax, underlying-type syntax, and initializer syntax are parsed
independently; the semantic specification defines which combinations are
valid.

### 3.3 Structures

```text
struct-declaration = "struct", IDENTIFIER, [ type-parameter-clause ],
                     "{", { const-block | struct-field, "," }, [ struct-field ], "}";

struct-field = IDENTIFIER, ":", type;
```

The declaration has no trailing semicolon in Carven syntax. Struct bodies
admit fields and static blocks.

### 3.4 Classes and functions

```text
class-declaration = "class", IDENTIFIER, [ type-parameter-clause ],
                    "{", { class-member }, [ struct-field ], "}";
class-member = const-block | struct-field, ","
             | [ "private" ], class-operation;
class-operation = [ function-modifier ], "fn", IDENTIFIER, [ type-parameter-clause ],
                  "(", [ class-parameter-list ], ")",
                  [ "->", function-result-type ], [ throw-clause ], function-body;
class-parameter-list = receiver, [ ",", [ function-parameter-list ] ]
                     | function-parameter-list;
receiver = [ "&" | "&&" ], "self";
```

The final field may omit its comma before `}`. An instance operation's first
parameter is untyped `self`, `&self`, or `&&self`. This fixed spelling is
contextual, not a globally reserved keyword. Without that receiver, a class
function is an associated operation; no `static` keyword is needed. Other
parameters require ordinary type annotations. Class fields and operations
may be interleaved. Class patterns, nested declarations, and C++ boundary
operations are not admitted within class bodies.
Associated operations may use `async fn`; async operations with an instance
receiver are rejected.

#### Functions

```text
function-definition = function-head, function-body;

function-body = ordinary-block | "=>", expression, ";";

function-head = [ function-modifier ], "fn", IDENTIFIER, [ type-parameter-clause ],
                "(", [ function-parameter-list ], ")",
                [ "->", function-result-type ],
                [ throw-clause ];

function-modifier = "const", [ "async" ] | "async", [ "const" ];

function-parameter-list = function-parameter,
                          { ",", function-parameter }, [ "," ];

function-parameter = parameter
                   | "const", binding-target, [ ":", type ];

parameter = [ access-marker ], binding-target, [ ":", type ];

access-marker = "&" | "&&";

function-result-type = type;

throw-clause = "throw", ( "(", ")" | named-type, { "+", named-type } );
```

Function definitions are top-level items or class operations. `import(cpp)` uses the same function
head, an optional `= ::qualified::target` binding, and `;`;
`export(cpp)` uses either function-body form. Ordinary `export` visibility may
prefix `import(cpp)`; `export(cpp)` and `import(cpp)` cannot be combined.
`export(cpp)` retains bare Carven visibility; its `export` token belongs to the
C++ interface form, not the ordinary visibility modifier.
`private export(cpp)` retains module-private Carven visibility. `export`
and `export(cpp)` cannot be stacked.
Both `const async fn` and `async const fn` apply the same two modifiers.
`async` introduces a function declaration, a test declaration, or an `async let` binding.

The optional `const` before `fn` declares that the function can execute in the
static stage. In a `const fn` body, semantically reachable named source calls must
select known `const fn` targets. Known lambda signatures and bodies are checked
recursively; unknown callable targets fail admission. Ordinary constant conditions
do not remove this definition check; operations after an unconditional return
need no executor capability.
A `const` function parameter requires a static argument at each call. It takes
no access marker and is never the `self` receiver. Lambda parameters use
`parameter` without this modifier.
`throw` introduces the callable's failure contract after the success result.
`throws` is an ordinary identifier. Nested functions and default arguments have
no syntax.
Named functions and class operations support checked parameterized bodies.
Class operations inherit their owner's parameters and may declare additional
parameters with the same clause.

```text
type-parameter-clause = "<", generic-parameter,
                        { ",", generic-parameter }, [ "," ], ">";
generic-parameter = "throw", IDENTIFIER
                  | IDENTIFIER, [ ":", predicate, { "+", predicate } ];
predicate = qualified-name;
```

A plain identifier declares a type parameter; `throw E` declares a failure-set
parameter. An application supplies a type or a failure clause in the declared
position. `throw ()` denotes an empty failure set.

### 3.5 Module Constants

The `module-constant-declaration` production is defined with the other
top-level items in section 3. It always has a named target, an initializer, and
a terminating semicolon. The spelling `_` is not a declaration name at module
scope. `private` and `export` may prefix the declaration through the common
`module-item` rule.

### 3.6 Tests

```text
test-declaration = [ function-modifier ], "test", [ STRING_LITERAL ], test-block;

test-block = "{", { statement }, "}";
```

A test declaration is a top-level item and cannot follow `export`. It has no
parameter or result syntax. A name is optional; explicit names must be unique
within their module. Anonymous tests are identified by source location in reports.
`async test` admits await and lexical children. `const test` and `const async test`
run when selected for test compilation. Both admit static asynchronous operations. Combined
modifiers accept either order, with `const async test` as the canonical spelling.

`check`, `require`, `fail`, and the printing names are ordinary identifiers.
Their calls use the ordinary expression grammar in tests, functions, and lambdas.
Name resolution and argument constraints are semantic rules.

## 4. Types

```text
type = projected-type | named-type | array-type | slice-type | tuple-type
     | grouped-type | function-type | pointer-type;

grouped-type = "(", type, ")";

tuple-type = "(", ")"
           | "(", type-list-element, ",",
             [ type-list-element, { ",", type-list-element }, [ "," ] ], ")";

type-list-element = type;

pointer-type = "ptr", "<", [ "&" ], type, ">";

named-type = qualified-type-name, [ type-arguments ];
projected-type = IDENTIFIER, "<", type, ">", "(", expression,
                 [ ",", expression ], ")";

type-arguments = "<", generic-argument,
                 { ",", generic-argument }, [ "," ], ">";
generic-argument = type | throw-clause;

qualified-type-name = IDENTIFIER, { "::", identifier-shaped-name }
                    | "::", identifier-shaped-name,
                      { "::", identifier-shaped-name };

qualified-name = IDENTIFIER, { "::", identifier-shaped-name };

array-type = "[", type, ";", expression, "]";

slice-type = "[", type, "]";

function-type = "fn",
                "(", [ function-type-parameter-list ], ")",
                "->", function-result-type,
                [ throw-clause ];

function-type-parameter-list = function-type-parameter,
                               { ",", function-type-parameter },
                               [ "," ];

function-type-parameter = [ access-marker ], type;
```

`String` is an `IDENTIFIER`. Its factories, dot methods, and `.bytes`/`.chars`
projections use ordinary member and call syntax.

The standard `Range<T>` type denotes an integer interval value; `T`
must be a builtin integer type. Half-open and closed intervals have this type.

Unqualified `ptr` in type position constructs a pointer type. Its optional inner
`&` selects writable target access; `ptr<&&T>` is invalid. This marker is part of
the pointer-type production. `*p` is dereference; `p->member`
abbreviates `(*p).member`. Neither spelling adds an address-of operation.

A named type can carry a nonempty generic argument list after its qualified name.
Arguments use their declared kind: an ordinary type or a `throw` failure clause.
A tuple such as `(i32, bool)` is one type argument.
Nested lists may close with `>>`; token splitting applies only during type
parsing and leaves expression shift operators unchanged.

Tuple types are positional products and preserve nesting. `(T)` groups a type;
`(T,)` is a one-element tuple. `()` denotes `void`, the empty product.
There is no type-alias declaration or general reference-type syntax.

## 5. Statements and Blocks

### 5.1 Ordinary Blocks

```text
ordinary-block = "{", { statement }, "}";
```

An ordinary block contains statements only and never contains an implicit result
expression. An empty ordinary block is valid.

### 5.2 Statement Categories

```text
statement = simple-statement
          | const-block
          | while-statement
          | for-statement
          | control-flow-statement;

simple-statement = variable-declaration
                 | return-statement
                 | throw-statement
                 | rethrow-statement
                 | break-statement
                 | continue-statement
                 | assignment-statement
                 | update-statement
                 | expression-statement;

assignment-statement = assignment-form, ";";

update-statement = update-form, ";";

expression-statement = expression, ";";

control-flow-statement = if-statement | match-form | try-form;

const-block = "const", [ STRING_LITERAL ], ordinary-block;
```

A direct unparenthesized `if`, `match`, or `try` at the beginning of a statement
starts a `control-flow-statement`; it is not a `simple-statement`. Parentheses
can make a control expression part of an expression statement.

The grammar has no standalone `{ ... }` block statement.
`const` blocks may appear at module scope or within statement blocks and do not
take a trailing semicolon.

### 5.3 Assignment and Update Forms

```text
assignment-form = expression, assignment-operator, expression;

assignment-operator = "=" | "+=" | "-=" | "*=" | "/=" | "%="
                    | "&=" | "|=" | "^=" | "<<=" | ">>=";

update-form = update-operator, prefix-expression;

update-operator = "++" | "--";
```

Assignment and update forms are actions, not expressions. They occur only in
the statement and `for` productions that explicitly admit them. Semantic
analysis determines whether the parsed target is mutable and assignable.

### 5.4 Variable Declarations

```text
variable-declaration = variable-declaration-head, ";";

variable-declaration-head = binding-kind, binding-target,
                            [ ":", type ],
                            "=", expression;

binding-kind = "let" | "var" | "const" | "async", "let";

named-binding-target = IDENTIFIER;

binding-target = named-binding-target
               | "(", binding-target, ")"
               | tuple-binding-target;

tuple-binding-target = "(", ")"
                     | "(", binding-target, ",",
                       [ binding-target, { ",", binding-target }, [ "," ] ], ")";
```

Every variable declaration has an initializer. The
identifier spelling `_` is a discard binding target; every other identifier,
including one beginning with `_`, is named. `let`, `var`, and local `const`
also accept recursive tuple targets such as `(a, _, (b, c))`. A trailing comma
distinguishes a one-element tuple target `(a,)` from grouped target `(a)`.
Targets preserve tuple positions and nesting; `_` discards its position,
including a `void` slot. Parameters and range bindings accept the same recursive
targets. `async let` requires one named target.

### 5.5 Control Transfer

```text
return-statement = "return", [ expression ], ";";

throw-statement = "throw", expression, ";";

rethrow-statement = "rethrow", ";";

break-statement = "break", ";";

continue-statement = "continue", ";";


```

The grammar does not decide whether a control-transfer form is valid at its
location. A call to the imported `cancel` names one lexical child. Analysis validates its
identity and owning scope. It requests cancellation without transferring control.
Its operand is a bare identifier, not a general expression.

### 5.6 While Statements

```text
while-statement = "while", [ expression ], ordinary-block;
```

The loop body is always braced. `while { ... }` has no condition.

### 5.7 For Statements

```text
for-statement = "const", "for", range-for-header, ordinary-block
              | "for", for-header, ordinary-block;

for-header = range-for-header | c-style-for-header;

range-for-header = for-binding, "in", range-for-source;

range-for-source = expression;

for-binding = [ "&" ], binding-target, [ ":", type ];

c-style-for-header = [ for-initializer ], ";",
                         expression, ";",
                         [ for-step-list ];

for-initializer = variable-declaration-head
                | assignment-form
                | expression;

for-step-list = for-step, { ",", for-step };

for-step = assignment-form | update-form | expression;
```

The first semicolon in a C-style header terminates the optional
`for-initializer`; it is not part of `variable-declaration-head`.

`const for` admits only a range header. Whether its range is static is a
semantic rule.

`..` and `..=` are maximal-munch tokens. Range expressions are available in
ordinary expression positions and require both bounds. Omitted bounds are
permitted only in range patterns. Step and implicit-reverse forms are not supported.

## 6. Branch Blocks

Braced `if-statement` branches, `if-form` result branches, protected `try-form`
bodies, and braced match or catch arms use `branch-block`.

```text
branch-block = "{", { statement }, [ branch-result ], "}";

branch-result = expression;
```

A branch block is a structural component of `if-statement`, `if-form`,
`match-form`, or `try-form`; it is not a general expression and cannot appear
independently.

A trailing unparenthesized `if-form`, `match-form`, or `try-form` without a
terminating semicolon inherits the containing branch’s statement or value role.
An inherited `if-form` has braces on every branch; an `if-statement` with any
arrow branch retains its statement role. A semicolon ends an expression
statement, and parentheses retain an explicitly grouped expression.

## 7. Expressions

<span id="precedence"></span>

### 7.1 Precedence and Associativity

The expression grammar is ordered from the loosest binding form to the tightest.

```text
expression = access-expression | pipeline-expression;
pipeline-expression = range-expression, { "|>", pipeline-call, [ "?" ] };
pipeline-call = qualified-name, [ type-arguments ], "(", [ argument-list ], ")";

range-expression = logical-or-expression,
                   [ ( ".." | "..=" ), logical-or-expression ];

access-expression = access-marker, expression;

logical-or-expression = logical-and-expression,
                        { "||", logical-and-expression };

logical-and-expression = bitwise-or-expression,
                         { "&&", bitwise-or-expression };

bitwise-or-expression = bitwise-xor-expression,
                        { "|", bitwise-xor-expression };

bitwise-xor-expression = bitwise-and-expression,
                         { "^", bitwise-and-expression };

bitwise-and-expression = comparison-expression,
                         { "&", comparison-expression };

comparison-expression = shift-expression,
                        [ comparison-operator, shift-expression ];

comparison-operator = "==" | "!=" | "<" | "<=" | ">" | ">=";

shift-expression = additive-expression,
                   { ( "<<" | ">>" ), additive-expression };

additive-expression = multiplicative-expression,
                      { ( "+" | "-" ), multiplicative-expression };

multiplicative-expression = cast-expression,
                            { ( "*" | "/" | "%" ), cast-expression };

cast-expression = prefix-expression,
                  { "as", type };
```

Binary operators expressed with repetition are left-associative. Comparison
operators are one non-associative level: an unparenthesized expression contains
at most one comparison operator. Cast expressions are left-associative. Prefix
and postfix operations bind more tightly than `as`; `as` binds more tightly
than multiplication, division, remainder, addition, and subtraction.

Carven has no comma expression. Commas belong only to explicit lists, separators,
or alternative productions.

### 7.2 Prefix Expressions

```text
prefix-expression = prefix-operator, prefix-expression
                  | await-expression
                  | postfix-expression;

prefix-operator = "!" | "-" | "~" | "*";

await-expression = "await", await-operand, { propagation-operation };

await-operand = prefix-operator, await-operand
              | "await", await-operand
              | nonpropagating-postfix-expression;

nonpropagating-postfix-expression = primary-expression,
                                   { call-operation | index-operation
                                   | member-operation };
```

`await action()?` applies propagation to the awaited completion. The `?`
marker is parsed outside the await operand. Grouping starts a full expression,
so `await (action()?)` instead propagates inside the operand. A call, member, or
index operation on an awaited result requires grouping, such as
`(await action()).member`; the postfix operations in `await action().member`
belong to its operand.

### 7.3 Postfix Expressions

```text
postfix-expression = primary-expression, { postfix-operation };

postfix-operation = call-operation
                  | type-arguments
                  | index-operation
                  | member-operation
                  | propagation-operation;

call-operation = "(", [ argument-list ], ")";

argument-list = call-argument, { ",", call-argument }, [ "," ];

call-argument = expression-list-element;

expression-list-element = expression;

index-operation = "[", expression, "]";

member-operation = ( "." | "::" | "->" ), identifier-shaped-name
                 | ( "." | "->" ), tuple-position;

tuple-position = "0" | NONZERO_DECIMAL_DIGIT, { DECIMAL_DIGIT };

propagation-operation = "?";
```

`tuple-position` uses decimal digits without leading zeros, separators, suffixes,
or exponents. Numeric fields chain normally: `value.0.1` selects two positions,
and `pointer->0` is `(*pointer).0`. Decimal components following a member dot or
arrow remain separate from the next dot; ordinary numeric literals retain their
floating-point syntax. `::` and a bare leading dot do not introduce positional
fields.

Postfix type arguments are recognized only when the complete list is followed
by `(` or `::`. The decision uses tokens; expression comparisons and shifts
otherwise retain their ordinary parsing. A parameterized enum qualifier can
select a case, as in `Maybe<i32>::Some(1)`.

### 7.4 Primary Expressions

```text
primary-expression = interpolated-string
                   | literal
                   | construction-expression
                   | contextual-case-expression
                   | IDENTIFIER
                   | global-cpp-name
                   | grouped-expression
                   | tuple-expression
                   | array-expression
                   | lambda-expression
                   | if-form
                   | match-form
                   | const-expansion
                   | try-form;

const-expansion = "const", "for", range-for-header, "=>", expression;

literal = NUMBER_LITERAL | STRING_LITERAL | C_STRING_LITERAL | CHAR_LITERAL
        | "true" | "false" | "nullptr";

global-cpp-name = "::", identifier-shaped-name,
                  { "::", identifier-shaped-name };

contextual-case-expression = ".", IDENTIFIER;

grouped-expression = "(", expression, ")";

tuple-expression = "(", ")"
                 | "(", expression-list-element, ",",
                   [ expression-list-element,
                     { ",", expression-list-element }, [ "," ] ], ")";

construction-expression = construction-type,
                          "{", [ construction-initializer-list ], "}"
                        | "{", [ construction-initializer-list ], "}";

construction-type = named-type | function-type;

construction-initializer-list = positional-initializer-list
                              | field-initializer-list;

positional-initializer-list = expression,
                              { ",", expression },
                              [ "," ];

field-initializer-list = "..."
                       | field-initializer, { ",", field-initializer },
                         [ "," | ",", "..." ];

field-initializer = IDENTIFIER, [ ":", expression ];

array-expression = "[", [ array-element-list ], "]"
                 | "[", expression, ";", expression, "]";

array-element-list = expression,
                     { ",", expression },
                     [ "," ];

lambda-expression = "[", [ capture-list ], "]",
                    "(", [ lambda-parameter-list ], ")",
                    [ "->", type ], [ throw-clause ],
                    ( ordinary-block | "=>", expression );

capture-list = capture, { ",", capture }, [ "," ];
capture = [ "&" ], IDENTIFIER;

lambda-parameter-list = parameter, { ",", parameter }, [ "," ];
```

An expression-bodied lambda does not consume a trailing semicolon or comma;
these delimit the enclosing declaration, statement, or argument list. The body
is one complete expression, including nested lambdas and value control forms.

An access expression begins only at the start of an `expression` production.
Its marker therefore covers the complete expression to its right. Infix `&`
and `&&` remain bitwise-and and logical-and at their existing precedence
levels. Access markers introduce no call-specific syntax: a marked argument
is an ordinary access expression. Captures and range bindings admit only their
separate optional `&` marker, not `&&`.

Parentheses group an expression and do not introduce a block. The grammar
provides no C-style cast syntax or parenthesized object-construction alternative.
`.Case` is a contextual-case expression; `.Case(arguments)` is that expression
followed by an ordinary call operation. The semantic specification determines
whether the selected case is a value or callable and whether contextual type
information is sufficient.

## 8. Conditional Forms

```text
if-statement = [ "const" ], "if", condition, if-statement-body,
               { "else", "if", condition, if-statement-body },
               [ "else", if-statement-body ];

if-statement-body = branch-block | "=>", simple-statement;

condition = expression, [ "is", type ];
if-form = [ "const" ], "if", condition, branch-block,
          { "else", "if", condition, branch-block },
          [ "else", branch-block ];
```

At the beginning of a statement, each conditional branch may use either a
block or `=>` followed by one simple statement with its required semicolon.
Direct nested control statements and `const` blocks require braces. All
`else if` and `else` arms belong to the same chain.

In expression position, `if-form` requires braced result branches. Arrow
branches do not produce a value.

A leading `const` makes the whole chain a static selection; `else if` arms do
not repeat it.

## 9. Try and Match Forms

A `try` form uses the following typed catch shell:

```text
try-form = "try", branch-block, "catch", "{", [ catch-arm-list ], "}";
catch-arm-list = catch-arm, { ",", catch-arm }, [ "," ];
catch-arm = catch-pattern, [ "if", expression ], "=>", match-arm-body;
catch-pattern = catch-atom, { "|", catch-atom };
catch-atom = "_" | named-type, "(", pattern, ")";
```

### 9.1 Match Form and Patterns

```text
match-form = [ "const" ], "match", expression,
             "{", [ match-arm-list ], "}";

match-arm-list = match-arm, { ",", match-arm }, [ "," ];

match-arm = pattern, [ "if", expression ], "=>", match-arm-body;

pattern = or-pattern;

or-pattern = atomic-pattern, { "|", atomic-pattern };

atomic-pattern = wildcard-pattern
               | literal-pattern
               | negative-number-pattern
               | binding-pattern
               | constraint-pattern
               | case-pattern
               | tuple-pattern
               | struct-pattern
               | array-pattern
               | "(", pattern, ")"
               | range-pattern;

tuple-pattern = "(", ")"
              | "(", pattern, ",", [ pattern, { ",", pattern }, [ "," ] ], ")";

struct-pattern = [ qualified-name ], "{", [ struct-pattern-fields ], "}";

struct-pattern-fields = "...", [ "," ]
                      | struct-pattern-field, { ",", struct-pattern-field },
                        [ ",", "..." ], [ "," ];

struct-pattern-field = IDENTIFIER, [ ":", pattern ] | "&", IDENTIFIER;

array-pattern = "[", [ pattern-list ], "]";

range-pattern = shift-expression, "..", [ shift-expression ]
              | "..", shift-expression
              | [ shift-expression ], "..=", shift-expression;

wildcard-pattern = "_";

literal-pattern = NUMBER_LITERAL | STRING_LITERAL | C_STRING_LITERAL | CHAR_LITERAL
                | "true" | "false";

negative-number-pattern = "-", NUMBER_LITERAL;

binding-pattern = [ "&" ], IDENTIFIER;

case-pattern = case-name, [ "(", [ pattern-list ], ")" ];

case-name = ".", IDENTIFIER
          | qualified-name, "::", identifier-shaped-name;

pattern-list = pattern, { ",", pattern }, [ "," ];

constraint-pattern = "is", constraint-operand;

constraint-operand = qualified-name | array-type;
```

Patterns are a syntactic category independent from `expression`. Range bounds
are expressions; parentheses permit the full expression grammar. An unparenthesized
`|` separates pattern alternatives. Range operators are non-associative.
A bare identifier introduces a binding; it does not match membership in a
stored range.

Struct patterns select named fields. A field without `:` introduces a binding
with the field's name; `&field` introduces a Write binding. The trailing `...`
permits omitted fields and must be the final entry. The optional qualifier names
the subject's struct declaration. Array patterns require the fixed array's exact
element count; they do not admit rest patterns.

### 9.2 Match Arm Bodies

```text
match-arm-body = match-expression-arm
               | control-transfer-form
               | branch-block;

control-transfer-form = return-form | throw-form | "rethrow"
                      | "break" | "continue";

return-form = "return", [ expression ];

throw-form = "throw", expression;

match-expression-arm = expression;
```

The comma separating arms is not part of an arm body. A concise control-transfer
arm has no semicolon. Declarations, loops, and multiple statements require a
`branch-block`.

## 10. Syntactic Disambiguation

The following rules resolve grammar ambiguities without name lookup or type
lookup.

### 10.1 Statement and Expression Boundaries

- At the beginning of a statement, an unparenthesized `if`, `match`, or `try`
  starts a complete `control-flow-statement`.
- An expression statement is terminated by `;`; its value is not part of the
  enclosing syntax.
- An ordinary expression immediately followed by the closing brace of a
  `branch-block` is a `branch-result` candidate.
- A trailing `if-form`, `match-form`, or `try-form` without `;` occupies the role
  required by its branch position.

### 10.2 Branch Parsing

The parser first recognizes statement forms in a branch block. An ordinary
expression followed by `;` is a statement. An ordinary expression directly
followed by the branch closing brace is the optional branch result. A nested
`if-form`, `match-form`, or `try-form` inherits the syntactic role of the branch
position in which it appears.

### 10.3 Lists and Separators

Every explicitly delimited comma-separated list admits at most one optional
trailing comma when its production says `[ "," ]`. A trailing comma never
creates an empty element. A comma not owned by such a production is invalid.

### 10.4 Patterns

The keyword `is` always starts a constraint pattern. An identifier followed by
`{` starts a struct pattern; otherwise a bare identifier is parsed as
`binding-pattern` without consulting a symbol table. Enum case-pattern syntax
uses `.Case` or `Owner::Case`, optionally followed by a parenthesized pattern
list; semantic analysis validates the selected case and its payload arity. The
`|` tokens between
`atomic-pattern` nodes belong to the pattern grammar; bitwise `|` belongs to the
expression grammar outside a pattern.

### 10.5 Construction and Calls

`T { ... }` supplies an explicit construction type. `{ ... }` omits the type
and needs a known expected type. It accepts positional fields, named fields
with an optional trailing `...`, or an empty initializer. In match and catch arm bodies, a leading `{` followed by
`IDENTIFIER :` or `...` begins a construction expression. Other leading braces begin a
branch block, so an empty `{}` remains an empty block. Use `({})` for an empty
construction arm. Required function and control-flow bodies remain blocks.
These decisions use tokens only, without name or type lookup.
Parentheses following a parsed expression always start a call operation.
`T(...)` is parsed as a call regardless of the name's resolved meaning. The
production accepts the `construction-type` forms defined above.

In a control-flow header whose expression is followed immediately by a required
body, the `{` at the header's outer delimiter depth always begins that body. A
construction expression at that depth must therefore be grouped to remain part
of the header expression. This applies equally to named and function
construction types. As syntax-only examples, `while ready {}` has the name
expression `ready` and an empty body, while `while (Flag {}) {}` and
`while (fn() -> bool { predicate }) {}` use grouped construction expressions as
their conditions; semantic validity is separate. The same boundary rule
applies to `if` and `match` headers, the container iterable and each bound in a
range-for source, and the final step position of a C-style `for` header.

## Static type syntax

In a projected type, the identifier must resolve to the imported `meta` operation. The `is` test in an if condition requires static selection. See [static control](functions.md) and [reflection](reflection.md). A pipeline call takes an ordinary argument list with the left operand supplied first.
