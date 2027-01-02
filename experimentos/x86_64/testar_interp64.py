#!/usr/bin/env python3
"""Muta somente o ELF próprio; executa pelo PT_INTERP no host e guarda casos para QEMU."""
import os
import pathlib
import struct
import subprocess
import sys
import tempfile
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
# GNU ld pode produzir PT_LOAD vazio. Use a posição de GNU_STACK na
# biblioteca (não no executável) para prova independente da versão do linker.
lib=base/"libfurya-demo.so"
lib_original=lib.read_bytes()
lph=u64(lib_original,32);ln=struct.unpack_from("<H",lib_original,56)[0]
slot=next(lph+j*56 for j in range(ln) if u32(lib_original,lph+j*56)==0x6474e551)
def testar_vazio(flags=4,arq=0,mem=0,va=0x2000,al=4096,esperado=0):
    b=bytearray(lib_original)
    struct.pack_into("<IIQQQQQQ",b,slot,1,flags,0x2000,va,va,arq,mem,al)
    with tempfile.TemporaryDirectory(prefix="furya-interp-vazio-") as tmp:
        (pathlib.Path(tmp)/lib.name).write_bytes(b)
        r=subprocess.run([str(base/"aplicativo_dinamico64.elf")],cwd=tmp,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=5)
    assert r.returncode==esperado,(flags,arq,mem,va,al,r.returncode,r.stdout,r.stderr)
    assert (b"PT_INTERP EXECUTOU APLICATIVO" in r.stdout)==(esperado==0)
testar_vazio()
testar_vazio(7,esperado=18)
testar_vazio(arq=1,esperado=18)
testar_vazio(al=3,esperado=18)
testar_vazio(va=0x10001,esperado=18)
testar_vazio(va=0x2001,esperado=18)
print("OK PT_INTERP LOAD vazio: sem páginas, W+X, extensão, alinhamento e limites recusados")
for name,blob,expected in cases:
    target=base/name;target.write_bytes(blob);os.chmod(target,0o755)
    r=subprocess.run([str(target)],cwd=base,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=5)
    assert r.returncode==expected,(name,r.returncode,r.stdout,r.stderr)
    assert b"PT_INTERP EXECUTOU APLICATIVO" not in r.stdout
    print("OK PT_INTERP host rejeita",name,"exit",expected)
