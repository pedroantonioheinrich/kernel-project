#!/usr/bin/env python3
"""Mesmo resolvedor freestanding do kernel, em host com UBSan."""
import ctypes as c,pathlib,sys
lib=c.CDLL(str(pathlib.Path(sys.argv[1]).resolve()))
class Reg(c.Structure):
    _fields_=[("inode",c.c_uint64),("proximo",c.c_uint64),("tipo",c.c_ubyte),("tamanho",c.c_ubyte),("nome",c.c_char*64)]
assert c.sizeof(Reg)==88
v=lib.vfs64
v.argtypes=[c.c_uint,c.c_uint64,c.c_char_p,c.c_uint64,c.c_uint64,c.POINTER(Reg),c.c_void_p]
v.restype=c.c_int64
def resolver(p,base=16,mod=1):
    b=p.encode() if isinstance(p,str) else p
    return v(0,base,b,len(b),mod,None,None)
assert resolver("/")==16 and resolver("/sistema")==17 and resolver("/sistema/bibliotecas")==18
assert resolver("/usuarios/sessao/documentos/furya-fixture.txt")==1
assert resolver("furya-fixture.txt")==1
assert resolver("/lib64/libc.so.6")==resolver("/usr/lib64/libc.so.6")==resolver("/sistema/bibliotecas/libc.so.6")==3
assert resolver("/compat/linux/lib64/libc.so.6")==resolver("libc.so.6")==3
assert resolver("/lib64/libc.so.6",mod=0)==-2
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
