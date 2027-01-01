#!/usr/bin/env python3
"""DNS público opt-in real em QEMU; nunca abre rede no disco pessoal."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-dns-publico-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev","user,id=rede,restrict=off","-device","rtl8139,netdev=rede","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.comando("dns example.com");t.exigir("DNS: resposta A example.com = ")
        q.comando("rede");t.exigir("DNS: example.com = ");q.imagem("272-dns-publico")
        q.comando("dns localhost");t.exigir("DNS: use um domínio público")
        q.comando("ping");t.exigir("Resposta ICMP de 10.0.2.2")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK DNS público real: resolução A pela rede virtual, rejeição de nome local e ICMP preservado.")
