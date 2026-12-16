import os
import struct
import sys

# usage: mkshared.py <macbinary.bin> <shared folder> <name> <pad:0|1>
src, folder, name, pad = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4] == "1"

data = open(src, "rb").read()
dlen, rlen = struct.unpack(">II", data[83:91])
ftype = data[65:69]
fcreator = data[69:73]
fdata = data[128:128 + dlen]
frsrc = data[128 + dlen + ((128 - dlen % 128) % 128):][:rlen]
if pad and len(frsrc) % 2:
    frsrc += b"\0"

meta_dir = os.path.join(folder, ".macos", "meta", ".rsrc")
finf_dir = os.path.join(folder, ".macos", "meta", ".finf")
os.makedirs(meta_dir, exist_ok=True)
os.makedirs(finf_dir, exist_ok=True)

with open(os.path.join(folder, name), "wb") as f:
    f.write(fdata)
with open(os.path.join(meta_dir, name), "wb") as f:
    f.write(frsrc)
finf = ftype + fcreator + struct.pack(">H", 0) + struct.pack(">IH", 0, 0) + b"\0" * 6 + b"\0" * 16
with open(os.path.join(finf_dir, name), "wb") as f:
    f.write(finf[:32])
print("wrote", name, "rsrc", len(frsrc), "odd" if len(frsrc) % 2 else "even")
