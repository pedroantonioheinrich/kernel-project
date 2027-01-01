#!/usr/bin/env python3
"""Cria uma imagem FAT16/FAT32 de demonstração; nunca formata um arquivo existente."""
import os
import pathlib
import struct
import shutil
import subprocess
import sys
import tempfile

destino = pathlib.Path(sys.argv[1]).resolve()
sdk = pathlib.Path(sys.argv[2]).resolve()
tipo = sys.argv[3] if len(sys.argv)>3 else "16"
mbr = len(sys.argv)>4 and sys.argv[4]=="mbr"
if tipo not in ("16","32"): raise SystemExit("Use FAT 16 ou 32.")
if destino.exists():
    if not destino.is_file():
        raise SystemExit("Destino não é um arquivo normal.")
    print(f"Imagem já existe; preservada: {destino}")
    raise SystemExit(0)
destino.parent.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix="fat-exemplo-", dir=destino.parent) as tmp:
    pasta = pathlib.Path(tmp)
    img = pasta / "midia.img"
    subprocess.run(["mkfs.fat", "-C", "-F", tipo, "-s", "4" if tipo=="16" else "1", "-n", "FURYA", str(img), "32768" if tipo=="16" else "65536"], check=True)
    (pasta / "ola.txt").write_text(f"Ola do FAT{tipo}! Arquivo externo lido pelo Furya OS.\n", encoding="ascii")
    (pasta / "notas.txt").write_text("Pasta externa do Furya OS.\n", encoding="ascii")
    (pasta / "cadeia.txt").write_bytes(b"INICIO DA CADEIA\n" + b"0123456789\n"*350 + b"FIM DA CADEIA\n")
    (pasta / "vazio.txt").touch()
    (pasta / "ruim.exe").write_bytes(b"nao e um executavel")
    def copiar(origem, alvo):
        subprocess.run(["mcopy", "-i", str(img), str(origem), "::/"+alvo], check=True)
    subprocess.run(["mmd", "-i", str(img), "::/DOCS"], check=True)
    copiar(pasta/"ola.txt", "OLA.TXT")
    copiar(pasta/"notas.txt", "DOCS/NOTAS.TXT")
    copiar(pasta/"cadeia.txt", "CADEIA.TXT")
    copiar(pasta/"vazio.txt", "VAZIO.TXT")
    copiar(pasta/"ruim.exe", "RUIM.EXE")
    copiar(sdk/"elf_ola.elf", "OLA.ELF")
    copiar(sdk/"win_ola.exe", "OLA.EXE")
    if mbr:
        tamanho=img.stat().st_size//512
        inicio=2048
        # BPB primário e backup FAT32 indicam o início real da partição.
        with img.open("r+b") as f:
            boot=f.read(512);f.seek(28);f.write(struct.pack("<I",inicio))
            if tipo=="32":
                backup=struct.unpack_from("<H",boot,50)[0]
                if backup and backup!=0xffff:
                    f.seek(backup*512+28);f.write(struct.pack("<I",inicio))
        disco=pasta/"disco.img"
        tabela=bytearray(512)
        tabela[446]=0x80
        tabela[450]=0x0c if tipo=="32" else 0x0e
        struct.pack_into("<II",tabela,454,inicio,tamanho)
        tabela[510:512]=b"\x55\xaa"
        with disco.open("xb") as f, img.open("rb") as origem:
            f.write(tabela);f.seek(inicio*512);shutil.copyfileobj(origem,f)
        img=disco
    # Criação exclusiva: um caminho existente nunca é truncado.
    os.link(img, destino)
print(f"Imagem FAT{tipo} criada: {destino}")
