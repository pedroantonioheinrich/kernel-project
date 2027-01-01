#!/usr/bin/env python3
"""Mesmo resolvedor freestanding do kernel, em host com UBSan."""
import ctypes as c,pathlib,sys
lib=c.CDLL(str(pathlib.Path(sys.argv[1]).resolve()))
class Reg(c.Structure):
    _fields_=[("inode",c.c_uint64),("proximo",c.c_uint64),("tipo",c.c_ubyte),("tamanho",c.c_ubyte),("nome",c.c_char*32)]
assert c.sizeof(Reg)==56
v=lib.vfs64
v.argtypes=[c.c_uint,c.c_uint64,c.c_char_p,c.c_uint64,c.c_uint64,c.POINTER(Reg)]
v.restype=c.c_int64
def resolver(p,base=16,mod=1):
    b=p.encode() if isinstance(p,str) else p
    return v(0,base,b,len(b),mod,None)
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
assert v(99,16,b"/",1,1,None)==-22
print("OK 15 rejeições de escape, componente ausente, arquivo como diretório, entradas inválidas")
def listar(id,mod=1):
    p=0;result=[]
    for _ in range(40):
        s=Reg();r=v(1,id,None,p,mod,c.byref(s))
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
assert v(1,1,None,0,1,c.byref(Reg()))==-20
assert v(1,16,None,999,1,c.byref(Reg()))==-22
assert v(2,3,None,0,0,None)==0 and v(2,3,None,0,1,None)==1
print("OK listagem nativa sem aliases, cookies progressivos, tipos e módulos opcionais")
