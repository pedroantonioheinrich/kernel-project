#!/usr/bin/env python3
"""Seleção, clipboard entre abas, histórico de bloco e mouse real no Furya Code."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-selecao-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","EDITOR",str(fat),"32768"],check=True)
    texto="0123456789abcdef"*32;arq=pasta/"longa.txt";arq.write_text(texto)
    subprocess.run(["mcopy","-i",str(fat),str(arq),"::/LONGA.TXT"],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def abrir(nome):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("editor /"+nome)
            t.aguardar(lambda:"JANELA: Editor" in t.ler_serial()[antes:])
        def ver(nome,esperado):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("ver /"+nome)
            t.aguardar(lambda:"\n"+esperado+"\n" in t.ler_serial()[antes:]);print("OK texto",nome,repr(esperado[:64]))
        def atalho(tecla,espera):
            antes=len(t.ler_serial());q.tecla(tecla);t.aguardar(lambda:espera in t.ler_serial()[antes:])
        q.comando("fatcopiar /longa.txt /longa.txt");t.exigir("FAT: copiado para /longa.txt")
        abrir("a.txt");q.digitar("alpha beta gamma")
        q.tecla("ctrl+a");q.imagem("122-ide-selecao");atalho("ctrl+c","EDITOR: copia")
        atalho("ctrl+x","EDITOR: corte")
        atalho("ctrl+z","EDITOR: desfazer")
        q.tecla("end")
        for _ in range(5):q.tecla("shift+left")
        atalho("ctrl+x","EDITOR: corte")
        atalho("ctrl+z","EDITOR: desfazer");atalho("ctrl+y","EDITOR: refazer")
        q.tecla("ctrl+s");ver("a.txt","alpha beta ")
        abrir("b.txt");q.digitar("prefixo");q.tecla("ctrl+a");atalho("ctrl+v","EDITOR: colagem")
        atalho("ctrl+z","EDITOR: desfazer");q.tecla("ctrl+s");ver("b.txt","prefixo")
        abrir("b.txt");atalho("ctrl+y","EDITOR: refazer");q.tecla("ctrl+s");ver("b.txt","gamma")
        abrir("a.txt")
        # Posição real da área de texto x=280, primeira linha y=195.
        q.mover(-120,-105);q.botao(True);q.mover(40,0);q.botao(False)
        q.imagem("123-ide-selecao-mouse");atalho("ctrl+c","EDITOR: copia")
        abrir("c.txt");atalho("ctrl+v","EDITOR: colagem");q.tecla("ctrl+s");ver("c.txt","alpha")
        abrir("c.txt");q.tecla("ctrl+a");q.digitar("z");atalho("ctrl+z","EDITOR: desfazer")
        atalho("ctrl+y","EDITOR: refazer");q.tecla("ctrl+s");ver("c.txt","z")
        abrir("c.txt");atalho("ctrl+z","EDITOR: desfazer");q.tecla("ctrl+s");ver("c.txt","alpha")
        abrir("longa.txt");q.tecla("ctrl+a");atalho("ctrl+x","EDITOR: corte")
        atalho("ctrl+z","EDITOR: desfazer");atalho("ctrl+y","EDITOR: refazer");atalho("ctrl+v","EDITOR: colagem")
        atalho("ctrl+z","EDITOR: desfazer");atalho("ctrl+y","EDITOR: refazer")
        q.tecla("ctrl+s");ver("longa.txt",texto)
        q.imagem("124-ide-colagem-longa")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code seleção: teclado/mouse, copiar/cortar/colar entre abas, undo/redo de bloco e 512 bytes persistidos.")
