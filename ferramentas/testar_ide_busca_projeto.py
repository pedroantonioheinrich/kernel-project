#!/usr/bin/env python3
"""Busca de projeto literal, subpastas e buffer não salvo."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-busca-projeto-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def abrir(nome):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("editor /"+nome)
            t.aguardar(lambda:"JANELA: Editor" in t.ler_serial()[antes:])
        def ver(nome,esperado):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("ver /"+nome)
            t.aguardar(lambda:"\n"+esperado+"\n" in t.ler_serial()[antes:]);print("OK texto",nome,repr(esperado))
        def atalho(tecla,espera):
            antes=len(t.ler_serial());q.tecla(tecla);t.aguardar(lambda:espera in t.ler_serial()[antes:])
        q.comando("pasta /proj");t.exigir("Pasta criada.")
        q.comando("pasta /proj/sub")
        abrir("proj/a.lp");q.digitar("inicio(){retorne 0;}");q.tecla("f5")
        abrir("proj/sub/b.lp");q.digitar('inicio(){\nexibir("alvointerno");retorne 0;}')
        abrir("fora.lp");q.digitar('inicio(){exibir("foraunico");retorne 0;}');q.tecla("f5")
        abrir("proj/a.lp");atalho("ctrl+shift+f","EDITOR: busca no projeto");q.digitar("alvointerno")
        q.imagem("235-ide-busca-projeto");atalho("ret","EDITOR: resultado do projeto /proj/sub/b.lp linha 2")
        q.imagem("236-ide-busca-resultado");q.tecla("ctrl+s");q.tecla("f7");t.exigir("alvointerno");t.exigir("[P 1] Retorno: 0")
        abrir("proj/a.lp");atalho("ctrl+shift+f","EDITOR: busca no projeto");q.digitar("foraunico")
        antes=len(t.ler_serial());q.tecla("ret");q.imagem("237-ide-busca-escopo");assert "EDITOR: resultado do projeto" not in t.ler_serial()[antes:]
        q.tecla("esc");q.tecla("ctrl+s")
        ver("proj/a.lp","inicio(){retorne 0;}")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code busca de projeto: fonte não salvo, subpasta, seleção, execução e escopo virtual.")
