#!/usr/bin/env python3
"""Favoritos da aplicação, persistência e proteção de arquivos no disco temporário."""
import pathlib,subprocess,sys,tempfile,os
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-fav-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    def ligar():
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {root/'servidor_http.py'}","-device","rtl8139,netdev=rede","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
            t.exigir("ARQUIVOS: disco virtual montado");t.exigir("DHCP: ACK, IPv4")
            return vm,q
        except Exception:
            vm.terminate();vm.communicate(timeout=4);raise
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    for fase in (1,2,3):
        vm,q=ligar()
        try:
            q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
            if fase==1:
                q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Guia Furya")
                q.tecla("f7");q.tecla("a");t.exigir("NAVEGADOR: favorito salvo")
                q.tecla("a");q.imagem("75-web-favoritos")
                assert t.ler_serial().count("NAVEGADOR: favorito salvo")==1
            elif fase==2:
                q.tecla("f7");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Guia Furya")
                q.tecla("f7");q.tecla("delete");t.exigir("NAVEGADOR: favorito removido")
            else:
                q.tecla("f7");q.tecla("ret");q.imagem("76-web-favoritos-vazios")
                assert "NAVEGADOR: HTTP 200 | Guia Furya" not in t.ler_serial()
            assert q.enviar("query-status")["running"]
        except Exception:print(t.ler_serial(),file=sys.stderr);raise
        finally:fechar(vm,q)
    print("OK favoritos: gravação explícita, duplicata recusada, persistência após reinício e remoção persistente.")
