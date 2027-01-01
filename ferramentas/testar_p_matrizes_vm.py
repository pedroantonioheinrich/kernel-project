#!/usr/bin/env python3
"""Matrizes nativas P e entrada de elementos, em QEMU."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-matrizes-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo matrizes");t.exigir("Exemplo criado: /exemplo-matrizes.lp");q.imagem("108-p-matrizes-editor")
        q.tecla("f7");t.exigir("P MATRIZ: Furya OS | soma=42 | ativo=1");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /matrizler.lp");q.digitar("inicio(){inteiro m[2][2];ler(m[1][1]);exibir(m[1][1]);retorne 0;}")
        q.tecla("f7");t.exigir("[P 2] Entrada solicitada.");q.comando("42")
        t.exigir("42\n[P 2] Retorno: 0")
        q.comando("editor /matrizerro.lp");q.digitar("inicio(){inteiro m[2][2];ler(m[0][2]);retorne 0;}")
        q.tecla("f7");t.exigir("[P 3] Falha: Índice fora da matriz")
        assert "[P 3] Entrada solicitada." not in t.ler_serial()
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n")
        q.imagem("109-p-matrizes-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P VM matrizes: dados, cadeia, lógico, ler elemento, limites antes da entrada e compilador ativo.")
