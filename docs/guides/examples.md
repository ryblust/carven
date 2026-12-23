# Example applications

Try six applications that range from mixing audio samples to changing a game’s scoring rule while it runs.

After you [install Carven](../toolchain/install.md), open a terminal in the [examples directory](../../examples/README.md) of the Carven repository. Pick any command below. Each project runs on its own.

| Command | What to try |
| --- | --- |
| `carven run audio-mixer -- 0.5` | Change the gain to `0.25` and compare the samples |
| `carven run log-analyzer` | Compare accepted and rejected records in the sample logs |
| `carven run config-inspector -- --help` | Find a configuration field in the list of options |
| `carven run registry` | Look up a component by name |
| `carven run stream-collector` | Trace a failure across the C++ boundary |
| `carven run live-gameplay` | Compare calls made before and after a rule changes |

To analyze your own log, run `carven run log-analyzer -- --stdin`. Enter `INFO nope malformed` and `INFO 12 connected` on separate lines, then end the input. Press Ctrl+D on an empty line in macOS or Linux, or Ctrl+Z followed by Enter in the Windows console. The JSON report should show `"accepted":1` and `"rejected":1`.

## Choose an exercise

[Recover from malformed records](records.md) or [choose when work runs](stages.md). Both exercises run in a single file.
