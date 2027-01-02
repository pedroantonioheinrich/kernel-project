#!/usr/bin/env python3
"""PE32+ com imports reais; mutações não publicam plano nem IAT parcial."""
import ctypes as C
import pathlib,struct,sys
f=bytearray(pathlib.Path(sys.argv[2]).read_bytes())
fn=C.CDLL(sys.argv[1]).pe_plano64
fn.argtypes=[C.c_void_p,C.c_uint64,C.c_uint64,C.c_void_p,C.c_void_p];fn.restype=C.c_int
def le(off,fmt="I"):return struct.unpack_from("<"+fmt,f,off)[0]
pe=le(60);opt=pe+24;sections=opt+le(pe+20,"H")
tab={bytes(f[i:i+8]).rstrip(b"\0").decode():i for i in range(sections,sections+40*le(pe+6,"H"),40)}
def off(rva):
    for sec in tab.values():
        va=le(sec+12);raw=le(sec+16)
        if va<=rva<va+raw:return le(sec+20)+rva-va
    raise AssertionError(rva)
d=le(opt+112+8);a=le(opt+112+12*8);h=off(d)
ilt=le(h);dll=le(h+12);iat=le(h+16)
npid=le(off(ilt));nexit=le(off(ilt)+8)
base=0x440000
def call(data,valid=False,base=base):
    p=C.create_string_buffer(b"\xa5"*3352,3352);r=C.create_string_buffer(b"\x5a"*2072,2072)
    b=C.create_string_buffer(bytes(data));rc=fn(b,len(data),base,p,r)
    if valid:
        assert rc==0,rc
        return p.raw,r.raw
    assert rc<0 and p.raw==b"\xa5"*3352 and r.raw==b"\x5a"*2072,rc
def mut(label,changes):
    b=f[:]
    for o,t,v in changes:struct.pack_into("<"+t,b,o,v)
    call(b);print("OK import PE rejeitado:",label)
