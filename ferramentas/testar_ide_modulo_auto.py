#!/usr/bin/env python3
"""Autocomplete de símbolos de módulos P transitivos e buffers não salvos."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-modulo-auto-") as tmp:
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
        abrir("base.lp");q.digitar("funcao inteiro dobro(inteiro n){retorne n*2;}");q.tecla("f5")
        abrir("util.lp");q.digitar('usar "base.lp";');q.tecla("f5")
        q.digitar("funcao inteiro triplo(inteiro n){retorne n*3;}")
        abrir("principal.lp");q.digitar('usar "util.lp";inicio(){exibir(dob')
        q.tecla("ctrl+spc");q.imagem("218-ide-auto-modulo");atalho("ret","EDITOR: sugestao aplicada dobro")
        q.digitar("(21));exibir(trip");q.tecla("ctrl+spc");atalho("tab","EDITOR: sugestao aplicada triplo")
        q.digitar("(14));retorne 0;}");q.tecla("f5")
        abrir("util.lp");q.tecla("f5")
        abrir("principal.lp");q.tecla("f7");t.exigir("4242");t.exigir("[P 1] Retorno: 0")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code autocomplete: dependência transitiva, buffer não salvo, inserção e execução.")
