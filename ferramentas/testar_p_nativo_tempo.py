#!/usr/bin/env python3
"""P -> BRX inteiramente dentro do Furya, sem compilador host."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp")
    t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    fontes={
        'tempo.lp':'inicio(){inteiro a=agora();esperar(30);inteiro b=agora();inteiro r=aleatorio();cadeia d=data_hora();esperar(0);se(b-a>=30&&r>=0&&tamanho_texto(d)==19){exibir("tempo ok");retorne 0;}retorne 1;}',
        'tempoerro.lp':'inicio(){esperar(-1);retorne 0;}',
        'tempochunk.lp':'inicio(){inteiro a=agora();esperar(10010);se(agora()-a>=10010){exibir("chunk ok");retorne 0;}retorne 1;}',
    }
    fat=pasta/"fontes.img"
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    arquivos_fat={}
    for i,(nome,fonte) in enumerate(fontes.items()):
        curto=f"p{i:03d}.lp";arq=pasta/curto;arq.write_text(fonte,encoding="utf-8")
        subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+curto.upper()],check=True)
        arquivos_fat[nome]=curto
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            q.tecla("f1");antes=len(t.ler_serial());q.comando(s)
            t.aguardar(lambda:esperado in t.ler_serial()[antes:])
        def rodar(nome,resultado,retorno=0):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("executar-app /apps/"+nome+".brx")
            t.aguardar(lambda:resultado in t.ler_serial()[antes:] and
                "Carregado do disco BRX: "+nome in t.ler_serial()[antes:] and
                "Encerrado, retorno "+str(retorno) in t.ler_serial()[antes:])
        def carregar(nome):
            comando("fatcopiar /"+arquivos_fat[nome]+" /"+nome,"FAT: copiado para /"+nome)
        carregar('tempo.lp')
        comando("compilar-p /tempo.lp tempo","P nativo: código x86 gerado no Furya")
        rodar("tempo","tempo ok")
        carregar('tempoerro.lp')
        comando("compilar-p /tempoerro.lp tempoerro","P nativo: código x86 gerado no Furya")
        rodar("tempoerro","P nativo: serviço de tempo inválido ou indisponível",1)
        carregar('tempochunk.lp')
        comando("compilar-p /tempochunk.lp tempochunk","P nativo: código x86 gerado no Furya")
        q.tecla("f1");antes=len(t.ler_serial());q.comando("executar-app /apps/tempochunk.brx")
        t.aguardar(lambda:"chunk ok" in t.ler_serial()[antes:] and "Encerrado, retorno 0" in t.ler_serial()[antes:],limite=30)
        print("OK serviços P nativos: relógio PIT, espera curta e em blocos, RTC, aleatório e erro de intervalo.")
        comando("imprimir compilador nativo ativo","compilador nativo ativo")
        assert q.enviar("query-status")["running"]
        print("OK P BRX: kernel continua ativo após a prova.")
    except Exception:
        print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
