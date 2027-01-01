#!/usr/bin/env python3
"""Incorpora binários x86 de modo usuário, compilados separadamente por NASM."""
import pathlib, sys
destino = pathlib.Path(sys.argv[1])
entradas = [pathlib.Path(p) for p in sys.argv[2:]]
out = ["/* Gerado a partir dos aplicativos de modo usuário. */",
       "typedef struct {const char *nome;const uint8_t *codigo;size_t tamanho;} binario_nativo;"]
for p in entradas:
    codigo=p.read_bytes()
    if not 0 < len(codigo) <= 4096: raise SystemExit(f"Binário fora do limite: {p}")
    out.append(f"static const uint8_t codigo_{p.stem}[] = {{"+",".join(f"0x{b:02x}" for b in codigo)+"};")
out.append("static const binario_nativo binarios[] = {")
for p in entradas:
    out.append(f'{{"{p.stem}",codigo_{p.stem},sizeof codigo_{p.stem}}},')
out.append("};")
destino.write_text("\n".join(out)+"\n")
