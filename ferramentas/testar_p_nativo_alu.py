#!/usr/bin/env python3
"""Modelos ALU P código i386 real, fontes UTF-8 sintéticas via FAT descartável."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-alu-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    with disco.open("r+b") as f:f.truncate(16777216) # somente fixture descartável
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
        "alu.lp": 'blood test arit{inteiro a=7;inteiro b=3;inteiro m=-2147483647-1;afirmar(a+b==10);afirmar(a-b==4);afirmar(a*b==21);afirmar(-a/b==-2);afirmar(-a%b==-1);afirmar(m%-1==0);afirmar(valor_absoluto(-a)==7);afirmar(!0);logico l=2;afirmar(l==1);afirmar(a!=b);afirmar(a>b);afirmar(b<a);afirmar(b<=a);afirmar(a>=b);afirmar(a==7);}blood test atrib{inteiro x=10;x++;x--;x+=4;x-=2;x*=3;x/=2;x%=7;cadeia t="a";t+="b";real r=2.5;r*=2;r/=2;r++;r--;afirmar(x==4);afirmar(t=="ab");afirmar(r==2.5);}inicio(){exibir("ALU ASM OK");retorne 0;}',
        "aluerr.lp": 'blood test soma{inteiro a=2147483647;inteiro b=a+1;}blood test sub{inteiro a=-2147483647-1;inteiro b=a-1;}blood test mul{inteiro a=2147483647;inteiro b=a*2;}blood test div0{inteiro a=1;inteiro b=a/0;}blood test divov{inteiro a=-2147483647-1;inteiro b=a/-1;}blood test resto0{inteiro a=1;inteiro b=a%0;}blood test segue{afirmar(1);}inicio(){retorne 0;}',
        "aluerr2.lp": 'blood test neg{inteiro a=-2147483647-1;inteiro b=-a;}blood test abs{inteiro a=-2147483647-1;inteiro b=valor_absoluto(a);}blood test realneg{real a=-214748.3648;real b=-a;}blood test segue{afirmar(1);}inicio(){retorne 0;}',
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_text(fonte,encoding="utf-8");subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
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
        comando("migrar3","Migração concluída: BRFS3")
        for nome in fontes:
            comando(f"fatcopiar /{nome} /{nome}",f"FAT: copiado para /{nome}")
            n=nome.split(".")[0]
            comando(f"compilar-p /{nome} {n}","P nativo: código x86 gerado no Furya")
        comando("paginas",t.quadros_texto())
        executar("alu","ALU ASM OK",0)
        t.exigir("BLOOD TEST [PASSOU]: arit");t.exigir("BLOOD TEST [PASSOU]: atrib")
        antes=len(t.ler_serial());executar("aluerr","Blood tests: 1 passaram, 6 falharam.",1)
        executar("aluerr2","Blood tests: 1 passaram, 3 falharam.",1)
        serial=t.ler_serial()[antes:]
        assert serial.count("P nativo: divisão por zero")==2
        assert serial.count("P nativo: inteiro fora do limite")==6
        assert serial.count("P nativo: real inválido ou fora do limite")==1
        t.exigir("BLOOD TEST [PASSOU]: segue")
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK ALU BRX: aritmética, atribuição composta/concatenação/reais, comparações, INT_MIN resto, nove erros controlados, continuação Blood, quadros recuperados.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
