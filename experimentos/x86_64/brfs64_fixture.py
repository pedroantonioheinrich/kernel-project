"""Imagens exclusivamente sintéticas de BRFS3 para provas host/guest."""
import struct

CAP=8319*512
BASES=(2048,10368)
CAMINHO="/usuarios/sessao/documentos/relatorio-de-testes-do-kernel.txt"
NOME=CAMINHO.rsplit("/",1)[1]
ATUAL=b"FURYA-BRFS3-ATUAL\n"
ANTIGO=b"FURYA-BRFS3-ANTIGO\n"

def fnv(data):
    h=2166136261
    for b in data:h=((h^b)*16777619)&0xffffffff
    return h

def registros(conteudo):
    # Fora de ordem de propósito: parser ordena e resolve pais após validar.
    return [(1,CAMINHO,conteudo),(2,"/usuarios/sessao/documentos",b""),
            (2,"/programas",b""),(1,"/programas/demo.lp",b"inicio(){}"),
            (2,"/usuarios",b""),(2,"/usuarios/sessao",b"")]

def payload(itens):
    return b"".join(struct.pack("<II64s",tipo,len(data),p.encode() if isinstance(p,str) else p)+data
                    for tipo,p,data in itens)

def imagem():
    d=bytearray(16777216);d[:6]=b"BRFS1\0";return d

def banco(d,i,geracao,itens=None,raw=None,qtd=None):
    if raw is None:raw=payload(itens)
    if qtd is None:qtd=len(itens)
    off=BASES[i]*512
    d[off:off+512]=bytes(512)
    struct.pack_into("<IIIII",d,off,0x33465342,geracao,fnv(raw),len(raw),qtd)
    d[off+512:off+512+len(raw)]=raw

def duplo():
    d=imagem();banco(d,0,7,registros(ANTIGO));banco(d,1,8,registros(ATUAL));return d
