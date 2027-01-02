#!/usr/bin/env python3
"""Mapa Multiboot e alocador C sob UBSan por trap; sem tocar memória física do host."""
import ctypes as ct
import pathlib
import struct
import sys
lib=ct.CDLL(str(pathlib.Path(sys.argv[1]).resolve()))
op=lib.quadros64
op.argtypes=[ct.c_uint,ct.c_void_p,ct.c_uint64,ct.c_uint64]
op.restype=ct.c_uint64
estado=(ct.c_uint64*65)()
def entrada(base,tamanho,tipo):
    return struct.pack("<IQQI",20,base,tamanho,tipo)
def iniciar(mapa):
    origem=ct.create_string_buffer(mapa)
    return op(0,estado,ct.addressof(origem),len(mapa))
def livres():
    return op(3,estado,0,0)
valido=entrada(0,0x9f000,1)+entrada(0x100000,0x3f00000,1)
assert iniciar(valido)==1 and livres()==4096
enderecos=[op(1,estado,0,0) for _ in range(4096)]
assert enderecos==list(range(0x1000000,0x2000000,4096)) and livres()==0
assert op(1,estado,0,0)==0
print("OK 4096 quadros únicos, exaustão segura")
for a in enderecos[::2]:
    assert op(2,estado,a,0)==1 and op(2,estado,a,0)==0
assert livres()==2048
assert [op(1,estado,0,0) for _ in range(2048)]==enderecos[::2]
for a in enderecos:
    assert op(2,estado,a,0)==1
assert livres()==4096
print("OK liberar, double-free, reuso e contagem integral")
for a in (0,0x1000001,0x2000000,0xfffffffffffff000):
    assert op(2,estado,a,0)==0
print("OK endereços fora do pool e desalinhados")
# Preserve estado inclusive após inicialização inválida.
a=op(1,estado,0,0)
for mapa in (b"",valido[:-1],entrada(0x1000000,0x700000,1),
             valido+entrada(0x1800000,4096,2),
             entrada(0xfffffffffffff000,0x2000,1),
             struct.pack("<I",0xffffffff)+bytes(24)):
    antes=bytes(estado)
    assert iniciar(mapa)==0 and bytes(estado)==antes
assert op(2,estado,a,0)==1
print("OK 6 mapas inválidos/insuficientes/reservados sem modificar estado")

# Mesmo validador do módulo: a fonte não toca kernel/pool e destino 32–40MiB
# deve estar em RAM tipo 1, com metadados convencionais disjuntos.
def modulo(mapa,ini=0x180000,fim=0x430000,kernel=0x170000,desc=0x11000,mbi=0x10000,mp=0x12000):
    buf=ct.create_string_buffer(mapa)
    spec=(ct.c_uint64*8)(ct.addressof(buf),len(mapa),ini,fim,kernel,desc,mbi,mp)
    antes=bytes(estado)
    r=op(4,estado,ct.addressof(spec),0)
    assert bytes(estado)==antes
    return r
assert modulo(valido)==1
for kwargs in (dict(ini=0x160000),dict(ini=0x180001),dict(fim=0x180000),dict(fim=0x1000001),
               dict(fim=0x980001),dict(desc=0x10004),dict(mp=0x11008),dict(mp=0x9f000),
               dict(kernel=0x200000),dict(mbi=0xa0000)):
    assert modulo(valido,**kwargs)==0,kwargs
for mapa in (valido+entrada(0x300000,4096,2),valido+entrada(0x2400000,4096,2),
             entrada(0,0x9f000,1)+entrada(0x100000,0x2300000,1),valido[:-1]):
    assert modulo(mapa)==0
print("OK módulo Multiboot: 14 intervalos inválidos e metadados rejeitados sem alterar alocador")

# Reservas independentes: 32–40 para libc e 40–48 para BRFS combinado.
def reserva(opcao,mapa):
    buf=ct.create_string_buffer(mapa)
    antes=bytes(estado)
    resultado=op(opcao,estado,ct.addressof(buf),len(mapa))
    assert bytes(estado)==antes
    return resultado
