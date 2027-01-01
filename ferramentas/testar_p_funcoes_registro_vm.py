#!/usr/bin/env python3
"""Funções que recebem e retornam registros por valor."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-funcoes-registro-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo funcoes-registro");t.exigir("Exemplo criado: /exemplo-funcoes-registro.lp");q.imagem("169-p-funcoes-registro")
        q.tecla("f7");t.exigir("P FUNCOES REGISTRO: 42 | 7");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /registro-sem-retorno.lp");q.digitar("registro dado{inteiro n;}funcao dado f(){dado d;}inicio(){dado a=f();}")
        q.tecla("f7");t.exigir("Falha: Função de registro terminou sem retorno")
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n");q.imagem("170-p-funcoes-registro-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P funções de registro na VM: argumento por valor, retorno e falha sem retorno explícito.")
