#!/usr/bin/env python3
"""Escolha nativa compilada diretamente no Furya Code."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-escolha-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo escolha");t.exigir("Exemplo criado: /exemplo-escolha.lp")
        q.tecla("ctrl+j");t.exigir("EDITOR: verificacao P sem erros");q.imagem("134-p-escolha-editor")
        q.tecla("f7");t.exigir("P ESCOLHA: 42");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /escerr.lp")
        q.digitar("inicio(){escolha(1){caso 1");q.tecla("shift+semicolon");q.digitar("retorne 1;caso 1");q.tecla("shift+semicolon");q.digitar("retorne 2;}}")
        q.tecla("ctrl+j");t.exigir("EDITOR: diagnostico P: Caso repetido")
        q.tecla("f7");t.exigir("Compilação P: Caso repetido")
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n")
        q.imagem("135-p-escolha-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P escolha VM: exemplo nativo, saída 42, caso repetido recusado e compilador ativo.")
