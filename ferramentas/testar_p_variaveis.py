#!/usr/bin/env python3
"""Inspeção de variáveis tipadas da VM por escopo e PC."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-variaveis-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /variaveis.lp")
        q.digitar('funcao inteiro soma(inteiro n) {\ninteiro z=n+1;\nexibir(z);\nretorne z;\n}\ninicio(){\ninteiro n=9;\nreal r=1.25;\ncadeia s="ola"+" mundo";\nlogico b=verdadeiro;\ninteiro v[2];\nse(b){\ninteiro n=3;\nexibir(n);\n}\ninteiro x=soma(n);\nexibir(x);\nretorne 0;\n}')
        q.tecla("ctrl+d");t.exigir("[P 1] DEP: pausado")
        q.comando("dep-ponto 1 14");t.exigir("DEP: ponto registrado.")
        q.comando("dep-ponto 1 3")
        q.comando("dep-ponto 1 17")
        q.comando("dep-continuar 1");t.exigir("DEP: ponto de parada atingido.")
        q.comando("dep-vars 1");t.exigir("n : inteiro = 3");t.exigir('s : cadeia = "ola mundo"');t.exigir("r : real = 1.25");t.exigir("b : logico = verdadeiro");t.exigir("v : inteiro[] = [2 células]")
        assert "n : inteiro = 9" not in t.ler_serial()
        q.imagem("182-p-variaveis")
        q.comando("dep-valor 1 x");t.exigir("DEP: variável fora do escopo")
        q.comando("dep-continuar 1");t.aguardar(lambda:t.ler_serial().count("DEP: ponto de parada atingido.")==2)
        q.comando("dep-vars 1");t.exigir("z : inteiro = 10");t.exigir("n : inteiro = 9")
        q.comando("dep-valor 1 s");t.aguardar(lambda:t.ler_serial().count("DEP: variável fora do escopo")==2)
        q.comando("dep-continuar 1");t.aguardar(lambda:t.ler_serial().count("DEP: ponto de parada atingido.")==3)
        q.comando("dep-vars 1");t.exigir("x : inteiro = 10")
        q.comando("dep-valor 1 z");t.aguardar(lambda:t.ler_serial().count("DEP: variável fora do escopo")==3)
        q.comando("dep-continuar 1");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /movido.lp")
        q.digitar('inicio(){\ncadeia a="ola"+" p";\ncadeia b=mover a;\nexibir(b);\nretorne 0;\n}')
        q.tecla("ctrl+d");t.exigir("[P 2] DEP: pausado")
        q.comando("dep-ponto 2 4");q.comando("dep-continuar 2");t.aguardar(lambda:t.ler_serial().count("DEP: ponto de parada atingido.")==4)
        q.comando("dep-vars 2");t.exigir("a : cadeia = <movido>");t.exigir('b : cadeia = "ola p"')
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
    print("OK P variáveis: tipos reais, escopo, sombreamento, parâmetro, cadeia dinâmica, agregado, retorno e posse movida.")
