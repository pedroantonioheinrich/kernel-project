#!/usr/bin/env python3
"""Converte o Markdown canônico em tabelas C somente de leitura."""
import json
import pathlib
import re
import sys
import textwrap

origem, destino = map(pathlib.Path, sys.argv[1:3])
capitulos = []
atual = None
codigo = False
for linha in origem.read_text(encoding="utf-8").splitlines():
    if linha.startswith("## ") and not codigo:
        if atual:
            capitulos.append(atual)
        atual = (linha[3:].strip(), [])
        continue
    if atual is None:
        continue
    if linha.startswith("~~~"):
        codigo = not codigo
        continue
    tipo = 2 if codigo else 1 if linha.startswith("### ") else 0
    if tipo == 1:
        linha = linha[4:]
    if codigo:
        # Código é preservado por linha, com quebra visual de linhas longas.
        partes = [linha[i:i+54] for i in range(0, len(linha), 54)] or [""]
    else:
        partes = textwrap.wrap(linha, width=54, break_long_words=True, break_on_hyphens=False) or [""]
    atual[1].extend((tipo, p) for p in partes)
if atual:
    capitulos.append(atual)
assert capitulos and not codigo
def literal(s):
    return json.dumps(s, ensure_ascii=False)
saida = ["/* Gerado de docs/MANUAL.md; não edite manualmente. */"]
for i, (titulo, linhas) in enumerate(capitulos):
    saida.append(f"static const linha_manual cap_{i}[] = {{")
    saida.extend(f"    {{{t}, {literal(s)}}}," for t, s in linhas)
    saida.append("};")
saida.append("static const capitulo_manual capitulos[] = {")
for i, (titulo, linhas) in enumerate(capitulos):
    saida.append(f"    {{{literal(titulo)}, cap_{i}, {len(linhas)}}},")
saida.append("};")
destino.write_text("\n".join(saida)+"\n", encoding="utf-8")
print(f"Manual integrado: {len(capitulos)} capítulos, {sum(len(l) for _, l in capitulos)} linhas.")
