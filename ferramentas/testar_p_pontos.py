#!/usr/bin/env python3
"""Pontos de parada reais em linhas de bytecode P."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-pontos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /pontos.lp")
        q.digitar("inicio(){\ninteiro x=0;\nenquanto(x<2){\nexibir(x);\nx=x+1;\n}\nretorne 0;\n}")
        q.tecla("ctrl+d");t.exigir("[P 1] DEP: pausado")
        q.comando("dep-ponto 1 4");t.exigir("DEP: ponto registrado.")
        q.comando("dep-ponto 1 4");t.exigir("DEP: ponto já existe.")
        q.comando("dep-ponto 1 999");t.exigir("DEP: ponto inválido")
        q.comando("dep-ponto 1 5 /pontos.lp");t.aguardar(lambda:t.ler_serial().count("DEP: ponto registrado.")==2)
        q.comando("dep-pontos 1");t.exigir("/pontos.lp:4");t.exigir("/pontos.lp:5");t.exigir("Total: 2")
        q.comando("dep-remover-ponto 1 5");t.exigir("DEP: ponto removido.")
        q.comando("dep-continuar 1");t.exigir("DEP: ponto de parada atingido.")
        t.exigir("linha 4:")
        assert "[P 1] Retorno: 0" not in t.ler_serial()
        q.imagem("181-p-pontos")
        q.comando("dep-continuar 1");t.aguardar(lambda:t.ler_serial().count("DEP: ponto de parada atingido.")==2)
        q.comando("dep-remover-ponto 1 4");t.aguardar(lambda:t.ler_serial().count("DEP: ponto removido.")==2)
        q.comando("dep-continuar 1");t.exigir("[P 1] Retorno: 0")
        assert t.ler_serial().count("DEP: ponto de parada atingido.")==2
        q.comando("depurar /pontos.lp");t.exigir("[P 2] DEP: pausado")
        q.comando("dep-pontos 2");t.exigir("Total: 0")
        q.comando("dep-continuar 2");t.exigir("[P 2] Retorno: 0")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P pontos: criação, duplicata, validação, unidade, remoção, pausa em cada entrada da linha, retomada e isolamento por processo.")
