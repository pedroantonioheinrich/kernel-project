#!/usr/bin/env python3
"""Compilar e executar a nova sintaxe da LinguagemP no próprio Furya OS."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-fluxo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo fluxo");t.exigir("Exemplo criado: /exemplo-fluxo.lp");q.imagem("85-p-fluxo-editor")
        q.tecla("f7");t.exigir("P FLUXO: 20");t.exigir("Retorno: 0");q.imagem("86-p-fluxo-terminal")
        q.comando("editor /constante.lp");q.digitar("inicio(){constante inteiro x=1;x=5;}")
        q.tecla("f7");t.exigir("Compilação P: Constante não pode ser alterada")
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
    print("OK P nativo: exemplo original ampliado compilado no editor, saída real, validação de constantes e recuperação após erro.")
