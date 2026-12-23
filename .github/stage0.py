"""Prepare the interpreter used to run scripts/toolchain/bootstrap.cv on a clean CI runner."""

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tarfile


def verify(path, digest):
    with path.open("rb") as file:
        if hashlib.file_digest(file, "sha256").hexdigest() != digest:
            raise SystemExit(f"SHA-256 mismatch for {path}")


def fetch(path, url, digest):
    if not path.exists():
        if not url.startswith("https://"):
            raise SystemExit(f"Set an HTTPS download URL for {path}")
        subprocess.run(["curl", "--fail", "--location", "--retry", "3",
                        "--proto", "=https", "-o", path, url], check=True)
    verify(path, digest)


def download(path, release, name):
    asset = next((a for a in release["assets"] if a["name"] == name), None)
    if not asset or not asset.get("digest"):
        raise SystemExit(f"Missing package or digest for {name} in {release['tag_name']}")
    digest = asset["digest"].removeprefix("sha256:")
    fetch(path, asset["browser_download_url"], digest)
    print(f"{name} SHA-256 {digest}", flush=True)
    return digest


def unpack(path, root):
    with tarfile.open(path) as package:
        package.extractall(root, filter="data")


def build_seed(root, compiler, archive):
    seed = root.parent / "seed.tar.gz"
    fetch(seed, os.environ["CARVEN_SEED_URL"], os.environ["CARVEN_SEED_SHA256"])
    unpack(seed, root)
    for line in (root / "SHA256SUMS").read_text().splitlines():
        expected, path = line.split("  ", 1)
        verify(root / path, expected)
    unpack(archive, root)
    if sys.platform == "darwin":
        os.environ["SDKROOT"] = subprocess.check_output(
            ["xcrun", "--show-sdk-path"], text=True
        ).strip()
    suffix = ".exe" if os.name == "nt" else ""
    # The unoptimized seed runs the interpreter before the Release compiler exists.
    link = ["-Wl,--stack,33554432"] if os.name == "nt" else []
    compiler.parent.mkdir()
    subprocess.run([root / "xclang/bin" / ("clang++" + suffix), "@build.rsp",
                    *link, "-o", compiler], cwd=root, check=True)


def prepare(directory, host, target):
    xclang = json.loads(os.environ["XCLANG_RELEASE"])
    archive = directory / "xclang.tar.xz"
    digest = download(archive, xclang, f"xclang-{xclang['tag_name']}-{host}.tar.xz")
    root = directory / "stage0"
    root.mkdir()
    compiler = root / "bin" / ("carven.exe" if os.name == "nt" else "carven")
    if os.getenv("CARVEN_SEED_URL"):
        build_seed(root, compiler, archive)
    else:
        package = directory / "carven.tar.gz"
        download(package, json.loads(os.environ["CARVEN_RELEASE"]), f"carven-{target}.tar.gz")
        unpack(package, root)
    subprocess.run([compiler, "--version"], check=True)
    with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as env:
        print(f"CARVEN_XCLANG_SHA256={digest}", file=env)


if __name__ == "__main__":
    prepare(Path(os.environ["RUNNER_TEMP"]).resolve(), sys.argv[1], sys.argv[2])
