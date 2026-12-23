# Carven examples

Start with nine audio samples. By the end of the tour a C++ game can change its scoring rule while calls are still in flight. Each program runs on its own. Follow them in order to see how much of a program you can decide at compile time, at runtime, or after the host has started.

| Step | Program | Question to try |
| --- | --- | --- |
| 1 · Algorithm | [Audio Mixer](audio_mixer/main.cv) | Can one SIMD function compute both a preset and a live mix? |
| 2 · Application | [Log Analyzer](log_analyzer/main.cv) | Which input errors should stop the job? |
| 3 · Library | [Config Inspector](config_inspector/main.cv) | Can adding a field also add a command-line option? |
| 4 · Dynamic selection | [Registry](registry/main.cv) | Can a saved scene and a binary message share a registry without sharing decoders? |
| 5 · Native integration | [Stream Collector](stream_collector/main.cpp) | What can C++ keep after the input streams are gone? |
| 6 · Running host | [Live Gameplay](live_gameplay/main.cpp) | Which scoring rule applies to an event already in the queue? |

## Run the tour

Put the installed Carven toolchain on your PATH. From the checkout root, build all six examples and run the inline tests in the first four.

```sh
cd examples
carven build
carven test
```

All commands below run from `examples/`. You can copy this directory elsewhere and build it there. [Live Gameplay](build.cv) selects C++23 and declares `libraries: [.Hosting]`. Carven supplies the headers and static library from the same installation.

## 1 · Audio Mixer

```sh
carven run audio-mixer
carven interpret audio_mixer/main.cv -- 0.5
carven run audio-mixer -- 0.5
carven run audio-mixer -- 0.25
```

The first three runs give the same nine samples and one clipped sample. The first uses a preset computed by `const`. The next two pass a gain to the same [SIMD function](audio_mixer/main.cv) through the interpreter and native code.

```sh
carven inspect mix --refs --target audio-mixer
```

Find the four calls to `mix`. Compare the arguments in the preset, the command-line path and the two runtime tests.

**Watch sample nine.** It occupies the only active lane in the second eight-lane block. With gain `0.5` the sum is `1.5` and clamps to `1.0`. With `0.25` it lands exactly on `1.0`. The output sample looks identical, but the clipped count drops to zero. A `const test` checks the preset and a runtime test checks the boundary.

**Try a failure.** Pass `-1` for the gain. Then temporarily change the gain in [the preset](audio_mixer/main.cv) to `-1.0` and run `carven check audio_mixer/main.cv`. The same `throw .InvalidGain` now stops the check before you run anything. Restore the preset before continuing.

## 2 · Log Analyzer

The mixer rejects a bad gain. A log processor can keep going after a bad record. Follow [the entry point](log_analyzer/main.cv) from two sources to a single report.

```sh
carven run log-analyzer
carven run log-analyzer -- --files log_analyzer/samples/application.log log_analyzer/samples/gateway.log
carven run log-analyzer -- --stdin < log_analyzer/samples/application.log
```

The first command uses built-in samples. The two-file command prints the following report. Stdin supplies just the application log.

```json
{"accepted":4,"rejected":1,"warnings":1,"errors":1,"slow":["retry token=[redacted] route=/jobs","upstream api_key=[redacted] route=/jobs"]}
```

- **Start work.** [`read_sources`](log_analyzer/sources.cv) is a regular `const fn`. It combines two cold reads with `when_all`. `await pending?` starts them and delivers results in argument order. Regular files read synchronously in chunks of up to 64 KiB. Between chunks, `checkpoint()` lets the other task run and observes cancellation.
- **Choose where to recover.** A failed read cancels outstanding work. The group closes its children before propagating the failure. [Record processing](log_analyzer/analysis.cv) catches malformed lines individually, counts them and continues. It borrows message slices and builds owned strings for the slow records.
- **Specialize a lookup.** [`sensitive`](log_analyzer/analysis.cv) uses `const if` to compare the single application key directly. For the gateway it builds a `StaticIndex` at compile time and checks each incoming key with `contains`.

```sh
carven test log_analyzer/main.cv
carven inspect StaticIndex --std
```

