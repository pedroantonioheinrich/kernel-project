#!/usr/bin/env python3
"""Navegação de âncoras HTML locais e entre páginas."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-ancoras-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}","-device","rtl8139,netdev=rede,id=placa","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        q.tecla("ctrl+l");q.digitar("/secoes");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Seções Furya")
        q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: seção capitulo")
        q.imagem("191-web-ancora")
        assert t.ler_serial().count("NAVEGADOR: GET")==2
        q.tecla("ctrl+l");q.tecla("shift+3");q.digitar("ausente");q.tecla("ret");t.exigir("NAVEGADOR: seção não encontrada")
        assert t.ler_serial().count("NAVEGADOR: GET")==2
        q.tecla("ctrl+l");q.tecla("shift+3");q.tecla("ret");t.exigir("NAVEGADOR: seção início")
        q.tecla("ctrl+l");q.digitar("/secoes2");q.tecla("shift+3");q.digitar("destino");q.tecla("ret")
        t.exigir("NAVEGADOR: HTTP 200 | Seções adicionais");t.exigir("NAVEGADOR: seção destino")
        q.imagem("192-web-ancora-outra")
        assert t.ler_serial().count("NAVEGADOR: GET")==3
        q.tecla("tab");q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: seção capitulo")==2)
        assert t.ler_serial().count("NAVEGADOR: GET")==4
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Web âncoras: salto local sem GET, ausente, topo, navegação para outro documento e volta.")
