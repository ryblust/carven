"""Build the two-document host outside the checkout, then exercise hot replacement."""
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile


def verify(root, compiler):
    subprocess.run([compiler, "build", "--release", "-j", "2"], cwd=root, check=True)
    update = root / "tests/interop/hosting/document_pair_updated.cv"
    program = root / "build/release/bin" / ("pair.exe" if os.name == "nt" else "pair")
    original = update.read_text()

    def run(name, source, rejection=""):
        update.write_text(source)
        result = subprocess.run([program], cwd=root, capture_output=True, text=True, timeout=30)
        if rejection:
            passed = result.returncode == 1 and "reload error 3: " + rejection in result.stderr
        else:
            passed = result.returncode == 0 and "documents: render replaced" in result.stdout
        if not passed:
            raise RuntimeError(f"{name}\n{result.stdout}\n{result.stderr}")
        print(name, rejection or "accepted")

    run("baseline", original)
    run("field", original.replace("documents: Vector", "refs: Vector")
        .replace("selection.documents", "selection.refs"),
        "source replacement changes the compiled entry: selected")
    run("failure field", original.replace("code: i32", "status: i32")
        .replace("error.code", "error.status"),
        "host binding does not match the native declaration: tests.interop.hosting.document_pair.read")
    run("withdrawn", original)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: python3 verify.py CARVEN_INSTALL_PREFIX")
    prefix = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp).resolve() / "document host"
        shutil.copytree(Path(__file__).parent, work, ignore=shutil.ignore_patterns("build", "__pycache__"))
        verify(work, prefix / "bin" / ("carven.exe" if os.name == "nt" else "carven"))
