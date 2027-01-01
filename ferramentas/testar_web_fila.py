#!/usr/bin/env python3
"""Fila FIFO de abas explícitas sem conflito, cancelamento da espera, rede restrita."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-fila-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}","-device","rtl8139,netdev=rede","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        def endereco(s):
            q.tecla("ctrl+l");q.digitar(s);q.tecla("ret")
        def nova(s):
            q.tecla("ctrl+t");q.digitar(s);q.tecla("ret")
        endereco("/fila-lenta");t.exigir("NAVEGADOR: GET http://10.0.2.100:8080/fila-lenta")
        nova("/sobre");t.exigir("NAVEGADOR: navegação em fila na aba 2")
        nova("/guia");t.exigir("NAVEGADOR: navegação em fila na aba 3");q.imagem("332-web-fila")
        t.aguardar(lambda:"NAVEGADOR: HTTP 200 | Guia Furya" in t.ler_serial(),25)
        s=t.ler_serial()
        assert s.index("NAVEGADOR: HTTP 200 | Fila lenta")<s.index("NAVEGADOR: GET http://10.0.2.100:8080/sobre")<s.index("NAVEGADOR: HTTP 200 | Sobre o Furya OS")<s.index("NAVEGADOR: GET http://10.0.2.100:8080/guia")
        q.imagem("333-web-fila-concluida")
        q.tecla("ctrl+tab");endereco("/fila-lenta")
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: GET http://10.0.2.100:8080/fila-lenta")==2)
        q.tecla("ctrl+tab");endereco("/erro");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: navegação em fila na aba 2")==2)
        q.tecla("esc");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Fila lenta")==2)
        assert "NAVEGADOR: GET http://10.0.2.100:8080/erro" not in t.ler_serial()
        q.imagem("334-web-fila-cancelada")
        assert "transferência anterior interrompida" not in t.ler_serial() and q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK fila de abas: FIFO com três solicitações explícitas, sem descartar transferência e cancelamento antes do GET.")
