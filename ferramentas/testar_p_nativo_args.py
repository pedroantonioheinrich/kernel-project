#!/usr/bin/env python3
"""P argumentos código i386 real, fontes UTF-8 sintéticas via FAT descartável."""
import os,pathlib,subprocess,sys,tempfile,re
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-args-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "args.lp":'inicio(){exibir("args ");exibir(argumento(0));exibir(" ");inteiro n=quantidade_argumentos();exibir(n);inteiro i=1;enquanto(i<=n){exibir(" [");exibir(argumento(i));exibir("]");i+=1;}exibir(" env [");exibir(ambiente("MODO"));exibir("] [");exibir(ambiente("AUSENTE"));exibir("]");retorne 0;}'.encode(),
      "argbad.lp":'inicio(){exibir(argumento(1));retorne 0;}'.encode(),
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_bytes(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            q.tecla("f1");antes=len(t.ler_serial());
            for c in s:
                if "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret")
            t.aguardar(lambda:esperado in t.ler_serial()[antes:])
        def executar(nome,esperado,retorno):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("executar-app /apps/"+nome+".brx")
            t.aguardar(lambda:esperado in t.ler_serial()[antes:] and "Carregado do disco BRX: "+nome in t.ler_serial()[antes:] and "Encerrado, retorno "+str(retorno) in t.ler_serial()[antes:])
        for nome in fontes:
            comando(f"fatcopiar /{nome} /{nome}",f"FAT: copiado para /{nome}")
            n=nome.split(".")[0]
            comando(f"compilar-p /{nome} {n}","P nativo: código x86 gerado no Furya")
        comando("exportar MODO=primeiro","Variáveis exportadas para novos processos do Furya.")
        comando("paginas",t.quadros_texto())
        def rodar_linha(linha,resultado,retorno=0):
            q.tecla("f1");antes=len(t.ler_serial());q.comando(linha)
            t.aguardar(lambda:resultado in t.ler_serial()[antes:] and "Encerrado, retorno "+str(retorno) in t.ler_serial()[antes:])
        rodar_linha("executar-app /apps/args.brx","args args 0 env [primeiro] []")
        rodar_linha('executar-app /apps/args.brx "texto com espacos" "" terceiro',"args args 3 [texto com espacos] [] [terceiro] env [primeiro] []")
        comando("exportar MODO=segundo","Variáveis exportadas para novos processos do Furya.")
        rodar_linha("executar-app /apps/args.brx 1 2 3 4 5 6 7 8 9","args args 9 [1] [2] [3] [4] [5] [6] [7] [8] [9] env [segundo] []")
        rodar_linha("executar-app /apps/args.brx 1 2 3 4 5 6 7 8 9 10","P nativo: argumentos inválidos ou índice fora do limite",1)
        rodar_linha("executar-app /apps/argbad.brx","P nativo: argumentos inválidos ou índice fora do limite",1)
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK P argumentos nativos: nome, vazio, aspas, nove tokens, dez recusados, índice inválido, ambiente privado e quadros recuperados.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
