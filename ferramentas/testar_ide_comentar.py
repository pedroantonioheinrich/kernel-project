#!/usr/bin/env python3
"""Comentar linhas P, undo/redo e execução."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-comentar-") as tmp:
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
        bruto='inicio(){\n    // original\n\n    exibir(42);\n    retorne 0;\n}'
        esperado='// inicio(){\n    // // original\n\n    // exibir(42);\n    // retorne 0;\n// }'
        abrir("comentar.lp");atalho("ctrl+i","Recuo automático P desativado")
        q.digitar(bruto);q.tecla("ctrl+s");ver("comentar.lp",bruto)
        abrir("comentar.lp");q.tecla("ctrl+a");atalho("ctrl+slash","EDITOR: linhas comentadas")
        q.imagem("211-ide-comentar");q.tecla("ctrl+s");ver("comentar.lp",esperado)
        abrir("comentar.lp");atalho("ctrl+z","EDITOR: desfazer");q.tecla("ctrl+s");ver("comentar.lp",bruto)
        abrir("comentar.lp");atalho("ctrl+y","EDITOR: refazer");q.tecla("ctrl+s");ver("comentar.lp",esperado)
        abrir("comentar.lp");q.tecla("ctrl+a");atalho("ctrl+slash","EDITOR: comentarios removidos")
        q.tecla("ctrl+s");ver("comentar.lp",bruto)
        abrir("comentar.lp");q.tecla("f7");t.exigir("42");t.exigir("[P 1] Retorno: 0")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code comentários: linhas vazias, comentários preexistentes, undo/redo, restauração e execução.")
