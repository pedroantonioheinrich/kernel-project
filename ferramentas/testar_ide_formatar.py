#!/usr/bin/env python3
"""Formatar recuo P mantendo conteúdo, comentários, cadeias e edição atômica."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-formatar-") as tmp:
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
        bruto='inicio(){\n inteiro x=42;\n // { comentario\n  se(x==42){\n/* abre {\n       preserve } */\nexibir("chaves { }");\n  exibir(x);\n }\n retorne 0;\n   }'
        esperado='inicio(){\n    inteiro x=42;\n    // { comentario\n    se(x==42){\n        /* abre {\n       preserve } */\n        exibir("chaves { }");\n        exibir(x);\n    }\n    retorne 0;\n}'
        abrir("formatar.lp");atalho("ctrl+i","Recuo automático P desativado")
        q.digitar(bruto);q.tecla("ctrl+s");ver("formatar.lp",bruto)
        abrir("formatar.lp");atalho("ctrl+shift+i","EDITOR: recuo formatado")
        q.imagem("200-ide-formatar")
        q.tecla("ctrl+s");ver("formatar.lp",esperado)
        abrir("formatar.lp");atalho("ctrl+shift+i","EDITOR: recuo já padronizado")
        atalho("ctrl+z","EDITOR: desfazer");q.tecla("ctrl+s");ver("formatar.lp",bruto)
        abrir("formatar.lp");atalho("ctrl+y","EDITOR: refazer");q.tecla("ctrl+s");ver("formatar.lp",esperado)
        abrir("formatar.lp");q.tecla("f7");t.exigir("chaves { }42");t.exigir("[P 1] Retorno: 0")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code formatação: recuo estrutural, comentários/cadeias preservados, idempotência, undo/redo e execução.")
