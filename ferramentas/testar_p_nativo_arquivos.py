#!/usr/bin/env python3
"""P -> BRX inteiramente dentro do Furya, sem compilador host."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp")
    t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    bloco="ab"*150
    fontes={
        'arquivos.lp':'inicio(){se(arquivo_existe("outro.txt")){exibir("releu ");exibir(tamanho_arquivo("outro.txt"));exibir(" ");exibir(remover_arquivo("outro.txt"));retorne 0;}escrever_arquivo("nota.txt","'+bloco+'");exibir("fs ");exibir(arquivo_existe("nota.txt"));exibir(" ");exibir(tamanho_texto(ler_arquivo("nota.txt")));exibir(" ");exibir(ler_trecho_arquivo("nota.txt",298,2));exibir(" ");exibir(anexar_arquivo("nota.txt","!"));exibir(" ");exibir(renomear_arquivo("nota.txt","outro.txt"));exibir(" ");exibir(contem_texto(listar_arquivos(),"outro.txt"));retorne 0;}',
        'isolado.lp':'inicio(){exibir("isolado ");exibir(arquivo_existe("outro.txt"));retorne 0;}',
        'fserro.lp':'inicio(){escrever_arquivo("../escape.txt","nao");retorne 0;}',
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
        carregar('arquivos.lp')
        comando("compilar-p /arquivos.lp arquivos","P nativo: código x86 gerado no Furya")
        rodar("arquivos","fs 1 300 ab 301 0 1")
        carregar('isolado.lp')
        comando("compilar-p /isolado.lp isolado","P nativo: código x86 gerado no Furya")
        rodar("isolado","isolado 0")
        rodar("arquivos","releu 301 0")
        carregar('fserro.lp')
        comando("compilar-p /fserro.lp fserro","P nativo: código x86 gerado no Furya")
        rodar("fserro","P nativo: operação de arquivo privado recusada ou indisponível",1)
        print("OK P arquivos privados nativos: escrita em dois blocos, leitura, trecho, anexar, renomear, listar, remover, isolamento e travessia recusada.")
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
