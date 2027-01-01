#!/usr/bin/env python3
"""Cadeias dinâmicas, funções e GC na VM P real do Furya OS."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-cadeias-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo cadeias");t.exigir("Exemplo criado: /exemplo-cadeias.lp");q.imagem("91-p-cadeias-ide")
        q.tecla("f7");t.exigir("P CADEIAS: Ola Pedro | Valor: 199");t.exigir("Retorno: 0");q.imagem("92-p-cadeias-terminal")
        q.comando("exemplo funcoes");t.exigir("Exemplo criado: /exemplo-funcoes.lp");q.tecla("f7");t.exigir("Fatorial de 6: 720")
        q.comando("imprimir p ativo");t.exigir("\np ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P em QEMU: cadeias dinâmicas, função tipada, concatenação, GC e recursividade.")
