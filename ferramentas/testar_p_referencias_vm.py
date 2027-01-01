#!/usr/bin/env python3
"""Referências locais de 1 e 2 níveis na VM P."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-referencias-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo referencias");t.exigir("Exemplo criado: /exemplo-referencias.lp");q.imagem("190-p-referencias")
        q.tecla("f7");t.exigir("P REF: 42");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /ref-vida.lp");q.digitar("inicio(){inteiro x=0;inteiro* p=&x;{inteiro y=1;p=&y;}}")
        q.tecla("ctrl+j");t.exigir("PTR003: referência não pode sobreviver ao alvo")
        q.tecla("f1");q.comando("editor /ref-escapa.lp");q.digitar("inicio(){inteiro x=0;inteiro* p=&x;retorne p;}")
        q.tecla("ctrl+j");t.exigir("PTR005: use desreferência")
        q.tecla("f1");q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK referências P: desreferência local, endereço de referência, retorno de valor, fuga recusada e compilador ativo.")
