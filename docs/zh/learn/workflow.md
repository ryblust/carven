# 运行、格式化与排错

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/workflow.md)

先查明测试失败的原因，再格式化文件，跟踪解释器中的函数调用。最后回到[商店工程](build.md)，找出所有用到某个函数的位置。

## 从一个文件开始

保存为 `prices.cv`。

```carven
const fn line_total(price: i32, quantity: i32) -> i32 => price * quantity;

const test {
    check(line_total(12, 3) == 36);
}
```

```sh
carven test --timings prices.cv
```

这条命令运行一项静态测试并报告各阶段耗时。把预期值改为 35，重新运行，诊断会显示实际值 36。恢复预期值，删掉函数前的 `const`，再运行一次测试。静态测试需要调用 `const fn`。继续前先补回 `const`。

## 格式化一个文件

```sh
carven format prices.cv
carven format write prices.cv
carven format check prices.cv
```

`carven format prices.cv` 在终端预览格式化后的内容。`write` 将修改写回文件，`check` 检查文件是否仍需格式化。用 `carven format check .` 可以检查整个目录。

## 跟踪执行过程

把[分支与循环](control.md)中调用 `clamp_count` 的程序保存为 `main.cv`。

```sh
carven interpret --trace main.cv
carven interpret --max-steps 10000 main.cv
carven compile -o generated main.cv
```

在跟踪记录里找到两次 `clamp_count` 调用。传入 `-3` 时，函数在第 2 行返回。传入 `12` 时，函数会执行到第 3 行。第二条命令限制解释器的步数。最后一条命令把 C++ 和构建清单写入 `generated` 目录。

## 找到调用方

回到[商店工程](build.md)。

```sh
carven inspect
carven search fn discounted --exact
carven inspect discounted --refs
```

第一条命令显示工程概况。后两条分别定位 `discounted` 的定义和列出引用位置。能找到主程序和测试中调用它的地方吗？命令选项见[工具链指南](../toolchain/README.md)。

[全部课程](README.md) · 下一课 [追踪语言服务器中的编辑](lsp.md)
