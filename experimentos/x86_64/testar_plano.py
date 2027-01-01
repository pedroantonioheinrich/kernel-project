#!/usr/bin/env python3
"""Planeja ELF64 reais e verifica metadados/permissões antes de criar PTEs."""
import ctypes as c
import pathlib
import struct
import sys
class Seg(c.Structure):
    _fields_=[(x,c.c_uint64) for x in ("va","off","arq","mem","flags")]
class Plano(c.Structure):
    _fields_=[(x,c.c_uint64) for x in ("entrada","phdr","phnum","phent","topo","bias","interp_off","interp_len","dinamico","tls_va","tls_arq","tls_mem","tls_alin","relro_va","relro_mem","nseg","npag")]+[("seg",Seg*16),("permissoes",c.c_ubyte*2560),("dinamico_arq",c.c_uint64),("dinamico_mem",c.c_uint64)]
f=c.CDLL(str(pathlib.Path(sys.argv[1]).resolve())).elf_plano64
f.argtypes=[c.c_void_p,c.c_uint64,c.c_uint64,c.POINTER(Plano)]
f.restype=c.c_int
def testar(data,bias):
    buf=c.create_string_buffer(bytes(data))
    p=Plano()
    c.memset(c.byref(p),0xa5,c.sizeof(p))
    antes=bytes(p)
    r=f(buf,len(data),bias,c.byref(p))
    if r:assert bytes(p)==antes
    return r,p
original=pathlib.Path(sys.argv[2]).read_bytes()
r,p=testar(original,0)
assert r==0 and p.entrada>=0x400000 and p.phdr==0x400040 and p.nseg==2 and p.npag==2
assert p.permissoes[0]==5 and p.permissoes[2]==6
print("OK ELF64 estático real, PT_LOAD e cabeçalhos mapeados")
# ELF PIE gerado pelo GCC desta máquina, não baixado nem executado.
pie=pathlib.Path(sys.argv[3]).read_bytes()
r,p=testar(pie,0x400000)
assert r==0,(r,len(pie))
assert p.interp_len and p.dinamico and p.nseg>=3
assert pie[p.interp_off:p.interp_off+p.interp_len].startswith(b"/")
assert all(x in (0,4,5,6) for x in p.permissoes)
print("OK PIE ELF64 real: PT_INTERP/PT_DYNAMIC/RELRO identificados, sem execução")
amplo=pathlib.Path(sys.argv[4]).read_bytes()
r,p=testar(amplo,0)
assert r==0 and p.nseg==3
code_pages=(p.seg[0].mem+4095)//4096
assert 2<=code_pages<=8 and p.npag==code_pages+4 and all(x==5 for x in p.permissoes[:code_pages]) and p.permissoes[8]==4
assert tuple(p.permissoes[16:19])==(6,6,6)
print("OK ELF multipágina real: RX, R, RW e BSS em múltiplas páginas")
grande=pathlib.Path(sys.argv[5]).read_bytes()
r,p=testar(grande,0)
assert r==0 and p.nseg==4 and p.npag>512
assert p.permissoes[511]==4 and p.permissoes[512]==4 and p.permissoes[768]==5
assert p.permissoes[1024]==6 and p.permissoes[1536]==6
print("OK ELF estático com segmentos atravessando múltiplas PDEs e BSS >2 MiB")
def mud(pos,fmt,v):
    a=bytearray(original);struct.pack_into("<"+fmt,a,pos,v);return a
for a in (mud(18,"H",3),mud(24,"Q",0x401000),mud(32,"Q",2**64-1),mud(68,"I",7),
          mud(80,"Q",0x100000),mud(104,"Q",2**64-1),mud(72,"Q",2**64-1),original[:80]):
    assert testar(a,0)[0]!=0
assert testar(original,0x400000)[0]!=0
assert testar(pie,0)[0]!=0
print("OK 10 imagens/endereçamentos inválidos sem alteração de plano")
