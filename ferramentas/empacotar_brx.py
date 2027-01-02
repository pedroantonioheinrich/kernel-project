#!/usr/bin/env python3
"""Empacota um binário x86 plano, não um executável ELF ou arquivo do host."""
import pathlib, struct, sys

MAGIC = 0x31585242
def fnv(dados):
    h=2166136261
    for b in dados:
        h=((h^b)*16777619)&0xffffffff
    return h

def validar(pacote):
    if not 24 < len(pacote) <= 24+32768:
        raise ValueError("Pacote fora dos limites BRFS")
    marca, versao, abi, tamanho, entrada, checksum=struct.unpack("<6I", pacote[:24])
    codigo=pacote[24:]
    if marca!=MAGIC or versao not in (1,2) or abi!=1 or tamanho>(4096 if versao==1 else 32768) or tamanho!=len(codigo) or entrada>=tamanho or checksum!=fnv(codigo):
        raise ValueError("Cabeçalho BRX, ABI ou checksum inválido")
    return codigo

def empacotar(codigo,versao=1):
    if versao not in (1,2) or not 0<len(codigo)<=(4096 if versao==1 else 32768) or codigo.startswith(b"\x7fELF"):
        raise ValueError("Use binário x86 plano no limite da versão BRX")
    return struct.pack("<6I",MAGIC,versao,1,len(codigo),0,fnv(codigo))+codigo

if __name__=="__main__":
    origem,destino=map(pathlib.Path,sys.argv[1:3])
    pacote=empacotar(origem.read_bytes())
    validar(pacote)
    destino.parent.mkdir(parents=True,exist_ok=True)
    destino.write_bytes(pacote)
    print("Pacote BRX:",destino)
