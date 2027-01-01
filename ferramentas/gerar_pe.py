#!/usr/bin/env python3
"""Monta PE32 real com IAT padrão, opcionalmente relocável via R_386_32 do ELF de ligação."""
import pathlib,struct,sys
BASE=0x40020000
KERNEL=["ExitProcess","GetStdHandle","WriteFile","GetTickCount","Sleep","GetCurrentProcessId","VirtualAlloc","VirtualFree","CreateFileA","ReadFile","CloseHandle","GetLastError",
        "GetModuleHandleA","GetProcAddress","LoadLibraryA","FreeLibrary","GetModuleFileNameA","GetCommandLineA","SetLastError","GetFileSize","SetFilePointer","GetProcessHeap","HeapAlloc","HeapFree"]
USER=["MessageBoxA"]
def align(n,a):return (n+a-1)//a*a
def reloc_do_elf(p,base):
    """Converte relocação absoluta x86, preservada por GNU ld --emit-relocs, em HIGHLOW."""
    if p[:6]!=b"\x7fELF\x01\x01":raise ValueError("ELF de ligação inválido")
    shoff=struct.unpack_from("<I",p,32)[0];ents,num=struct.unpack_from("<HH",p,46)
    if ents!=40 or shoff+ents*num>len(p):raise ValueError("Tabela ELF inválida")
    alvos=set()
    for i in range(num):
        sh=struct.unpack_from("<10I",p,shoff+i*40)
        if sh[1]!=9:continue # SHT_REL
        off,tam,ent=sh[4],sh[5],sh[9]
        if ent!=8 or tam%8 or off+tam>len(p):raise ValueError("Relocação ELF inválida")
        for j in range(off,off+tam,8):
            va,info=struct.unpack_from("<II",p,j);tipo=info&255
            if tipo in (0,2,4):continue # NONE, PC32, PLT32: não mudam com a base
            if tipo!=1 or not base+0x1000<=va<=base+0x20000-4:raise ValueError("Relocação ELF não suportada")
            alvo=va-base
            if alvo in alvos:raise ValueError("Relocação duplicada")
            alvos.add(alvo)
    if not alvos:raise ValueError("Nenhuma referência absoluta para realocar")
    blocos={}
    for alvo in sorted(alvos):blocos.setdefault(alvo&~4095,[]).append(0x3000|(alvo&4095))
    r=bytearray()
    for pagina,entradas in blocos.items():
        if len(entradas)%2:entradas.append(0)
        r+=struct.pack("<II",pagina,8+2*len(entradas))+struct.pack("<"+"H"*len(entradas),*entradas)
    return bytes(r)
def pe(text,data,base=BASE,reloc=b""):
    if not 0<len(text)<=61440 or not 0<len(data)<=65536:raise ValueError("Seções do SDK excedem o limite")
    im=bytearray(2048);cursor=0x300
    def nome(s,hint=False):
        nonlocal cursor
        b=(b"\0\0" if hint else b"")+s.encode("ascii")+b"\0"
        r=0x20000+cursor;im[cursor:cursor+len(b)]=b;cursor=align(cursor+len(b),2);return r
    for index,(dll,apis,iat,ilt) in enumerate([("KERNEL32.dll",KERNEL,0x100,0x200),("USER32.dll",USER,0x180,0x280)]):
        dll_rva=nome(dll)
        struct.pack_into("<5I",im,index*20,0x20000+ilt,0,0,dll_rva,0x20000+iat)
        for j,api in enumerate(apis):
            r=nome(api,True);struct.pack_into("<I",im,ilt+j*4,r);struct.pack_into("<I",im,iat+j*4,r)
    if cursor>2048:raise ValueError("Tabela de importações muito grande")
    sec=[(b".text",0x1000,text,0x60000020),(b".data",0x10000,data,0xc0000040),(b".idata",0x20000,bytes(im[:align(cursor,2)]),0xc0000040)]
    if reloc:sec.append((b".reloc",0x21000,reloc,0x42000040))
    cab=align(0x98+224+len(sec)*40,512)
    h=bytearray(cab);h[:2]=b"MZ";struct.pack_into("<I",h,60,0x80)
    h[0x80:0x84]=b"PE\0\0";struct.pack_into("<HHIIIHH",h,0x84,0x14c,len(sec),0,0,0,224,0x0102 if reloc else 0x0103)
    o=0x98
    struct.pack_into("<HBBIIIIII",h,o,0x10b,1,0,align(len(text),512),sum(align(len(x[2]),512) for x in sec[1:]),0,0x1000,0x1000,0x10000)
    struct.pack_into("<III",h,o+28,base,4096,512)
    struct.pack_into("<6H",h,o+40,4,0,0,0,4,0)
    struct.pack_into("<IIIHH",h,o+56,0x22000 if reloc else 0x21000,cab,0,3,0x140 if reloc else 0x100)
    struct.pack_into("<6I",h,o+72,0x100000,4096,0x100000,4096,0,16)
    struct.pack_into("<II",h,o+104,0x20000,60)
    struct.pack_into("<II",h,o+96+12*8,0x20100,0x88)
    if reloc:struct.pack_into("<II",h,o+136,0x21000,len(reloc))
    off=cab;payload=bytearray()
    for i,(name,rva,raw,flags) in enumerate(sec):
        padded=align(len(raw),512)
        struct.pack_into("<8s6I2HI",h,o+224+i*40,name,len(raw),rva,padded,off,0,0,0,0,flags)
        payload+=raw+b"\0"*(padded-len(raw));off+=padded
    result=bytes(h+payload)
    if len(result)>65535:raise ValueError("PE32 excede a capacidade de arquivo BRFS3")
    return result
if __name__=="__main__":
    texto,dados,destino=map(pathlib.Path,sys.argv[1:4])
    base=BASE;reloc=b""
    if len(sys.argv)==5:
        base=0x00400000;reloc=reloc_do_elf(pathlib.Path(sys.argv[4]).read_bytes(),base)
    destino.write_bytes(pe(texto.read_bytes(),dados.read_bytes(),base,reloc))
    print("PE32 gerado:",destino,("com realocações" if reloc else "base fixa"))
