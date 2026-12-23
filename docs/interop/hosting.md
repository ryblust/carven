# Replace logic inside a C++ application

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/interop/hosting.md)

Change a game’s scoring rule without restarting the application or losing its state. The Hosting library lets the C++ application load Carven code, advance calls in small steps and replace the rule at runtime. For a fixed rule, use a [generated entry](README.md).

## Try the scoring rule

From the checkout root, run the two modes of [Live Gameplay](../../examples/live_gameplay/main.cpp).

```sh
cd examples
carven run live-gameplay
carven run live-gameplay -- frames
```

The first command submits a call with a score of 100 and queues a second event with the same score. The game then changes the rule from adding 10 to doubling the score. The two results depend on when the host selects a rule.

| Call | Score | When the rule is selected |
| --- | ---: | --- |
| Submitted before reload | 110 | At submission |
| Queued before reload | 200 | When `poll` accepts the queued event |
| Submitted after reload | 200 | At submission |
| Submitted after a signature mismatch | 200 | The last successful rule remains active |

The second command replays recorded input. To try a different scoring rule, make a copy of the `examples` directory. Edit `live_gameplay/bonus.cv` in that copy and run `carven run live-gameplay` from the copied directory.

## Open a session

Use C++23. In [the build plan](../../examples/build.cv), select
`.CppStandard(.Cpp23)` and add `.Hosting` to `options.native.libraries`.
An external C++ host adds the installation's `crafts` directory to the
include path and links its Hosting library. Include the generated API header
for each compiled entry.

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

Check the `std::expected` returned by `HostSession::create` before using the session. The contract records the source module, exported name, access to each argument, return type and declared failures. Register only the operations that the host can provide.

## Drive and update the session

1. Call `submit` with a name and arguments. Use `subscribe` with an owner
   for an event source. Keep the subscription alive while posting events.
2. Call `poll(quantum)` on the owner thread. A quantum bounds event admissions
   and call slices. Return control to the application when waiting for an
   external completion. Native callbacks must return promptly.
3. Check `HostTask::result()` for completion, then distinguish host errors
   from the program's result. Cancel unwanted tasks.
4. Pass candidate source and required entry names to `reload`. Check its
   result before reporting a successful update. Admitted calls retain their
   selected code. A code snapshot and `restore` affect future calls and leave
   external side effects intact.
5. Use `close` to cancel and drain work. Release dependent resources after
   providers detach.

The host owns application state and decides when to accept new code.
See the [session API](../../tools/hosting/include/carven/hosting/api.hpp)
and [frame replay](../../examples/live_gameplay/frames.cpp).
