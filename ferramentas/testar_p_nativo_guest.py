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
        editar("arrays.lp",'funcao inteiro soma(inteiro n){inteiro v[3];inteiro m[2][2];v[1]=n;m[1][0]=2;retorne v[1]+m[1][0];} inicio(){real r[2];r[1]=1.25;exibir("arrays ");exibir(soma(40));exibir(" real ");exibir(r[1]*2);retorne 0;}')
        comando("compilar-p /arrays.lp arrays","P nativo: código x86 gerado no Furya")
        rodar("arrays","arrays 42 real 2.5")
        editar("vetorerro.lp",'inicio(){inteiro v[2];inteiro i=-1;v[i]=1;retorne 0;}')
        comando("compilar-p /vetorerro.lp vetorerro","P nativo: código x86 gerado no Furya")
        rodar("vetorerro","P nativo: índice fora do vetor ou matriz",1)
        editar("matrizerro.lp",'inicio(){inteiro m[2][2];inteiro i=2;exibir(m[0][i]);retorne 0;}')
        comando("compilar-p /matrizerro.lp matrizerro","P nativo: código x86 gerado no Furya")
        rodar("matrizerro","P nativo: índice fora do vetor ou matriz",1)
        print("OK vetor e matriz nativos em frame privado: 42, reais 2.5, negativos/eixo inválido retorno 1.")
        editar("registro.lp",'registro item{inteiro n;real x;} funcao inteiro altera(item a){a.n=7;retorne a.n;} inicio(){item a;a.n=42;a.x=1.25;item b=a;exibir("reg ");exibir(altera(b));exibir(" ");exibir(a.n);exibir(" ");exibir(b.n);exibir(" ");exibir(b.x);retorne 0;}')
        comando("compilar-p /registro.lp registro","P nativo: código x86 gerado no Furya")
        rodar("registro","reg 7 42 42 1.25")
        editar("regvetor.lp",'registro d{inteiro n;} inicio(){d a[2];a[0].n=42;a[1]=a[0];a[0].n=7;exibir("copia ");exibir(a[1].n);retorne 0;}')
        comando("compilar-p /regvetor.lp regvetor","P nativo: código x86 gerado no Furya")
        rodar("regvetor","copia 42")
        print("OK registros P nativos: campos, cópia snapshot, parâmetro por valor e vetor de registros.")
        editar("regret.lp",'registro item{inteiro n;real x;} funcao item criar(inteiro n){item r;r.n=n;r.x=1.25;retorne r;} inicio(){item a=criar(42);exibir("ret ");exibir(a.n);exibir(" ");exibir(a.x);retorne 0;}')
        comando("compilar-p /regret.lp regret","P nativo: código x86 gerado no Furya")
        rodar("regret","ret 42 1.25")
        editar("regrec.lp",'registro par{inteiro a;inteiro b;} funcao par cria(){par p;p.a=40;p.b=2;retorne p;} funcao par rec(inteiro n){se(n==0){retorne cria();}par p=rec(n-1);p.a+=1;retorne p;} inicio(){par q=rec(3);exibir("rec ");exibir(q.a);exibir(" ");exibir(q.b);retorne 0;}')
        comando("compilar-p /regrec.lp regrec","P nativo: código x86 gerado no Furya")
        rodar("regrec","rec 43 2")
        editar("regerro.lp",'registro par{inteiro a;inteiro b;} funcao par cria(inteiro n){se(n==1){par p;retorne p;}} inicio(){par q=cria(0);retorne 0;}')
        comando("compilar-p /regerro.lp regerro","P nativo: código x86 gerado no Furya")
        rodar("regerro","P nativo: função de registro terminou sem retorno",1)
        print("OK retorno agregado ring3: real, zero argumentos, recursão, ausência de retorno controlada.")
        editar("refs.lp",'funcao inteiro muda(inteiro n){inteiro a=n;inteiro b=1;inteiro *p=&a;inteiro **q=&p;**q=42;p=&b;*p=7;exibir("refs ");exibir(a);exibir(" ");exibir(**q);retorne b;} inicio(){real x=1.25;real *rp=&x;*rp=2.5;inteiro z=muda(40);exibir(" ");exibir(z);exibir(" ");exibir(x);retorne 0;}')
        comando("compilar-p /refs.lp refs","P nativo: código x86 gerado no Furya")
        rodar("refs","refs 42 7 7 2.5")
        print("OK referências P nativas locais: um/dois níveis, reatribuição, função e real.")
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