p,r=call(f,True)
q=lambda b,o:struct.unpack_from("<Q",b,o)[0]
assert q(r,0)==3 and q(r,8)==q(r,16)==0
assert q(r,40)==base+iat and q(r,48)==0x4a0000
assert q(r,56)==base+iat+8 and q(r,64)==0x4a0010
perms=p[776:776+2560]
assert perms[(0x4a0000-0x400000)//4096]==5
assert perms[(base+iat-0x400000)//4096]==4
assert q(p,32)==base+le(opt+56)
print("OK PE real: DIR64 + dois imports Kernel32, IAT RO/NX e módulo RX")
mut("DLL desconhecida",[(off(dll),"B",ord("X"))])
mut("API desconhecida",[(off(npid)+2,"B",ord("X"))])
mut("ordinal",[(off(ilt),"Q",0x8000000000000001),(off(iat),"Q",0x8000000000000001)])
mut("timestamp bound",[(h+4,"I",1)])
mut("forwarder",[(h+8,"I",1)])
mut("segundo descritor",[(h+20,"I",1)])
mut("ILT sobre IAT",[(h,"I",iat)])
mut("IAT fora diretorio",[(h+16,"I",0xfffffff0)])
mut("IAT dir divergente",[(opt+112+12*8,"I",a+8)])
mut("IAT tamanho divergente",[(opt+116+12*8,"I",16)])
mut("IAT dir ausente",[(opt+112+12*8,"I",0),(opt+116+12*8,"I",0)])
mut("IAT pre-resolvida",[(off(iat),"Q",0x140001000)])
mut("ILT sem terminador",[(off(ilt)+16,"Q",npid)])
mut("IAT sem terminador",[(off(iat)+16,"Q",npid)])
mut("API duplicada",[(off(ilt)+8,"Q",npid),(off(iat)+8,"Q",npid)])
mut("ILT desalinhada",[(h,"I",ilt+1)])
mut("nome invade IAT",[(off(ilt),"Q",iat),(off(iat),"Q",iat)])
mut("nome desalinhado",[(off(ilt),"Q",npid+1),(off(iat),"Q",npid+1)])
mut("nome fora diretorio",[(off(ilt),"Q",0x1000),(off(iat),"Q",0x1000)])
mut("diretorio truncado",[(opt+116+8,"I",40)])
mut("IAT gravavel (perfil exige RO)",[(tab[".idata"]+36,"I",le(tab[".idata"]+36)|0x80000000)])
mut("IAT sem terminador DLL",[(off(dll)+12,"B",ord("X"))])
call(f,base=0x4a0000)
print("OK PE import rejeita colisão do módulo RX")

# Novo perfil com quatro imports; o par anterior continua independente.
if len(sys.argv)>3:
    f=bytearray(pathlib.Path(sys.argv[3]).read_bytes())
    pe=le(60);opt=pe+24;sections=opt+le(pe+20,"H")
    tab={bytes(f[i:i+8]).rstrip(b"\0").decode():i for i in range(sections,sections+40*le(pe+6,"H"),40)}
    d=le(opt+112+8);a=le(opt+112+12*8);h=off(d)
    ilt=le(h);iat=le(h+16)
    nomes=[le(off(ilt)+8*i) for i in range(4)]
    p,r=call(f,True)
    assert q(r,0)==5
    for i,v in enumerate((0x4a0000,0x4a0010,0x4a0020,0x4a0050)):
        assert q(r,40+16*i)==base+iat+8*i and q(r,48+16*i)==v
    assert p[776+(base+iat-0x400000)//4096]==4
    print("OK quatro imports reais: PID, saída, handle e WriteFile")
    mut("WriteFile desconhecida",[(off(nomes[3])+2,"B",ord("X"))])
    mut("quatro imports duplicados",[(off(ilt)+24,"Q",nomes[2]),(off(iat)+24,"Q",nomes[2])])
    mut("quatro imports sem terminador",[(off(ilt)+32,"Q",nomes[3])])
    mut("quatro IAT sem terminador",[(off(iat)+32,"Q",nomes[3])])
    mut("tamanho IAT incompleto",[(opt+116+12*8,"I",32)])

if len(sys.argv)>4:
    f=bytearray(pathlib.Path(sys.argv[4]).read_bytes())
    pe=le(60);opt=pe+24;sections=opt+le(pe+20,"H")
    tab={bytes(f[i:i+8]).rstrip(b"\0").decode():i for i in range(sections,sections+40*le(pe+6,"H"),40)}
    d=le(opt+112+8);a=le(opt+112+12*8);h=off(d)
    ilt=le(h);iat=le(h+16)
    nomes=[le(off(ilt)+8*i) for i in range(29)]
    p,r=call(f,True)
    assert q(r,0)==30
    for i,v in enumerate((0x4a0000,0x4a0010,0x4a0020,0x4a0050,0x4a0080,0x4a00c0,0x4a0100,0x4a0140,0x4a0180,0x4a01c0,0x4a0200,0x4a0240,0x4a0280,0x4a02c0,0x4a0300,0x4a0340,0x4a0380,0x4a03c0,0x4a0400,0x4a0440,0x4a0480,0x4a04c0,0x4a0500,0x4a0540,0x4a0580,0x4a05c0,0x4a0600,0x4a0640,0x4a0680)):
        assert q(r,40+16*i)==base+iat+8*i and q(r,48+16*i)==v
    assert p[776+(base+iat-0x400000)//4096]==4
    print("OK vinte e nove imports reais incluindo VFS, relógio e IAT RO")
    mut("GetSystemTimeAsFileTime desconhecida",[(off(nomes[17])+2,"B",ord("X"))])
    mut("Sleep desconhecida",[(off(nomes[18])+2,"B",ord("X"))])
    mut("GetSystemInfo desconhecida",[(off(nomes[19])+2,"B",ord("X"))])
    mut("GetNativeSystemInfo desconhecida",[(off(nomes[20])+2,"B",ord("X"))])
    mut("GetFileType desconhecida",[(off(nomes[21])+2,"B",ord("X"))])
    mut("GetCurrentThreadId desconhecida",[(off(nomes[22])+2,"B",ord("X"))])
    mut("WriteConsoleW desconhecida",[(off(nomes[23])+2,"B",ord("X"))])
    mut("CreateFileW desconhecida",[(off(nomes[24])+2,"B",ord("X"))])
    mut("GetFileInformationByHandle desconhecida",[(off(nomes[25])+2,"B",ord("X"))])
    mut("VirtualQuery desconhecida",[(off(nomes[26])+2,"B",ord("X"))])
    mut("GetFileAttributesA desconhecida",[(off(nomes[28])+2,"B",ord("X"))])
    mut("GetFileAttributesW desconhecida",[(off(nomes[27])+2,"B",ord("X"))])
    mut("GetLastError desconhecida",[(off(nomes[15])+2,"B",ord("X"))])
    mut("SetLastError desconhecida",[(off(nomes[16])+2,"B",ord("X"))])
    mut("QueryPerformanceCounter desconhecida",[(off(nomes[13])+2,"B",ord("X"))])
    mut("QueryPerformanceFrequency desconhecida",[(off(nomes[14])+2,"B",ord("X"))])
    mut("VirtualProtect desconhecida",[(off(nomes[11])+2,"B",ord("X"))])
    mut("GetFileSizeEx desconhecida",[(off(nomes[8])+2,"B",ord("X"))])
    mut("CreateFileA desconhecida",[(off(nomes[4])+2,"B",ord("X"))])
    mut("vinte e nove imports duplicados",[(off(ilt)+56,"Q",nomes[6]),(off(iat)+56,"Q",nomes[6])])
    mut("vinte e nove ILT sem terminador",[(off(ilt)+232,"Q",nomes[22])])
    mut("vinte e nove IAT sem terminador",[(off(iat)+232,"Q",nomes[22])])
    mut("IAT de vinte e nove incompleta",[(opt+116+12*8,"I",232)])

    # Subconjuntos não contíguos, de um a doze, incluindo ordens diferentes.
    for indices in ([28],[28,27,4],[27],[27,24,25],[26],[26,25,24,23,4],[25],[25,24,23,4],[24],[24,23,4],[23],[23,22],[22],[21,22],[19],[20,19,1],[11],[9,1,4],[8,3,11,1,0],[11,10,9,8,7,6,5,4,3,2,1,0]):
        b=f[:]
        struct.pack_into("<I",b,opt+116+12*8,8*(len(indices)+1))
        for i,j in enumerate(indices):
            struct.pack_into("<Q",b,off(ilt)+8*i,nomes[j])
            struct.pack_into("<Q",b,off(iat)+8*i,nomes[j])
        struct.pack_into("<Q",b,off(ilt)+8*len(indices),0)
        struct.pack_into("<Q",b,off(iat)+8*len(indices),0)
        pp,rr=call(b,True)
        assert q(rr,0)==len(indices)+1
        expected=(0x4a0000,0x4a0010,0x4a0020,0x4a0050,0x4a0080,0x4a00c0,0x4a0100,0x4a0140,0x4a0180,0x4a01c0,0x4a0200,0x4a0240,0x4a0280,0x4a02c0,0x4a0300,0x4a0340,0x4a0380,0x4a03c0,0x4a0400,0x4a0440,0x4a0480,0x4a04c0,0x4a0500,0x4a0540,0x4a0580,0x4a05c0,0x4a0600,0x4a0640,0x4a0680)
        for i,j in enumerate(indices):
            assert q(rr,40+16*i)==base+iat+8*i and q(rr,48+16*i)==expected[j]
        print("OK subconjunto PE independente e ordem livre:",indices)
    mut("IAT acima de vinte e nove imports",[(opt+116+12*8,"I",248)])
