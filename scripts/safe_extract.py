#!/usr/bin/env python3
"""Extracts a .tar.gz or .zip whose members all live under one top-level
folder into DEST (that folder's contents, not the folder itself). Refuses
absolute paths, '..' segments, links leaving the archive and special files
(tarfile's 'data' filter); DEST must not exist yet.

  safe_extract.py ARCHIVE DEST
"""

import os
import pathlib
import shutil
import sys
import tarfile
import tempfile
import zipfile


def top_level(names):
    tops = {pathlib.PurePosixPath(n).parts[0] for n in names if n.strip("/")}
    if len(tops) != 1:
        raise ValueError(f"expected one top-level folder, found {sorted(tops)[:5]}")
    return tops.pop()


def check_name(name):
    path = pathlib.PurePosixPath(name)
    if name.startswith(("/", "\\")) or "\\" in name or ".." in path.parts or ":" in name:
        raise ValueError(f"unsafe member path {name!r}")


def extract(archive, staging):
    if archive.endswith((".tar.gz", ".tgz")):
        with tarfile.open(archive, "r:gz") as tar:
            names = tar.getnames()
            for name in names:
                check_name(name)
            tar.extractall(staging, filter="data")
        return top_level(names)
    if archive.endswith(".zip"):
        with zipfile.ZipFile(archive) as z:
            names = z.namelist()
            for info in z.infolist():
                check_name(info.filename)
                mode = (info.external_attr >> 16) & 0o170000
                if mode not in (0, 0o100000, 0o040000):
                    raise ValueError(f"special file {info.filename!r}")
            z.extractall(staging)
        return top_level(names)
    raise ValueError("unknown archive type (expected .tar.gz or .zip)")


def main():
    if len(sys.argv) != 3:
        print(__doc__, file=sys.stderr)
        return 2
    archive, dest = sys.argv[1], os.path.abspath(sys.argv[2])
    if os.path.exists(dest):
        print(f"safe_extract: {dest} exists", file=sys.stderr)
        return 1
    parent = os.path.dirname(dest)
    os.makedirs(parent, exist_ok=True)
    staging = tempfile.mkdtemp(prefix=".extract-", dir=parent)
    try:
        top = extract(archive, staging)
        os.replace(os.path.join(staging, top), dest)
    except (OSError, ValueError, tarfile.TarError, zipfile.BadZipFile) as e:
        print(f"safe_extract: {archive}: {e}", file=sys.stderr)
        return 1
    finally:
        shutil.rmtree(staging, ignore_errors=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
