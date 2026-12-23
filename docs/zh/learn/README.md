# 学习 Carven

从[第一个程序](first-program.md)开始，先让程序跑起来，再试着改一个输入，看看结果有什么变化。

在空目录里打开终端。除非教程另有说明，每次都用一个完整的示例替换 `main.cv` 的内容。

| 要做的事 | 命令 |
| --- | --- |
| 运行程序 | `carven interpret main.cv` |
| 只检查代码 | `carven check main.cv` |
| 运行文件中的测试 | `carven test main.cv` |

## 写一个小程序

计算订单总价，再按金额决定是否收取运费。

1. [运行第一个程序](first-program.md)
2. [命名与更新值](values.md)
3. [分支与循环](control.md)
4. [用函数组织计算](functions.md)

## 组织数据

把相关的值放在一起，传给函数处理，再按需要的格式输出。

5. [记录与集合](aggregates.md)
6. [读取、修改与转移值](ownership.md)
7. [文本存储与借用视图](text.md)
8. [格式化与打印](formatting.md)

## 拆分并验证程序

组织代码，处理无效输入，单独测试函数。

9. [把程序拆成模块](modules.md)
10. [失败处理与恢复](failures.md)
11. [捕获状态与传递行为](closures.md)
12. [测试成功与失败路径](testing.md)

## 选择执行时机

在编译期生成路由列表，查看结构体的字段，再学习如何协调多个异步任务。

13. [编译期准备](constants.md)
14. [在编译期给字符分类](tokens.md)
15. [异步工作流](async.md)

## 连接原生代码

在本机调用 C++ 函数，再试着让 C++ 调用 Carven 函数。

16. [调用 C++ 与导出接口](interop.md)
17. [使用原生指针](pointers.md)

## 动手做项目

想用一个文件做练习，可以从库存管理或 JSON 输入流开始。想试试多文件工程，可以从第 20 课的商店程序开始，第 21 课会继续用到它。

18. [批量处理库存请求](project.md)
19. [读取 JSON 输入流](data-pipeline.md)
20. [用 Carven 构建与测试](build.md)
21. [运行、格式化与排错](workflow.md)
22. [追踪语言服务器中的编辑](lsp.md)

## 查阅规则

[语言](../language/README.md) · [标准库](../standard/README.md) · [工具链](../toolchain/README.md) · [C++ 互操作](../interop/README.md) · [示例工程](../../../examples/README.md) · [English](../../learn/README.md)
