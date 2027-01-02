#!/usr/bin/env python3
"""P Unicode código i386 real, fontes UTF-8 sintéticas via FAT descartável."""
import os,pathlib,subprocess,sys,tempfile,re
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-unicode-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "uni.lp":'inicio(){cadeia a=aparar_texto("  ação café  ");exibir("utf ");exibir(tamanho_caracteres(a));exibir(" ");exibir(comeca_com(a,"ação"));exibir(" ");exibir(termina_com(a,"café"));exibir(" ");exibir(maiusculo(a));exibir(" ");exibir(minusculo("AÇÃO CAFÉ"));exibir(" ");exibir(trecho_texto(a,0,4));exibir(" ");exibir(repetir_texto("ç",3));retorne 0;}'.encode(),
      "uni_gc.lp":'inicio(){cadeia a=maiusculo("ação");inteiro i=0;enquanto(i<100){cadeia t=minusculo(a);i+=1;}exibir("gc utf ");exibir(a);retorne 0;}'.encode(),
      "uni_part.lp":'inicio(){cadeia a=substituir_texto("a|a|c","a","ação");exibir("part ");exibir(a);exibir(" ");exibir(contar_partes(a,"|"));exibir(" ");exibir(parte_texto(a,"|",1));exibir(" ");exibir(contar_partes("um||três|","|"));retorne 0;}'.encode(),
      "uni_sep.lp":'inicio(){exibir(contar_partes("a",""));retorne 0;}'.encode(),
      "uni_bad.lp":b'inicio(){exibir(tamanho_caracteres("\xc0\xaf"));retorne 0;}',
      "uni_idx.lp":'inicio(){exibir(trecho_texto("ação",3,2));retorne 0;}'.encode(),
      "uni_rep.lp":'inicio(){exibir(repetir_texto("ç",256));retorne 0;}'.encode(),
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
        antes=len(t.ler_serial());comando("ver /apps/uni.brx","Pacote BRX válido | código x86:")
        n=re.search(r"Pacote BRX válido \| código x86: (\d+) bytes",t.ler_serial()[antes:])
        assert n and int(n.group(1))>4096,n
        comando("paginas",t.quadros_texto())
        executar("uni","utf 9 1 1 AÇÃO CAFÉ ação café ação ççç",0)
        executar("uni_gc","gc utf AÇÃO",0)
        executar("uni_part","part ação|ação|c 3 ação 4",0)
        executar("uni_sep","P nativo: UTF-8 ou intervalo de texto inválido",1)
        executar("uni_bad","P nativo: UTF-8 ou intervalo de texto inválido",1)
        executar("uni_idx","P nativo: UTF-8 ou intervalo de texto inválido",1)
        executar("uni_rep","P nativo: cadeia excede 511 bytes ou arena de 64 cadeias esgotada",1)
        comando("instalar calculo","Aplicativo instalado: /apps/calculo.brx")
        executar("calculo","Calculo C nativo: 42",0)
        comando("paginas",t.quadros_texto())
        comando("imprimir unicode nativo ativo","unicode nativo ativo")
        assert q.enviar("query-status")["running"]
        print("OK BRX2 multipágina >4 KiB, Unicode P e BRX1 legado, quadros recuperados.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
