#!/usr/bin/env python3
"""Opt-in: Furya resolve e abre HTTP público direto; HTTPS continua via gateway."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-dns-cache-publico-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    gateway="user,id=rede,restrict=off,guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(root/"servidor_http.py")+" --internet"
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",gateway,"-device","rtl8139,netdev=rede","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        def endereco(s):
            q.tecla("ctrl+l")
            for ch in s:
                if ch==":":q.tecla("shift+semicolon")
                else:q.digitar(ch)
            q.tecla("ret")
        endereco("furya:rede");t.exigir("REDE: sem resposta pública confirmada")
        q.tecla("ctrl+shift+d");t.exigir("NAVEGADOR: modo HTTP direto selecionado")
        endereco("http://127.0.0.1/");t.exigir("HTTP direto: somente IPv4/domínio público")
        endereco("http://example.com/")
        t.exigir("DNS: resposta A example.com = ");t.exigir("HTTP DIRETO: IPv4 público ")
        t.exigir("NAVEGADOR: GET HTTP direto público")
        t.aguardar(lambda:t.ler_serial().count("TCP: conexão estabelecida (SYN, SYN-ACK, ACK).")>=2)
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP ")>=2)
        q.imagem("319-http-direto-cache-inicial")
        antes=t.ler_serial().count("NAVEGADOR: GET HTTP direto público")
        q.tecla("f5");t.exigir("DNS: cache válido example.com = ")
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: GET HTTP direto público")==antes+1)
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Example Domain")>=2)
        q.imagem("320-http-direto-cache")
        assert t.ler_serial().count("DNS: resposta A example.com = ")==1

        endereco("furya:rede");t.exigir("REDE: última resposta pública HTTP 200 | HTTP direto, sem TLS");q.imagem("321-rede-cache-confirmada")
        antes_https=t.ler_serial().count("NAVEGADOR: HTTP 200 | Example Domain")
        endereco("https://example.com/");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Example Domain")==antes_https+1,30)
        q.imagem("322-https-gateway-cache")
        endereco("furya:rede");t.exigir("REDE: última resposta pública HTTP 200 | HTTPS via gateway, TLS verificado no host");q.imagem("323-rede-https-cache")
        q.tecla("f12");q.imagem("324-desktop-rede-cache")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK DNS cache: duas cargas HTTP públicas, uma consulta DNS, cache TTL respeitado e HTTPS gateway confirmado.")
