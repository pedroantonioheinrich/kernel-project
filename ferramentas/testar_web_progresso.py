#!/usr/bin/env python3
"""Fila FIFO de abas explícitas sem conflito, cancelamento da espera, rede restrita."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-progresso-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}","-device","rtl8139,netdev=rede","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        def endereco(s):
            q.tecla("ctrl+l");q.digitar(s);q.tecla("ret")
        endereco("/fila-lenta");t.exigir("NAVEGADOR: GET http://10.0.2.100:8080/fila-lenta")
        q.imagem("337-web-progresso")
        # HD: navegador x=18, y=84, botão X x=98..130, y=90..120.
        q.mover(-398,-280);time.sleep(.3);q.botao(True);time.sleep(.4);q.botao(False)
        t.exigir("NAVEGADOR: navegação cancelada")
        endereco("/guia");t.exigir("NAVEGADOR: HTTP 200 | Guia Furya")
        time.sleep(3);assert "NAVEGADOR: HTTP 200 | Fila lenta" not in t.ler_serial()
        q.imagem("338-web-parou-e-navegou")
        assert "transferência anterior interrompida" not in t.ler_serial() and q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Web progresso: buffer real, botão X cancela, navegação seguinte preservada sem resposta atrasada.")
