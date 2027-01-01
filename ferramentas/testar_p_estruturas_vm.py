#!/usr/bin/env python3
"""Registros aninhados e matrizes no Furya Code, entrada e limites."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-estruturas-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo estruturas");t.exigir("Exemplo criado: /exemplo-estruturas.lp");q.imagem("155-p-estruturas-editor")
        q.tecla("f7");t.exigir("P ESTRUTURAS: Furya | 42");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /estrutura-entrada.lp");q.digitar("registro nota{real valor;}registro dado{nota n;}inicio(){dado d[2][2];ler(d[0][1].n.valor);exibir(d[0][1].n.valor);retorne 0;}")
        q.tecla("f7");t.exigir("[P 2] Entrada solicitada.");q.comando("8.5");t.exigir("8.5\n[P 2] Retorno: 0")
        q.comando("editor /estrutura-erro.lp");q.digitar("registro nota{inteiro valor;}registro dado{nota n;}inicio(){dado d[2][2];ler(d[0][2].n.valor);}")
        q.tecla("f7");t.exigir("Falha: Índice fora do vetor");assert "[P 3] Entrada solicitada." not in t.ler_serial()
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n");q.imagem("156-p-estruturas-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P estruturas VM: registros aninhados, matrizes, entrada real e eixo inválido antes da entrada.")
