#!/usr/bin/env python3
"""Histórico por aba, navegação e limpeza local."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-historico-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}","-device","rtl8139,netdev=rede,id=placa","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Guia Furya")
        q.tecla("ctrl+l");q.digitar("/sobre");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Sobre o Furya OS")
        q.tecla("ctrl+h");t.exigir("NAVEGADOR: histórico da aba aberto");q.imagem("173-web-historico")
        q.tecla("home");q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Furya Web")==2)
        q.tecla("ctrl+h");q.tecla("down");q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Guia Furya")==2)
        q.tecla("ctrl+h");q.tecla("delete");t.exigir("NAVEGADOR: histórico limpo");q.tecla("esc")
        antes=t.ler_serial().count("NAVEGADOR: GET");q.tecla("backspace");assert t.ler_serial().count("NAVEGADOR: GET")==antes
        q.tecla("ctrl+t");q.digitar("/sobre");q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Sobre o Furya OS")==2)
        q.tecla("ctrl+h");q.imagem("174-web-historico-aba");q.tecla("esc");q.tecla("ctrl+tab")
        q.tecla("ctrl+h");q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Guia Furya")==3)
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK histórico Furya Web: salto sem duplicar, limpeza, aba independente e retorno.")
