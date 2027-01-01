#!/usr/bin/env python3
"""Superfície gráfica P, pixels, tecla e isolamento por PID."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-grafico-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo grafico-p");t.exigir("Exemplo criado: /exemplo-grafico-p.lp")
        q.tecla("f7");t.exigir("GRÁFICO: superfície P privada PID 1");q.imagem("243-p-grafico")
        dados=(t.SAIDA/"243-p-grafico.ppm").read_bytes();assert dados.count(bytes((95,241,190)))>1000
        q.tecla("f1");q.comando("editor /bloqueio.lp")
        fonte='inicio(){exibir(grafico_abrir());exibir(" | ");exibir(grafico_retangulo(0,0,10,10,0));retorne 0;}'
        for c in fonte:
            if c==",":q.tecla("comma")
            else:q.digitar(c)
        q.tecla("f7");t.exigir("-16 | -13");t.exigir("[P 2] Retorno: 0")
        q.tecla("f10");q.imagem("244-p-grafico-isolado");q.tecla("ret")
        t.exigir("P GRAFICO tecla: 10");t.exigir("[P 1] Retorno: 0")
        q.tecla("f1");q.comando("imprimir grafico ativo");t.exigir("\ngrafico ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P gráfico: canvas real, RGB, texto, tecla, isolamento de PID e terminal.")
