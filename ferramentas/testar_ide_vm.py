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
        # Três buffers independentes, alterações e desfazer preservados.
        q.comando("editor /a.txt");q.digitar("alfa")
        q.tecla("f1");q.comando("editor /b.txt");q.digitar("beta")
        q.tecla("f1");q.comando("editor /c.txt");q.digitar("gama")
        q.imagem("96-furya-code-multibuffer")
        q.tecla("ctrl+w");t.exigir("EDITOR: aba alterada protegida")
        q.tecla("f1");q.comando("editor /d.txt");t.exigir("EDITOR: abas alteradas protegidas")
        q.comando("editor /a.txt");t.exigir("EDITOR: aba ativa /a.txt")
        q.tecla("ctrl+z");q.tecla("ctrl+y");q.tecla("ctrl+s")
        antes=t.ler_serial().count("EDITOR: aba ativa /b.txt");q.tecla("ctrl+tab");t.aguardar(lambda:t.ler_serial().count("EDITOR: aba ativa /b.txt")>antes);q.tecla("ctrl+s")
        q.tecla("f1");q.comando("editor /c.txt");q.tecla("ctrl+s")
        q.tecla("ctrl+w");t.exigir("EDITOR: aba fechada")
        q.tecla("f1");q.comando("ver /a.txt");t.exigir("\nalfa\n")
        q.comando("ver /b.txt");t.exigir("\nbeta\n")
        q.comando("ver /c.txt");t.exigir("\ngama\n")
        q.comando("apagar /c.txt");t.exigir("Removido.")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code: buffers independentes, alternância, desfazer/refazer, proteção, arquivos persistidos e execução P.")
