"""Build the installed rules in a disposable external project."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time


def verify(project, prefix):
    fixture = Path(__file__).resolve().parent
    shutil.copytree(fixture, project, ignore=shutil.ignore_patterns("bin", "build", ".xmake", "__pycache__"))
    env = dict(os.environ, CARVEN_PREFIX=str(prefix))

    def run(*args, failure=None):
        result = subprocess.run(args, cwd=project, env=env, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if failure is None and result.returncode:
            raise RuntimeError(result.stdout)
        if failure is not None and (not result.returncode or failure not in result.stdout):
            raise RuntimeError(f"expected rejection containing {failure!r}\n{result.stdout}")
        return result.stdout.strip()

    def build(*targets, **kwargs):
        return run("xmake", "build", "-j", "2", *targets, **kwargs)

    def execute(target, expected):
        exe = project / "bin" / (target + (".exe" if os.name == "nt" else ""))
        actual = run(exe)
        if actual != expected:
            raise RuntimeError(f"{target}: expected {expected!r}, got {actual!r}")
        print(target, actual)

    def check(label, expected="42", target="app"):
        build(target)
        print(label, end=" ")
        execute(target, expected)

    def next_edit():
        # Some Xmake builds compare whole-second mtimes, including for plain C++
        # targets. Start the next edit after that timestamp interval ends.
        time.sleep(1.01 - time.time() % 1)

    def change(path, old, new, expected):
        original = path.read_text()
        if original.count(old) != 1:
            raise RuntimeError(f"missing unique {old!r} in {path}")
        next_edit()
        path.write_text(original.replace(old, new))
        check(path.name, expected)
        next_edit()
        path.write_text(original)
        check(f"restored {path.name}")

    def output_files():
        native = list((project / "build/.objs").rglob("*"))
        return {p: p.stat().st_mtime_ns for p in [*native, *(project / "bin").iterdir()] if p.is_file()}

    # Neither project discovery nor Craft native integration belongs to this generator.
    craft = project / "crafts/math"
    for directory in [project, craft]:
        (directory / "build.cv").write_text("this is deliberately invalid Carven source!\n")

    build()
    print("ignored invalid project and Craft build.cv")
    execute("app", "42")
    execute("host", "42")
    execute("paths", "result.cv")
    passing = "carven: tests: 2 passed; 0 failed"
    execute("suite", passing)
    run("xmake", "test")
    before = output_files()
    if sum(path.name.startswith("native.cpp.") and path.parent.name == "fs" for path in before) != 1:
        raise RuntimeError("expected one fs implementation")
    build()
    if before != output_files():
        raise RuntimeError("unexpected native rebuild")
    print("unchanged objects and executables")

    def manifest(target):
        files = list((project / "build/.gens" / target).rglob("manifest.json"))
        if len(files) != 1:
            raise RuntimeError(f"expected one manifest for {target}, got {files}")
        return files[0]

    tests = json.loads(manifest("suite").read_text())
    if tests["runtime_test_count"] != 2 or len(tests["test_owners"]) != 2:
        raise RuntimeError("incorrect test discovery")
    extra = project / "checks/extra.cv"
    next_edit()
    extra.write_text('test "added" { assert(true); }\n')
    check("added root", "carven: tests: 3 passed; 0 failed", "suite")
    next_edit()
    extra.unlink()
    check("removed root", passing, "suite")

    change(project / "main.cv", "println(answer())", "println(answer() + 1)", "43")
    change(craft / "api.cv", "twice(21)", "twice(22)", "44")
    change(craft / "bridge.hpp", "factor = 2", "factor = 3", "63")
    change(craft / "bridge.cpp", "n * factor", "n * factor + 4", "46")

    api = craft / "api.cv"
    original = api.read_text()
    next_edit()
    api.write_text(original.replace("twice(21)", "missing(21)"))
    build("app", failure="missing")
    next_edit()
    api.write_text(original)
    check("restored invalid source")

    generated = manifest("app").parent / "modules/main.cpp"
    next_edit()
    generated.write_text("#error stale\n")
    check("repaired overwritten output")
    next_edit()
    generated.unlink()
    check("repaired deleted output")

    config = project / "xmake.lua"
    next_edit()
    config.write_text(config.read_text().replace("tests = true", "tests = {entry = false}"))
    build("suite", failure="embedded test runners are unsupported")
    print("rejected obsolete embedded runner")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: python3 verify.py CARVEN_INSTALL_PREFIX")
    with tempfile.TemporaryDirectory() as directory:
        verify(Path(directory).resolve() / "external project", Path(sys.argv[1]).resolve())
