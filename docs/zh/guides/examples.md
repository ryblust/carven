# 应用示例

从混合音频采样到在游戏运行时修改计分规则，下面六个示例都可以单独运行。

[安装 Carven](../toolchain/install.md) 后，在 Carven 仓库的[示例目录](../../../examples/README.md)中打开终端，任选一条命令试试。

| 命令 | 可以尝试的变化 |
| --- | --- |
| `carven run audio-mixer -- 0.5` | 把增益改成 `0.25`，比较两次输出的采样值 |
| `carven run log-analyzer` | 查看内置日志中哪些记录被接受，哪些被拒绝 |
| `carven run config-inspector -- --help` | 在命令行选项中找到对应的配置字段 |
| `carven run registry` | 按名称查找组件 |
| `carven run stream-collector` | 追踪一次跨越 C++ 边界的失败 |
| `carven run live-gameplay` | 比较规则更新前后的调用结果 |

要分析自己的日志，运行 `carven run log-analyzer -- --stdin`。分两行输入 `INFO nope malformed` 和 `INFO 12 connected`，然后结束输入。在 macOS 或 Linux 的空行上按 Ctrl+D，在 Windows 控制台按 Ctrl+Z 后回车。JSON 报告中应当出现 `"accepted":1` 和 `"rejected":1`。

## 选择一个练习

试试[从损坏的记录中恢复](records.md)或[选择计算阶段](stages.md)。两个练习都只需一个文件。
