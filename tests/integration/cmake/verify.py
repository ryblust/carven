"""Replay the installed package in a disposable, out-of-tree Ninja project."""

import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def run(*args, failure=None):
    result = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if failure is None:
        if result.returncode:
            raise RuntimeError(result.stdout)
    elif not result.returncode or failure not in result.stdout:
        raise RuntimeError(f"expected build rejection containing {failure!r}\n{result.stdout}")
    return result.stdout.strip()


def verify(root, prefix):
    source = root / "client project"
    build = root / "build"
    fixture = Path(__file__).resolve().parent
    shutil.copytree(fixture, source, ignore=shutil.ignore_patterns("build", "__pycache__"))
    craft = source / "crafts/math"
    # Even an invalid project script in an imported Craft must be irrelevant.
    (craft / "build.cv").write_text("invalid project declaration!\n")
    with (source / "CMakeLists.txt").open("a") as project:
        project.write('file(APPEND "${CMAKE_BINARY_DIR}/configure.log" "configured")\n')
    run("cmake", "-G", "Ninja", "-S", source, "-B", build,
        f"-DCarven_DIR={prefix}/share/cmake/Carven", "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON")
    command = ["cmake", "--build", build, "--parallel", "2"]
    run(*command)
    print(run("ctest", "--test-dir", build, "--output-on-failure"))
    units = [Path(row["file"]).as_posix()
             for row in json.loads((build / "compile_commands.json").read_text())]
    for suffix in ("/math/value.cpp", "/std/fs/native.cpp", "/carven/program-entry.cpp", "/carven/test-entry.cpp"):
        if sum(path.endswith(suffix) for path in units) != 1:
            raise RuntimeError(f"expected one implementation of {suffix}: {units}")
    executable = build / ("native.exe" if sys.platform == "win32" else "native")
    before = executable.stat().st_mtime_ns
    log = run(*command)
    if "no work to do" not in log or executable.stat().st_mtime_ns != before:
        raise RuntimeError(f"unexpected no-change rebuild\n{log}")
    print("all targets unchanged")

    def check(label, expected):
        run(*command, "--target", "native")
        actual = run(executable)
        if actual != str(expected):
            raise RuntimeError(f"{label}: expected {expected}, found {actual}")
        print(f"{label}: {actual}")

    def change(path, old, new, expected):
        text = path.read_text()
        if text.count(old) != 1:
            raise RuntimeError(f"missing unique input {old!r} in {path}")
        path.write_text(text.replace(old, new))
        check(path.name, expected)
        path.write_text(text)
        check(f"restored {path.name}", 42)

    change(source / "bridge.cv", "=> answer()", "=> answer() + 2", 44)
    change(craft / "api.cv", "+ 2", "+ 3", 43)
    config_log = build / "configure.log"
    configured = config_log.read_text()
    (craft / "build.cv").write_text("still invalid!\n")
    change(craft / "value.cpp", "return initial;", "return initial + 4;", 46)
    change(craft / "value.hpp", "initial = 40", "initial = 7", 9)

    if configured != config_log.read_text():
        raise RuntimeError("external C++ or build script edits reconfigured Carven targets")
    print("native edits used the native build only")

    api = craft / "api.cv"
    original = api.read_text()
    api.write_text(original.replace("raw() + 2", "missing() + 2"))
    run(*command, failure="unknown function name 'missing'")
    api.write_text(original)
    check("restored invalid source", 42)
    # Reconfigure from the new imports and remove obsolete generated units.
    imported = source / "offset.cv"
    imported.write_text("fn offset() -> i32 => 5;\n")
    bridge = source / "bridge.cv"
    original = bridge.read_text()
    bridge.write_text("import .offset using offset;\n" + original.replace("=> answer()", "=> answer() + offset()"))
    check("added module", 47)
    imported.write_text("fn offset() -> i32 => 6;\n")
    check("edited new module", 48)
    bridge.write_text(original)
    imported.unlink()
    check("removed module", 42)
    if (build / "carven/bridge/generated/modules/offset.cpp").exists():
        raise RuntimeError("obsolete generated module survived")
    generated = build / "carven/bridge/generated/modules/bridge.cpp"
    generated.write_text("#error stale generated file\n")
    check("repaired overwritten output", 42)
    generated.unlink()
    check("repaired deleted output", 42)

    project = source / "CMakeLists.txt"
    project.write_text(project.read_text().replace("NO_ENTRY bridge.cv", "NO_ENTRY main.cpp"))
    run(*command, failure="Expected a .cv root")
    print("native file rejected as a Carven root")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: python3 verify.py CARVEN_INSTALL_PREFIX")
    with tempfile.TemporaryDirectory() as directory:
        verify(Path(directory).resolve(), Path(sys.argv[1]).resolve())
