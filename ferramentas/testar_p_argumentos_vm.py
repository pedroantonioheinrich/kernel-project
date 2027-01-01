#!/usr/bin/env python3
"""Argumentos de linha de comando da VM P."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-argumentos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo argumentos");t.exigir("Exemplo criado: /exemplo-argumentos.lp")
        q.tecla("f7");t.exigir("Programa: /exemplo-argumentos.lp");t.exigir("Argumentos: 0");t.exigir("[P 1] Retorno: 0")
        q.comando('executar /exemplo-argumentos.lp "texto com espacos" "" terceiro');t.exigir("Argumentos: 3\n> texto com espacos\n> \n> terceiro");t.exigir("[P 2] Retorno: 0")
        q.comando("variaveis nome=pedro")
        q.digitar('executar-app /exemplo-argumentos.lp "');q.tecla("shift+4");q.digitar('nome heinrich" vazio');q.tecla("ret")
        t.exigir("Argumentos: 2\n> pedro heinrich\n> vazio");t.exigir("[P 3] Retorno: 0")
        q.imagem("149-p-argumentos")
        q.comando("executar /exemplo-argumentos.lp 1 2 3 4 5 6 7 8 9 10");t.exigir("P: limite de 9 argumentos")
        q.comando("editor /argbad.lp");q.digitar('inicio(){exibir(argumento(1));retorne 0;}');q.tecla("f7");t.exigir("Falha: Índice de argumento inválido")
        q.comando("imprimir terminal ativo");t.exigir("\nterminal ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P VM argumentos: modo literal/expandido, espaços e vazio, caminho, limites.")
