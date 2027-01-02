#!/usr/bin/env python3
"""P gráficos código i386 real, fontes UTF-8 sintéticas via FAT descartável."""
import os,pathlib,subprocess,sys,tempfile,re,json
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-graf-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    with disco.open("r+b") as f:f.truncate(16777216) # somente fixture descartável
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "graf.lp":'inicio(){inteiro c=cor_rgb(95,241,190);exibir("pre ");exibir(grafico_retangulo(0,0,10,10,c));grafico_abrir();exibir(" draw ");exibir(grafico_limpar(cor_rgb(10,20,30)));exibir(" ");exibir(grafico_retangulo(20,20,100,80,c));exibir(" ");exibir(grafico_linha(0,0,319,199,cor_rgb(112,191,220)));exibir(" ");exibir(grafico_circulo(200,100,35,cor_rgb(255,204,99)));exibir(" ");exibir(grafico_texto(5,5,16777215,"Furya P nativo"));exibir(" ");exibir(grafico_texto(5,5,0,""));exibir(" ");exibir(grafico_retangulo(65536,0,1,1,c));exibir(" ");exibir(grafico_retangulo(319,199,100000,100000,c));exibir(" ");exibir(grafico_circulo(50,50,-1,c));exibir(" ");exibir(grafico_apresentar());exibir(" canvas pronto");inteiro b=0;enquanto(b==0){b=grafico_clique();esperar(10);}exibir(" clique ");exibir(b>0);exibir(" ponteiro ");exibir(grafico_ponteiro()>=0);inteiro t=0;enquanto(t==0){t=grafico_tecla();esperar(10);}exibir(" tecla ");exibir(t);grafico_fechar();retorne 0;}'.encode(),
      "rgberro.lp":'inicio(){exibir(cor_rgb(256,0,0));retorne 0;}'.encode(),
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
        comando("executar-app /apps/graf.brx","canvas pronto")
        t.exigir("pre -13");t.exigir(" draw 0 0 0 0 0 0 -22 0 -22 0 canvas pronto")
        q.imagem("264-p-graf-brx")
        pix=(t.SAIDA/"264-p-graf-brx.ppm").read_bytes()
        assert pix.count(bytes((95,241,190)))>1000
        assert pix.count(bytes((112,191,220)))>100 and pix.count(bytes((255,204,99)))>50
        q.mover(0,19);q.botao(True);q.botao(False)
        t.exigir("clique 1 ponteiro 1")
        q.tecla("ret");t.exigir("tecla 10");t.exigir("Encerrado, retorno 0")
        executar("rgberro","P nativo: componente RGB ou handle de texto inválido",1)
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK gráfico P BRX: pixels reais, forma/texto, clique/ponteiro/tecla, limites e quadros recuperados.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
