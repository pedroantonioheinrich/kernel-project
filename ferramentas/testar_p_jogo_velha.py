#!/usr/bin/env python3
"""Jogo da velha P real, dois jogadores, reset e saída."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-jogo-velha-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo jogo-velha");t.exigir("Exemplo criado: /exemplo-jogo-velha.lp")
        q.tecla("f7");t.exigir("GRÁFICO: superfície P privada PID 1");time.sleep(.8);q.imagem("247-p-jogo-velha")
        cx,cy=400,300
        def clicar(x,y):
            global cx,cy
            q.mover(x-cx,y-cy);cx,cy=x,y;q.botao(True);time.sleep(.35);q.botao(False);time.sleep(.35)
        def casa(i,j):
            antes=t.ler_serial().count("JOGO: jogada ");clicar(170+j*100,249+i*100)
            t.aguardar(lambda:t.ler_serial().count("JOGO: jogada ")>antes)
        for i,j in [(0,0),(1,0),(0,1),(1,1),(0,2)]:casa(i,j)
        t.exigir("JOGO: X venceu");time.sleep(.8);q.imagem("248-p-jogo-velha-x")
        clicar(570,439);t.exigir("JOGO: reiniciado");time.sleep(.6)
        for i,j in [(0,0),(0,2),(0,1),(1,1),(1,0),(2,0)]:casa(i,j)
        t.exigir("JOGO: O venceu");time.sleep(.8);q.imagem("249-p-jogo-velha-o")
        q.tecla("q");t.exigir("JOGO: encerrado");t.exigir("[P 1] Retorno: 0")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK jogo da velha P: cliques reais, X vence, reinício, O vence e saída.")
