#!/usr/bin/env python3
"""Testa o plano de relocação contra uma biblioteca ELF real que dlopen carrega."""
import ctypes as c
import pathlib
import struct
import sys

class Seg(c.Structure):
    _fields_=[(x,c.c_uint64) for x in ("va","off","arq","mem","flags")]
class Plano(c.Structure):
    _fields_=[(x,c.c_uint64) for x in ("entrada","phdr","phnum","phent","topo","bias","interp_off","interp_len","dinamico","tls_va","tls_arq","tls_mem","tls_alin","relro_va","relro_mem","nseg","npag")]+[("seg",Seg*16),("permissoes",c.c_ubyte*2560),("dinamico_arq",c.c_uint64),("dinamico_mem",c.c_uint64)]
class Alvo(c.Structure):
    _fields_=[("destino",c.c_uint64),("valor",c.c_uint64)]
class Reloc(c.Structure):
    _fields_=[("quantidade",c.c_uint64),("relro_inicio",c.c_uint64),("relro_fim",c.c_uint64),("alvos",Alvo*128)]
plan=c.CDLL(str(pathlib.Path(sys.argv[1]).resolve())).elf_plano64
plan.argtypes=[c.c_void_p,c.c_uint64,c.c_uint64,c.POINTER(Plano)];plan.restype=c.c_int
reloc=c.CDLL(str(pathlib.Path(sys.argv[2]).resolve())).elf_reloc64
reloc.argtypes=[c.c_void_p,c.c_uint64,c.POINTER(Plano),c.POINTER(Reloc)];reloc.restype=c.c_int
lib=pathlib.Path(sys.argv[3]).resolve()
dados=lib.read_bytes()
prova=c.CDLL(str(lib)).furya_pie_prova
prova.argtypes=[];prova.restype=c.c_uint64
assert prova()==0x1234567cb
print("OK dlopen Linux da biblioteca própria com duas relocações reais")

def planejar(blob,bias):
    p=Plano();buf=c.create_string_buffer(bytes(blob))
    assert plan(buf,len(blob),bias,c.byref(p))==0
    return p
def aplicar(blob,p,esperado=True):
    r=Reloc();c.memset(c.byref(r),0xa5,c.sizeof(r));antes=bytes(r)
    buf=c.create_string_buffer(bytes(blob));res=reloc(buf,len(blob),c.byref(p),c.byref(r))
    if esperado:assert res==0,res
    else:assert res<0 and bytes(r)==antes,res
    return r
def off(p,va):
    for s in p.seg[:p.nseg]:
        if s.va<=va<s.va+s.arq:return s.off+va-s.va
    raise ValueError(va)
def dinamica(p,blob=dados):
    d=off(p,p.dinamico);return {struct.unpack_from("<Q",blob,i)[0]:i for i in range(d,d+p.dinamico_arq,16) if struct.unpack_from("<Q",blob,i)[0]}
def mut(pos,v):
    b=bytearray(dados);struct.pack_into("<Q",b,pos,v);return b

for blob,bias in ((dados,0x440000),(pathlib.Path(sys.argv[5]).read_bytes(),0x480000),(pathlib.Path(sys.argv[6]).read_bytes(),0x4c0000)):
    p=planejar(blob,bias);r=aplicar(blob,p)
    tags=dinamica(p,blob);rela=struct.unpack_from("<Q",blob,tags[7]+8)[0]
    offs=off(p,bias+rela)
    assert r.quantidade==2
    for i in range(2):
        dest,info,val=struct.unpack_from("<QQQ",blob,offs+i*24)
        assert info==8 and (r.alvos[i].destino,r.alvos[i].valor)==(bias+dest,bias+val)
    assert r.relro_inicio==p.relro_va&~4095 and r.relro_fim==p.relro_va+p.relro_mem
    assert r.relro_inicio<=r.alvos[0].destino<r.relro_fim
    assert r.alvos[1].destino>=r.relro_fim
    print(f"OK RELATIVE e RELRO com base {bias:#x}")
p=planejar(dados,0x440000);tags=dinamica(p)
rela=struct.unpack_from("<Q",dados,tags[7]+8)[0];q=off(p,p.bias+rela)
target=struct.unpack_from("<Q",dados,q)[0]
cases=[
    ("DT_NEEDED",mut(tags[16],1)),("DT_TEXTREL",mut(tags[16],22)),
    ("DT_RELAENT inválido",mut(tags[9]+8,16)),("RELASZ truncado",mut(tags[8]+8,47)),
    ("RELA fora da imagem",mut(tags[7]+8,2**64-1)),
    ("relocação simbólica GLOB_DAT",mut(q+8,6|(1<<32))),
    ("símbolo não zero",mut(q+8,8|(1<<32))),
    ("destino código RX",mut(q,0x250)),("destino desalinhado",mut(q,target+1)),
    ("destino fora da imagem",mut(q,2**64-1)),
    ("destino repetido",mut(q+24,target)),
    ("addend fora da imagem",mut(q+16,0x2000000)),
    ("addend negativo/overflow",mut(q+16,2**64-1)),
    ("RELACOUNT incorreto",mut(tags[0x6ffffff9]+8,1)),
]
for nome,b in cases:
    aplicar(b,p,False);print("OK rejeita",nome)
# O PIE do GCC com PT_INTERP é classificado, não relocado por esse perfil.
pie=pathlib.Path(sys.argv[4]).read_bytes();aplicar(pie,planejar(pie,0x400000),False)
print("OK rejeita PT_INTERP e mantém plano de saída intacto")
# RELRO malformado também não publica nenhuma relocação.
p.relro_mem-=1;aplicar(dados,p,False)
print("OK rejeita RELRO com final não alinhado")
