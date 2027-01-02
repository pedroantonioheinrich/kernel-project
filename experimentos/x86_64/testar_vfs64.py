#!/usr/bin/env python3
"""Mesmo resolvedor freestanding do kernel, em host com UBSan."""
import ctypes as c,pathlib,sys
lib=c.CDLL(str(pathlib.Path(sys.argv[1]).resolve()))
class Reg(c.Structure):
    _fields_=[("inode",c.c_uint64),("proximo",c.c_uint64),("tipo",c.c_ubyte),("tamanho",c.c_ubyte),("nome",c.c_char*64)]
assert c.sizeof(Reg)==88
raw_v=lib.vfs64
raw_v.argtypes=[c.c_uint,c.c_uint64,c.c_char_p,c.c_uint64,c.c_uint64,c.POINTER(Reg),c.c_void_p,c.c_void_p]
raw_v.restype=c.c_int64
def v(*args):return raw_v(*args,None)
def resolver(p,base=16,mod=1):
    b=p.encode() if isinstance(p,str) else p
    return v(0,base,b,len(b),mod,None,None)
assert resolver("/")==16 and resolver("/sistema")==17 and resolver("/sistema/bibliotecas")==18
assert resolver("/usuarios/sessao/documentos/furya-fixture.txt")==1
assert resolver("furya-fixture.txt")==1
assert resolver("/ação-😀.txt")==1
assert resolver("/lib64/libc.so.6")==resolver("/usr/lib64/libc.so.6")==resolver("/sistema/bibliotecas/libc.so.6")==3
assert resolver("/compat/linux/lib64/libc.so.6")==resolver("libc.so.6")==3
assert resolver("/lib64/libc.so.6",mod=0)==-2
for prefixo in ("/lib/x86_64-linux-gnu", "/usr/lib/x86_64-linux-gnu"):
    assert resolver(prefixo)==18
    assert resolver(prefixo+"/libc.so.6")==3
    assert resolver(prefixo+"/libfurya-demo.so")==2
    assert resolver(prefixo+"/libc.so.6",mod=0)==-2
    assert resolver(prefixo+"/libc.so.6/..")==-20
    assert resolver(prefixo+"/../..")==16
    assert resolver(prefixo+"/../../..")==-13
    assert resolver(prefixo+"/ausente/../libc.so.6")==-2
assert resolver("/lib")==resolver("/usr/lib")==4
assert resolver("/lib/x86_64-linux-gnux/libc.so.6")==-2

assert resolver("libfurya-demo.so",base=18)==2
assert resolver("/sistema//bibliotecas/./libfurya-demo.so")==2
assert resolver("../../sistema/bibliotecas/libfurya-demo.so",base=21)==2
assert resolver("..",base=18)==17 and resolver("/lib64/..")==17
assert resolver("/",base=999)==16
print("OK hierarquia, aliases canônicos, módulos condicionais e relativo por diretório")
for p,erro in [
    ("",-2),("/..",-13),("/sistema/../../libc.so.6",-13),
    ("/ausente/../sistema",-2),("/sistema/bibliotecas/libc.so.6/",-20),
    ("/libc.so.6/../libc.so.6",-20),("/SISTEMA",-2),("C:\\Windows",-22),
    (b"/sistema/\x00bibliotecas",-22),("/"+"x"*256,-36),("/"+"x"*4095,-36),
    (b"/sistema/\x01",-22),("/lib64x/libc.so.6",-2)
]:
    assert resolver(p)==erro,(p,erro,resolver(p))
assert resolver("libc.so.6",base=1)==-20
assert v(99,16,b"/",1,1,None,None)==-22
print("OK 15 rejeições de escape, componente ausente, arquivo como diretório, entradas inválidas")
def listar(id,mod=1):
    p=0;result=[]
    for _ in range(40):
        s=Reg();r=v(1,id,None,p,mod,c.byref(s),None)
        if r==0:return result
        assert r==1 and s.proximo>p
        result.append((s.nome.decode(),s.inode,s.tipo))
        p=s.proximo
    raise AssertionError("listagem sem fim")
