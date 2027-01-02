#!/usr/bin/env python3
"""Perfil gráfico HD real e interface; discos temporários, sem rede."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-video-hd-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("VÍDEO: 1024x768");t.exigir("VÍDEO: back-buffer reservado 3145728 bytes.")
        q.tecla("f12");t.exigir("DESKTOP: área de trabalho visível");q.imagem("275-furya-hd-desktop")
        q.tecla("ctrl+esc");t.exigir("MENU: aberto");q.imagem("276-furya-hd-menu");q.tecla("esc")
        q.tecla("f12");t.exigir("DESKTOP: janelas restauradas")
        q.comando("exemplo grafico-eventos");t.exigir("Exemplo criado: /exemplo-grafico-eventos.lp")
        q.imagem("277-furya-hd-code");q.tecla("f7");t.exigir("GRÁFICO: superfície P privada PID")
        q.imagem("278-furya-hd-grafico")
        q.tecla("f11");t.exigir("NAVEGADOR: início interno");q.imagem("279-furya-hd-web")
        q.tecla("f12");t.aguardar(lambda:t.ler_serial().count("DESKTOP: área de trabalho visível")==2)
        q.tecla("f12");t.aguardar(lambda:t.ler_serial().count("DESKTOP: janelas restauradas")==2)
        assert q.enviar("query-status")["running"]
        for nome in ("275-furya-hd-desktop","276-furya-hd-menu","277-furya-hd-code","278-furya-hd-grafico","279-furya-hd-web"):
            with (t.SAIDA/(nome+".ppm")).open("rb") as f:
                assert f.readline().strip()==b"P6" and f.readline().strip()==b"1024 768"
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK HD 1024x768: back-buffer reservado e framebuffer real, desktop restaurável, menu, código, gráficos e navegador.")
