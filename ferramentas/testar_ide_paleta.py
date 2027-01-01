#!/usr/bin/env python3
"""Furya Code Ctrl+P: filtro de caminho e proteção de abas alteradas."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-paleta-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /paleta.lp");q.digitar('inicio(){exibir(42);retorne 0;}')
        def paleta(filtro,esperado,captura=None):
            antes=len(t.ler_serial());q.tecla("ctrl+shift+p");q.digitar(filtro)
            if captura:q.imagem(captura)
            q.tecla("ret");t.aguardar(lambda:esperado in t.ler_serial()[antes:]);print("OK",esperado)
        paleta("salvar","EDITOR: documento guardado no disco","157-ide-paleta")
        paleta("verificar","EDITOR: paleta Verificar código P")
        paleta("executar","42\n[P 1] Retorno: 0")
        q.comando("editor /paleta.lp")
        q.tecla("ctrl+shift+p");q.digitar("alternar");q.imagem("158-ide-paleta-filtro");q.tecla("esc")
        q.tecla("ctrl+shift+p");q.digitar("abrir arquivo");q.tecla("ret");q.digitar("paleta");q.tecla("ret")
        t.exigir("EDITOR: abertura rápida /paleta.lp")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code paleta: filtro, comandos reais de salvar/verificar/executar e abrir arquivos.")