assert reserva(5,valido)==reserva(6,valido)==1
curto=entrada(0,0x9f000,1)+entrada(0x100000,0x2b00000,1)
assert reserva(5,curto)==1 and reserva(6,curto)==0
assert reserva(5,valido+entrada(0x2900000,4096,2))==1
assert reserva(6,valido+entrada(0x2900000,4096,2))==0
assert reserva(5,valido+entrada(0x2100000,4096,2))==0
assert reserva(6,valido+entrada(0x2100000,4096,2))==1
print("OK reservas independentes libc e BRFS, insuficiência e regiões reservadas")

assert reserva(7,valido)==1
assert reserva(7,valido+entrada(0x3500000,4096,2))==0
assert reserva(7,entrada(0,0x9f000,1)+entrada(0x100000,0x3300000,1))==0
print("OK reserva scratch transacional de 48–60 MiB, RAM insuficiente/ocupada recusadas")

assert reserva(8,valido)==1
assert reserva(8,valido+entrada(0x205000,4096,2))==0
assert reserva(8,entrada(0x200000,0x8000,1))==0
assert reserva(8,entrada(0x200000,0x9000,1))==0
assert reserva(8,valido+entrada(0x209000,4096,2))==0
assert reserva(8,entrada(0x200000,0x13000,1))==1
assert reserva(8,entrada(0x200000,0x12000,1))==0
assert reserva(8,valido+entrada(0x212000,4096,2))==0
print("OK reserva temporária, trace e scratch supervisor 2 MiB, 19 páginas RAM tipo 1")
assert reserva(9,valido)==1
assert reserva(9,entrada(0x213000,0x3000,1))==0
assert reserva(9,valido+entrada(0x216000,4096,2))==0
print("OK reserva DMA RTL64 quatro páginas, insuficiente/ocupada recusada")

assert reserva(10,valido)==1
assert reserva(10,entrada(0x217000,0x5000,1))==0
assert reserva(10,valido+entrada(0x21c000,4096,2))==0
print("OK reserva socketpair e trace seis páginas supervisor")

assert reserva(11,valido)==1
assert reserva(11,entrada(0x21d000,0x7000,1))==0
assert reserva(11,valido+entrada(0x224000,4096,2))==0
print("OK reserva pipe snapshot tabela de frames oito páginas supervisor")

assert reserva(12,entrada(0x225000,0x2000,1))==1
assert reserva(12,entrada(0x225000,0x1000,1))==0
assert reserva(12,entrada(0x225000,0x2000,1)+entrada(0x226000,0x1000,2))==0
print("OK reserva RAM rede supervisor: duas páginas completas sem sobreposição")

assert reserva(13,entrada(0x227000,0xd000,1))==1
assert reserva(13,entrada(0x227000,0xc000,1))==0
assert reserva(13,entrada(0x227000,0xd000,1)+entrada(0x233000,0x1000,2))==0
print("OK reserva VFS PIE mmap treze páginas supervisor")

assert reserva(14,entrada(0x234000,0x8000,1))==1
assert reserva(14,entrada(0x234000,0x7000,1))==0
assert reserva(14,entrada(0x234000,0x8000,1)+entrada(0x23b000,0x1000,2))==0
print("OK reserva trace ampliado: oito páginas supervisor sem sobreposição")

assert reserva(15,entrada(0x23c000,0x4000,1))==1
assert reserva(15,entrada(0x23c000,0x3000,1))==0
assert reserva(15,entrada(0x23c000,0x4000,1)+entrada(0x23f000,0x1000,2))==0
print("OK reserva scratch PIE ampliado: quatro páginas supervisor sem sobreposição")

assert reserva(16,entrada(0x240000,0x3000,1))==1
assert reserva(16,entrada(0x240000,0x2000,1))==0
assert reserva(16,entrada(0x240000,0x3000,1)+entrada(0x242000,0x1000,2))==0
assert reserva(16,valido)==1
print("OK reserva planos ELF/PE e BRFS: três páginas supervisor")
