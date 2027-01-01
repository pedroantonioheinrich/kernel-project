#!/usr/bin/env python3
"""Globais de módulos com inicialização ordenada, estado e diagnóstico."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-globais-modulos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("pasta /modglob");t.exigir("Pasta criada.")
        def fonte(nome,conteudo):
            q.tecla("f1");q.comando("editor /modglob/"+nome);q.digitar(conteudo);q.tecla("f5");q.tecla("f1")
        fonte("base.lp","constante inteiro base=40;")
        fonte("util.lp",'usar "base.lp";inteiro contador=base+1;funcao inteiro inc() efeitos estado{contador+=1;retorne contador;}')
        fonte("main.lp",'usar "util.lp";inicio(){exibir("modulos ");exibir(inc());retorne 0;}')
        q.comando("p /modglob/main.lp");t.exigir("modulos 42");t.exigir("[P 1] Retorno: 0")
        q.comando("p /modglob/main.lp");t.exigir("[P 2] Retorno: 0")
        t.aguardar(lambda:t.ler_serial().count("modulos 42")>=2)
        q.imagem("215-p-globais-modulos")
        fonte("erro.lp","\ninteiro x=y;")
        fonte("errmain.lp",'usar "erro.lp";inteiro y=2;inicio(){}')
        q.comando("p --verificar /modglob/errmain.lp");t.exigir("P: /modglob/erro.lp:2:")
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
    print("OK P globais de módulos: dependências em ordem, dois processos isolados e diagnóstico no módulo.")
