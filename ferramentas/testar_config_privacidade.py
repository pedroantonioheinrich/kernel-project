#!/usr/bin/env python3
"""Preferência de teclado virtual persistente e privacidade da prancheta."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-config-privacidade-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    def ligar():
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");return vm,q
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    vm,q=ligar()
    try:
        q.digitar("abc");q.tecla("ctrl+shift+c");t.exigir("BRSH: linha copiada");q.tecla("ctrl+u")
        q.comando("prancheta");t.exigir("Área de transferência: 3 bytes na sessão.")
        q.comando("configuracoes");t.exigir("CONFIG: painel aberto")
        q.tecla("6");t.exigir("CONFIG: transferência limpa");q.imagem("221-config-privacidade")
        q.tecla("4");t.exigir("CONFIG: teclado ABNT2");q.tecla("esc")
        q.comando("prancheta");t.exigir("Área de transferência: 0 bytes na sessão.")
        q.comando("teclado");t.exigir("Teclado ABNT2 básico.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar()
    try:
        q.comando("teclado");t.exigir("Teclado ABNT2 básico.")
        q.comando("prancheta");t.exigir("Área de transferência: 0 bytes na sessão.")
        q.comando("teclado us");t.exigir("Preferência do teclado salva.");t.exigir("Teclado US.")
        q.comando("imprimir invalido > /furya-teclado.txt")
        q.comando("teclado abnt2");t.exigir("Teclado aplicado apenas nesta sessão.")
        q.comando("ver furya-teclado.txt");t.exigir("\ninvalido\n")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar()
    try:
        q.comando("teclado");t.exigir("Teclado US.")
        q.comando("ver furya-teclado.txt");t.exigir("\ninvalido\n")
        q.digitar("abc");q.tecla("ctrl+shift+c");q.tecla("ctrl+u")
        q.comando("prancheta --limpar");t.exigir("Área de transferência limpa.")
        q.comando("prancheta");t.exigir("Área de transferência: 0 bytes na sessão.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    print("OK Furya Configurações: teclado persistente em dois boots, perfil inválido preservado e prancheta limpa pela interface e BRSH.")
