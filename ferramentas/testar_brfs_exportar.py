#!/usr/bin/env python3
"""Bancos BRFS1/2/3 sintéticos, recuperação, traversal e exportação sem escrita."""
import hashlib
from pathlib import Path
import struct
import tempfile
import brfs_exportar as b

def criar(tam):
    imagem = bytearray(tam)
    imagem[:6] = b"BRFS1\0"
    return imagem

def compacto(imagem, versao, banco, geracao, itens):
    marca, offsets, _, _ = b.FORMATOS[versao]
    inicio = offsets[banco] * b.SETOR
    bloco = b"".join(struct.pack("<II64s", tipo, len(dados), nome.encode()) + dados for tipo, nome, dados in itens)
    struct.pack_into("<IIIII", imagem, inicio, marca, geracao, b.fnv1a(bloco), len(bloco), len(itens))
    imagem[inicio+b.SETOR:inicio+b.SETOR+len(bloco)] = bloco

with tempfile.TemporaryDirectory(prefix="brfs-exportar-") as d:
    raiz = Path(d)
    img = raiz / "brfs.img"
    velho = [(2, "/projeto", b""), (1, "/projeto/arquivo.lp", b"antigo")]
    novo = [(2, "/projeto", b""), (2, "/projeto/sub", b""), (1, "/projeto/sub/arquivo.lp", b"novo\0binario")]
    dados = criar(1048576)
    compacto(dados, 2, 0, 10, velho)
    compacto(dados, 2, 1, 11, novo)
    img.write_bytes(dados)
    hash_antes = hashlib.sha256(img.read_bytes()).hexdigest()
    v, g, entradas = b.ler_imagem(img)
    assert (v, g) == (2, 11)
    assert b.extrair(entradas, "/projeto", raiz/"copia") == 1
    assert (raiz/"copia/sub/arquivo.lp").read_bytes() == b"novo\0binario"
    assert hashlib.sha256(img.read_bytes()).hexdigest() == hash_antes
    try:
        b.extrair(entradas, "/projeto", raiz/"copia")
        assert False, "sobrescrita não bloqueada"
    except FileExistsError:
        pass
    # Banco novo corrompido: recupera o íntegro.
    dados[b.FORMATOS[2][1][1]*512 + 512 + 70] ^= 1
    assert b.selecionar(dados)[:2] == (2, 10)
    mal = criar(1048576)
    compacto(mal, 2, 0, 1, [(1, "/../escape", b"nao")])
    try:
        b.selecionar(mal)
        assert False, "caminho malicioso aceito"
    except ValueError:
        pass
    assert not (raiz/"escape").exists()
    v1 = criar(1048576)
    rec = struct.Struct("<II64s2048s")
    bloco = bytearray(((rec.size*24+511)//512)*512)
    rec.pack_into(bloco, 0, 1, 3, b"/a.txt", b"abc")
    inicio = 512
    struct.pack_into("<III", v1, inicio, b.FORMATOS[1][0], 4, b.fnv1a(bloco))
    v1[inicio+512:inicio+512+len(bloco)] = bloco
    assert b.selecionar(v1)[:2] == (1,4)
    v3 = criar(16777216)
    compacto(v3, 2, 0, 100, velho)
    compacto(v3, 3, 0, 1, [(1, "/grande.txt", b"x"*25000)])
    v, g, entradas = b.selecionar(v3)
    assert (v,g) == (3,1) and len(entradas["/grande.txt"][1]) == 25000
    assert b.extrair(entradas, "/grande.txt", raiz/"grande") == 1
    assert (raiz/"grande/grande.txt").stat().st_size == 25000
    print("OK exportador BRFS: versões 1/2/3, geração, corrupção, traversal, arquivo binário, destino novo e imagem intacta.")
