#!/usr/bin/env python3
"""Terminal BRSH integrado ao Furya Code."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-debug-integrado-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /depide.lp")
        q.digitar('inicio(){\ninteiro x=1;\nx=42;\nexibir(x);\nretorne 0;\n}')
        q.tecla("ctrl+shift+d");t.exigir("EDITOR: depuração integrada PID 1");t.exigir("[P 1] DEP: pausado")
        q.imagem("241-ide-depurador")
        q.mover(-122,76);q.botao(True);q.botao(False);t.exigir("EDITOR DEP: linha")
        q.botao(True);q.botao(False);t.aguardar(lambda:t.ler_serial().count("EDITOR DEP: linha")>=2)
        q.mover(164,0);q.botao(True);q.botao(False);t.exigir("EDITOR DEP: variáveis")
        q.imagem("242-ide-depurador-vars")
        q.mover(-82,0);q.botao(True);q.botao(False);t.exigir("EDITOR DEP: retomar");t.exigir("[P 1] Retorno: 0")
        q.tecla("f1");q.comando("editor /depide.lp");q.tecla("ctrl+shift+d");t.exigir("EDITOR: depuração integrada PID 2")
        q.mover(164,0);q.botao(True);q.botao(False);t.exigir("EDITOR DEP: parar")
        q.tecla("f1");q.comando("imprimir depurador ativo");t.exigir("\ndepurador ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code depurador integrado: controles gráficos de linha, variáveis, retomar, parar e terminal.")
