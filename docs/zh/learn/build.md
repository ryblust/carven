# 用 Carven 构建与测试

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/build.md)

构建一个小型商店程序，验证它的折扣规则。先[安装工具链](../toolchain/install.md)，本课会用到配套的原生编译器。

新建空目录 `shop`，在里面创建 `src` 子目录。本课的命令都在 `shop` 目录下运行。

## 把计算和测试写在一起

把折扣规则和测试一起保存到 `src/pricing.cv`。单价以分为单位。折扣参数的范围是 0 到 100，例如传入 25 表示减去原价的 25%。

```carven
fn discounted(price: i32, percent: i32) -> i32 =>
    price * (100 - percent) / 100;

test "discounted price" {
    check(discounted(1200, 0) == 1200);
    check(discounted(1200, 25) == 900);
}
```

在 `src/main.cv` 里导入函数，打印折后价格。

```carven
import .pricing using discounted;

println("Order total:", discounted(1200, 25));
```

## 给应用起名

把下面的文件保存为 `build.cv`，与 `src` 目录同级。

```carven
import std::build using project;

project({
    targets: [{
        name: "shop",
        kind: .Executable,
        sources: ["src/main.cv"],
        ...
    }],
    ...
})?;
```

调用 `project` 定义构建计划。`...` 给其余字段填入默认值，`?` 向上传递构建失败。`sources` 只列出了 `src/main.cv`，Carven 会顺着它的导入找到 `pricing.cv` 及其中的测试。

```sh
carven build
carven run shop
carven test shop
carven query --sources
```

程序输出 `Order total: 900`。测试分别验证了原价和折后价。看看 `carven query --sources` 输出的列表，找出两个源文件。

把测试里的 900 改为 901，重新运行 `carven test shop`，再恢复正确的值。如果测试文件没有被应用导入，可以在构建计划的 `tests` 字段里加入[测试目标](../toolchain/projects.md)。

## 组合构建选项

运行 `carven run --release shop`，确认优化构建也打印 `Order total: 900`。现在试试在普通函数里为目标选择优化方式。用下面的代码替换 `build.cv`。

```carven
import std::build using { project, BuildOptions }

fn options_for(compact: bool) -> BuildOptions => {
    settings: [.Optimize(if compact { .Size } else { .None })],
    ...
};

project({
    targets: [{
        name: "shop",
        kind: .Executable,
        sources: ["src/main.cv"],
        options: options_for(true),
        ...
    }],
    ...
})?;
```

运行 `carven query`，在 `shop` 目标的 `native_settings` 中找到 `optimization`。把 `options_for(true)` 改成 `options_for(false)`，再查询一次。这个值会从 `Size` 变成 `None`。

[全部课程](README.md) · 下一课 [运行、格式化与排错](workflow.md)
