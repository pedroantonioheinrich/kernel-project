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
