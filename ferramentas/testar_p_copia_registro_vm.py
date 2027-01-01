#!/usr/bin/env python3
"""Cópia por valor de registros da VM no editor."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-copia-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo copia");t.exigir("Exemplo criado: /exemplo-copia.lp");q.imagem("160-p-copia-editor")
        q.tecla("f7");t.exigir("P COPIA: Furya | 42");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /copia-erro.lp");q.digitar("registro d{inteiro n;}inicio(){d a[2][2];a[0][0]=a[1][-1];}")
        q.tecla("f7");t.exigir("Falha: Índice fora do vetor")
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n");q.imagem("161-p-copia-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P cópia VM: inicialização e atribuição, independência, índice inválido e recuperação.")
