import { orbitExample } from './orbit-example.ts';
import { sceneExample } from './scene-example.ts';

export const releaseReportSource = `import std::toml using { TOMLValue, TOMLValueError }

struct BudgetExceeded {
    total: i64,
    budget: i64
}

fn release_report(title: str, manifest: TOMLValue) -> String throw TOMLValueError + BudgetExceeded {
    let release = manifest.get("release")?;
    let name = release.get("name")?.as_string()?;
    let budget = release.get("budget")?.as_i64()?;
    let artifacts = manifest.get("artifact")?;
    var report = f"{title}\\nRelease {name}\\n";
    var total = 0i64;

    for artifact in artifacts.elements()? {
        let path = artifact.get("path")?.as_string()?;
        let size = artifact.get("bytes")?.as_i64()?;
        report.append_format(f"{path}: {size} bytes\\n");
        total += size;
    }
    if total > budget => throw BudgetExceeded { total, budget };

    report.append_format(f"Total: {total} / {budget} bytes\\n");
    return report;
}

test "a release above its budget is rejected" {
    try {
        let manifest = TOMLValue::parse("""
            [release]
            name = "storefront"
            budget = 100
            [[artifact]]
            path = "app.js"
            bytes = 120
            """)?;
        release_report("Release review", manifest)?;
        fail("expected the budget check to reject this release");
    } catch {
        BudgetExceeded(error) => check(error.total == 120),
        _ => fail("expected a budget failure"),
    }
}
`;

export const pricingSource = `struct Quote {
    subtotal: i32,
    saved: i32,
    total: i32,
}

fn discounted(price: i32, percent: i32) -> i32 => price * (100 - percent) / 100;

fn quote(price: i32, percent: i32) -> Quote {
    let total = discounted(price, percent);
    return {
        subtotal: price,
        saved: price - total,
        total: total
    };
}

test "discounted price" {
    check(discounted(1200, 0) == 1200);
    check(discounted(1200, 25) == 900);
}

test "quote keeps the original amount" {
    let result = quote(1200, 25);
    check(result.subtotal == result.saved + result.total);
}
`;

export const workspaceExamples = [
  {
    id: 'pricing-preview',
    entry: 'src/main.cv',
    previewEntry: 'src/pricing.cv',
    title: { en: 'Order discounts', zh: '计算订单折扣' },
    description: {
      en: 'Change the amount or discount to see how quote calculates the total. Edit discounted in pricing.cv to try another rule.',
      zh: '调整金额或折扣，看看 quote 如何计算应付金额。想换一种算法，可以修改 pricing.cv 里的 discounted 函数。',
    },
    defaultView: 'preview',
    source: `import .pricing using quote;

let result = quote(1200, 25);
println("Order total:", result.total);
`,
    files: { 'src/pricing.cv': pricingSource },
    selectedFile: 'src/pricing.cv',
    stdin: '',
  },
  {
    id: 'workspace-report',
    entry: 'src/main.cv',
    producesFiles: true,
    title: { en: 'Release size limit', zh: '检查发布包大小' },
    description: {
      en: 'Set a size limit in data/release.toml. Run the program to see whether the files fit and download the report.',
      zh: '在 data/release.toml 中设置大小上限。运行程序，检查文件总大小是否超出限制。通过后，可以下载报告。',
    },
    defaultView: 'files',
    source: `import std::fs using { read_text, write_text, FileError }
import std::io using { stdin, InputTooLarge, StdinError }
import std::utf using UTF8Error;
import std::toml using { TOMLValue, TOMLParseError, TOMLValueError }
import .report using { release_report, BudgetExceeded }

async fn main() throw FileError + StdinError + InputTooLarge + UTF8Error + TOMLParseError + TOMLValueError + BudgetExceeded {
    let fallback: String = "Release checklist";
    let title = match await stdin().read_line()? {
        .Data(text) => text,
        .End => fallback,
    };
    let text = read_text("data/release.toml")?;
    let manifest = TOMLValue::parse(text.as_str())?;
    let report = release_report(title.as_str(), manifest)?;
    write_text("report.txt", report.as_str())?;
    println("Saved report.txt");
}
`,
    files: {
      'src/report.cv': releaseReportSource,
      'data/release.toml': `[release]
name = "storefront"
budget = 524288

[[artifact]]
path = "index.html"
bytes = 7840

[[artifact]]
path = "app.js"
bytes = 286720

[[artifact]]
path = "styles.css"
bytes = 19456

[[artifact]]
path = "fonts.woff2"
bytes = 98304
`,
    },
    selectedFile: 'src/main.cv',
    stdin: 'Carven 0.2.0 release\n',
  },
  sceneExample,
  orbitExample,
] as const;

export interface WorkspacePreset {
  entry?: string;
  previewEntry?: string;
  source: string;
  producesFiles?: boolean;
  files?: Record<string, string>;
  selectedFile?: string;
  stdin?: string;
  argumentText?: string;
}
