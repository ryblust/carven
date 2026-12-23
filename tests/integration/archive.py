"""Check the packaged SDK with a portable reader, including hidden source files."""

import hashlib
from pathlib import Path
import sys
import tarfile


def verify(archive, prefix):
    expected = Path(str(archive) + ".sha256").read_text().split()[0]
    with archive.open("rb") as file:
        if hashlib.file_digest(file, "sha256").hexdigest() != expected:
            raise SystemExit("Toolchain archive checksum mismatch")

    installed = {p.relative_to(prefix).as_posix(): p.read_bytes()
                 for p in (prefix / "crafts").rglob("*.cv")}
    installed[".carven-toolchain"] = (prefix / ".carven-toolchain").read_bytes()
    with tarfile.open(archive, "r|gz") as package:
        for entry in package:
            name = entry.name.removeprefix("./")
            if name.endswith(".cv") or name == ".carven-toolchain":
                if not entry.isfile() or installed.pop(name, None) != package.extractfile(entry).read():
                    raise SystemExit(f"Unexpected or changed file in archive: {name}")
    if installed:
        raise SystemExit(f"Archive omitted {sorted(installed)}")


if __name__ == "__main__":
    verify(Path(sys.argv[1]), Path(sys.argv[2]))
