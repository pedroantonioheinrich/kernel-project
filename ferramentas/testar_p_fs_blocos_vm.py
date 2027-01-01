#!/usr/bin/env python3
"""P FS em blocos reais, mock blood e isolamento."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-fs-blocos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={"blocos.lp":"""blood test mock{prover fs="abcdef";afirmar(tamanho_arquivo("log.txt")==6);afirmar(ler_trecho_arquivo("log.txt",1,3)=="bcd");}
inicio(){
    cadeia bloco="";
    para(inteiro i=0;i<40;i++){juntar(bloco,"0123456789");}
    remover_arquivo("log.txt");
    para(inteiro i=0;i<5;i++){se(anexar_arquivo("log.txt",bloco)!=(i+1)*400){retorne 1;}}
    se(tamanho_arquivo("log.txt")!=2000||tamanho_arquivo("../log.txt")!=-22){retorne 2;}
    se(ler_trecho_arquivo("log.txt",1998,10)!="89"||ler_trecho_arquivo("log.txt",2000,4)!=""){retorne 3;}
    exibir("blocos ");exibir(tamanho_arquivo("log.txt"));exibir(" ");exibir(ler_trecho_arquivo("log.txt",399,4));
    retorne 0;
}"""}
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_text(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            antes=len(t.ler_serial())
            for ch in s:
                if ch=="$":q.tecla("shift+4")
                elif ch=="?":q.tecla("shift+slash")
                else:q.digitar(ch)
            q.tecla("ret");t.aguardar(lambda:esperado in t.ler_serial()[antes:]);print("OK",esperado)
        comando("fatcopiar /blocos.lp /blocos.lp","FAT: copiado para /blocos.lp")
        q.comando("p /blocos.lp");t.exigir("Blood tests: 1 passaram, 0 falharam.")
        t.exigir("blocos 2000 9012");t.exigir("[P 1] Retorno: 0");q.imagem("220-p-fs-blocos")
        q.comando("espaco /dados-p/blocos.lp/log.txt");t.exigir("2000")
        q.comando("imprimir terminal ativo");t.exigir("\nterminal ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P FS blocos: append 2000 bytes, tamanho, leitura cruzada/fim, caminho protegido e blood.")
