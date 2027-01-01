#!/usr/bin/env python3
"""Somente planeja bibliotecas locais; não copia, redistribui nem executa glibc."""
import ctypes as c
import hashlib
import pathlib
import sys
class Seg(c.Structure):
    _fields_=[(x,c.c_uint64) for x in ("va","off","arq","mem","flags")]
class Plano(c.Structure):
    _fields_=[(x,c.c_uint64) for x in ("entrada","phdr","phnum","phent","topo","bias","interp_off","interp_len","dinamico","tls_va","tls_arq","tls_mem","tls_alin","relro_va","relro_mem","nseg","npag")]+[("seg",Seg*16),("permissoes",c.c_ubyte*2560),("dinamico_arq",c.c_uint64),("dinamico_mem",c.c_uint64)]
assert c.sizeof(Plano)==3352
f=c.CDLL(str(pathlib.Path(sys.argv[1]).resolve())).elf_plano64
f.argtypes=[c.c_void_p,c.c_uint64,c.c_uint64,c.POINTER(Plano)];f.restype=c.c_int
pa=[]
for nome,bias in ((sys.argv[2],0x600000),(sys.argv[3],0x800000)):
    orig=pathlib.Path(nome).read_bytes()
    p=Plano();buf=c.create_string_buffer(orig)
    assert f(buf,len(orig),bias,c.byref(p))==0,nome
    assert p.nseg>=3 and p.dinamico and p.relro_mem
    assert all(x in (0,4,5,6) for x in p.permissoes)
    assert p.phdr>=bias and bias<=p.entrada<p.topo
    print("OK plano local",pathlib.Path(nome).name,"sha256",hashlib.sha256(orig).hexdigest(),"páginas",p.npag,"base",hex(bias),"topo",hex(p.topo),"TLS",p.tls_mem)
    pa.append(p)
assert pa[0].topo<=pa[1].bias and pa[1].topo<=0xb00000
assert pa[1].tls_mem>0
assert pa[0].npag+pa[1].npag>512
print("OK planos coexistem sem sobreposição na janela expandida; não executados")
