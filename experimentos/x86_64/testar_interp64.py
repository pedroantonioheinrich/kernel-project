#!/usr/bin/env python3
"""Muta somente o ELF próprio; executa pelo PT_INTERP no host e guarda casos para QEMU."""
import os
import pathlib
import struct
import subprocess
import sys
base=pathlib.Path(sys.argv[1]).resolve()
original=(base/"aplicativo_dinamico64.elf").read_bytes()
def u64(blob,off):return struct.unpack_from("<Q",blob,off)[0]
def u32(blob,off):return struct.unpack_from("<I",blob,off)[0]
phoff=u64(original,32);phnum=struct.unpack_from("<H",original,56)[0]
loads=[];dyn=None
for j in range(phnum):
    p=phoff+j*56
    t=u32(original,p);off=u64(original,p+8);va=u64(original,p+16);arq=u64(original,p+32)
    if t==1:loads.append((va,off,arq))
    if t==2:dyn=(off,arq)
assert dyn
def off(va,n=1):
    for v,o,z in loads:
        if v<=va and va+n<=v+z:return o+va-v
    raise ValueError(va)
tags={u64(original,j):u64(original,j+8) for j in range(dyn[0],dyn[0]+dyn[1],16) if u64(original,j)}
# unknown imported symbol in the real PLT relocation, not a new executable stub.
sym=u64(original,off(tags[23],24)+8)>>32
symname=u32(original,off(tags[6]+24*sym,24))
n=off(tags[5]+symname)
assert original[n:n+15].startswith(b"furya_demo_soma")
b=bytearray(original);b[n]=ord("X")
cases=[("interp-simbolo-falta.elf",b,20)]
# valid ELF/DT_NEEDED, malicious relocation tries to target executable bytes.
b=bytearray(original);struct.pack_into("<Q",b,off(tags[7],24),u64(original,24))
cases.append(("interp-destino-rx.elf",b,20))
# loader must reject unapproved dependency before opening a file.
n=off(tags[5]+tags[1])
assert original[n:].startswith(b"libfurya-demo.so\0")
b=bytearray(original);b[n]=ord("X")
cases.append(("interp-necessaria-falta.elf",b,16))
for name,blob,expected in cases:
    target=base/name;target.write_bytes(blob);os.chmod(target,0o755)
    r=subprocess.run([str(target)],cwd=base,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=5)
    assert r.returncode==expected,(name,r.returncode,r.stdout,r.stderr)
    assert b"PT_INTERP EXECUTOU APLICATIVO" not in r.stdout
    print("OK PT_INTERP host rejeita",name,"exit",expected)
