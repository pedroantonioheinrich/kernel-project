#!/usr/bin/env python3
"""Prova transacional com PE AMD64 real produzido pelo GNU ld."""
import ctypes as C
import pathlib
import struct
import sys

lib=C.CDLL(sys.argv[1])
fn=lib.pe_plano64
fn.argtypes=[C.c_void_p,C.c_uint64,C.c_uint64,C.c_void_p,C.c_void_p]
fn.restype=C.c_int
f=bytearray(pathlib.Path(sys.argv[2]).read_bytes())
def u16(p):return struct.unpack_from("<H",f,p)[0]
def u32(p):return struct.unpack_from("<I",f,p)[0]
pe=u32(60);opt=pe+24;sections=opt+u16(pe+20)
tab={bytes(f[i:i+8]).rstrip(b"\0").decode():i for i in range(sections,sections+40*u16(pe+6),40)}
base=0x440000
def call(data,base=base,valid=False):
    plan=C.create_string_buffer(b"\xa5"*3352,3352)
    reloc=C.create_string_buffer(b"\x5a"*2072,2072)
    buf=C.create_string_buffer(bytes(data))
    result=fn(buf,len(data),base,plan,reloc)
    if valid:
        assert result==0,result
        return plan.raw,reloc.raw
    assert result<0 and plan.raw==b"\xa5"*3352 and reloc.raw==b"\x5a"*2072,result
def mut(label,changes):
    d=f[:]
    for off,fmt,value in changes:struct.pack_into("<"+fmt,d,off,value)
    call(d)
    print("OK PE rejeitado:",label)
p,r=call(f,valid=True)
q=lambda b,off:struct.unpack_from("<Q",b,off)[0]
assert q(p,0)==base+u32(opt+16)
assert q(p,32)==base+u32(opt+56)
assert q(p,120)==len(tab)+1
perms=p[776:776+2560]
assert perms[(base-0x400000)//4096]==4
assert perms[(base+u32(tab[".text"]+12)-0x400000)//4096]==5
assert perms[(base+u32(tab[".data"]+12)-0x400000)//4096]==6
assert q(r,0)==1 and q(r,24)==base+u32(tab[".data"]+12)
assert q(r,32)==q(r,24)+8
assert q(r,8)==q(r,16)==0
print("OK PE AMD64 plano e DIR64, header R, codigo RX, dados RW")
for length in (0,63,pe+23,opt+111,sections+39,u32(tab[".reloc"]+20)+3):
    call(f[:length])
print("OK PE seis truncamentos preservam saidas")
call(f,0x441000);call(f,0xb00000)
print("OK PE bases invalidas")
mut("DOS",[(0,"H",0)])
mut("assinatura",[(pe,"I",0)])
mut("maquina",[(pe+4,"H",0x14c)])
mut("PE32",[(opt,"H",0x10b)])
mut("DLL",[(pe+22,"H",u16(pe+22)|0x2000)])
mut("cabecalho curto",[(opt+60,"I",512)])
mut("diretorios fora header",[(opt+108,"I",17)])
mut("SizeOfImage",[(opt+56,"I",0x1000)])
mut("base preferida overflow",[(opt+24,"Q",0xffffffffffff0000)])
mut("alinhamento",[(opt+32,"I",512)])
mut("entrada em dados",[(opt+16,"I",u32(tab[".data"]+12))])
mut("entrada padding",[(opt+16,"I",u32(tab[".text"]+12)+u32(tab[".text"]+8))])
mut("RWX",[(tab[".text"]+36,"I",u32(tab[".text"]+36)|0x80000000)])
mut("sobreposicao VA",[(tab[".data"]+12,"I",u32(tab[".text"]+12))])
mut("sobreposicao RAW",[(tab[".data"]+20,"I",u32(tab[".text"]+20))])
mut("RAW fora arquivo",[(tab[".text"]+20,"I",0xfffffe00)])
mut("TLS",[(opt+112+9*8,"I",u32(tab[".data"]+12)),(opt+116+9*8,"I",8)])
mut("import nao vazio",[(u32(tab[".idata"]+20),"I",1)])
mut("reloc removido",[(opt+112+5*8,"I",0),(opt+116+5*8,"I",0)])
ro=u32(tab[".reloc"]+20)
mut("bloco curto",[(ro+4,"I",4)])
mut("tipo desconhecido",[(ro+8,"H",0x3000)])
mut("duplicado",[(ro+10,"H",0xa000)])
mut("reloc RX",[(ro,"I",u32(tab[".text"]+12))])
mut("destino fora secao",[(ro+8,"H",0xaff8)])
mut("ponteiro fora imagem",[(u32(tab[".data"]+20),"Q",0xffffffffffffffff)])
