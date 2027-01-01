#!/usr/bin/env python3
"""Perfil gráfico HD real e interface; discos temporários, sem rede."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-dock-fhd-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.aguardar(lambda:"SISTEMA: pronto" in t.ler_serial(),30)
        t.exigir("VÍDEO: 1920x1080")
        q.tecla("f12");t.exigir("DESKTOP: área de trabalho visível");q.imagem("325-furya-dock-fhd")
        q.tecla("f12");t.exigir("DESKTOP: janelas restauradas")
        q.tecla("ctrl+alt+left");t.exigir("JANELA: encaixe esquerda Terminal")
        q.tecla("f11");t.exigir("NAVEGADOR: início interno")
        q.tecla("ctrl+alt+right");t.exigir("JANELA: encaixe direita Navegador")
        q.imagem("326-furya-encaixe-duplo")
        q.tecla("f1");q.comando("imprimir multitarefa");t.exigir("\nmultitarefa\n")
        q.tecla("f11");q.tecla("ctrl+alt+up");t.exigir("JANELA: maximizada Navegador");q.imagem("327-furya-maximizada")
        q.tecla("ctrl+alt+down");t.exigir("JANELA: encaixe restaurado")
        # Arrastar título original até a extrema direita: prévia e encaixe.
        q.mover(-710,-470);time.sleep(.4);q.botao(True);time.sleep(.4);q.mover(1800,0)
        q.imagem("328-furya-encaixe-preview");time.sleep(.3);q.botao(False)
        t.aguardar(lambda:t.ler_serial().count("JANELA: encaixe direita Navegador")==2)
        q.imagem("329-furya-encaixe-mouse")
        q.tecla("f12");q.mover(-520,990);time.sleep(.4);q.botao(True);time.sleep(.45);q.botao(False)
        t.aguardar(lambda:t.ler_serial().count("JANELA: Navegador")>=3)
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK dock FHD: teclado, duas janelas, maximizar/restaurar, arraste para encaixe e clique de dock.")
