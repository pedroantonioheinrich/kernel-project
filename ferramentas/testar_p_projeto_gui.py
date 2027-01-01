#!/usr/bin/env python3
"""Projeto gráfico modular P construído e executado no guest."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-projeto-gui-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo --listar");t.exigir("Exemplos reais da Linguagem P:");t.exigir("jogo-velha");t.exigir("grafico-eventos")
        q.comando("p --novo-gui /minha-ui");t.exigir("P: projeto criado: /minha-ui")
        q.comando("p --verificar /minha-ui/principal.lp");t.exigir("P: fonte verificado: /minha-ui/principal.lp")
        q.comando("p /minha-ui/principal.lp");t.exigir("GRÁFICO: superfície P privada PID 1");q.imagem("250-p-projeto-gui")
        q.mover(0,19);q.botao(True);q.botao(False);t.exigir("GUI: clique 1");q.imagem("251-p-projeto-gui-clique")
        before=(t.SAIDA/"250-p-projeto-gui.ppm").read_bytes()
        after=(t.SAIDA/"251-p-projeto-gui-clique.ppm").read_bytes()
        assert before!=after
        q.tecla("q");t.exigir("[P 1] Retorno: 0")
        q.tecla("f1");q.comando("p --novo-gui /minha-ui");t.exigir("P --NOVO exige pasta inexistente")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK projeto GUI P: catálogo real, criação modular, verificação, clique, saída e proteção de destino.")
