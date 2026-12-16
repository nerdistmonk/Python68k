import os
import sys

# Convert CR line endings to LF in every file under the given directory.
# Used for the shared-folder copy of Lib, which Retro68's C library reads as LF.
root = sys.argv[1]
changed = 0
for dirpath, dirnames, filenames in os.walk(root):
    for name in filenames:
        path = os.path.join(dirpath, name)
        with open(path, "rb") as f:
            data = f.read()
        if b"\r" not in data:
            continue
        with open(path, "wb") as f:
            f.write(data.replace(b"\r\n", b"\n").replace(b"\r", b"\n"))
        changed += 1
print("converted", changed, "files")
