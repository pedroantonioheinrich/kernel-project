#!/usr/bin/env python3
"""Painel de navegador em Full HD, mouse, atalhos e nenhuma requisição automática."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-painel-fhd-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.aguardar(lambda:"SISTEMA: pronto" in t.ler_serial(),30)
        t.exigir("VÍDEO: 1920x1080");q.tecla("f11");t.exigir("NAVEGADOR: início interno")
        q.imagem("305-web-fhd-painel")
        # Browser x=18,y=84,w=1884; body sidebar x=1150. Cursor starts 960,540.
        q.mover(340,-145);q.imagem("306-web-fhd-hover-painel")
        # Click second action: favorites (body-relative y=277).
        q.mover(0,-20);time.sleep(.35);q.botao(True);time.sleep(.5);q.botao(False);t.exigir("NAVEGADOR: ação do painel 1")
        q.imagem("307-web-fhd-favoritos");q.tecla("esc")
        # Click third action: history, then copy address (action 4).
        q.mover(0,42);time.sleep(.35);q.botao(True);time.sleep(.5);q.botao(False);t.exigir("NAVEGADOR: histórico da aba aberto")
        q.tecla("esc");q.mover(0,84);time.sleep(.35);q.botao(True);time.sleep(.5);q.botao(False);t.exigir("NAVEGADOR: endereço copiado pelo painel")
        # Hover first link with no GET; click diagnosis explicitly via sidebar.
        q.mover(-1070,-149);q.imagem("308-web-fhd-destino")
        assert "NAVEGADOR: GET " not in t.ler_serial()
        q.mover(1070,191);time.sleep(.35);q.botao(True);time.sleep(.5);q.botao(False);t.exigir("NAVEGADOR: ação do painel 5")
        q.imagem("309-web-fhd-rede")
        assert "NAVEGADOR: GET " not in t.ler_serial() and q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Navegador FHD: ações clicáveis, favoritos, histórico, cópia e diagnóstico local sem GET.")
