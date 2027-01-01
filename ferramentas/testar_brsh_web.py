#!/usr/bin/env python3
"""BRSH abre navegador e pesquisa explícita sem GET inicial indevido."""
import os,pathlib,subprocess,sys,tempfile,time,re
import testar as t
root=pathlib.Path(__file__).resolve().parent
online=len(sys.argv)>2 and sys.argv[2]=="--internet"
with tempfile.TemporaryDirectory(prefix="teste-brsh-web-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    gateway="user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(root/"servidor_http.py")+(" --internet" if online else "")
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",gateway,"-device","rtl8139,netdev=rede","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        def cmd(s):
            q.tecla("f1")
            for c in s:
                if c==":":q.tecla("shift+semicolon")
                else:q.digitar(c)
            q.tecla("ret")
        cmd("navegador --rede");t.exigir("NAVEGADOR: diagnóstico de rede interno")
        assert "NAVEGADOR: GET" not in t.ler_serial()
        cmd("navegador http://10.0.2.100:8080/guia");t.exigir("NAVEGADOR: HTTP 200 | Guia Furya")
        cmd("navegador --direto http://127.0.0.1/");t.exigir("HTTP direto: somente IPv4/domínio público")
        assert "NAVEGADOR: GET HTTP direto público" not in t.ler_serial()
        cmd("navegador --pesquisar linguagem c");t.exigir("NAVEGADOR: pesquisa DuckDuckGo")
        if online:t.aguardar(lambda:re.search(r"NAVEGADOR: HTTP 200 \| .*DuckDuckGo",t.ler_serial().split("NAVEGADOR: GET gateway público")[-1]) is not None,30)
        else:t.exigir("NAVEGADOR: HTTP 403")
        q.imagem("340-brsh-pesquisa-publica" if online else "340-brsh-pesquisa-bloqueada")
        cmd("navegador --wiki linguagem c");t.exigir("NAVEGADOR: pesquisa Wikipédia")
        if online:t.aguardar(lambda:re.search(r"NAVEGADOR: HTTP 200 \| .*Wikipédia",t.ler_serial().split("NAVEGADOR: GET gateway público")[-1]) is not None,30)
        else:t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 403")==2,20)
        q.imagem("341-brsh-wiki-publica" if online else "341-brsh-wiki-bloqueada")
        cmd("imprimir terminal ativo");t.exigir("\nterminal ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH Web: abertura explícita, rede local, URL, bloqueio privado, buscas "+("públicas" if online else "bloqueadas em laboratório")+".")