The sample test runs the asynchronous reads, parsing, redaction and counts at compile time. The file test runs at runtime. Find `contains` in the member list. The gateway calls this method. Fields such as `slots` and `probes` describe the private implementation of the index.

**Try another key.** Add `"route"` to `gateway_fields` and rerun the two-file command. The gateway message now contains `route=[redacted]`. The application message still contains `route=/jobs`. Remove the added key before running the tests.

<details>
<summary>Input format and failure policy</summary>

- Each UTF-8 line has the form `LEVEL milliseconds message`, with one ASCII space after the level and one after the number. Levels are `INFO`, `WARN` and `ERROR`. Latency ranges from 0 through 60000 ms. The message may be empty. LF, CRLF and a final line without a newline are accepted.
- Each ASCII space starts a new word, including inside quotes. The first `=` separates the case-sensitive key from its value. Application logs mask `token`. Gateway logs mask `token`, `authorization`, `cookie`, `api_key`, `access_token`, `refresh_token`, `session_id` and `client_secret`. A matching value becomes `[redacted]`.
- Empty lines are skipped. Malformed lines, including invalid UTF-8 and out-of-range latencies, increment `rejected`. Messages at or above 30 ms go into `slow` in file order, application first and gateway second.
- Each external input has a 16 MiB limit. An open or read failure, oversized input, invalid arguments or JSON encoding failure ends the command with a nonzero status.

</details>

## 3 · Config Inspector

The analyzer uses `encode(report)` to turn a record into JSON. Run `carven inspect std::json::encode --std` to find the encoder in your installation. Now use the same idea in [a small options library](config_inspector/options.cv).

```sh
carven run config-inspector -- --help
carven run config-inspector -- width=1920 fullscreen=true title=Game
```

```json
{"width":1920,"height":720,"fullscreen":true,"title":"Game"}
```

[`Graphics` and its defaults](config_inspector/main.cv) drive three operations. `usage` builds help text at compile time. `apply` compares the runtime key with each name in `const for member in meta<T>().fields`. It passes the actual field by writable reference to `assign`, where `const if` selects the parser for `bool`, `u32` or `String`. The standard encoder writes the result. Try `fullscreen=yes` to see a rejected value.

**Add one option.** Add `vsync: bool,` to `Graphics` and `vsync: true,` to `defaults`. Run `--help` again, then pass `vsync=false`. Look for the new field in both help and JSON. The parser needs no list of graphics settings. Its compile-time test also uses an unrelated audio setting.

**Try an unsupported field type.** Change `width: u32` to `width: u64` and run `carven check config_inspector/main.cv`. The library reports `unsupported option type u64` when it selects a parser. Compare that with `fullscreen=yes`, which reaches the boolean parser and fails at runtime. Restore the original fields.

## 4 · Registry

Config Inspector reads a field name. [The scene loader](registry/scene.cv) reads a component key and chooses which type to construct. [The message reader](registry/wire.cv) does the same with the first byte of a binary message.

```sh
carven run registry
carven run registry -- '{"v":1,"type":"health","hp":42}' '{"v":2,"type":"audio","clip":"Rain","looping":true}'
carven interpret registry/main.cv -- 10 2902414201 a3ff01 00
```

With no arguments the program lists the current component keys. Start each scene argument with `{`. The old save produces `hp 42` and the new one produces `audio Rain true`. The last command reads four hex packets.

```text
ping
set AB true
point 255 1
wire unknown
```

Both modules call [register](registry/catalog.cv) from the same local module at compile time. It checks for duplicate keys and records the index and payload count of each case. At runtime the matching branch alone reads the payload. The compiler knows that `Set` takes a string and a boolean, while `Point` takes one pair. Each module keeps its own readers private.

**Try changing the schema.** Swap the order of `Ping` and `Set` in `Message`. The same packets still work because their tags belong to the protocol. Change the tag for `Set` to `0x10` and run `carven check registry/main.cv`. Registration fails before any packet arrives. Restore the tag before continuing.

## 5 · Stream Collector

Here [C++ owns two streams](stream_collector/main.cpp), calls [Carven](stream_collector/workflow.cv), and lends them to a [native line reader](stream_collector/stream.hpp) through `import(cpp)`.

