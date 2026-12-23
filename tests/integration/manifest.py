"""Check the standalone translation contract without invoking a build system."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile


def verify(prefix, root):
    compiler = prefix / "bin" / ("carven.exe" if sys.platform == "win32" else "carven")
    (root / "build.cv").write_text("invalid project declaration!\n")
    entry = root / "main.cv"
    output = root / "generated files"
    manifest = output / "manifest.json"

    def translate():
        subprocess.run([compiler, "compile", "-o", output, entry], cwd=root, check=True)
        data = json.loads(manifest.read_text())
        paths = [Path(value) for value in data["native_sources"]]
        assert len(paths) == len(set(paths))
        assert all(path.is_absolute() and path.is_file() for path in paths)
        return paths, data["system_libraries"]

    net = """import std::net using { NetConnectionView, NetError, read }

private async fn copy(source: NetConnectionView) throw NetError { await read(source, 10)?; }
private fn main() {}
"""
    entry.write_text(net)
    first = translate()
    paths, libraries = first
    assert set(paths) == {
        output / "carven/program-entry.cpp",
        output / "modules/main.cpp",
        prefix / "crafts/carven/std/net/native.cpp",
    }, paths
    assert libraries == [{"platform": "windows", "libraries": ["ws2_32"]}]
    assert translate() == first

    # A stale consumer edit must invalidate the compiler's publication.
    stale = json.loads(manifest.read_text())
    stale["native_sources"] = []
    manifest.write_text(json.dumps(stale))
    assert translate() == first
    entry.write_text('import std::fs using join;\nfn main() { println(join("a", "b")); }\n')
    paths, libraries = translate()
    assert not libraries
    sdk = [p for p in paths if not p.is_relative_to(output)]
    assert sdk == [prefix / "crafts/carven/std/fs/native.cpp"], sdk
    entry.write_text(net)
    assert translate() == first
    print("Manifest selection, platform requirements, reuse, repair and rollback passed.")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: python3 tests/integration/manifest.py CARVEN_INSTALL_PREFIX")
    with tempfile.TemporaryDirectory() as project:
        verify(Path(sys.argv[1]).resolve(), Path(project).resolve())
