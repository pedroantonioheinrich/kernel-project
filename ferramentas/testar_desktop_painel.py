#!/usr/bin/env python3
"""Desktop com métricas reais, ação de editor e diagnóstico local."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-desktop-painel-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.aguardar(lambda:"SISTEMA: pronto" in t.ler_serial(),30)
        q.comando("paginas");t.exigir(t.quadros_texto())
        q.tecla("f12");t.exigir("DESKTOP: área de trabalho visível");q.imagem("347-desktop-metricas")
        q.mover(-350,-20);time.sleep(.4);q.botao(True);time.sleep(.4);q.botao(False)
        t.exigir("DESKTOP: Furya Code aberto pelo cartão");t.exigir("JANELA: Editor");q.imagem("348-desktop-editor")
        q.tecla("f12");q.mover(0,-90);time.sleep(.4);q.botao(True);time.sleep(.4);q.botao(False)
        t.exigir("NAVEGADOR: diagnóstico de rede interno")
        assert "NAVEGADOR: GET" not in t.ler_serial() and q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK desktop: RAM/arquivos/tempo reais, cartão Furya Code e diagnóstico por mouse.")
