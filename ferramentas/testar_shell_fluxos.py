#!/usr/bin/env python3
"""Pipelines/redirecionamento do BRSH em disco descartável; sem comandos do host."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-fluxo-shell-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(cmd,msg):
            antes=t.ler_serial().count(msg)
            especiais={"$":"shift+4","?":"shift+slash",":":"shift+semicolon","'":"apostrophe",",":"comma","\\":"backslash"}
            for c in cmd:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.aguardar(lambda:t.ler_serial().count(msg)>antes)
        comando(r"imprimir -e 'uva\Npera\Nuva' | buscar uva | contar linhas","\n2\n")
        comando("imprimir ola > /a.txt; imprimir mundo >> /a.txt; ler-arquivo /a.txt | contar linhas","\n2\n")
        comando("ordenar < /a.txt > /b.txt; ler-arquivo /b.txt","\nmundo\nola\n")
        comando("buscar zzz < /a.txt || imprimir nao-achou","\nnao-achou\n")
        comando("imprimir --erro aviso 2> /erro.txt; ler-arquivo /erro.txt","\naviso\n")
        comando("imprimir --erro junto 2>&1 | contar linhas","\n1\n")
        comando("imprimir '>'","\n>\n")
        comando("buscar zzz < /a.txt > /a.txt || ler-arquivo /a.txt","\nola\nmundo\n")
        comando("imprimir novo < /ausente > /a.txt","Entrada deve ser arquivo")
        comando("ler-arquivo /a.txt","\nola\nmundo\n")
        comando("imprimir proibido | executar /apps/falha.brx","Pipe/redirecionamento disponível apenas")
        comando("imprimir proibido > /apps/teste.txt","Destino de redirecionamento protegido")
        comando("imprimir resposta | ler RESPOSTA; imprimir $RESPOSTA","\nresposta\n")
        q.imagem("90-brsh-fluxos")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH: pipelines, redirecionamento/append, entrada, erros separados/mesclados, filtros e preservação de arquivos.")
