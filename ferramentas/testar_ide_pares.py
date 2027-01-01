#!/usr/bin/env python3
"""Pares de delimitadores P, seleção e undo do editor."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-pares-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /pares.lp");q.tecla("ctrl+shift+b");t.exigir("Pares automáticos P ativados")
        q.digitar("inicio(");q.imagem("176-ide-pares")
        q.digitar('){exibir(42);retorne 0;}');q.tecla("f7");t.exigir("42\n[P 1] Retorno: 0")
        q.comando("editor /pares-teste.lp");q.digitar("(");q.tecla("backspace");q.digitar("[");q.tecla("ctrl+z")
        q.digitar("abc");q.tecla("ctrl+a");q.digitar('"');q.tecla("esc");q.tecla("f5");q.tecla("f1")
        q.comando("ver /pares-teste.lp");t.exigir('\n"abc"\n')
        q.tecla("f2");q.tecla("ctrl+shift+b");t.exigir("Pares automáticos P desativados")
        q.imagem("177-ide-pares-selecao")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code pares: fechamento, código executado, apagar par, undo, seleção e toggle.")
