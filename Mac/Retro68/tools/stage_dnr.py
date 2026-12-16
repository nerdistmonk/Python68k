import os, struct, sys

S = "/root/MacOS Shared"
src = sys.argv[1]
folder = sys.argv[2]
name = sys.argv[3]

d = open(src, "rb").read()
dl, rl = struct.unpack(">II", d[83:91])
ftype, fcr = d[65:69], d[69:73]
fdata = d[128:128 + dl]
rsrc = d[128 + dl + ((128 - dl % 128) % 128):][:rl]
if len(rsrc) % 2:
    rsrc += b"\0"

meta = os.path.join(S, ".macos", "meta", folder)
os.makedirs(os.path.join(S, folder), exist_ok=True)
os.makedirs(os.path.join(meta, ".rsrc"), exist_ok=True)
os.makedirs(os.path.join(meta, ".finf"), exist_ok=True)
open(os.path.join(S, folder, name), "wb").write(fdata)
open(os.path.join(meta, ".rsrc", name), "wb").write(rsrc)
open(os.path.join(meta, ".finf", name), "wb").write((ftype + fcr + b"\0" * 24)[:32])
print("staged", name, len(fdata), len(rsrc))
