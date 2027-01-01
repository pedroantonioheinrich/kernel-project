#!/usr/bin/env python3
"""Registros globais P, cópia nominal, vetores, módulos e funções."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-registros-globais-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "dados.lp":"registro A{inteiro x;}registro B{A a;cadeia nome;}B g;B equipe[2][2];",
      "main.lp":"""usar "dados.lp";
funcao B mudar(B b) efeitos nenhum{b.a.x=42;b.nome="furya";retorne b;}
blood test alterar{g.a.x=20;g.nome="teste";afirmar(g.a.x==20&&g.nome=="teste");}
blood test isolado{afirmar(g.a.x==0&&g.nome=="");}
inicio(){
    g=mudar(g);equipe[1][1]=g;g.a.x=0;
    B local=equipe[1][1];g.a=local.a;
    cadeia t;para(inteiro i=0;i<200;i++){t=inteiro_para_cadeia(i);}
    se(local.nome=="furya"){exibir("registros globais ");exibir(g.a.x);}
    retorne 0;
}""",
      "bad.lp":"registro A{inteiro x;}A g[2];inicio(){g[2].x=1;}",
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
        t.exigir("registros globais 42");t.exigir("[P 1] Retorno: 0");q.imagem("226-p-registros-globais")
        q.comando("p /main.lp");t.exigir("[P 2] Retorno: 0")
        t.aguardar(lambda:t.ler_serial().count("registros globais 42")==2)
        q.comando("p /bad.lp");t.exigir("Índice fora")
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
    print("OK P registros globais: módulo, matriz, cópia local/global, funções por valor, GC, blood e limite.")
