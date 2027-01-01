#!/usr/bin/env python3
"""LinguagemP VM: entrada nativa cooperativa, cancelamento e exclusividade."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-vm-entrada-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /ler.lp");t.exigir("JANELA: Editor")
        q.digitar('inicio(){\ncadeia nome;inteiro idade;logico ativo;\nexibir("vm nome");ler(nome);\nexibir("vm idade");ler(idade);\nexibir("vm ativo");ler(ativo);\nexibir("vm dados ");exibir(nome);exibir(" | ");exibir(idade);exibir(" | ");exibir(ativo);retorne 0;}')
        def aguardar_entrada(n):t.aguardar(lambda:t.ler_serial().count("[P 1] Entrada solicitada.")>=n,30)
        q.tecla("f7");aguardar_entrada(1)
        q.tecla("f3");t.exigir("JANELA: Calculadora");q.digitar("999");q.tecla("f1")
        q.digitar("pedro heinrich");q.imagem("107-p-vm-entrada");q.tecla("ret")
        t.exigir("vm idade");aguardar_entrada(2);q.comando("abc");t.exigir("[P 1] Valor inválido.");aguardar_entrada(3)
        q.comando("-2147483648");t.exigir("vm ativo");aguardar_entrada(4);q.comando("sim")
        t.aguardar(lambda:t.ler_serial().count("[P 1] Valor inválido.")==2);aguardar_entrada(5)
        q.comando("verdadeiro");t.exigir("vm dados pedro heinrich | -2147483648 | 1");t.exigir("[P 1] Retorno: 0")
        q.digitar("executar /ler.lp; aguardar ");q.tecla("shift+4");q.tecla("shift+1");q.tecla("ret")
        t.exigir("[P 2] Entrada solicitada.");q.tecla("esc")
        t.exigir("[P 2] Entrada cancelada, retorno 130");t.exigir("BRSH: trabalho P:2 finalizado, status 130.")
        q.comando("editor /duplo.lp");q.digitar('inicio(){cadeia nome;ler(nome);exibir(nome);retorne 0;}');q.tecla("f5");q.tecla("f1")
        q.comando("executar /duplo.lp; executar /duplo.lp")
        t.exigir("[P 3] Entrada solicitada.");q.comando("primeiro")
        t.exigir("\nprimeiro\n");t.exigir("[P 3] Retorno: 0");t.exigir("[P 4] Entrada solicitada.")
        q.comando("segundo");t.exigir("\nsegundo\n");t.exigir("[P 4] Retorno: 0")
        q.comando("imprimir terminal ativo");t.exigir("\nterminal ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P VM: entrada de cadeia, inteiro e lógico, validação, foco, cancelamento, espera e exclusividade.")
