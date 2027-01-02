#!/usr/bin/env python3
"""Prova teclado virtual QEMU, não altera layout do host."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-abnt-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.tecla("f1");q.comando("teclado abnt2");t.exigir("Teclado ABNT2 básico.")
        q.digitar("imprimir ");q.tecla("alt_r+q");q.tecla("alt_r+w");q.tecla("ret");t.exigir("brsh> imprimir /?");t.exigir("Curinga sem correspondência.")
        q.digitar("imprimir ");q.tecla("kp_1");q.tecla("kp_2");q.tecla("kp_decimal");q.tecla("kp_3");q.tecla("kp_enter");t.exigir("\n12,3\n")
        q.comando("teclado us");t.exigir("Teclado US.")
        q.digitar("imprimir ");q.tecla("kp_4");q.tecla("kp_decimal");q.tecla("kp_5");q.tecla("ret");t.exigir("\n4.5\n")
        q.tecla("num_lock");q.digitar("imprimir ab");q.tecla("kp_4");q.tecla("x");q.tecla("ret");t.exigir("\naxb\n")
        q.tecla("num_lock");q.digitar("imprimir ");q.tecla("kp_6");q.tecla("ret");t.exigir("\n6\n")
        print("OK teclado ABNT2 AltGr e numérico US/ABNT, NumLock, navegação e Enter estendido reais.")
    except Exception:
        print(t.ler_serial(),file=sys.stderr)
        raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
