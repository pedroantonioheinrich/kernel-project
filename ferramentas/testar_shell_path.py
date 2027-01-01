#!/usr/bin/env python3
"""Busca de comandos no PATH virtual do BRSH."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-path-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(cmd,esperado):
            antes=len(t.ler_serial())
            especiais={"$":"shift+4","?":"shift+slash",":":"shift+semicolon","'":"apostrophe"}
            for c in cmd:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.aguardar(lambda:esperado in t.ler_serial()[antes:]);print("OK",esperado)
        comando("imprimir $PATH","\n/apps\n")
        comando("instalar calculo","Aplicativo instalado: /apps/calculo.brx")
        comando("qual calculo","\n/apps/calculo.brx\n")
        comando("calculo","NATIVO")
        t.exigir("[NATIVO 100] Encerrado, retorno 0")
        for nome in ("bin","alt"):
            comando("criar-pasta /"+nome,"Pasta criada.")
            q.comando("editor /"+nome+"/ola.lp");q.digitar('inicio(){exibir("'+nome+' ");exibir(argumento(1));retorne 0;}');q.tecla("f5");q.tecla("f1")
        comando("variaveis PATH=/bin:/alt:/apps; qual ola","\n/bin/ola.lp\n")
        comando('ola "texto um"',"bin texto um");t.exigir("[P 1] Retorno: 0")
        comando("variaveis PATH=/alt:/bin:/apps; executar-app ola segundo","alt segundo");t.exigir("[P 2] Retorno: 0")
        comando("executar ola terceiro","alt terceiro");t.exigir("[P 3] Retorno: 0")
        comando("qual imprimir","Comando interno: imprimir")
        comando("ajuda","/alt/ola.lp")
        comando("variaveis PATH=.:/apps","Variável inválida")
        comando("qual ola","\n/alt/ola.lp\n")
        comando("variaveis PATH=/bin:","Variável inválida")
        comando("remover-variavel PATH; ir-para /bin; ola teste","Comando desconhecido: ola")
        comando("imprimir $?","\n127\n")
        comando("qual ./ola.lp","\n/bin/ola.lp\n")
        comando("./ola.lp direto","bin direto");t.exigir("[P 4] Retorno: 0")
        comando("variaveis PATH=/bin:/apps; qual ola","\n/bin/ola.lp\n")
        q.imagem("154-brsh-path")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH PATH: padrão, native/P, prioridade, expansão, QUAL, inválidos, remoção e caminho explícito.")
