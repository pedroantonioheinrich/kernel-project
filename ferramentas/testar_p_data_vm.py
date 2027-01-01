#!/usr/bin/env python3
"""Data e hora RTC real na VM P, efeito e teste simulado."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-data-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-rtc","base=2027-01-01T12:00:00,clock=vm","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /data.lp")
        fonte='blood test mock{prover relogio=90061000;afirmar(data_hora()=="1970-01-02 01:01:01");}inicio(){exibir(data_hora());retorne 0;}'
        for c in fonte:
            if c==":":q.tecla("shift+semicolon")
            else:q.digitar(c)
        q.tecla("f7");t.exigir("Blood tests: 1 passaram, 0 falharam.");t.exigir("2027-01-01 12:00:");t.exigir("[P 1] Retorno: 0")
        q.imagem("201-p-data-hora")
        q.comando("editor /data-erro.lp");q.digitar("funcao cadeia f() efeitos nenhum{retorne data_hora();}inicio(){}")
        q.tecla("ctrl+j");t.exigir("EFX001: efeito(s) não declarado(s) em f: relogio")
        q.tecla("f1");q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P data_hora VM: hora RTC fixada, cadeia, blood mock, efeito e diagnóstico.")
