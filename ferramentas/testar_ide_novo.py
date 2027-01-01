#!/usr/bin/env python3
"""Novo arquivo pelo editor, proteção de destino e execução."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-novo-") as tmp:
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
        q.comando("pasta /projeto");t.exigir("Pasta criada.")
        abrir("projeto/base.lp");q.digitar("inicio(){retorne 0;}");q.tecla("f5")
        atalho("ctrl+n","EDITOR: novo arquivo");q.digitar("novo.lp");q.imagem("233-ide-novo")
        atalho("ret","EDITOR: novo buffer /projeto/novo.lp");q.imagem("234-ide-novo-buffer")
        q.digitar('inicio(){exibir(42);retorne 0;}');q.tecla("ctrl+s");q.tecla("f7");t.exigir("42");t.exigir("[P 1] Retorno: 0")
        abrir("projeto/base.lp");atalho("ctrl+n","EDITOR: novo arquivo");q.digitar("novo.lp");atalho("ret","EDITOR: novo arquivo recusado");q.tecla("esc")
        ver("projeto/novo.lp","inicio(){exibir(42);retorne 0;}")
        abrir("projeto/base.lp");atalho("ctrl+n","EDITOR: novo arquivo");q.digitar("ausente/teste.lp");atalho("ret","EDITOR: novo arquivo recusado");q.tecla("esc")
        abrir("projeto/base.lp");atalho("ctrl+n","EDITOR: novo arquivo");q.digitar("cancelado.lp");q.tecla("esc")
        q.tecla("f1");q.comando("ver /projeto/cancelado.lp");t.exigir("Arquivo não encontrado.")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code novo arquivo: caminho relativo, buffer, salvar, executar, destino protegido e cancelar.")
