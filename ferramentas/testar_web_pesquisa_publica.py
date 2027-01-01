#!/usr/bin/env python3
"""Opt-in busca pública explícita e alternativa Wikipédia no Furya Web."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-pesquisa-publica-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    gateway="user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(root/"servidor_http.py")+" --internet"
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",gateway,"-device","rtl8139,netdev=rede","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        q.tecla("ctrl+k");q.digitar("linguagem c")
        q.imagem("284-web-pesquisa-termo")
        # Digitar e editar não navega até confirmação Enter.
        assert "NAVEGADOR: pesquisa DuckDuckGo" not in t.ler_serial()
        q.tecla("ret");t.exigir("NAVEGADOR: pesquisa DuckDuckGo")
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP ")>=2,25)
        print(t.ler_serial().split("NAVEGADOR: HTTP ")[-1].splitlines()[0])
        q.imagem("285-web-pesquisa-ddg")
        q.tecla("tab");q.tecla("ret")
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP ")>=3,30)
        q.imagem("289-web-resultado-aberto")
        q.tecla("ctrl+l");q.tecla("shift+slash");q.digitar("w linguagem c");q.tecla("ret");t.exigir("NAVEGADOR: pesquisa Wikipédia")
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP ")>=4,25)
        print(t.ler_serial().split("NAVEGADOR: HTTP ")[-1].splitlines()[0])
        q.imagem("286-web-pesquisa-wiki")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK pesquisa pública: entrada aguarda Enter, consulta online e alternativa Wikipédia.")
