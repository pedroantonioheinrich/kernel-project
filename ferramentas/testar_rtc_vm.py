#!/usr/bin/env python3
"""RTC em QEMU com hora virtual fixada, comando e relógio gráfico."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-rtc-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-rtc","base=2027-01-01T12:00:00,clock=vm","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("Furya OS | inicialização");t.exigir("Furya OS | terminal brsh")
        q.comando("data");t.exigir("RTC: 2027-01-01 12:00:")
        q.comando("data | contar linhas");t.exigir("\n1\n")
        q.comando("ajuda data");t.exigir("DATA - relógio RTC")
        q.imagem("197-rtc")
        q.comando("data");t.aguardar(lambda:t.ler_serial().count("RTC: 2027-01-01 12:00:")>=2)
        assert q.enviar("query-status")["running"]
        print("OK RTC real no QEMU: hora virtual, pipe, ajuda e captura do relógio gráfico.")
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
