#!/usr/bin/env python3
"""Furya Code Ctrl+H: substituir uma/todas, undo/redo e remoção."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-troca-") as tmp:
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
        abrir("troca.txt");q.digitar("foo foo\nfoo")
        q.tecla("ctrl+h");q.digitar("foo");atalho("ret","EDITOR: busca encontrada")
        q.tecla("tab");q.digitar("bar");q.imagem("147-ide-troca")
        atalho("ret","EDITOR: ocorrência substituída");q.tecla("esc");q.tecla("ctrl+s");ver("troca.txt","bar foo\nfoo")
        abrir("troca.txt");atalho("ctrl+z","EDITOR: desfazer");q.tecla("ctrl+s");ver("troca.txt","foo foo\nfoo")
        abrir("troca.txt");atalho("ctrl+y","EDITOR: refazer")
        q.tecla("ctrl+h");atalho("ctrl+ret","EDITOR: troca total 2");q.imagem("148-ide-troca-todas");q.tecla("esc")
        q.tecla("ctrl+s");ver("troca.txt","bar bar\nbar")
        abrir("troca.txt");atalho("ctrl+z","EDITOR: desfazer");q.tecla("ctrl+s");ver("troca.txt","bar foo\nfoo")
        abrir("troca.txt");atalho("ctrl+y","EDITOR: refazer");q.tecla("ctrl+s");ver("troca.txt","bar bar\nbar")
        abrir("remover.txt");q.digitar("abc abc")
        q.tecla("ctrl+h");q.tecla("backspace");q.tecla("backspace");q.tecla("backspace");q.digitar("abc")
        q.tecla("tab");q.tecla("backspace");q.tecla("backspace");q.tecla("backspace")
        atalho("ctrl+ret","EDITOR: troca total 2");q.tecla("esc");q.tecla("ctrl+s");ver("remover.txt"," ")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code troca: ocorrência, todas, undo/redo atômico, remoção e persistência.")
