#!/usr/bin/env python3
"""Opt-in Internet: leitor Gateway em página real pequena e documento HTML grande."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-leitor-publico-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    gateway="user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(root/"servidor_http.py")+" --internet"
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
        endereco("https://example.com/");t.exigir("NAVEGADOR: HTTP 200 | Example Domain")
        q.tecla("ctrl+shift+r");t.exigir("NAVEGADOR: leitura preferida");t.exigir("NAVEGADOR: versão de leitura recebida")
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Example Domain")>=2)
        q.imagem("280-web-leitor-publico")
        q.tecla("ctrl+u");t.exigir("NAVEGADOR: fonte HTML aberta");q.imagem("281-web-fonte-leitura")
        q.tecla("ctrl+u");t.exigir("NAVEGADOR: fonte HTML fechada")
        q.tecla("ctrl+shift+r");t.exigir("NAVEGADOR: leitura automática")
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Example Domain")>=3)
        endereco("https://www.rfc-editor.org/rfc/rfc9110.html")
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: versão de leitura recebida")>=2,30)
        t.aguardar(lambda:"NAVEGADOR: HTTP 200 | RFC 9110" in t.ler_serial(),30)
        q.imagem("282-web-rfc-leitor")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK leitura pública real: opt-in, fonte rotulada, saída, documento grande automaticamente reduzido.")
