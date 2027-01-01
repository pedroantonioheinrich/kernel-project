#!/usr/bin/env python3
"""LinguagemP VM: entrada nativa cooperativa, cancelamento e exclusividade."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-globais-entrada-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /ler-global.lp")
        q.digitar('cadeia nome;inteiro total;logico ativo;real nota;inicio(){exibir("nome");ler(nome);exibir("total");ler(total);exibir("ativo");ler(ativo);exibir("nota");ler(nota);exibir(nome);exibir(" ");exibir(total);exibir(" ");exibir(ativo);exibir(" ");exibir(nota);para(total de 1 ate 42){}exibir(" contador ");exibir(total);retorne 0;}')
        def aguardar_entrada(n):
            # A VM pode imprimir o rótulo antes de abrir o campo APP>.
            # Enviar teclas somente após a nova solicitação efetiva.
            t.aguardar(lambda:t.ler_serial().count("[P 1] Entrada solicitada.")>=n,30)
        q.tecla("f7");aguardar_entrada(1)
        q.comando("furya");t.exigir("total");aguardar_entrada(2)
        q.comando("abc");t.exigir("[P 1] Valor inválido.");aguardar_entrada(3)
        q.comando("7");t.exigir("ativo");aguardar_entrada(4)
        q.comando("verdadeiro");t.exigir("nota");aguardar_entrada(5)
        q.comando("2.5");t.exigir("furya 7 1 2.5 contador 42")
        t.exigir("[P 1] Retorno: 0");q.imagem("219-p-global-entrada")
        q.comando("p /ler-global.lp");t.exigir("[P 2] Entrada solicitada.");q.tecla("esc");t.exigir("[P 2] Entrada cancelada, retorno 130")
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
    print("OK P globais: ler todos os tipos escalares, entrada inválida/cancelamento e para global.")