```sh
carven run stream-collector
```

```text
Read 8 records; unique: 4; duplicates: 4
alpha
beta
gamma
delta
```

Each call to `records.insert(&&record)` hands a string to the set. Compute the duplicate count while the set still owns the records. Then `records.into_values()` moves the unique strings into the report in first-seen order. The C++ caller can print them after both streams have gone out of scope.

**Cross the boundary with a failure.** A command-line argument replaces the second input. Run `carven run stream-collector -- 12345678901234567`. The 17-byte record exceeds the 16-byte limit. Carven raises `RecordTooLong` and C++ reads the two fields with `failure_if<workflow::RecordTooLong>()` before returning exit code 1. Remove one digit and it succeeds.

The function `collect` and its report and failure types are private to the Carven module. The C++ header exposes all three, so changing either record can affect the consumer.

After a default build, open `build/debug/generated/stream-collector/carven/api/stream_collector/workflow.hpp`. Find `collect`, `Report` and `RecordTooLong`. The example uses the names from the Carven module, so adding a different failure to `collect` cannot change which failure it handles. A stopped operation, an unknown failure and a successful report each have their own branch. The only handwritten header here adapts `std::istream`.

## 6 · Live Gameplay

Use a generated C++ contract again, this time to register a [native scoring rule](live_gameplay/gameplay.cv) with a [running host](live_gameplay/main.cpp). `host_entry<&game::score>()` registers the function with its own generated contract. The host reads the module and function names from `carven::contract<&game::score>`. All four pickups are worth 100 points before bonuses.

```sh
carven run live-gameplay
```

```text
Submitted before reload: 110
Queued before reload: 200
Submitted after reload: 200
After signature rejection: 200
```

The first call binds to the compiled `points + 10` at submission. A second pickup is already queued, but the host has yet to poll. The host requires the score entry when it loads [the double-points rule](live_gameplay/bonus.cv). A missing or private score function rejects the update before any replacement takes effect. The queued event resolves its name at dispatch and gets the new rule, just like a fresh submission. The [next update](live_gameplay/incompatible.cv) changes the parameter to `bool`. The session rejects that signature and keeps the double-points rule.

```sh
carven search fn score --exact
carven inspect score --target live-gameplay
```

Search finds three declarations. Only `gameplay.cv` belongs to the compiled target. The host reads the two other files when it tries an update.

**Change the game without rebuilding.** Change `points * 2` to `points * 3` in `bonus.cv`. From this directory run `./build/debug/bin/live-gameplay` directly (append `.exe` on Windows). Expect `110, 300, 300, 300`. Each invocation runs the full reload sequence in one process. The host reads the files explicitly, so no file watcher is needed.

Restore the sample edits before running the tour again.

### Replay movement and collisions

From the examples directory run the [frame replay](live_gameplay/frames.cpp) in the same executable.

```sh
carven run live-gameplay -- frames
```

[The recording](live_gameplay/frames.txt) starts the player at 0 with a wall at 10. Each line of output shows the previous position, input, proposed position and committed position. The host passes values to the rules and commits only after both succeed.

| Rules | Input | Proposed | Committed |
| --- | --- | --- | --- |
| Native | 2 | 2 | 2 |
| [Dash](live_gameplay/dash.cv) | 2 | 6 | 6 |
| [Sprint](live_gameplay/sprint.cv) with Dash collision | 1, 1 | 9, 12 | 9, 9 |
| Dash restored at 6 | 1, 1 | 8, 10 | 8, 9 |
| Native restored at 9 | 1 | 10 | 10 |

Sprint defines movement alone. Requiring both entries rejects the update. Requiring only movement keeps Dash's collision rule. The first difference appears at 6 on input 1, even though both runs end at 9.

Save the rules with `session.snapshot_code()` and the world with an ordinary value copy. Use `session.restore(*snapshot)` in the same open session. Restoring code leaves the world, queued events and pending requests alone. The replay restores the world separately for Dash and deliberately keeps it for the return to native code. Drop snapshots when the host no longer needs their code.
