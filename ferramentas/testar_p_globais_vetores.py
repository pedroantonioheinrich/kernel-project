#!/usr/bin/env python3
"""Vetores e matrizes globais P em módulos, GC, blood e entrada."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-globais-vetores-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "dados.lp":"inteiro v[3];cadeia nomes[2][2];real taxa[2];logico ativo[2];",
      "main.lp":"""usar "dados.lp";
blood test alterar{v[0]=20;nomes[1][1]="teste";afirmar(v[0]==20&&nomes[1][1]=="teste");}
blood test isolado{afirmar(v[0]==0&&nomes[1][1]=="");}
inicio(){
    v[0]=20;ler(v[1]);nomes[1][1]="fu"+"rya";taxa[0]=1.5;ativo[0]=verdadeiro;
    cadeia t;para(inteiro i=0;i<200;i++){t=inteiro_para_cadeia(i);}
    se(nomes[1][1]=="furya"&&taxa[0]==1.5&&ativo[0]){exibir("vetores globais ");exibir(v[0]+v[1]);}
    retorne 0;
}""",
      "bad.lp":"inteiro m[2][3];inicio(){m[0][3]=1;}",
    }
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
        for nome in fontes:
            comando(f"fatcopiar /{nome} /{nome}",f"FAT: copiado para /{nome}")
        q.comando("p /main.lp");t.exigir("Blood tests: 2 passaram, 0 falharam.")
        t.exigir("[P 1] Entrada solicitada.");q.comando("22");t.exigir("vetores globais 42");t.exigir("[P 1] Retorno: 0")
        q.imagem("225-p-vetores-globais")
        q.comando("p /main.lp");t.exigir("[P 2] Entrada solicitada.");q.comando("22");t.exigir("[P 2] Retorno: 0")
        t.aguardar(lambda:t.ler_serial().count("vetores globais 42")==2)
        q.comando("p /bad.lp");t.exigir("Índice fora do vetor/matriz global")
        q.comando("imprimir vm ativa");t.exigir("\nvm ativa\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P vetores globais: módulo, matriz, GC, blood, ler, dois processos e limite por dimensão.")
