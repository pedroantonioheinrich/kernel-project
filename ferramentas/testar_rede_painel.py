#!/usr/bin/env python3
"""Diagnóstico local e clique real no desktop; sem GET automático."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-rede-painel-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    for ativo in (False,True):
        qmp=str(pasta/("qmp-"+str(ativo)));t.SERIAL.unlink(missing_ok=True)
        rede=["-netdev","user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(root/"servidor_http.py"),"-device","rtl8139,netdev=rede"] if ativo else ["-nic","none"]
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std",*rede,"-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
            if ativo:t.exigir("DHCP: ACK, IPv4")
            q.tecla("f12");t.exigir("DESKTOP: área de trabalho visível")
            q.mover(0,130);q.botao(True);q.botao(False)
            t.exigir("NAVEGADOR: diagnóstico de rede interno")
            assert "NAVEGADOR: GET" not in t.ler_serial()
            q.imagem("291-rede-painel-ativo" if ativo else "290-rede-painel-offline")
            q.tecla("f5");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: diagnóstico de rede interno")==2)
            assert "NAVEGADOR: GET" not in t.ler_serial()
            if ativo:
                q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: GET http://10.0.2.100:8080/web")
                t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
            assert q.enviar("query-status")["running"]
        except Exception:print(t.ler_serial(),file=sys.stderr);raise
        finally:
            if q:
                try:q.enviar("quit")
                except Exception:pass
                q.fechar()
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=4)
    print("OK painel rede: offline e DHCP real, diagnóstico local atualizado, GET apenas em link explícito.")
