#!/usr/bin/env python3
"""Consultas GET textuais explícitas sem POST, cancelamento e codificação."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-form-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}","-device","rtl8139,netdev=rede,id=placa","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        q.tecla("ctrl+l");q.digitar("/consulta");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Consulta Furya")
        q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: consulta GET aberta")
        q.digitar("cancelar");q.tecla("esc")
        assert "/resultado?q=cancelar" not in t.ler_serial()
        q.tecla("ret");q.digitar("furya & os");q.imagem("152-web-form")
        q.tecla("ret");t.exigir("NAVEGADOR: GET http://10.0.2.100:8080/resultado?q=furya+%26+os")
        t.exigir("NAVEGADOR: HTTP 200 | Documento de texto");q.imagem("153-web-form-resultado")
        q.tecla("backspace");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Consulta Furya")==2)
        q.tecla("tab");q.tecla("tab");q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Furya Web")==2)
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Web consultas GET: abertura, cancelamento, codificação, resposta e retorno.")
