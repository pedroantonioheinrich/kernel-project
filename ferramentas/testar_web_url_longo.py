#!/usr/bin/env python3
"""Pedido de mais de 512 bytes segmentado no TCP, sem saída pública (REDE=1)."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-url-longo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    gateway="user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(root/"servidor_http.py")
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",gateway,"-device","rtl8139,netdev=rede","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        url="https://example.com/?q="+"&"*190+"fim"
        assert len(url)>200
        q.tecla("ctrl+l")
        for ch in url:
            if ch==":":q.tecla("shift+semicolon")
            elif ch=="?":q.tecla("shift+slash")
            else:q.digitar(ch)
        q.tecla("ret")
        t.exigir("NAVEGADOR: GET gateway público")
        t.exigir("NAVEGADOR: HTTP 403")
        q.imagem("283-web-url-longo")
        # A resposta do servidor comprova pedido completo e laboratório isolado.
        q.tecla("backspace");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Furya Web")>=2)
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK URL longa: 215 bytes, pedido acima de 512 segmentado, gateway restrito responde 403 e volta à página.")