root=listar(16)
assert [x[0] for x in root]==[".","..","sistema","programas","usuarios","dados","config","temporarios","volumes","compat"]
assert listar(18)==[(".",18,4),("..",17,4),("libfurya-demo.so",2,8),("libc.so.6",3,8)]
assert listar(18,0)[-1]==("libfurya-demo.so",2,8)
assert listar(4)==[(".",4,4),("..",16,4),("x86_64-linux-gnu",18,4)]
assert listar(30)==[(".",30,4),("..",16,4),("lib64",18,4),("lib",4,4)]
assert listar(19)==[(".",19,4),("..",16,4)]
assert v(1,1,None,0,1,c.byref(Reg()),None)==-20
assert v(1,16,None,999,1,c.byref(Reg()),None)==-22
assert v(2,3,None,0,0,None,None)==0 and v(2,3,None,0,1,None,None)==1
print("OK listagem nativa sem aliases, cookies progressivos, tipos e módulos opcionais")

# Namespace montado também usa as mesmas operações C, com nomes até 63 bytes.
class Item(c.Structure):
    _fields_=[("tipo",c.c_uint32),("tamanho",c.c_uint32),("offset",c.c_uint32),
              ("pai",c.c_uint32),("caminho",c.c_char*64)]
class Volume(c.Structure):
    _fields_=[(n,c.c_uint32) for n in ("geracao","banco","bytes","quantidade","hash","reservado")]+[("itens",Item*64)]
assert c.sizeof(Volume)==5144
volume=Volume();volume.geracao=1;volume.quantidade=3
nome_longo="relatorio-de-testes-do-kernel.txt"
for i,(nome,tipo_,pai_) in enumerate((("/usuarios",2,0xffffffff),("/usuarios/documentos",2,0),("/usuarios/documentos/"+nome_longo,1,1))):
    volume.itens[i].caminho=nome.encode();volume.itens[i].tipo=tipo_;volume.itens[i].pai=pai_
def montado(p,base=16):
    b=p.encode()
    return v(0,base,b,len(b),2,None,c.byref(volume))
assert resolver("/volumes/brfs")==-2
assert montado("/volumes/brfs")==31
assert montado("/volumes/brfs/usuarios/documentos/"+nome_longo)==34
assert montado("..",31)==26 and montado("../..",33)==31
assert montado("../../../..",31)==-13
assert montado("inexistente/..",31)==-2
sr=Reg();assert v(1,33,None,2,2,c.byref(sr),c.byref(volume))==1
assert sr.nome.decode()==nome_longo and sr.inode==34 and sr.tipo==8
assert v(1,33,None,sr.proximo,2,c.byref(sr),c.byref(volume))==0
assert v(1,26,None,2,2,c.byref(sr),c.byref(volume))==1 and sr.nome==b"brfs"
assert v(0,16,b"/",1,2,None,None)==-22
volume.quantidade=65;assert montado("/")==-22
print("OK volume BRFS montado: nome longo, inodes, pais, cookies, ausência e limites")

def canon(id,esperado,vol=None,rec=1):
    buf=c.create_string_buffer(4096)
    ptr=c.cast(buf,c.POINTER(Reg))
    n=v(8,id,None,4096,rec,ptr,vol)
    assert n==len(esperado)+1 and buf.value==esperado.encode(),(id,n,buf.value)
    for i in range(8):buf[i]=b'X'
    assert v(8,id,None,len(esperado),rec,ptr,vol)==-34 and buf.raw[:8]==b'X'*8
canon(4,"/lib");canon(16,"/");canon(18,"/sistema/bibliotecas");canon(25,"/temporarios");canon(30,"/usr")
volume.quantidade=3;canon(33,"/volumes/brfs/usuarios/documentos",c.byref(volume),2)
assert v(8,1,None,4096,1,c.cast(c.create_string_buffer(4096),c.POINTER(Reg)),None)==-20
print("OK cwd canônico: raiz, aliases, BRFS, buffer insuficiente intacto")
class TmpItem(c.Structure):
    _fields_=[("tamanho",c.c_uint64),("ativo",c.c_ubyte),("refs",c.c_ubyte),("reservado",c.c_ubyte*6),("nome",c.c_char*64),("dados",c.c_ubyte*4096)]
