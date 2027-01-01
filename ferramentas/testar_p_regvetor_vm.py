#!/usr/bin/env python3
"""Vetores de registros no Furya Code, entrada tipada e limites."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-regvetor-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo regvetor");t.exigir("Exemplo criado: /exemplo-regvetor.lp");q.imagem("144-p-regvetor-editor")
        q.tecla("f7");t.exigir("P GRUPO: Furya OS | soma=42");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /campler.lp");q.digitar("registro pessoa{cadeia nome;real nota;}inicio(){pessoa p[2];ler(p[1].nome);ler(p[1].nota);exibir(p[1].nome);exibir(p[1].nota);retorne 0;}")
        q.tecla("f7");t.exigir("[P 2] Entrada solicitada.");q.comando("pedro")
        t.aguardar(lambda:t.ler_serial().count("[P 2] Entrada solicitada.")==2)
        q.comando("8.5");t.exigir("pedro8.5\n[P 2] Retorno: 0")
        q.comando("editor /campbad.lp");q.digitar("registro pessoa{inteiro idade;}inicio(){pessoa p[2];ler(p[2].idade);}")
        q.tecla("f7");t.exigir("Falha: Índice fora do vetor");assert "[P 3] Entrada solicitada." not in t.ler_serial()
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n");q.imagem("145-p-regvetor-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P vetores de registros VM: dados, real/console, índice inválido antes de entrada e recuperação.")
