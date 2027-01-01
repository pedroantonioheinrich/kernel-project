#!/usr/bin/env python3
"""Navegador Furya Web, requisições TCP reais e interface em QEMU isolado."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    def ligar(rede):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        opts=["-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}"+(" --internet" if rede==2 else ""),"-device","rtl8139,netdev=rede,id=placa"] if rede else ["-nic","none"]
        vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std",*opts,"-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");return vm,q
        except Exception:
            if q:q.fechar()
            vm.terminate();vm.communicate(timeout=4);raise
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    def url(q,valor):
        q.tecla("f6");
        for trecho in valor.split(":")[:-1]:q.digitar(trecho);q.tecla("shift+semicolon")
        q.digitar(valor.split(":")[-1]);q.tecla("ret")
    vm,q=ligar(True)
    try:
        t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("JANELA: Navegador");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        q.imagem("62-web-inicio")
        q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Guia Furya")
        q.imagem("63-web-guia")
        q.tecla("backspace");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Furya Web")==2)
        # A primeira âncora do documento fica na linha y=304..328.
        q.mover(-280,15);q.botao(True);q.botao(False)
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Guia Furya")==2)
        url(q,"/erro");t.exigir("NAVEGADOR: HTTP 404 | Documento de texto");q.imagem("64-web-404")
        url(q,"/redirecionar");t.exigir("NAVEGADOR: HTTP 200 | Sobre o Furya OS")
        q.tecla("f6");q.digitar("http");q.tecla("shift+semicolon");q.digitar("//example.com");q.tecla("ret")
        t.exigir("NAVEGADOR: HTTP 403 | Documento de texto")
        assert "NAVEGADOR: GET http://example.com" not in t.ler_serial()
        q.tecla("backspace");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Sobre o Furya OS")==2)
        url(q,"/grande");t.exigir("NAVEGADOR: HTTP 200 | Documento grande")
        q.tecla("f1");q.comando("http");t.exigir("HTTP: status 200")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar(False)
    try:
        q.tecla("f11");t.exigir("NAVEGADOR: Rede indisponível")
        q.tecla("f1");q.comando("imprimir sistema ativo");t.exigir("\nsistema ativo\n")
    finally:fechar(vm,q)
    print("OK Furya Web: HTTP real, HTML, links mouse/teclado, histórico, endereço, 404, redirecionamento e rede isolada.")

    if "--internet" in sys.argv:
        vm,q=ligar(2)
        try:
            t.exigir("DHCP: ACK, IPv4")
            q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
            url(q,"https://example.com/")
            t.aguardar(lambda:"NAVEGADOR: HTTP 200 | Example Domain" in t.ler_serial(),limite=18)
            q.imagem("72-web-https-publica")
            url(q,"https://www.iana.org/domains/reserved")
            t.aguardar(lambda:"NAVEGADOR: HTTP 200 | IANA-managed Reserved Domains" in t.ler_serial(),limite=18)
            q.imagem("74-web-iana")
            url(q,"http://127.0.0.1/")
            t.exigir("NAVEGADOR: HTTP 403 | Documento de texto")
            q.imagem("73-web-destino-bloqueado")
            assert q.enviar("query-status")["running"]
        except Exception:print(t.ler_serial(),file=sys.stderr);raise
        finally:fechar(vm,q)
        print("OK gateway público: HTTPS example.com e IANA com certificado validado no host, destino privado bloqueado.")
