#!/usr/bin/env python3
"""Inspeção de variáveis tipadas da VM por escopo e PC."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-dep-elemento-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /elementos.lp")
        q.digitar('inteiro v[3];\ncadeia m[2][2];\ninicio(){\nreal r[2];\nlogico b[2];\nv[2]=42;\nm[1][0]="furya";\nr[1]=1.25;\nb[1]=verdadeiro;\nexibir(v[2]);\nretorne 0;\n}')
        q.tecla("ctrl+d");t.exigir("[P 1] DEP: pausado")
        q.comando("dep-ponto 1 10");t.exigir("DEP: ponto registrado.")
        q.comando("dep-continuar 1");t.exigir("DEP: ponto de parada atingido.")
        q.comando("dep-elemento 1 v 2");t.exigir("global v[2] : inteiro = 42")
        q.comando("dep-elemento 1 m 1 0");t.exigir('global m[1][0] : cadeia = "furya"')
        q.comando("dep-elemento 1 r 1");t.exigir("r[1] : real = 1.25")
        q.comando("dep-elemento 1 b 1");t.exigir("b[1] : logico = verdadeiro")
        q.imagem("240-p-dep-elemento")
        q.comando("dep-elemento 1 v 3");t.exigir("DEP: elemento fora do limite")
        q.comando("dep-elemento 1 m 2 0");t.aguardar(lambda:t.ler_serial().count("DEP: elemento fora do limite")==2)
        q.comando("dep-continuar 1");t.exigir("[P 1] Retorno: 0")
        q.comando("dep-elemento 1 v 2");t.aguardar(lambda:t.ler_serial().count("DEP: elemento fora do limite")==3)
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P depurador: elementos tipados locais/globais, matriz, limites e pausa.")
