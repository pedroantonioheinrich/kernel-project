#!/usr/bin/env python3
"""P entrada código i386 real, fontes UTF-8 sintéticas via FAT descartável."""
import os,pathlib,subprocess,sys,tempfile,re,json
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-console-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    with disco.open("r+b") as f:f.truncate(16777216) # somente fixture descartável
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "ler.lp":'inteiro g=0;inicio(){cadeia nome;inteiro idade;logico ativo;real v[2];inteiro m[2][2];exibir("nome");ler(nome);exibir("idade");ler(idade);exibir("ativo");ler(ativo);exibir("real");ler(v[1]);exibir("matriz");ler(m[1][0]);exibir("global");ler(g);exibir("dados ");exibir(nome);exibir(" ");exibir(idade);exibir(" ");exibir(ativo);exibir(" ");exibir(v[1]);exibir(" ");exibir(m[1][0]);exibir(" ");exibir(g);retorne 0;}'.encode(),
      "um.lp":'inicio(){inteiro x;ler(x);exibir("um ");exibir(x);retorne 0;}'.encode(),
      "indbad.lp":'inicio(){inteiro a[2];inteiro i=2;ler(a[i]);retorne 0;}'.encode(),
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_bytes(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            q.tecla("f1");antes=len(t.ler_serial());q.comando(s)
            t.aguardar(lambda:esperado in t.ler_serial()[antes:])
        def executar(nome,esperado,retorno):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("executar-app /apps/"+nome+".brx")
            t.aguardar(lambda:esperado in t.ler_serial()[antes:] and "Carregado do disco BRX: "+nome in t.ler_serial()[antes:] and "Encerrado, retorno "+str(retorno) in t.ler_serial()[antes:])
        for nome in fontes:
            comando(f"fatcopiar /{nome} /{nome}",f"FAT: copiado para /{nome}")
            n=nome.split(".")[0]
            comando(f"compilar-p /{nome} {n}","P nativo: código x86 gerado no Furya")
        comando("paginas",t.quadros_texto())
        def entrada(n):
            t.aguardar(lambda:t.ler_serial().count("Entrada solicitada.")>=n,30)
        comando("executar-app /apps/ler.brx","Entrada solicitada.")
        entrada(1);q.tecla("f3");t.exigir("JANELA: Calculadora");q.digitar("999");q.tecla("f1");q.comando("pedro")
        entrada(2);q.comando("abc");t.exigir("Valor inválido. Digite novamente.")
        entrada(3);q.comando("-2147483648")
        entrada(4);q.comando("sim");entrada(5);q.comando("verdadeiro")
        entrada(6);q.comando("1.00001");entrada(7);q.comando("2.5")
        entrada(8);q.comando("42");entrada(9);q.comando("7")
        t.exigir("dados pedro -2147483648 1 2.5 42 7");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        comando("executar-app /apps/um.brx","Entrada solicitada.");entrada(10);q.tecla("esc")
        t.exigir("[NATIVO 101] Encerrado, retorno 130")
        comando("executar-app /apps/um.brx","Entrada solicitada.");entrada(11);q.comando("21")
        t.exigir("um 21");t.exigir("[NATIVO 102] Encerrado, retorno 0")
        executar("indbad","P nativo: índice fora do vetor ou matriz",1)
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK P entrada BRX: cadeia, INT_MIN, lógico, real, matriz, global, retry, foco, Esc130 e índice protegido.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
