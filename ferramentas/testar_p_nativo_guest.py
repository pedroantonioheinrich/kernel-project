#!/usr/bin/env python3
"""P -> BRX inteiramente dentro do Furya, sem compilador host."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp")
    t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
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
        def editar(nome,fonte):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("editor /"+nome)
            t.aguardar(lambda:"JANELA: Editor" in t.ler_serial()[antes:])
            q.tecla("ctrl+a");q.digitar(fonte);q.tecla("ctrl+s")
        editar("soma.lp",'inicio(){inteiro x=20;inteiro y=22;exibir("resultado ");exibir(x+y);retorne 0;}')
        comando("compilar-p /soma.lp soma","P nativo: código x86 gerado no Furya")
        comando("ver /apps/soma.brx","Pacote BRX válido | código x86")
        rodar("soma","resultado 42");q.imagem("260-p-brx-nativo")
        editar("soma.lp",'inicio(){inteiro i=0;inteiro s=0;enquanto(i<7){s+=i;i+=1;}exibir("resultado ");exibir(s);retorne 0;}')
        comando("compilar-p /soma.lp soma --substituir","Aplicativo recompilado: /apps/soma.brx")
        rodar("soma","resultado 21")
        editar("soma.lp",'inicio(){inteiro x=;retorne 0;}')
        comando("compilar-p /soma.lp soma --substituir","Compilação P:")
        rodar("soma","resultado 21")
        editar("soma.lp",'inicio(){real x=1.25;exibir(real_para_cadeia(x));retorne 0;}')
        comando("compilar-p /soma.lp soma --substituir","P nativo: instrução fora do recorte x86")
        rodar("soma","resultado 21")
        editar("erro.lp",'inicio(){inteiro x=0;exibir(42/x);retorne 0;}')
        comando("compilar-p /erro.lp erro","P nativo: código x86 gerado no Furya")
        rodar("erro","P nativo: divisão por zero",1)
        editar("overflow.lp",'inicio(){inteiro x=2147483647;exibir(x+1);retorne 0;}')
        comando("compilar-p /overflow.lp overflow","P nativo: código x86 gerado no Furya")
        rodar("overflow","P nativo: inteiro fora do limite",1)
        longo="a"*255+"fim"+"b"*16
        editar("texto.lp",'inicio(){exibir("");exibir("'+longo+'");retorne 0;}')
        comando("compilar-p /texto.lp texto","P nativo: código x86 gerado no Furya")
        rodar("texto",longo)
        editar("funcoes.lp",'funcao inteiro sub(inteiro a,inteiro b){inteiro x=a-b;retorne x;} funcao inteiro fat(inteiro n){se(n<=1){retorne 1;}retorne n*fat(n-1);} inicio(){inteiro x=40;exibir("funcoes ");exibir(sub(x,2)+4);exibir(" fat ");exibir(fat(6));retorne 0;}')
        comando("compilar-p /funcoes.lp funcoes","P nativo: código x86 gerado no Furya")
        rodar("funcoes","funcoes 42 fat 720")
        print("OK P funções escalares em ring3: parâmetros na ordem, locais distintos, fatorial 720.")
        editar("recursao.lp",'funcao inteiro rec(inteiro n){se(n==0){retorne 1;}retorne rec(n-1);} inicio(){exibir(rec(100));retorne 0;}')
        comando("compilar-p /recursao.lp recursao","P nativo: código x86 gerado no Furya")
        rodar("recursao","P nativo: limite de pilha de chamadas",1)
        print("OK recursão excedente termina com retorno 1, sem falha do kernel.")
        editar("reais.lp",'funcao real dobro(real x){retorne x*2;} inicio(){real x=dobro(1.25);exibir("real ");exibir(x);exibir(" raiz ");exibir(raiz(4));exibir(" pot ");exibir(potencia(2.0,3));exibir(" arred ");exibir(arredondar(-1.5));se(x>2){exibir(" ok");}retorne 0;}')
        comando("compilar-p /reais.lp reais","P nativo: código x86 gerado no Furya")
        rodar("reais","real 2.5 raiz 2.0 pot 8.0 arred -2 ok")
        editar("realerro.lp",'inicio(){inteiro n=214749;real x=n;exibir(x);retorne 0;}')
        comando("compilar-p /realerro.lp realerro","P nativo: código x86 gerado no Furya")
        rodar("realerro","P nativo: real inválido ou fora do limite",1)
        editar("realzero.lp",'inicio(){real x=0.0;exibir(1.0/x);retorne 0;}')
        comando("compilar-p /realzero.lp realzero","P nativo: código x86 gerado no Furya")
        rodar("realzero","P nativo: divisão por zero",1)
        print("OK reais P compilados: promoção, função, operações, raiz/potência/arredondamento, comparação mista, overflow e zero.")
        comando("imprimir compilador nativo ativo","compilador nativo ativo")
        assert q.enviar("query-status")["running"]
        print("OK P -> BRX i386 ring3: editar, salvar, compilar, executar, recompilar, erro preserva binário e divisão por zero controlada.")
    except Exception:
        print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
