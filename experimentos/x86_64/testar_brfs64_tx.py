#!/usr/bin/env python3
"""Motor transacional BRFS3: somente bytearrays e callbacks de disco sintético."""
import ctypes as C
import pathlib,sys,struct
from brfs64_fixture import *
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[2]/"ferramentas"))
from brfs_exportar import selecionar as legado_selecionar

class Item(C.Structure):
    _fields_=[("tipo",C.c_uint32),("tamanho",C.c_uint32),("offset",C.c_uint32),("pai",C.c_uint32),("caminho",C.c_char*64)]
class Plano(C.Structure):
    _fields_=[(k,C.c_uint32) for k in ("geracao","banco","bytes","quantidade","hash","reservado")]+[("itens",Item*64)]
class Pedido(C.Structure):
    _fields_=[(k,C.c_uint32) for k in ("operacao","geracao_esperada","banco_esperado","tamanho")]+[
        ("caminho",C.c_char*64),("destino",C.c_char*64),("dados",C.c_void_p),("atual",C.c_void_p),("novo",C.c_void_p),("cap",C.c_uint64)]
class Resultado(C.Structure):
    _fields_=[(k,C.c_uint32) for k in ("anterior","geracao","banco","bytes","quantidade","hash")]
Reader=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.c_void_p)
Writer=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.c_void_p)
Sync=C.CFUNCTYPE(C.c_int,C.c_void_p)
PUT,MKDIR,DELETE,RENAME=1,2,3,4
OK,REJEITADO,IO,INCERTO=1,0,-1,-2

