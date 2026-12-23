# Profile-guided compiler releases

**Status** · Exploration

## Summary

Measure whether a trained compiler saves enough time on everyday projects to
justify the extra release work on each host. Keep the normal Release build as
the baseline and fallback. A release script can run training and validation
without adding a profile mode to every project's build plan.

## Design

Start after a clean runner can build, test, install and relocate the ordinary
distribution. Freeze a source snapshot, SDK, target, driver, flags, job limit
and training inputs. Use separate directories for the baseline, training
build and optimized build, including PCH, objects and ThinLTO caches.

1. Build the compiler with the [distribution settings](../build.cv).
   Record the effective driver arguments and generated source hashes.
2. Instrument the same compiler. Give each task a fresh raw profile path
   such as `LLVM_PROFILE_FILE=raw/01-%p.profraw`. Check exit status, output,
   diagnostics and the presence of a nonempty profile for every task.
3. Merge only this run's listed files with the matching `llvm-profdata merge`.
   Rebuild with the profile and normal release linking. Include the profile
   content digest and effective options in every affected cache key.
4. Run the [test driver](../tests/run.cv) and rebuild an ordinary compiler
   from empty caches with each candidate. Compare generated files and the
   new compilers at the same generation. Package only the validated tools.

Use compiler translation, Formatter check and lint, log analysis, configuration
parsing, recoverable failures, invalid audio parameters, a Release query and
cold and warm example builds for training. Reserve Analyzer, LSP, JSON and an
external project for independent measurement. Validate that the invalid input
produces the intended diagnostic.

### Instrumentation choices

| Variant | Training | Final build |
| --- | --- | --- |
| LLVM IR | `-fprofile-generate -mllvm -disable-preinline` | `-fprofile-use=PATH -mllvm -disable-preinline` |
| Clang frontend | `-fprofile-instr-generate` | `-fprofile-instr-use=PATH` |

Keep warnings as errors. On macOS, omitting `-Wl,-dead_strip` during the
frontend training link retained zero-count records for seven missing files.
Restore dead stripping for the final link. Symbol stripping is independent.

With IR instrumentation, one reserve specialization needed 6, 10 and 6
counters across three translation units after early inlining. Disabling that
pass in both builds made the counts agree. Recheck this LLVM option on each
upgrade. Reject mismatched profiles and configurations.

## Validation

A macOS arm64 experiment on an M1 Pro with xclang 23.1.6 compared the
ordinary O3, PCH and ThinLTO build with each trained compiler. Each workload
ran 18 times per variant, cycling through all six orders. Values below are
median paired reductions in wall time for the compiler process.

| Workload | IR | Frontend |
| --- | ---: | ---: |
| Check the compiler | 24.4% | 21.4% |
| Translate the compiler | 19.9% | 17.1% |
| Check Analyzer | 23.7% | 22.4% |
| Query the root project | 27.1% | 23.5% |

The binaries measured 7.90 MiB for the baseline, 8.18 MiB for IR and
8.41 MiB for the frontend. All three produced the same 2,356 generated
files and the same rebuilt compiler. Direct wall-time comparisons between
the two trained versions remained inconclusive.

Repeat on each release host. Measure variability, CPU, memory, training
time, package size and end-to-end builds separately. Replace profile contents
at the same path and change one flag to test invalidation. Keep ThinLTO
where the gain is uncertain. Revisit post-link optimization only with a
measurable remaining bottleneck and a supported host toolchain.
