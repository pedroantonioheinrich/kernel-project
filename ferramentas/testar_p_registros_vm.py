#!/usr/bin/env python3
"""Registros P nativos, entrada de campo e diagnóstico, em QEMU."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-registros-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo registros");t.exigir("Exemplo criado: /exemplo-registros.lp");q.imagem("110-p-registros-editor")
        q.tecla("f7");t.exigir("P REGISTRO: Pedro | idade=38 | ativo=1 | outra=Furya");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /regler.lp");q.digitar("registro pessoa{cadeia nome;inteiro idade;}inicio(){pessoa p;ler(p.nome);ler(p.idade);exibir(p.nome);exibir(p.idade);retorne 0;}")
        q.tecla("f7");t.exigir("[P 2] Entrada solicitada.");q.comando("pedro")
        t.aguardar(lambda:t.ler_serial().count("[P 2] Entrada solicitada.")==2);q.comando("38")
        t.exigir("pedro38\n[P 2] Retorno: 0")
        q.comando("editor /regerro.lp");q.digitar("registro pessoa{inteiro idade;}inicio(){pessoa p;p.outro=1;}")
        q.tecla("f7");t.exigir("Compilação P: Campo não declarado no registro")
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n")
        q.imagem("111-p-registros-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P VM registros: dados e tipos, entrada de campo, diagnóstico e compilador ativo.")
