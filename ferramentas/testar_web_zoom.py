#!/usr/bin/env python3
"""Zoom visual e reflow por aba, pesquisa e navegação preservadas."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-zoom-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}","-device","rtl8139,netdev=rede,id=placa","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        q.imagem("183-web-zoom-normal")
        q.tecla("ctrl+equal");t.exigir("NAVEGADOR: zoom 200%")
        q.imagem("184-web-zoom-ampliado")
        assert (t.SAIDA/"183-web-zoom-normal.ppm").read_bytes()!=(t.SAIDA/"184-web-zoom-ampliado.ppm").read_bytes()
        q.tecla("ctrl+f");q.digitar("servidor");t.exigir("NAVEGADOR: busca ocorrência 1/1")
        q.imagem("185-web-zoom-busca")
        q.tecla("esc");q.tecla("ctrl+t");q.digitar("/sobre");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Sobre o Furya OS")
        antes=t.ler_serial().count("NAVEGADOR: zoom 100%")
        q.tecla("ctrl+0");assert t.ler_serial().count("NAVEGADOR: zoom 100%")==antes
        q.tecla("ctrl+tab");q.tecla("ctrl+minus");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: zoom 100%")==antes+1)
        q.tecla("ctrl+equal");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: zoom 200%")==2)
        q.tecla("home");q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Guia Furya")
        q.tecla("ctrl+0");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: zoom 100%")==antes+2)
        assert t.ler_serial().count("NAVEGADOR: GET")==3
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Web zoom: 100/200%, renderização, pesquisa, estado independente, atalhos e navegação sem GET extra.")
