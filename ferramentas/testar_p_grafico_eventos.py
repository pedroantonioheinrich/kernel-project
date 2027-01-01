#!/usr/bin/env python3
"""Desenho de linhas/círculos e clique na superfície P."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-grafico-eventos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo grafico-eventos");t.exigir("Exemplo criado: /exemplo-grafico-eventos.lp")
        q.tecla("f7");t.exigir("GRÁFICO: superfície P privada PID 1");q.imagem("245-p-grafico-eventos")
        dados=(t.SAIDA/"245-p-grafico-eventos.ppm").read_bytes()
        assert dados.count(bytes((112,191,220)))>100 and dados.count(bytes((255,204,99)))>50
        q.mover(0,19);q.botao(True);q.botao(False)
        t.exigir("P clique OK");t.exigir("[P 1] Retorno: 0");q.imagem("246-p-grafico-clique")
        dados2=(t.SAIDA/"246-p-grafico-clique.ppm").read_bytes();assert dados2.count(bytes((95,241,190)))>dados.count(bytes((95,241,190)))+10000
        q.tecla("f1");q.comando("imprimir clique ativo");t.exigir("\nclique ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P gráfico eventos: linhas/círculo, pixels, clique escalado e redesenho real.")
