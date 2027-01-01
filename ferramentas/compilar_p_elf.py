#!/usr/bin/env python3
"""LinguagemP original -> C -> ELF32 Furya. O código gerado nunca roda no host."""
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import os

raiz = pathlib.Path(__file__).resolve().parent.parent
if len(sys.argv) != 3:
    raise SystemExit("Uso: compilar_p_elf.py FONTE.lp NOME")
fonte = pathlib.Path(sys.argv[1]).resolve()
nome = sys.argv[2]
if not fonte.is_relative_to(raiz) or fonte.suffix.lower() != ".lp" or not fonte.is_file():
    raise SystemExit("Escolha um arquivo .lp regular dentro do projeto Furya OS.")
if not re.fullmatch(r"[a-zA-Z0-9_-]{1,20}", nome):
    raise SystemExit("NOME deve ter 1 a 20 letras, números, _ ou -.")
host = raiz / "build/linguagem-p/hosted/lp"
if not host.is_file():
    raise SystemExit("Compile primeiro o frontend: make p-host")
saida = raiz / "build/linguagem-p"
runtime = raiz / "linguagem-p/runtime"
original = raiz / "linguagem-p/original"
abi = raiz / "programas/nativos"
include_gcc = subprocess.check_output(["gcc", "-print-file-name=include"], text=True).strip()
cflags = ["-m32", "-std=c11", "-O0", "-g0", "-ffreestanding", "-fno-builtin", "-fno-pie", "-fno-pic",
          "-fno-stack-protector", "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
          "-mno-sse", "-mno-mmx", "-mpreferred-stack-boundary=2", "-mincoming-stack-boundary=2",
          "-fno-omit-frame-pointer", "-Wall", "-Wextra", "-nostdinc", "-isystem", include_gcc,
          "-I", str(runtime/"include"), "-I", str(original/"include"), "-I", str(abi), "-I", str(raiz/"nucleo"), "-DFURYA_P_ELF"]
# Isolar a tradução: somente arquivos .lp regulares da pasta do fonte, sem links,
# sem leitura de pastas irmãs ou cookies/dados do host. O resolvedor da cópia
# do frontend também verifica o caminho canônico dos módulos.
with tempfile.TemporaryDirectory(prefix="traducao-", dir=saida) as tmp:
    trabalho=pathlib.Path(tmp)
    contador=0;total=0
    for base,dirs,files in os.walk(fonte.parent,followlinks=False):
        dirs[:]=[d for d in dirs if not d.startswith(".") and d not in ("build","node_modules") and not (pathlib.Path(base)/d).is_symlink()]
        for arq in files:
            p=pathlib.Path(base)/arq
            if p.suffix.lower()!=".lp" or p.is_symlink() or not p.is_file():continue
            tamanho=p.stat().st_size;contador+=1;total+=tamanho
            if tamanho>131072 or contador>100 or total>1048576:
                raise SystemExit("Área de fontes excede 100 arquivos/1 MiB; escolha uma pasta menor.")
            dest=trabalho/p.relative_to(fonte.parent);dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(p,dest)
    subprocess.run([str(host),"-c",fonte.name],cwd=trabalho,check=True)
    c=trabalho/"codigo_gerado.c"
    if not c.is_file():raise SystemExit("O frontend não produziu C.")
    objetos=[]
    for i,src in enumerate([c,*sorted(runtime.glob("*.c")),raiz/"nucleo/p_json.c"]):
        obj=trabalho/f"{i}.o"
        subprocess.run(["gcc",*cflags,"-c",str(src),"-o",str(obj)],cwd=trabalho,check=True)
        objetos.append(str(obj))
    elf=trabalho/(nome+".elf")
    subprocess.run(["ld","-m","elf_i386","-n","-s","-T",str(runtime/"p_elf.ld"),"-o",str(elf),*objetos],check=True)
    if elf.stat().st_size>65535:raise SystemExit("ELF excede 65535 bytes do BRFS3.")
    # Somente artefatos validados do build, substituição atômica dos resultados.
    os.replace(c,saida/(nome+".c"))
    os.replace(elf,saida/(nome+".elf"))
print(f"ELF32 Furya: {saida/nome}.elf (nenhuma execução do programa no host)")
