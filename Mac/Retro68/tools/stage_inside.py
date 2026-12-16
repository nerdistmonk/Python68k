import os, struct, sys
S = "/root/MacOS Shared"
d = open("/root/work/python-build/python.bin", "rb").read()
dl, rl = struct.unpack(">II", d[83:91])
ftype, fcr = d[65:69], d[69:73]
fdata = d[128:128 + dl]
rsrc = d[128 + dl + ((128 - dl % 128) % 128):][:rl]
if len(rsrc) % 2:
    rsrc += b"\0"
name = "PythonR68"
meta = os.path.join(S, ".macos", "meta", "Python152")
os.makedirs(os.path.join(meta, ".rsrc"), exist_ok=True)
os.makedirs(os.path.join(meta, ".finf"), exist_ok=True)
open(os.path.join(S, "Python152", name), "wb").write(fdata)
open(os.path.join(meta, ".rsrc", name), "wb").write(rsrc)
open(os.path.join(meta, ".finf", name), "wb").write((ftype + fcr + b"\0" * 24)[:32])
print("staged", len(rsrc))
