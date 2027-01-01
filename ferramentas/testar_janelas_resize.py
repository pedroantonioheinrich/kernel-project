#!/usr/bin/env python3
"""Redimensionamento real de janela HD por mouse e edição preservada."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-janelas-resize-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("VÍDEO: 1024x768")
        q.comando("editor /redimensionar.txt");t.exigir("EDITOR: aba ativa /redimensionar.txt")
        q.digitar("teste");q.imagem("287-editor-antes-resize")
        q.mover(425,287);q.botao(True);q.mover(-200,-120);q.botao(False)
        t.exigir("JANELA: redimensionada Editor 700x480");q.imagem("288-editor-resize")
        q.digitar(" fim");q.tecla("f5");t.exigir("EDITOR: documento guardado no disco")
        q.tecla("f1");q.comando("ver /redimensionar.txt");t.exigir("teste fim")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK janela HD redimensionada por mouse, edição e gravação preservadas.")