class Temp(c.Structure):_fields_=[("itens",TmpItem*8)]
assert c.sizeof(TmpItem)==4176 and TmpItem.dados.offset==80 and c.sizeof(Temp)==33408
tmp=Temp()
def abrir_temp(p,flags,base=16):
    b=p.encode() if isinstance(p,str) else p
    s=Reg();s.inode=flags
    return raw_v(3,base,b,len(b),0,c.byref(s),None,c.byref(tmp))
def resolver_temp(p,base=16):
    b=p.encode()
    return raw_v(0,base,b,len(b),0,None,None,c.byref(tmp))
assert resolver_temp("/tmp")==resolver_temp("/temporarios")==25
assert abrir_temp("/tmp/rascunho",0)==-2
assert abrir_temp("/tmp/rascunho",0x42)==96 and resolver_temp("/temporarios/rascunho")==96
assert resolver_temp("rascunho",25)==96
tmp.itens[0].tamanho=3;tmp.itens[0].dados[2]=99
assert abrir_temp("/tmp/rascunho",0xc2)==-17 and tmp.itens[0].dados[2]==99
assert abrir_temp("/tmp/rascunho",0x200)==-22 and tmp.itens[0].tamanho==3
assert abrir_temp("/tmp/rascunho",0x202)==96 and tmp.itens[0].tamanho==0 and tmp.itens[0].dados[2]==0
assert abrir_temp("/temporarios/relatório",0x42)==97
assert abrir_temp("/sistema/arquivo",0x42)==-30
assert abrir_temp("/tmp/../../arquivo",0x42)==-13
assert abrir_temp(b"/tmp/\xc0\x80",0x42)==-22
assert abrir_temp("/tmp/inexistente/nome",0x42)==-2
for i in range(6):assert abrir_temp(chr(97+i),0x42,25)==98+i
assert abrir_temp("/tmp/excesso",0x42)==-28
pos=0;itens=[]
while True:
    sr=Reg();ret=raw_v(1,25,None,pos,0,c.byref(sr),None,c.byref(tmp))
    if not ret:break
    assert ret==1 and sr.proximo>pos
    itens.append((sr.nome.decode(),sr.inode))
    pos=sr.proximo
assert len(itens)==10 and itens[2]==("rascunho",96) and itens[3]==("relatório",97)
assert raw_v(2,96,None,0,0,None,None,c.byref(tmp))==1 and v(2,96,None,0,0,None,None)==0
print("OK temporários: aliases, criação, listagem, UTF-8, limites e truncamento")


class Statfs(c.Structure):
    _fields_=[(x,c.c_uint64) for x in ("tipo","bloco","blocos","livres","disponiveis","arquivos","arquivos_livres","fsid","nome_max","fragmento","flags")]+[("reservado",c.c_uint64*4)]
assert c.sizeof(Statfs)==120
def estat(id,rec=1,vol=None,temp=None):
    q=Statfs();out=c.cast(c.byref(q),c.POINTER(Reg))
    assert raw_v(9,id,None,0,rec,out,vol,temp)==0
    return q
s=estat(16)
assert s.arquivos==19 and estat(4).arquivos==s.arquivos and estat(18).arquivos==s.arquivos
assert (s.tipo,s.bloco,s.blocos,s.livres,s.flags,s.nome_max)==(0x46555259,4096,0,0,7,31)
tmpfs=Temp()
s=estat(25,temp=c.byref(tmpfs));assert s.tipo==0x4652544d and s.blocos==s.livres==s.arquivos==s.arquivos_livres==8 and s.flags==6
tmpfs.itens[0].ativo=1;tmpfs.itens[1].ativo=2;tmpfs.itens[1].refs=1
s=estat(97,temp=c.byref(tmpfs));assert s.livres==s.arquivos_livres==6
volume.quantidade=3;volume.bytes=4097
s=estat(34,2,c.byref(volume));assert s.tipo==0x42524633 and s.blocos==2 and not s.livres and s.flags==7
s=Statfs();c.memset(c.byref(s),0x55,c.sizeof(s));o=c.cast(c.byref(s),c.POINTER(Reg))
assert raw_v(9,999,None,0,1,o,None,None)==-2 and s.tipo==0x5555555555555555
print("OK statfs VFS: catálogo fixo, snapshot BRFS, quota temporária e FD desvinculado")
