#!/usr/bin/env python3
"""Abas reais, históricos privados e uma transferência em segundo plano."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-abas-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}","-device","rtl8139,netdev=rede,id=placa","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        def nova(s):
            antes=len(t.ler_serial());q.tecla("ctrl+t")
            t.aguardar(lambda:"NAVEGADOR: nova aba" in t.ler_serial()[antes:])
            q.digitar(s);q.tecla("ret")
        def ativa(i):
            antes=len(t.ler_serial());q.tecla("ctrl+tab")
            t.aguardar(lambda:f"NAVEGADOR: aba ativa {i}" in t.ler_serial()[antes:])
        def total(s,n):t.aguardar(lambda:t.ler_serial().count(s)==n)
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Guia Furya")
        nova("/sobre");t.exigir("NAVEGADOR: HTTP 200 | Sobre o Furya OS")
        ativa(1);q.tecla("backspace");total("NAVEGADOR: HTTP 200 | Furya Web",2)
        ativa(2)
        antes=t.ler_serial().count("NAVEGADOR: GET")
        q.tecla("backspace");assert t.ler_serial().count("NAVEGADOR: GET")==antes
        nova("/lento");t.exigir("NAVEGADOR: GET http://10.0.2.100:8080/lento")
        ativa(1);t.exigir("NAVEGADOR: HTTP 200 | Pagina lenta")
        s=t.ler_serial();assert s.index("NAVEGADOR: GET http://10.0.2.100:8080/lento")<s.rindex("NAVEGADOR: aba ativa 1")<s.index("NAVEGADOR: HTTP 200 | Pagina lenta")
        q.imagem("116-web-abas")
        # O mouse começa no centro da tela. Clique na segunda aba e em seguida na terceira.
        antes=len(t.ler_serial());q.mover(-120,-160);q.botao(True);q.botao(False)
        t.aguardar(lambda:"NAVEGADOR: aba ativa 2" in t.ler_serial()[antes:])
        antes=len(t.ler_serial());q.mover(170,0);q.botao(True);q.botao(False)
        t.aguardar(lambda:"NAVEGADOR: aba ativa 3" in t.ler_serial()[antes:])
        q.tecla("tab");q.tecla("ret");total("NAVEGADOR: HTTP 200 | Furya Web",3)
        q.tecla("ctrl+t");assert t.ler_serial().count("NAVEGADOR: nova aba")==2
        # Fecha a terceira aba pela área x, selecionando a primeira.
        q.mover(109,0);q.botao(True);q.botao(False);t.exigir("NAVEGADOR: aba fechada")
        q.tecla("ctrl+l");q.digitar("example.com");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 403 | Documento de texto")
        assert "NAVEGADOR: GET gateway público" in t.ler_serial()
        q.tecla("ctrl+w");q.tecla("ctrl+w");q.imagem("117-web-nova-aba")
        q.tecla("f1");q.comando("imprimir sistema ativo");t.exigir("\nsistema ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Web abas: três documentos, histórico independente, segundo plano, fechamento, limite, URL e bloqueio de rede pública.")
