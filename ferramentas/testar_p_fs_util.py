#!/usr/bin/env python3
"""Operações reais de dados privados P, anexar/renomear/listar/remover."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-fs-util-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo arquivos-util");t.exigir("Exemplo criado: /exemplo-arquivos-util.lp")
        q.tecla("f7");t.exigir("P FS LISTA: b.txt");t.exigir("P FS UTIL: um dois");t.exigir("[P 1] Retorno: 0")
        q.imagem("209-p-arquivos-util")
        q.comando("ler-arquivo /dados-p/exemplo-arquivos-util.lp/b.txt");t.exigir("um dois")
        q.comando("editor /fs-isolado.lp")
        fonte='blood test negado{afirmar(listar_arquivos()=="");afirmar(remover_arquivo("x")==-13);}inicio(){se(arquivo_existe("b.txt")||listar_arquivos()!=""){retorne 1;}se(remover_arquivo("b.txt")!=-2||remover_arquivo("../b.txt")!=-22){retorne 2;}exibir("P FS isolado");retorne 0;}'
        for c in fonte:
            if c==",":q.tecla("comma")
            elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
            else:q.digitar(c)
        q.tecla("f7");t.exigir("Blood tests: 1 passaram, 0 falharam.");t.exigir("P FS isolado");t.exigir("[P 2] Retorno: 0")
        q.comando("ler-arquivo /dados-p/exemplo-arquivos-util.lp/b.txt");t.exigir("um dois")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P FS util: lista, append, rename, conflito, remoção própria, isolamento e blood test.")
