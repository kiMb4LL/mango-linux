#!/usr/bin/env python3
"""Optional local native-window adjustment for one exact ChatGPT Linux build.
No vendor archive is distributed. Never run this automatically or after updates.
"""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import stat
import tempfile

ORIGINAL = "13238dfe943536b79c53d6fef3dd1bbf41f95b995949c0baaa498bc294142869"
PATCHED = "cb9b15ee9dc7b5c8daefd3058bab7bb4a7c70c229d1d2817551889885fabf82e"
TARGET = Path("/usr/lib/chatgpt/resources/app.asar")
BACKUP = Path("/var/lib/mango/patch-backups/chatgpt-26.1218.102019-1/app.asar")
CHANGES = {
    # Updated ASAR entry integrity metadata for the exact known archive.
    17639: b"b2575a395a585dcb8076fbcea32b15ffc8569ca2b255c439142f020dff5146b2",
    17803: b"e459693a0ccd0fb8f668f093903d94975dd71c2c248edd483e3a52bdf74f5622",
    # Select the existing native title bar path instead of the Linux custom chrome.
    15530925: b"X", 15606324: b"Y", 15620253: b"X",
}
def digest(data):
    return hashlib.sha256(data).hexdigest()

def patched(data):
    if digest(data) != ORIGINAL:
        raise ValueError("Unsupported archive; no changes made")
    result = bytearray(data)
    for offset, value in CHANGES.items():
        result[offset:offset+len(value)] = value
    if digest(result) != PATCHED:
        raise ValueError("Patch verification failed")
    return bytes(result)

def atomic(path, data, metadata):
    fd, filename = tempfile.mkstemp(prefix=".mango-", dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        os.chown(filename, metadata.st_uid, metadata.st_gid)
        os.chmod(filename, stat.S_IMODE(metadata.st_mode))
        os.replace(filename, path)
    finally:
        if os.path.exists(filename):
            os.unlink(filename)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("status", "apply", "rollback"))
    args = parser.parse_args()
    if TARGET.is_symlink() or not TARGET.is_file():
        parser.error("Expected installed regular archive")
    current = TARGET.read_bytes()
    sha = digest(current)
    if args.action == "status":
        print("original" if sha == ORIGINAL else "patched" if sha == PATCHED else "unsupported version")
        return
    if os.geteuid() != 0:
        parser.error("apply and rollback require root; close ChatGPT first")
    if args.action == "apply":
        if sha == PATCHED:
            print("Already patched")
            return
        result = patched(current)
        BACKUP.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        if BACKUP.exists() and digest(BACKUP.read_bytes()) != ORIGINAL:
            parser.error("Existing backup is not the expected original")
        if not BACKUP.exists():
            with BACKUP.open("xb") as stream:
                stream.write(current)
            os.chmod(BACKUP, 0o600)
        atomic(TARGET, result, TARGET.stat())
        print("Patched local archive; backup:", BACKUP)
    elif sha == ORIGINAL:
        print("Already original")
    elif sha == PATCHED and BACKUP.is_file() and digest(BACKUP.read_bytes()) == ORIGINAL:
        atomic(TARGET, BACKUP.read_bytes(), TARGET.stat())
        print("Restored original archive")
    else:
        parser.error("Unexpected archive or missing valid backup; reinstall signed vendor package")
if __name__ == "__main__":
    main()
