#!/usr/bin/env python3
"""Extrai uma árvore BRFS1/2/3 de uma imagem virtual, nunca grava na imagem."""
import argparse
import os
from pathlib import Path, PurePosixPath
import stat
import struct

SETOR = 512
MAX_ENTRADAS = 64
FORMATOS = {1: (0x31465342, (1, 129), 128, 2048),
            2: (0x32465342, (257, 1152), 895, 6144),
            3: (0x33465342, (2048, 10368), 8320, 65536)}

def fnv1a(dados):
    h = 2166136261
    for b in dados:
        h = ((h ^ b) * 16777619) & 0xffffffff
    return h

def caminho(raw):
    if isinstance(raw, bytes):
        if not raw or raw[-1] != 0 or b"\0" not in raw:
            raise ValueError("caminho BRFS sem terminador")
        raw = raw.split(b"\0", 1)[0].decode("utf-8", "strict")
    if raw == "/":
        return raw
    if not raw.startswith("/") or len(raw.encode("utf-8")) >= 64:
        raise ValueError("caminho BRFS inválido")
    componentes = raw[1:].split("/")
    if any(not c or c in (".", "..") or any(ord(x) < 33 or x in "\\:" for x in c) for c in componentes):
        raise ValueError("caminho BRFS não canônico")
    return raw

def inserir(entradas, tipo, tamanho, nome, dados, limite):
    if tipo not in (1, 2) or tamanho >= limite or len(dados) != tamanho or (tipo == 2 and tamanho):
        raise ValueError("registro BRFS inválido")
    nome = caminho(nome)
    if nome == "/" or nome in entradas:
        raise ValueError("registro BRFS duplicado")
    entradas[nome] = (tipo, dados)

def validar_arvore(entradas):
    for nome in entradas:
        pai = str(PurePosixPath(nome).parent)
        if pai != "/" and (pai not in entradas or entradas[pai][0] != 2):
            raise ValueError("diretório pai inválido")

def banco(imagem, versao, setor):
    marca, _, setores, limite = FORMATOS[versao]
    inicio = setor * SETOR
    if inicio + setores * SETOR > len(imagem):
        return None
    cab = imagem[inicio:inicio+SETOR]
    try:
        m, g, h = struct.unpack_from("<III", cab)
        if m != marca or not g:
            return None
        entradas = {}
        inicio += SETOR
        if versao == 1:
            registro = struct.Struct("<II64s2048s")
            total = ((24 * registro.size + 511) // 512) * 512
            bloco = imagem[inicio:inicio+total]
            if fnv1a(bloco) != h:
                return None
            for i in range(24):
                tipo, tam, nome, dados = registro.unpack_from(bloco, i * registro.size)
                if not tipo:
                    continue
                if tam >= limite or dados[tam] != 0:
                    return None
                inserir(entradas, tipo, tam, nome, dados[:tam], limite)
        else:
            tam, qtd = struct.unpack_from("<II", cab, 12)
            if tam > (setores - 1) * SETOR or qtd > MAX_ENTRADAS:
                return None
            bloco = imagem[inicio:inicio+tam]
            if fnv1a(bloco) != h:
                return None
            pos = 0
            for _ in range(qtd):
                if tam - pos < 72:
                    return None
                tipo, n, nome = struct.unpack_from("<II64s", bloco, pos)
                pos += 72
                if n > tam - pos:
                    return None
                inserir(entradas, tipo, n, nome, bloco[pos:pos+n], limite)
                pos += n
            if pos != tam:
                return None
        validar_arvore(entradas)
        return g, entradas
    except (ValueError, UnicodeError, struct.error, IndexError):
        return None

def selecionar(imagem):
    if len(imagem) not in (1048576, 16777216) or imagem[:6] != b"BRFS1\0":
        raise ValueError("não é uma imagem de dados virtual Furya reconhecida")
    for versao in (3, 2, 1):
        if versao == 3 and len(imagem) != 16777216:
            continue
        candidatos = [(g, e) for offset in FORMATOS[versao][1]
                      if (r := banco(imagem, versao, offset)) is not None for g, e in (r,)]
        if candidatos:
            escolhido = candidatos[0]
            for outro in candidatos[1:]:
                delta = (outro[0] - escolhido[0]) & 0xffffffff
                if 0 < delta < 0x80000000:
                    escolhido = outro
            return versao, escolhido[0], escolhido[1]
    if len(imagem) >= 6 and all(not x for x in imagem[6:]):
        return 2, 0, {}
    raise ValueError("nenhum banco BRFS íntegro; imagem preservada")

def ler_imagem(nome):
    fd = os.open(nome, os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0))
    with os.fdopen(fd, "rb") as f:
        antes = os.fstat(f.fileno())
        if not stat.S_ISREG(antes.st_mode) or antes.st_size not in (1048576, 16777216):
            raise ValueError("use somente arquivo regular de imagem BRFS de 1 ou 16 MiB")
        dados = f.read(antes.st_size + 1)
        depois = os.fstat(f.fileno())
        if (antes.st_size, antes.st_mtime_ns) != (depois.st_size, depois.st_mtime_ns) or len(dados) != antes.st_size:
            raise ValueError("imagem mudou durante a leitura; feche o QEMU e tente novamente")
        return selecionar(dados)

def extrair(entradas, origem, destino):
    origem = caminho(origem)
    if origem != "/" and origem not in entradas:
        raise ValueError("origem BRFS não encontrada")
    raiz = PurePosixPath(origem)
    arquivo = origem != "/" and entradas[origem][0] == 1
    itens = []
    for nome, (tipo, dados) in entradas.items():
        p = PurePosixPath(nome)
        if arquivo:
            if nome == origem:
                itens.append((Path(p.name), tipo, dados))
        elif p != raiz and raiz in p.parents:
            itens.append((Path(*p.relative_to(raiz).parts), tipo, dados))
    destino = Path(destino)
    # A pasta indicada deve ser nova, sem seguir links existentes.
    if destino.exists() or destino.is_symlink():
        raise FileExistsError("destino já existe; nenhum arquivo será sobrescrito")
    if not destino.parent.is_dir() or any(p.is_symlink() for p in [destino.parent, *destino.parent.parents]):
        raise ValueError("pasta pai ausente ou caminho contém link simbólico")
    destino.mkdir(mode=0o700)
    # Diretórios primeiro; não copiamos permissões/links/executabilidade do guest.
    for rel, tipo, dados in sorted(itens, key=lambda r: (len(r[0].parts), str(r[0]))):
        alvo = destino / rel
        if tipo == 2:
            alvo.mkdir(mode=0o700)
        else:
            with alvo.open("xb") as f:
                f.write(dados)
            os.chmod(alvo, 0o600)
    return sum(tipo == 1 for _, tipo, _ in itens)

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--imagem", required=True, help="imagem de dados virtual (QEMU desligado)")
    ap.add_argument("--origem", required=True, help="arquivo ou diretório absoluto BRFS")
    ap.add_argument("--destino", required=True, help="pasta nova de destino no host")
    a = ap.parse_args()
    try:
        v, geracao, entradas = ler_imagem(a.imagem)
        n = extrair(entradas, a.origem, a.destino)
        print(f"BRFS{v} geração {geracao}: {n} arquivo(s) exportado(s), imagem intacta.")
    except (OSError, ValueError, UnicodeError) as e:
        ap.exit(1, f"Exportação recusada: {e}\n")
if __name__ == "__main__":
    main()
