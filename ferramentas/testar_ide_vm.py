#!/usr/bin/env python3
"""Furya Code: edição, atalhos, busca, abas, painel lateral e execução real."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /ide.lp");t.exigir("JANELA: Editor")
        q.digitar("inicio(){inteiro x=42;exibir(x);retorne 0;}")
        q.tecla("ctrl+s");t.exigir("EDITOR: documento guardado no disco")
        q.digitar("x");q.tecla("ctrl+z");t.exigir("EDITOR: desfazer")
        q.tecla("ctrl+y");t.exigir("EDITOR: refazer");q.tecla("ctrl+z")
        q.tecla("ctrl+f");q.digitar("inteiro");q.tecla("ret");t.exigir("EDITOR: busca encontrada")
        q.imagem("87-furya-code-busca");q.tecla("esc")
        q.tecla("ctrl+b");q.imagem("88-furya-code-sem-painel");q.tecla("ctrl+b")
        q.tecla("f1");q.comando("editor /segundo.lp");q.digitar("inicio(){retorne 0;}");q.tecla("ctrl+s")
        q.imagem("89-furya-code-abas")
        # Primeira aba: janela x42/y76, corpo y106, tab x~240/y160.
        q.mover(-155,-140);q.botao(True);q.botao(False)
        q.tecla("f7");t.exigir("Retorno: 0")
        assert "42" in t.ler_serial()
        q.comando("ver /ide.lp");t.exigir("inicio(){inteiro x=42;exibir(x);retorne 0;}")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code: guardar, desfazer/refazer, busca, painel, abas por mouse e execução P.")
