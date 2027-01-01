#!/usr/bin/env python3
"""Monitor de programas P e processos nativos com abas reais."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-monitor-vm-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("Furya OS | inicialização");t.exigir("Furya OS | terminal brsh")
        q.comando("editor /monitor.lp");q.digitar("inicio(){esperar(15000);retorne 42;}");q.tecla("f7")
        t.exigir("[P 1] Compilado e iniciado.")
        q.comando("nativo ipcreceptor");t.exigir("IPC RECEPTOR: aguardando mensagem.")
        q.tecla("f4");t.exigir("JANELA: Monitor")
        q.tecla("2");t.exigir("MONITOR: Linguagem P");q.imagem("231-monitor-p")
        q.tecla("tab");t.exigir("MONITOR: Nativos");q.imagem("232-monitor-nativo")
        q.tecla("f1");q.comando("parar 1");q.comando("encerrar 100")
        q.comando("imprimir monitor ativo");t.exigir("\nmonitor ativo\n")
        assert q.enviar("query-status")["running"]
        print("OK monitor: execução P/nativa real, abas e retorno ao terminal.")
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
