#!/usr/bin/env python3
"""Catálogo real do BRSH em QEMU: cobertura, categorias, alias e largura."""
import os,pathlib,re,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent
fonte=(root/"nucleo/brsh_ajuda.inc").read_text()
categorias=re.findall(r'\[AJ_([A-Z]+)\]=\{"([^"]+)","([^"]+)"\}',fonte)
linhas=re.findall(r'\{"([^"]+)","([^"]+)","([^"]+)",AJ_([A-Z]+),(true|false)\}',fonte)
assert len(linhas)==125 and len(categorias)==12
assert [n for n,*_ in linhas]==sorted({n for n,*_ in linhas})
assert sum(eligible=="true" for *_,eligible in linhas)==63
assert all(len(n)<=22 and len(d)<=25 for n,d,*_ in linhas)
esperado={}
for cat,chave,titulo in categorias:
    esperado[chave]=[(n,d) for n,d,uso,c,eligible in linhas if c==cat]
assert sum(map(len,esperado.values()))==125
with tempfile.TemporaryDirectory(prefix="furya-ajuda-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg",
        "-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none",
        "-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def rodar(cmd,final):
            inicio=len(t.ler_serial());q.comando(cmd)
            t.aguardar(lambda:final in t.ler_serial()[inicio:],20)
            return t.ler_serial()[inicio:]
        def rows(bloco):
            return [(m.group(1),m.group(2)) for m in re.finditer(r"^([A-Z0-9-]+) +\| (.+)$",bloco,re.M) if m.group(1)!="COMANDO"]
        full=rodar("ajuda","AJUDA <comando>: detalhes e sintaxe.")
        assert "125 comandos internos" in full and "== GRAMÁTICA E ATALHOS ==" in full and "PATH: /apps" in full
        for chave,entradas in esperado.items():
            bloco=full.split(f"== {chave} | ",1)[1].split("\n== ",1)[0]
            assert rows(bloco)==entradas,(chave,rows(bloco),entradas)
            assert all(l.index("|")==23 and len(l)<=50 for l in bloco.splitlines()[1:] if " | " in l and not l.startswith("== "))
        print("OK AJUDA: 125 comandos, 12 categorias, ordem e colunas exatas")
        indice=rodar("ajuda --categorias","AJUDA <comando>: sintaxe e descrição.")
        assert [n for n,d in rows(indice)]==list(esperado)
        print("OK AJUDA: índice compacto")
        q.comando("limpar")
        pastas=rodar("ajuda --categoria pastas","AJUDA <comando>: detalhes e sintaxe.")
        assert rows(pastas)==esperado["PASTAS"] and "== REDE |" not in pastas
        q.imagem("ajuda-pastas")
        print("OK AJUDA: filtro de categoria, tela real")
        assert "DATA - relógio RTC" in rodar("ajuda data","Descrição: Relógio RTC")
        assert "LISTAR [-A|--TODOS]" in rodar("ajuda listar","Descrição: Lista entradas")
        assert "IR-PARA [pasta|-]" in rodar("ajuda ir-para","Descrição: Muda de pasta")
        assert "DHCP [RENOVAR]" in rodar("ajuda dhcp","Descrição: Solicita ou renova IPv4")
        assert "COMPILAR-P arquivo.lp nome" in rodar("ajuda compilar-p","Descrição: Compila P nativo")
        detalhe=rodar("ajuda navegador","Descrição: Abre Furya Web")
        assert "--DIRETO" in detalhe
        assert all(len(l)<=48 for l in detalhe.splitlines()[1:] if l.strip()),detalhe
        print("OK AJUDA: sintaxe antiga/nova, quebra legível")
        assert "Apelido: filtrar -> BUSCAR" in rodar("ajuda filtrar","Descrição: Filtra linhas")
        rodar("apelido diga imprimir","Apelido definido: diga -> IMPRIMIR")
        assert "Apelido: diga -> IMPRIMIR" in rodar("ajuda diga","Descrição: Escreve texto")
        rodar("apelido indevido ajuda","Escolha comando PT-BR do catálogo")
        rodar("ajuda --categoria inexistente","Categoria desconhecida.")
        rodar("ajuda modificar-permissoes","Descrição: Sem suporte no BRFS")
        print("OK AJUDA: apelidos, whitelist preservada e limites explícitos")
        if "VÍDEO: 800x600" in t.ler_serial():
            # Terminal mínimo (420px = 50 colunas); a tabela continua íntegra.
            q.mover(377,237);q.botao(True);q.mover(-344,0);q.botao(False)
            t.exigir("JANELA: redimensionada Terminal 420x481")
            q.comando("limpar");rodar("ajuda --categoria pastas","AJUDA <comando>: detalhes e sintaxe.")
            q.imagem("ajuda-pastas-estreita")
            print("OK AJUDA: janela mínima de 420 px")
        assert q.enviar("query-status")["running"]
    except Exception:
        print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