class Motor:
    def __init__(self,biblioteca):
        self.lib=C.CDLL(str(pathlib.Path(biblioteca).resolve()))
        self.montar=self.lib.brfs64_montar
        self.montar.argtypes=[Reader,C.c_void_p,C.c_void_p,C.c_uint64,C.POINTER(Plano)]
        self.montar.restype=C.c_int
        self.tx=self.lib.brfs64_transacao
        self.tx.argtypes=[Reader,Writer,Sync,C.c_void_p,C.POINTER(Pedido),C.POINTER(Resultado)]
        self.tx.restype=C.c_int
        self.atual=C.create_string_buffer(CAP);self.novo=C.create_string_buffer(CAP)
    def ler(self,d):
        @Reader
        def reader(ctx,lba,dest):
            if lba>=32768:return 0
            C.memmove(dest,bytes(d[lba*512:(lba+1)*512]),512)
            return 1
        p=Plano()
        assert self.montar(reader,None,self.atual,CAP,C.byref(p))==1
        arv={i.caminho.decode("utf-8"):(i.tipo,bytes(self.atual[i.offset:i.offset+i.tamanho])) for i in p.itens[:p.quantidade]}
        assert legado_selecionar(bytes(d))==(3,p.geracao,arv)
        return p.banco,p.geracao,arv
    def executar(self,d,op,nome,dados=b"",destino=b"",falha=None,modo="antes",ajuste=None,muda=None):
        ativo,g,arv=self.ler(d)
        base=BASES[1-ativo]
        original=bytes(d)
        vol=bytearray(d)
        pendente={}
        eventos=[]
        violacoes=[]
        # No teste, todo setor escrito tem de pertencer exclusivamente ao banco inativo.
        def evento(k,lba=None):
            eventos.append((k,lba))
            return falha==len(eventos)
        def aplicar(lba,bloco):
            vol[lba*512:lba*512+512]=bloco
        @Reader
        def reader(ctx,lba,dest):
            if lba>=32768:return 0
            bloco=bytes(pendente.get(lba,vol[lba*512:(lba+1)*512]))
            if muda:bloco=muda(lba,bloco,eventos)
            if bloco is None:return 0
            C.memmove(dest,bloco,512)
            return 1
        @Writer
        def writer(ctx,lba,ptr):
            if not (base<=lba<base+8320):
                violacoes.append(lba);return 0
            bloco=C.string_at(ptr,512)
            morreu=evento("write",lba)
            if morreu and modo=="antes":return 0
            if morreu and modo=="rasgado":
                # Prefixo durável e sufixo antigo: setor rasgado.
                aplicar(lba,bloco[:137]+vol[lba*512+137:(lba+1)*512])
                return 0
            pendente[lba]=bloco
            if morreu and modo=="depois":
                # Falha após a operação tocar mídia física, antes da confirmação.
                aplicar(lba,bloco)
                return 0
            return 1
        @Sync
        def sync(ctx):
            morreu=evento("sync")
            if morreu and modo=="antes":return 0
            pares=list(pendente.items())
            if morreu and modo=="rasgado":pares=pares[:len(pares)//2]
            for lba,bloco in pares:aplicar(lba,bloco);pendente.pop(lba)
            return int(not morreu)
        blob=C.create_string_buffer(dados)
        nome=nome.encode() if isinstance(nome,str) else nome
        destino=destino.encode() if isinstance(destino,str) else destino
        q=Pedido(op,g,ativo,len(dados),nome,destino,C.addressof(blob),C.addressof(self.atual),C.addressof(self.novo),CAP)
        if ajuste:ajuste(q)
        r=Resultado();C.memset(C.addressof(r),0xa5,C.sizeof(r));antes=bytes(r)
        rc=self.tx(reader,writer,sync,None,C.byref(q),C.byref(r))
        # Queda de energia: descartamos escrita que só estava no cache.
        assert not violacoes,violacoes
        assert vol[:base*512]==original[:base*512] and vol[(base+8320)*512:]==original[(base+8320)*512:]
        if rc!=OK:assert bytes(r)==antes
        if rc==OK:
            assert (r.anterior,r.geracao,r.banco)==(g,(g+1)&0xffffffff or 1,1-ativo)
            b,ng,nova=self.ler(vol)
            assert (b,ng)==(r.banco,r.geracao)
            cab=struct.unpack_from("<IIIII",vol,base*512)
            assert (r.hash,r.bytes,r.quantidade)==cab[2:]
        return rc,vol,eventos,self.ler(vol)

def testar(lib):
    m=Motor(lib)
    d=duplo()
    novo="/usuarios/sessao/documentos/ação.txt"
    esperado=m.ler(d)[2].copy()
    etapas=[
        (PUT,novo,b"texto\0binario",b"", lambda a:a.update({novo:(1,b"texto\0binario")})),
        (PUT,CAMINHO,b"substituido"*100,b"",lambda a:a.update({CAMINHO:(1,b"substituido"*100)})),
        (MKDIR,"/usuarios/sessao/projetos",b"",b"",lambda a:a.update({"/usuarios/sessao/projetos":(2,b"")})),
        (RENAME,"/usuarios/sessao/documentos",b"","/usuarios/sessao/projetos/doc",None),
        (DELETE,"/usuarios/sessao/projetos/doc/ação.txt",b"",b"",lambda a:a.pop("/usuarios/sessao/projetos/doc/ação.txt")),
        (MKDIR,"/temporarios",b"",b"",lambda a:a.update({"/temporarios":(2,b"")})),
        (DELETE,"/temporarios",b"",b"",lambda a:a.pop("/temporarios")),
    ]
    for op,nome,data,dest,alterar in etapas:
        rc,d,ev,(_,g,arv)=m.executar(d,op,nome,data,dest)
        assert rc==OK,(op,nome,rc)
        if alterar:alterar(esperado)
        else:esperado={dest+p[len(nome):] if p==nome or p.startswith(nome+"/") else p:v for p,v in esperado.items()}
        assert arv==esperado,(op,nome,arv,esperado)
        assert [k for k,l in ev][:2]==["write","sync"] and [k for k,l in ev][-2:]==["write","sync"]
        print("OK BRFS3 transação",op,nome,"geração",g)
    rejeicoes=[
        (PUT,"/ausente/arquivo",b"x",b"",None),
        (PUT,"/programas",b"x",b"",None),
        (PUT,b"/a/../b",b"x",b"",None),
        (PUT,b"/a\\b",b"x",b"",None),
        (PUT,b"/a:b",b"x",b"",None),
        (PUT,b"/a\xff",b"x",b"",None),
        (PUT,b"/a\xc0\xaf",b"x",b"",None),
        (PUT,b"/a\xed\xa0\x80",b"x",b"",None),
        (PUT,b"/a\xf4\x90\x80\x80",b"x",b"",None),
        (MKDIR,"/programas",b"",b"",None),
        (DELETE,"/usuarios",b"",b"",None),
        (DELETE,"/ausente",b"",b"",None),
        (RENAME,"/usuarios",b"","/usuarios/sessao/movido",None),
        (RENAME,"/usuarios",b"","/programas",None),
        (RENAME,"/usuarios",b"","/ausente/movido",None),
        (PUT,"/maior",b"x"*65536,b"",None),
        (PUT,"/stale",b"x",b"",lambda q:setattr(q,"geracao_esperada",q.geracao_esperada-1)),
        (PUT,"/alias",b"x",b"",lambda q:setattr(q,"novo",q.atual)),
        (PUT,"/dados",b"x",b"",lambda q:setattr(q,"dados",q.novo)),
    ]
    for op,nome,data,dest,ajuste in rejeicoes:
        rc,vol,ev,_=m.executar(d,op,nome,data,dest,ajuste=ajuste)
        assert rc==REJEITADO and not ev and vol==d,(op,nome,rc,ev)
    print("OK BRFS3",len(rejeicoes),"rejeições sem qualquer operação de escrita")
    cheia=imagem();banco(cheia,0,5,[(1,"/f%02d"%i,b"") for i in range(64)])
    rc,vol,ev,_=m.executar(cheia,PUT,"/cheio",b"")
    assert rc==REJEITADO and vol==cheia and not ev
    print("OK BRFS3 limitação de 64 entradas preservada")
    vazio=imagem();banco(vazio,0,3,[(1,"/ultimo",b"x")])
    rc,vol,_,(_,g,arv)=m.executar(vazio,DELETE,"/ultimo")
    assert rc==OK and g==4 and arv=={}
    rc,vol,_,(_,g,arv)=m.executar(vol,PUT,"/vazio")
    assert rc==OK and g==5 and arv=={"/vazio":(1,b"")}
    print("OK BRFS3 payload vazio e arquivo de tamanho zero")
    maximo=(bytes(range(256))*256)[:-1]
    rc,vol,_,(_,g,arv)=m.executar(vol,PUT,"/vazio",maximo)
    assert rc==OK and g==6 and arv=={"/vazio":(1,maximo)}
    print("OK BRFS3 arquivo binário no limite de 65.535 bytes")
    rc,vol,_,_=m.executar(duplo(),MKDIR,"/usuarios/sessao/projetos")
    assert rc==OK
    rc,novo,ev,_=m.executar(vol,RENAME,"/usuarios/sessao/documentos",destino="/usuarios/sessao/projetos/arquivos")
    assert rc==REJEITADO and novo==vol and not ev
    print("OK BRFS3 renomeação com descendente acima do limite de 63 bytes recusada")
    leituras=0
    def concorrente(lba,bloco,eventos):
        nonlocal leituras
        if lba==BASES[1]:
            leituras+=1
            if leituras>=3:return bloco[:4]+struct.pack("<I",9)+bloco[8:]
        return bloco
    orig=duplo()
    rc,vol,ev,_=m.executar(orig,PUT,"/stale",b"novo",muda=concorrente)
    assert rc==REJEITADO and not ev and orig==vol
    print("OK BRFS3 mudança de geração antes da gravação cancela transação")
    wrap=imagem();banco(wrap,0,0xffffffff,registros(ANTIGO));rc,_,_,(b,g,_)=m.executar(wrap,PUT,CAMINHO,ATUAL)
    assert rc==OK and (b,g)==(1,1)
    print("OK BRFS3 geração modular na transação")
    orig=duplo()
    payload_nova=bytes(range(256))*9
    rc,vol,eventos,(_,_,arv_nova)=m.executar(orig,PUT,CAMINHO,payload_nova)
    assert rc==OK
    arv_antiga=m.ler(orig)[2]
    for n in range(1,len(eventos)+1):
        for modo in ("antes","depois","rasgado"):
            rc,vol,ev,(b,g,arv)=m.executar(orig,PUT,CAMINHO,payload_nova,falha=n,modo=modo)
            assert rc in (IO,INCERTO),(n,modo,rc)
            assert (b,g,arv) in ((1,8,arv_antiga),(0,9,arv_nova)),(n,modo,b,g)
            if rc==IO:assert (b,g)==(1,8)
            print("OK BRFS3 queda simulada",n,modo,"recupera geração",g)
    print("OK BRFS3 nenhuma interrupção publicou árvore parcial, banco ativo intacto")
    def sem_releitura(lba,bloco,ev):
        return None if len(ev)>=len(eventos) else bloco
    rc,vol,_,(b,g,arv)=m.executar(orig,PUT,CAMINHO,payload_nova,muda=sem_releitura)
    assert rc==INCERTO and (b,g,arv)==(0,9,arv_nova)
    print("OK BRFS3 leitura final falha após commit: estado incerto, nunca sucesso falso")

if __name__=="__main__":
    testar(sys.argv[1])
