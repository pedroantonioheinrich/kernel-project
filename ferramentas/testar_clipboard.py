#!/usr/bin/env python3
"""Clipboard de texto virtual entre IDE, BRSH, Furya Web e Explorador."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-clipboard-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /copy.txt");q.digitar("imprimir texto compartilhado");q.tecla("f5");q.tecla("ctrl+a");q.tecla("ctrl+c")
        q.tecla("f1");q.tecla("ctrl+shift+v");t.exigir("BRSH: texto colado para edição")
        assert "\ntexto compartilhado\n" not in t.ler_serial()
        q.imagem("210-clipboard-shell")
        q.tecla("ret");t.exigir("\ntexto compartilhado\n")
        q.digitar("imprimir linha copiada");q.tecla("ctrl+shift+c");t.exigir("BRSH: linha copiada")
        q.tecla("ctrl+u");q.tecla("ctrl+v");q.tecla("ret");t.exigir("\nlinha copiada\n")
        q.comando("editor /endereco.txt");q.digitar("brfs");q.tecla("shift+semicolon");q.digitar("/copy.txt");q.tecla("ctrl+a");q.tecla("ctrl+c")
        q.tecla("f11");q.tecla("ctrl+l");q.tecla("ctrl+v");t.exigir("NAVEGADOR: texto colado sem navegar")
        assert "NAVEGADOR: BRFS /copy.txt" not in t.ler_serial()
        q.tecla("ret");t.exigir("NAVEGADOR: BRFS /copy.txt | copy.txt");q.tecla("ctrl+c");t.exigir("NAVEGADOR: texto copiado")
        q.tecla("f1");q.comando("editor /url.txt");q.tecla("ctrl+v");q.tecla("f5");q.tecla("f1");q.comando("ver /url.txt");t.exigir("\nbrfs:/copy.txt\n")
        q.tecla("f8");q.tecla("ctrl+f");q.digitar("url.txt");q.tecla("ret");t.exigir("EXPLORADOR: localizado /url.txt")
        q.tecla("ctrl+shift+c");t.exigir("EXPLORADOR: caminho copiado");q.tecla("f1");q.digitar("ver ");q.tecla("ctrl+shift+v");q.tecla("ret")
        t.aguardar(lambda:t.ler_serial().count("\nbrfs:/copy.txt\n")>=2)
        q.comando("editor /multi.txt");q.digitar("imprimir errado\nimprimir errado2");q.tecla("ctrl+a");q.tecla("ctrl+c");q.tecla("f1")
        q.tecla("ctrl+v");t.exigir("BRSH: colagem multilinha ou com controles recusada.")
        assert "\nerrado\n" not in t.ler_serial()
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya clipboard: editor/shell/web/explorador, prévia sem executar, URL, caminho e multilinha recusada.")
