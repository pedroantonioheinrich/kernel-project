#!/usr/bin/env python3
"""Operações temporárias em RAM com referências abertas (C freestanding/UBSan)."""
import ctypes as c,pathlib,sys
raw=c.CDLL(str(pathlib.Path(sys.argv[1]).resolve())).vfs64
class Reg(c.Structure):
    _fields_=[("inode",c.c_uint64),("proximo",c.c_uint64),("tipo",c.c_ubyte),("tamanho",c.c_ubyte),("nome",c.c_char*64)]
class Item(c.Structure):
    _fields_=[("tamanho",c.c_uint64),("ativo",c.c_ubyte),("refs",c.c_ubyte),("reservado",c.c_ubyte*6),("nome",c.c_char*64),("dados",c.c_ubyte*4096)]
class Estado(c.Structure):_fields_=[("itens",Item*8)]
class Rename(c.Structure):
    _fields_=[("base",c.c_uint64),("n",c.c_uint64),("flags",c.c_uint64),("caminho",c.c_char_p)]
raw.argtypes=[c.c_uint,c.c_uint64,c.c_char_p,c.c_uint64,c.c_uint64,c.c_void_p,c.c_void_p,c.c_void_p]
raw.restype=c.c_int64
assert c.sizeof(Item)==4176 and Item.refs.offset==9 and Item.dados.offset==80
e=Estado()
def v(op,path=b"",base=16,n=None,req=None):
    if isinstance(path,str):path=path.encode()
    return raw(op,base,path,len(path) if n is None else n,0,c.byref(req) if req is not None else None,None,c.byref(e))
def criar(p):
    r=Reg();r.inode=0x42
    return v(3,p,req=r)
def renomear(a,b,flags=0):
    n=b.encode()
    return v(5,a,req=Rename(16,len(n),flags,n))
assert criar("/tmp/a")==96 and criar("/tmp/b")==97
a,b=e.itens[0],e.itens[1]
a.refs=1;a.tamanho=3;a.dados[:3]=b"abc"
b.refs=1;b.tamanho=3;b.dados[:3]=b"xyz"
antes=bytes(e)
assert renomear("/tmp/a","/tmp/b",1)==-17 and bytes(e)==antes
assert renomear("/tmp/a","/sistema/fora")==-30 and bytes(e)==antes
assert renomear("/tmp/a","/tmp/b")==0
assert v(0,"/tmp/a")==-2 and v(0,"/temporarios/b")==96
assert b.ativo==2 and b.refs==1 and bytes(b.dados[:3])==b"xyz"
assert v(4,"/tmp/b")==0 and a.ativo==2 and a.refs==1 and bytes(a.dados[:3])==b"abc"
assert v(0,"/tmp/b")==-2
assert criar("/tmp/b")==98
assert v(6,base=96,n=1)==0 and a.tamanho==1 and a.dados[1]==0
assert v(6,base=96,n=4)==0 and bytes(a.dados[:4])==b"a\x00\x00\x00"
antes=bytes(e)
assert v(6,base=96,n=4097)==-27 and bytes(e)==antes
assert v(6,base=96,n=(1<<64)-1)==-22 and bytes(e)==antes
assert v(4,"/tmp/b")==0 and bytes(e.itens[2])==bytes(c.sizeof(Item))
assert criar("/tmp/reuso")==98
assert v(4,"/sistema/bibliotecas/libfurya-demo.so")==-30
print("OK unlink/rename: referência aberta preservada, reuso, limites e truncamento sem resíduo")
