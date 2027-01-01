#!/usr/bin/env python3
"""Terminal BRSH integrado ao Furya Code."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-terminal-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /painel.lp");q.digitar('inicio(){exibir("p no painel");retorne 0;}')
        q.tecla("ctrl+grave_accent");t.exigir("EDITOR: terminal integrado aberto")
        q.comando("imprimir painel ativo");t.exigir("\npainel ativo\n");q.imagem("171-ide-terminal")
        antes=t.ler_serial().count("JANELA: Terminal")
        q.tecla("f7");t.exigir("p no painel\n[P 1] Retorno: 0")
        assert t.ler_serial().count("JANELA: Terminal")==antes
        q.tecla("ctrl+d");t.exigir("[P 2] DEP: pausado");q.comando("dep-continuar 2");t.exigir("[P 2] Retorno: 0")
        q.imagem("172-ide-terminal-execucao")
        q.tecla("ctrl+grave_accent");t.exigir("EDITOR: terminal integrado fechado")
        q.tecla("f7");t.exigir("[P 3] Retorno: 0")
        assert t.ler_serial().count("JANELA: Terminal")==antes+1
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code terminal integrado: BRSH real, execução/debug P sem trocar janela e fechamento.")
