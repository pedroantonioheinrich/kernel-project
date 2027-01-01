#!/usr/bin/env python3
"""Intervalo refinado na VM: literal, valor dinâmico e recuperação."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-refinamento-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo refinamento");t.exigir("Exemplo criado: /exemplo-refinamento.lp")
        q.tecla("ctrl+j");t.exigir("EDITOR: verificacao P sem erros");q.imagem("136-p-refinamento-editor")
        q.tecla("f7");t.exigir("P REFINAMENTO: mes=7 | nota=8.5");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /referr.lp");q.digitar("inicio(){inteiro{1..12} mes=13;}")
        q.tecla("ctrl+j");t.exigir("EDITOR: diagnostico P: REF001: valor literal fora do intervalo")
        q.tecla("f7");t.exigir("Compilação P: REF001")
        q.comando("editor /refdin.lp");q.digitar("funcao inteiro dado(){retorne 13;}inicio(){inteiro{1..12} mes=dado();exibir(mes);}")
        q.tecla("f7");t.exigir("Falha: REF001: valor fora do intervalo refinado")
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n");q.imagem("137-p-refinamento-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P refinamento VM: inteiro/real, literal recusado, valor dinâmico guardado e compilador ativo.")
