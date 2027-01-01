#!/usr/bin/env python3
"""Localizar texto em documentos HTTP renderizados, sem enviar consulta pela rede."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-busca-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}","-device","rtl8139,netdev=rede,id=placa","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        q.tecla("ctrl+l");q.digitar("/grande");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Documento grande")
        q.tecla("ctrl+f");q.digitar("linha");t.exigir("NAVEGADOR: busca ocorrência 1/200")
        q.tecla("ret");t.exigir("NAVEGADOR: busca ocorrência 2/200")
        q.imagem("125-web-busca")
        q.tecla("up");q.tecla("up");t.exigir("NAVEGADOR: busca ocorrência 200/200")
        q.tecla("ret")
        q.tecla("ctrl+t");q.digitar("/sobre");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Sobre o Furya OS")
        q.tecla("ctrl+f");q.digitar("inexistente");t.exigir("NAVEGADOR: busca total 0")
        q.tecla("ctrl+tab");q.imagem("126-web-busca-retida")
        antes=len(t.ler_serial());q.tecla("ret");t.aguardar(lambda:"NAVEGADOR: busca ocorrência 2/200" in t.ler_serial()[antes:])
        q.tecla("esc");q.tecla("ctrl+l");q.digitar("/guia");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Guia Furya")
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
    print("OK Furya Web buscar: contagem 200, próxima/anterior, wrap, ausência, abas e nenhum pedido de rede da busca.")
