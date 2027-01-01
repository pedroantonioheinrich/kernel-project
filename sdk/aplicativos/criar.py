#!/usr/bin/env python3
import pathlib,re,sys
if len(sys.argv)!=3 or not re.fullmatch(r"[a-z][a-z0-9_]{0,22}",sys.argv[1]) or sys.argv[2] not in ("elf","exe"):
    sys.exit("Uso: make novo-app NOME=nome FORMATO=elf|exe")
p=pathlib.Path(__file__).resolve().parent
template=p/("elf_ola.c" if sys.argv[2]=="elf" else "win_janela.c")
dest=p/(sys.argv[1]+".c")
try:
    with dest.open("x",encoding="utf-8") as f:f.write(template.read_text(encoding="utf-8"))
except FileExistsError:sys.exit("Aplicativo já existe. Nenhum arquivo sobrescrito.")
print("Aplicativo criado:",dest)
