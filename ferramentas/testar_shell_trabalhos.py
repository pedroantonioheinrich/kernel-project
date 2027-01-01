#!/usr/bin/env python3
"""BRSH: PID, status final, espera cooperativa e continuacao em QEMU."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-trabalhos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(cmd,msg):
            especiais={"$":"shift+4","?":"shift+slash",":":"shift+semicolon", "'":"apostrophe",",":"comma","!":"shift+1","\\":"backslash"}
            for c in cmd:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.exigir(msg)
        comando("imprimir 'inicio(){retorne 7;}' > /ret.lp","brsh> imprimir")
        comando("executar-app /ret.lp; aguardar $! || imprimir p-status-$?","\np-status-7\n")
        t.exigir("BRSH: trabalho P:1 finalizado, status 7.")
        comando("nativo ola; aguardar $! && imprimir nativo-ok","\nnativo-ok\n")
        t.exigir("BRSH: trabalho N:100 finalizado, status 0.")
        comando("nativo falha; aguardar $! || imprimir nativo-status-$?","\nnativo-status-1\n")
        comando("aguardar N:100","BRSH: trabalho N:100 finalizado, status 0.")
        comando("ler resposta; imprimir resposta-$resposta","brsh> ler resposta;")
        q.comando("pedro");t.exigir("\nresposta-pedro\n")
        comando("imprimir -e 'executar-app $1\\Naguardar $! || imprimir script-$?\\Nimprimir fim' > /job.brsh","brsh> imprimir -e")
        comando("rodar-script /job.brsh /ret.lp","\nscript-7\n");t.exigir("\nfim\n");t.exigir("BRSH: script finalizado, status 0.")
        comando("imprimir 'inicio(){sempre{}}' > /lento.lp","brsh> imprimir 'inicio(){sempre{}}'")
        comando("executar-app /lento.lp; aguardar $! && imprimir jamais","BRSH: aguardando trabalho 3")
        q.tecla("f3");t.exigir("JANELA: Calculadora");q.tecla("f1");q.tecla("ctrl+c")
        t.exigir("BRSH: espera cancelada; processo não encerrado.")
        comando("imprimir $?","\n130\n");comando("programas","3 | Executando")
        comando("parar 3","Programa parado.")
        assert "\njamais\n" not in t.ler_serial()
        comando("trabalhos","Programas P (máquina virtual):")
        q.imagem("105-brsh-trabalhos")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH trabalhos: espera P/nativo, status, condicionais, LER, script, foco e cancelamento sem matar processo.")
