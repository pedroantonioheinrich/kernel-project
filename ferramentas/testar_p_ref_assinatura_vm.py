#!/usr/bin/env python3
"""Refinamento de argumento e retorno de funções P."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-ref-assinatura-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo ref-funcao");t.exigir("Exemplo criado: /exemplo-ref-funcao.lp");q.imagem("179-p-ref-assinatura")
        q.tecla("f7");t.exigir("P CONTRATO: mes=7 | nota=8.5");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /ref-erro.lp");q.digitar("funcao inteiro f(inteiro{1..12} n){retorne n;}inicio(){inteiro n=13;retorne f(n);}")
        q.tecla("f7");t.exigir("REF001: valor fora do intervalo refinado")
        q.comando("editor /ref-retorno.lp");q.digitar("funcao inteiro{1..12} f(inteiro n){retorne n;}inicio(){retorne f(0);}")
        q.tecla("f7");t.aguardar(lambda:t.ler_serial().count("REF001: valor fora do intervalo refinado")==2)
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK contratos P: funções com parâmetros e retorno refinados, guardas e recuperação.")
