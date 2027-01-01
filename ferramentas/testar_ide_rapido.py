#!/usr/bin/env python3
"""Furya Code Ctrl+P: filtro de caminho e proteção de abas alteradas."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-rapido-") as tmp:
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
        q.comando("criar-pasta /fontes")
        for nome in ("a.txt","b.txt","c.txt","d.txt"):
            q.comando("criar-arquivo /fontes/"+nome)
        abrir("fontes/a.txt");q.digitar("alteracao a")
        def rapido(filtro,espera):
            q.tecla("ctrl+p");q.digitar(filtro);atalho("ret",espera)
        rapido("fontes/b","EDITOR: abertura rápida /fontes/b.txt");q.digitar("alteracao b")
        rapido("fontes/c","EDITOR: abertura rápida /fontes/c.txt");q.digitar("alteracao c")
        rapido("fontes/d","EDITOR: abas alteradas protegidas");q.imagem("151-ide-rapido-protegido")
        q.tecla("esc");q.tecla("ctrl+s");ver("fontes/c.txt","alteracao c")
        abrir("fontes/c.txt")
        q.tecla("ctrl+p");q.digitar("fontes/");q.imagem("150-ide-rapido")
        q.tecla("end") # sem efeito no seletor; Escape não altera o documento
        q.tecla("esc")
        q.tecla("ctrl+p");q.digitar("ausente");q.tecla("ret");q.tecla("esc")
        rapido("fontes/d","EDITOR: abertura rápida /fontes/d.txt")
        rapido("fontes/a","EDITOR: abertura rápida /fontes/a.txt");q.tecla("ctrl+s");ver("fontes/a.txt","alteracao a")
        abrir("fontes/a.txt");rapido("fontes/b","EDITOR: abertura rápida /fontes/b.txt");q.tecla("ctrl+s");ver("fontes/b.txt","alteracao b")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code abertura rápida: filtro, cancelamento e proteção de três abas.")
