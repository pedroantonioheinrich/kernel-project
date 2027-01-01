#!/usr/bin/env python3
"""Imagens raster HTTP reais, clique e preservação entre abas; imagens inválidas recusadas."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-imagens-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    def ligar(internet=False):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        opts=["-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}"+(" --internet" if internet else ""),"-device","rtl8139,netdev=rede,id=placa"]
        vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std",*opts,"-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web");return vm,q
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    def endereco(q,u):
        q.tecla("ctrl+l")
        for trecho in u.split(":")[:-1]:q.digitar(trecho);q.tecla("shift+semicolon")
        q.digitar(u.split(":")[-1]);q.tecla("ret")
    vm,q=ligar()
    try:
        endereco(q,"/galeria");t.exigir("NAVEGADOR: HTTP 200 | Galeria Furya");q.imagem("118-web-galeria")
        q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Imagem PPM");t.exigir("NAVEGADOR: imagem 96x64");q.imagem("119-web-imagem")
        q.tecla("ctrl+t");q.digitar("/sobre");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Sobre o Furya OS")
        q.tecla("ctrl+tab");q.imagem("120-web-imagem-retida")
        q.tecla("backspace");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: HTTP 200 | Galeria Furya")==2)
        q.tecla("tab");q.tecla("tab");q.tecla("ret")
        t.exigir("NAVEGADOR: Imagem HTTP inválida ou acima dos limites.")
        q.tecla("f1");q.comando("imprimir sistema ativo");t.exigir("\nsistema ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    print("OK Furya Web imagens: HTML com alt clicável, pixels PPM, retenção por aba, rejeição de imagem inválida.")
    if "--internet" in sys.argv:
        vm,q=ligar(True)
        try:
            endereco(q,"https://httpbin.org/image/png")
            t.aguardar(lambda:"NAVEGADOR: HTTP 200 | Imagem PPM" in t.ler_serial(),limite=25)
            t.exigir("NAVEGADOR: imagem ");q.imagem("121-web-imagem-https")
            assert q.enviar("query-status")["running"]
        except Exception:print(t.ler_serial(),file=sys.stderr);raise
        finally:fechar(vm,q)
        print("OK imagem pública HTTPS: PNG convertido no gateway, PPM exibido no Furya OS.")
