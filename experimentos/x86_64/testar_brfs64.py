#!/usr/bin/env python3
"""Mesmo montador C do kernel, UBSan e leitores de imagens sintéticas."""
import ctypes as C
import pathlib,struct,sys
from brfs64_fixture import *

class Item(C.Structure):
    _fields_=[("tipo",C.c_uint32),("tamanho",C.c_uint32),("offset",C.c_uint32),("pai",C.c_uint32),("caminho",C.c_char*64)]
class Plano(C.Structure):
    _fields_=[(k,C.c_uint32) for k in ("geracao","banco","bytes","quantidade","hash","reservado")]+[("itens",Item*64)]
assert C.sizeof(Item)==80 and C.sizeof(Plano)==5144
Reader=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.c_void_p)
fn=C.CDLL(str(pathlib.Path(sys.argv[1]).resolve())).brfs64_montar
fn.argtypes=[Reader,C.c_void_p,C.c_void_p,C.c_uint64,C.POINTER(Plano)]
fn.restype=C.c_int
buf=C.create_string_buffer(CAP)
def montar(d,esperado=None,cap=CAP,transforma=None):
    p=Plano();C.memset(C.addressof(p),0xa5,C.sizeof(p))
    antes=bytes(p)
    @Reader
    def ler(ctx,lba,dest):
        start=lba*512
        if start+512>len(d):return 0
        data=bytes(d[start:start+512])
        if transforma:data=transforma(lba,data)
        if data is None:return 0
        C.memmove(dest,data,512);return 1
    r=fn(ler,None,buf,cap,C.byref(p))
    if esperado is None:
        assert not r and bytes(p)==antes,r
        return
    assert r==1 and (p.banco,p.geracao)==esperado,(r,p.banco,p.geracao)
    nomes=[e.caminho.decode() for e in p.itens[:p.quantidade]]
    assert nomes==sorted(nomes)
    for e in p.itens[:p.quantidade]:
        pai=e.caminho.decode().rsplit("/",1)[0]
        if not pai:assert e.pai==0xffffffff
        else:assert nomes[e.pai]==pai and p.itens[e.pai].tipo==2
        assert e.offset+e.tamanho<=p.bytes
    return p
d=duplo()
p=montar(d,(1,8))
i=next(e for e in p.itens[:p.quantidade] if e.caminho.decode()==CAMINHO)
assert buf.raw[i.offset:i.offset+i.tamanho]==ATUAL
print("OK BRFS3 banco mais novo, árvore ordenada e dados íntegros")
d[BASES[1]*512+8]^=1
p=montar(d,(0,7));i=next(e for e in p.itens[:p.quantidade] if e.caminho.decode()==CAMINHO)
assert buf.raw[i.offset:i.offset+i.tamanho]==ANTIGO
print("OK BRFS3 fallback para banco íntegro anterior")
d[BASES[0]*512+8]^=1;montar(d)
print("OK BRFS3 dois bancos corruptos não publicam plano")
d=imagem();banco(d,0,0xffffffff,registros(ANTIGO));banco(d,1,1,registros(ATUAL));montar(d,(1,1))
print("OK BRFS3 geração modular após overflow")
malformados=[
    [(1,"/a/../b",b"x")],[(1,"/a//b",b"x")],[(1,"/a/",b"x")],
    [(1,"/a/./b",b"x")],[(1,"/",b"x")],[(1,"/a\\b",b"x")],
    [(1,"/a:b",b"x")],[(1,"/a b",b"x")],[(1,b"/a\x7fb",b"x")],
    [(1,b"/"+b"a"*63,b"x")],[(1,"/x",b"x"),(1,"/x",b"y")],
    [(1,"/a/b",b"x")],[(1,"/a",b"x"),(1,"/a/b",b"x")],
    [(2,"/a",b"x")],[(3,"/a",b"")],[(1,"/a",bytes(65536))]
]
for itens in malformados:
    d=imagem();banco(d,1,9,itens);montar(d)
print("OK BRFS3 16 caminhos/tipos/duplicatas/pais inválidos recusados")
d=imagem();banco(d,0,7,registros(ANTIGO));d[BASES[0]*512+16:BASES[0]*512+20]=struct.pack("<I",65);montar(d)
d=imagem();banco(d,0,7,registros(ANTIGO));struct.pack_into("<I",d,BASES[0]*512+12,CAP+1);montar(d)
d=imagem();banco(d,0,7,raw=b"\0"*71,qtd=1);montar(d)
d=imagem();banco(d,0,7,raw=payload([(1,"/a",b"x")])+b"x",qtd=1);montar(d)
d=duplo();montar(d,cap=CAP-1);d[0]=0;montar(d)
d=duplo();montar(d,transforma=lambda l,b:None if l in (BASES[0]+1,BASES[1]+1) else b)
print("OK BRFS3 cabeçalhos, limites, leitura incompleta e assinatura inválidos")
d=imagem();banco(d,0,7,registros(ANTIGO));leituras=0
def muda(lba,b):
    global leituras
    if lba==BASES[0]:
        leituras+=1
        if leituras==2:return b[:4]+struct.pack("<I",8)+b[8:]
    return b
montar(d,transforma=muda);assert leituras==2
print("OK BRFS3 mudança entre validação e publicação recusada")
