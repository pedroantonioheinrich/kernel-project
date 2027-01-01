#!/usr/bin/env python3
"""Navegação por símbolos P no editor: fonte em memória, comentários, refinamentos."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-simbolos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /simbolos.lp")
        q.digitar('/* funcao inteiro falso() {} */\nregistro dado {inteiro valor;}\nfuncao inteiro{1..12} mes(inteiro n){retorne n;}\nfuncao inteiro dobro(inteiro n){retorne n*2;}\n// funcao inteiro fantasma() {}\ninicio(){\nexibir("funcao inteiro sombra");\nexibir(mes(5));\n}')
        q.tecla("ctrl+shift+o");t.exigir("EDITOR: símbolos 4")
        q.imagem("189-ide-simbolos")
        q.digitar("mes");q.tecla("ret");t.exigir("EDITOR: símbolo mes linha 3")
        q.tecla("ctrl+shift+o");q.digitar("dobro");q.tecla("ret");t.exigir("EDITOR: símbolo dobro linha 4")
        q.tecla("ctrl+shift+o");q.digitar("fantasma");q.tecla("ret");q.tecla("esc")
        assert "EDITOR: símbolo fantasma" not in t.ler_serial()
        q.tecla("ctrl+shift+p");q.digitar("simbolos");q.tecla("ret");t.exigir("EDITOR: paleta Símbolos do arquivo")
        q.digitar("entrada");q.tecla("ret");t.exigir("EDITOR: símbolo inicio linha 6")
        q.tecla("ctrl+shift+o");q.tecla("ctrl+p");q.tecla("esc")
        q.tecla("f7");t.exigir("[P 1] Retorno: 0")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code símbolos: pesquisa, saltos, comentários, texto, refinamento, paleta, troca de modo e execução.")
