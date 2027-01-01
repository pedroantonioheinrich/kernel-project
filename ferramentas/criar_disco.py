#!/usr/bin/env python3
"""Cria exclusivamente a imagem de dados do sistema, nunca sobrescreve."""
import pathlib
import sys
p = pathlib.Path(sys.argv[1])
p.parent.mkdir(parents=True, exist_ok=True)
if p.is_symlink():
    raise SystemExit("Imagem não pode ser um link simbólico.")
if p.exists():
    if not p.is_file():
        raise SystemExit("A imagem precisa ser um arquivo regular.")
    with p.open("rb") as f:
        if f.read(6) != b"BRFS1\0" or p.stat().st_size not in (1048576,16777216):
            raise SystemExit("Imagem inválida: não será alterada.")
else:
    with p.open("xb") as f:
        f.write(b"BRFS1\0")
        f.truncate(1048576)
    print("Disco virtual criado:", p)
