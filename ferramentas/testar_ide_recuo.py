#!/usr/bin/env python3
"""Autoindentação P, recuo de blocos, Ctrl+G e undo atômico."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-recuo-") as tmp:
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
        esperado="inicio(){\n    inteiro x=42;\n    se(x==42){\n        exibir(x);\n    }\n    retorne 0;\n}"
        abrir("recuo.lp")
        q.digitar("inicio(){\ninteiro x=42;\nse(x==42){\nexibir(x);\n}\nretorne 0;\n}")
        q.tecla("ctrl+s");ver("recuo.lp",esperado)
        abrir("recuo.lp");q.tecla("ctrl+g");q.digitar("4");q.tecla("ret");t.exigir("EDITOR: linha 4")
        q.imagem("127-ide-ir-linha")
        q.tecla("ctrl+a");atalho("tab","EDITOR: recuo aumentado");q.imagem("128-ide-recuo-bloco")
        q.tecla("ctrl+s");ver("recuo.lp","\n".join("    "+linha for linha in esperado.splitlines()))
        abrir("recuo.lp");atalho("ctrl+z","EDITOR: desfazer");q.tecla("ctrl+s");ver("recuo.lp",esperado)
        abrir("recuo.lp");atalho("ctrl+y","EDITOR: refazer")
        q.tecla("ctrl+a");atalho("shift+tab","EDITOR: recuo reduzido");q.tecla("f7");t.exigir("42\n[P 1] Retorno: 0")
        ver("recuo.lp",esperado)
        abrir("fechar.lp");q.digitar("inicio(){}");q.tecla("left");q.tecla("ret");q.digitar("retorne 0;");q.tecla("ctrl+s");ver("fechar.lp","inicio(){\n    retorne 0;\n}")
        abrir("sem.lp");atalho("ctrl+i","Recuo automático P desativado")
        q.digitar("inicio(){\nretorne 0;\n}");q.tecla("ctrl+s");ver("sem.lp","inicio(){\nretorne 0;\n}")
        abrir("sem.lp");atalho("ctrl+i","Recuo automático P ativado")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code recuo: P autoindentação, blocos, undo/redo, Ctrl+G, Enter antes de } e opção configurável.")
