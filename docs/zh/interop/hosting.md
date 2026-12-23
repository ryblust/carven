# 在 C++ 应用中更新逻辑

[文档](../README.md) · [本节目录](README.md) · [English](../../interop/hosting.md)

游戏运行时，怎样修改计分规则，同时保留当前进度？用 Hosting 库，C++ 应用可以加载 Carven 代码，分步执行调用，并在运行时替换规则。如果规则固定，直接使用[生成的入口](README.md)即可。

## 试验计分规则

在仓库根目录运行[游戏示例](../../../examples/live_gameplay/main.cpp)的两个模式。

```sh
cd examples
carven run live-gameplay
carven run live-gameplay -- frames
```

第一个命令运行的示例先提交一次计分调用，再把第二个计分事件放入队列。两次输入都是 100。游戏随后把规则从加 10 改为乘 2。两次结果取决于宿主在什么时刻选定规则。

| 调用 | 结果 | 选择规则的时间 |
| --- | ---: | --- |
| 更新前已提交 | 110 | 提交时 |
| 更新前已排队 | 200 | `poll` 从队列中取出并接受这个事件时 |
| 更新后提交 | 200 | 提交时 |
| 签名不匹配后提交 | 200 | 继续使用上一次成功更新的规则 |

第二个命令回放录制的输入。想试试不同的计分规则，可以复制一份 `examples` 目录，编辑副本中的 `live_gameplay/bonus.cv`，再从副本目录运行 `carven run live-gameplay`。

## 打开会话

宿主使用 C++23。在[构建计划](../../../examples/build.cv)中选择 `.CppStandard(.Cpp23)` 并将 `.Hosting` 加入 `options.native.libraries`。外部 C++ 宿主把安装目录下的 `crafts` 加入头文件搜索路径，链接配套的 Hosting 库。为每个编译好的入口包含相应的 API 头文件。

```cpp
#include <carven/api/live_gameplay/gameplay.hpp>
#include <carven/hosting/entry.hpp>
#include <array>

namespace game = carven::api::live_gameplay::gameplay;
using Score = carven::contract<&game::score>;

auto open_game() {
    const auto entries = std::array{host_entry<&game::score>()};
    auto options = host_session_options();
    options.entries = entries;
    return HostSession::create(Score::source_module, options);
}
```

使用会话前，先检查 `HostSession::create` 返回的 `std::expected`。契约记录了源模块、导出名称、参数的访问方式、返回类型和声明的失败。只登记宿主能够提供的操作。

## 驱动和更新会话

1. 调用 `submit` 传入名称和参数。需要事件源时，用所有者调用 `subscribe`。投递事件期间保留订阅对象。
2. 在会话所属线程上调用 `poll(quantum)`。一次轮询限制接收的事件和调用片段数量。等待外部完成时把控制权交还应用。原生回调应及时返回。
3. 用 `HostTask::result()` 判断任务是否完成，再区分宿主错误和程序结果。取消不再需要的任务。
4. 将候选源码和必需的入口名称传给 `reload`，检查返回值后确认更新是否成功。已接收的调用继续使用当时选中的代码。代码快照和 `restore` 作用于后续调用，已经发生的外部效果仍然保留。
5. 用 `close` 取消并清理运行中的任务，等待实现方解除关联后再释放相关资源。

宿主管理应用状态，决定何时接受新代码。参见[会话接口](../../../tools/hosting/include/carven/hosting/api.hpp)和[逐帧回放](../../../examples/live_gameplay/frames.cpp)。
