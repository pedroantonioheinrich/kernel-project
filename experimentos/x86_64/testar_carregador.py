#!/usr/bin/env python3
"""Testa o mesmo carregador C usado pelo boot, no host, com ELF real e entradas inválidas."""
import ctypes as ct
import pathlib
import random
import struct
import sys

lib = ct.CDLL(str(pathlib.Path(sys.argv[1]).resolve()))
carregar = lib.carregar_elf64
carregar.argtypes = [ct.c_void_p, ct.c_uint64, ct.c_void_p, ct.c_void_p, ct.POINTER(ct.c_uint64)]
carregar.restype = ct.c_int
original = pathlib.Path(sys.argv[2]).read_bytes()
pagina = 4096
sentinela = b"\xa5" * pagina

def teste(arquivo, n=None):
    origem = ct.create_string_buffer(bytes(arquivo))
    codigo = ct.create_string_buffer(sentinela, pagina)
    dados = ct.create_string_buffer(sentinela, pagina)
    entrada = ct.c_uint64(0xabaddeed)
    resultado = carregar(origem, len(arquivo) if n is None else n, codigo, dados, ct.byref(entrada))
    if resultado:
        assert codigo.raw == sentinela and dados.raw == sentinela and entrada.value == 0xabaddeed
    else:
        assert entrada.value >= 0x400000 and entrada.value < 0x401000
    return resultado, codigo.raw, dados.raw, entrada.value

def alterar(pos, fmt, valor):
    a = bytearray(original)
    struct.pack_into("<"+fmt, a, pos, valor)
    return a

r, c, d, e = teste(original)
assert r == 0 and e == 0x400000 and int.from_bytes(d[:8],"little") == 0x1234
assert d[8:] == bytes(pagina-8)
assert c[:16] == original[0x1000:0x1010]
print("OK ELF64 real: copia, entrada e BSS zerada")

casos = [
    ("assinatura incorreta", alterar(0,"I",0)),
    ("ELF32", alterar(4,"B",1)),
    ("big-endian", alterar(5,"B",2)),
    ("ET_DYN", alterar(16,"H",3)),
    ("arquitetura incorreta", alterar(18,"H",3)),
    ("tabela truncada", alterar(32,"Q",len(original)-1)),
    ("offset enorme", alterar(32,"Q",2**64-1)),
    ("phnum exagerado", alterar(56,"H",0xffff)),
    ("PT_INTERP", alterar(64,"I",3)),
    ("PT_DYNAMIC", alterar(64,"I",2)),
    ("codigo W+X", alterar(68,"I",7)),
    ("segmento fora do usuario", alterar(80,"Q",0x100000)),
    ("segmento maior que pagina", alterar(104,"Q",4097)),
    ("arquivo maior que memoria", alterar(96,"Q",4097)),
    ("offset segmento fora do arquivo", alterar(72,"Q",2**64-1)),
    ("alinhamento invalido", alterar(112,"Q",3)),
    ("offset sem congruencia", alterar(72,"Q",0x1001)),
    ("entrada na pilha", alterar(24,"Q",0x401000)),
    ("entrada fora do codigo carregado", alterar(24,"Q",0x400fff)),
    ("segmento duplicado", bytearray(original[:120]+original[64:120]+original[176:])),
    ("dados executaveis", alterar(124,"I",7)),
]
for nome, arquivo in casos:
    assert teste(arquivo)[0] != 0, nome
    print("OK rejeita", nome)
for tamanho in (0,1,16,63,64,119,175,4095,8192,8199):
    assert teste(original, tamanho)[0] != 0, tamanho
print("OK 10 truncamentos sem modificar destino")
rng = random.Random(64)
for _ in range(1000):
    arquivo = bytearray(original)
    for _ in range(1+rng.randrange(5)):
        pos = rng.randrange(176)
        arquivo[pos] ^= 1 << rng.randrange(8)
    teste(arquivo)
print("OK 1000 mutacoes deterministicas; rejeicoes transacionais")
