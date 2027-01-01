#!/usr/bin/env python3
"""Globais privadas por processo e efeito estado na VM P."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-globais-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo globais");t.exigir("Exemplo criado: /exemplo-globais.lp");q.imagem("194-p-globais")
        q.tecla("f7");t.exigir("Blood tests: 1 passaram, 0 falharam.");t.exigir("Furya OS | GLOBAL: 42");t.exigir("[P 1] Retorno: 0")
        q.comando("depurar /exemplo-globais.lp");t.exigir("[P 2] DEP: pausado")
        q.comando("dep-ponto 2 10");t.exigir("DEP: ponto registrado.")
        q.comando("dep-continuar 2");t.exigir("DEP: ponto de parada atingido.")
        q.comando("dep-vars 2");t.exigir("global contador : inteiro = 40");t.exigir('global nome : cadeia = "Furya OS"')
        q.imagem("195-p-globais-depurador")
        q.comando("dep-remover-ponto 2 10");t.exigir("DEP: ponto removido.")
        q.comando("dep-continuar 2");t.exigir("[P 2] Retorno: 0")
        q.comando("editor /global-erro.lp");q.digitar("inteiro x=1;funcao vazio f() efeitos nenhum{x=2;}inicio(){}")
        q.tecla("ctrl+j");t.exigir("EFX001: efeito(s) não declarado(s) em f: estado")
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
    print("OK P globais VM: inicialização, estado de função, blood test isolado, cadeia dinâmica, inspeção e diagnóstico.")
