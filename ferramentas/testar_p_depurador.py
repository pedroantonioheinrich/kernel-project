#!/usr/bin/env python3
"""Depuração cooperativa P via BRSH e Furya Code."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-depurador-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /debug.lp")
        q.digitar("inicio(){\ninteiro x=40;\nx=x+2;\nexibir(x);\nretorne 0;\n}")
        q.tecla("ctrl+d");t.exigir("[P 1] DEP: pausado")
        t.exigir("| passos 0")
        q.comando("programas");t.exigir("1 | Pausado DEP")
        q.comando("dep-passo 1");t.exigir("| passos 1")
        q.comando("dep-linha 1");t.aguardar(lambda:t.ler_serial().count("[P 1] DEP: pausado")>=3)
        q.comando("dep-local 1 0");t.exigir("DEP: célula 0 = 40 (valor bruto)")
        q.imagem("164-p-depurador")
        q.digitar("aguardar p");q.tecla("shift+semicolon");q.digitar("1");q.tecla("ret");t.exigir("Programa P pausado")
        q.comando("dep-continuar 1");t.exigir("DEP: execução normal retomada.");t.exigir("42\n[P 1] Retorno: 0")
        q.comando("editor /debug-espera.lp");q.digitar("inicio(){\nesperar(50);\nexibir(7);\nretorne 0;\n}");q.tecla("ctrl+d");t.exigir("[P 2] DEP: pausado")
        q.comando("dep-linha 2");t.exigir("operação pendente")
        q.comando("dep-estado 2");t.aguardar(lambda:t.ler_serial().count("[P 2] DEP: pausado")>=3)
        assert "[P 2] Retorno: 0" not in t.ler_serial()
        q.comando("dep-continuar 2");t.exigir("[P 2] Retorno: 0")
        q.comando("depurar /debug.lp");t.exigir("[P 3] DEP: pausado")
        q.comando("parar 3");t.exigir("Programa parado.")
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
    print("OK P depuração: pausa inicial, passo, linha, célula, espera cooperativa, retomar e parar.")
