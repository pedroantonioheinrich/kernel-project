#!/usr/bin/env python3
"""Full HD real: RAM reservada, escala de canvas e clique real em QEMU."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-video-fhd-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.aguardar(lambda:"SISTEMA: pronto" in t.ler_serial(),30)
        t.exigir("VÍDEO: 1920x1080");t.exigir("VÍDEO: back-buffer reservado 8294400 bytes.")
        q.tecla("f12");t.exigir("DESKTOP: área de trabalho visível");q.imagem("297-furya-fhd-desktop")
        q.tecla("f12");t.exigir("DESKTOP: janelas restauradas")
        q.comando("nativo teste_grafico");t.exigir("GRAFICO: contexto e ponteiros validados.");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.tecla("f1");q.comando("paginas");t.exigir(t.quadros_texto())
        q.comando("exemplo grafico-eventos");t.exigir("Exemplo criado: /exemplo-grafico-eventos.lp");q.tecla("f7");t.exigir("GRÁFICO: superfície P privada PID")
        def pronto():
            q.imagem("298-furya-fhd-canvas")
            return (t.SAIDA/"298-furya-fhd-canvas.ppm").read_bytes().count(bytes((255,204,99)))>1000
        t.aguardar(pronto,30)
        # Canvas 320x200 em escala 4 no centro da janela; clique no botão.
        q.mover(0,19);q.botao(True);time.sleep(.35);q.botao(False);t.exigir("P clique OK")
        q.imagem("299-furya-fhd-canvas-clique")
        q.tecla("f11");t.exigir("NAVEGADOR: início interno");q.imagem("300-furya-fhd-web")
        assert q.enviar("query-status")["running"]
        for nome in ("297-furya-fhd-desktop","298-furya-fhd-canvas","299-furya-fhd-canvas-clique","300-furya-fhd-web"):
            with (t.SAIDA/(nome+".ppm")).open("rb") as f:assert f.readline().strip()==b"P6" and f.readline().strip()==b"1920 1080"
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Full HD 1920x1080: back-buffer reservado, RAM privada recuperada, canvas escala 4 e clique real.")
