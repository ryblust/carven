# Streams, files, and processes

[Standard library](README.md) · [std::io](api/io.md) · [std::fs](api/fs.md) · [std::process](api/process.md) · [中文](../zh/standard/io.md)

## Choose text or bytes

Use `print` or `println` for normal output and `eprint` or `eprintln` for error messages. The names ending in `ln` add a newline. You can use all four without an import.

If the caller needs to handle a write failure, use `write_stdout(text)?` to write and flush text or `await write_stdout_async(&&bytes)?` to transfer a byte vector. Both report `StdoutError` on failure. Allow only one asynchronous writer at a time. Cancellation can leave part of the output on the stream.

Use [std::io.terminal](api/io.terminal.md) to check the terminal width, whether standard error goes to a terminal, and whether it supports ANSI escape sequences.

Import `stdin` from `std::io`. `stdin()` returns a handle to standard input. Await each read. Match `.Data(value)` and `.End` to distinguish an empty line from end of input.

| Method | Result | Recoverable failures |
| --- | --- | --- |
| `read(max_bytes)` | One byte chunk or end | `StdinError` |
| `read_all(limit)` | All bytes within a byte limit | `StdinError`, `InputTooLarge` |
| `read_text(limit)` | UTF-8 text | Also `UTF8Error` |
| `with_line_limit(n).read_line()` | Text without LF or CRLF, or end | Same as `read_text` |

## Frame byte streams

Use `ByteLines::new()` for one complete buffer. Each `next(bytes)` returns `.Line(start, end, terminated)` or `.End`. Slice the same input at those offsets. The range excludes LF and retains CR.

```carven run
import std::io using LineFramer;

var framer = LineFramer::new(32, .Strip);
framer.feed("rea".bytes)?;
let records = framer.feed("dy\r\n".bytes)?;
println(str::from_utf8(records.first())?);
framer.finish(.Reject)?;
```

`LineFramer` assembles records across chunks. The byte limit includes CR before stripping and excludes LF. `finish(.Return)` delivers an unterminated last record, while `.Reject` reports `Truncated`. A limit violation reports `TooLong` and ends framing. After finishing, further calls report `Finished`. Decode only when a complete record is available.

## Files

- `read_bytes(path)?` and `read_text(path)?` read a whole file. `FileError` carries the operation, path and cause. Invalid text retains the UTF-8 error inside `.InvalidUTF8`.
- For bounded reads use `FileReader::open(path)?` and `reader.read(limit)?` with a positive byte limit until `.End`. `size()` may be unavailable or change. Use `close()?` to observe close errors.
- Choose `write_text` or `write_bytes` for replacement, an `_atomic` variant for atomic replacement, or `write_text_new` to avoid overwriting an existing entry. Check the Boolean result of create-only operations.
- `entries` lists sorted immediate children. `files` takes a `DirectoryScan` for recursion and exclusions. `link_status` examines the entry itself and returns `.Other` for a symbolic link. `status` follows the link. Use `parent`, `filename` and `join` for path components.

### Temporary directories

Use `TemporaryDirectory::create()?` for an isolated workspace. To put it on the same filesystem as a destination file, use `create_in(parent)?` with an existing parent directory.

```carven
import std::fs using { TemporaryDirectory, join, write_text }

let work = TemporaryDirectory::create()?;
write_text(join(work.path(), "result.txt"), "42")?;
work.close()?;
```

Copies share one directory. The last handle attempts to remove the tree when it goes out of scope. Call `close()?` as above to handle cleanup errors, or call `keep()` to keep the files. Either choice applies to all copies. Leave the directory in place while using it.

## Processes

Pass a program and a list of arguments to `run`. Check the returned exit code separately from `ProcessError`. `run_with` also selects a working directory and output files. Empty paths inherit the corresponding streams. Redirections use the caller's directory.

`Process::spawn` opens pipes. Drain output while sending large inputs, call `close_input()?` when done writing, and await `wait()` to obtain the status. `terminate` requests termination. `spawn_inherited` shares the parent's streams. For independent commands, `ProcessGroup.wait` reports a completed child's index and status. [std::process.jobs](api/process.jobs.md) parses job limits.

For script arguments passed after `--`, use `main(args)`. `arguments()` exposes the process argument list, which can include the interpreter command and script path.

### Capturing child output

Use `Process::capture` when you only need the result. This program looks up Carven on `PATH` and prints the exit status, the byte count on stdout and the truncation flag.

```carven
import std::process using { Process, ProcessError, find_executable }

private async fn main() throw ProcessError {
    let result = await Process::capture(find_executable("carven")?, ["--version"], "", 4096)?;
    println(result.status, result.stdout.length(), result.stdout_truncated);
}
```

The third argument selects the working directory. An empty string inherits the current directory. The child receives EOF on stdin. Each output stream retains its first 4096 bytes and drains the rest. Check `stdout_truncated` and `stderr_truncated` before decoding. A byte limit can split a UTF-8 character. A nonzero exit status still returns a result.

To write complete output to files, use `Process::spawn_with(program, args, options)?` with the same paths as `run_with`. Continue other work, then call `await child.wait()?`. Timing out a wait leaves you in control of the child. Call `terminate()?` if needed and wait again.
