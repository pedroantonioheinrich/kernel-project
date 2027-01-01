#!/usr/bin/env python3
"""Gera uma mídia virtual separada; não abre nem modifica dados/disco.img."""
import os,pathlib,re,struct,sys,tempfile
from empacotar_brx import validar
origem,destino=map(pathlib.Path,sys.argv[1:3])
tipos={".brx":0,".elf":1,".exe":2}
if origem.suffix not in tipos or not re.fullmatch(r"[a-z0-9_-]{1,24}",origem.stem):
    raise SystemExit("Nome de aplicativo inválido.")
if destino.resolve()==origem.resolve() or destino.is_symlink() or (destino.exists() and not destino.is_file()):
    raise SystemExit("Destino inválido para a mídia.")
pacote=origem.read_bytes();tipo=tipos[origem.suffix]
if tipo==0:validar(pacote)
elif not 24<=len(pacote)<=65535:raise SystemExit("Executável fora do limite BRFS3.")
# O destino é sempre um arquivo de build indicado pelo Makefile, nunca BRFS.
if destino.exists():
    with destino.open("rb") as f:
        if f.read(6)!=b"BRIM1\0":
            raise SystemExit("Recusado sobrescrever arquivo que não seja mídia BRIM.")
cabecalho=bytearray(512)
cabecalho[:8]=b"BRIM1\0\0\0"
cabecalho[6]=tipo
struct.pack_into("<I",cabecalho,8,len(pacote))
nome=origem.stem.encode("ascii");cabecalho[12:12+len(nome)]=nome
destino.parent.mkdir(parents=True,exist_ok=True)
with tempfile.NamedTemporaryFile(dir=destino.parent,delete=False) as f:
    tmp=f.name
    f.write(cabecalho);f.write(pacote);f.truncate(1048576)
os.replace(tmp,destino)
print("Mídia de importação:",destino)
