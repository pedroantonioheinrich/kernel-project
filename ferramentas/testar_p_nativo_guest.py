#!/usr/bin/env python3
"""P -> BRX inteiramente dentro do Furya, sem compilador host."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp")
    t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    longo="a"*255+"fim"+"b"*16
    letra="a"*260
    fontes={
        'erro.lp':'inicio(){inteiro x=0;exibir(42/x);retorne 0;}',
        'overflow.lp':'inicio(){inteiro x=2147483647;exibir(x+1);retorne 0;}',
        'texto.lp':'inicio(){exibir("");exibir("'+longo+'");retorne 0;}',
        'funcoes.lp':'funcao inteiro sub(inteiro a,inteiro b){inteiro x=a-b;retorne x;} funcao inteiro fat(inteiro n){se(n<=1){retorne 1;}retorne n*fat(n-1);} inicio(){inteiro x=40;exibir("funcoes ");exibir(sub(x,2)+4);exibir(" fat ");exibir(fat(6));retorne 0;}',
        'recursao.lp':'funcao inteiro rec(inteiro n){se(n==0){retorne 1;}retorne rec(n-1);} inicio(){exibir(rec(100));retorne 0;}',
        'reais.lp':'funcao real dobro(real x){retorne x*2;} inicio(){real x=dobro(1.25);exibir("real ");exibir(x);exibir(" raiz ");exibir(raiz(4));exibir(" pot ");exibir(potencia(2.0,3));exibir(" arred ");exibir(arredondar(-1.5));se(x>2){exibir(" ok");}retorne 0;}',
        'realerro.lp':'inicio(){inteiro n=214749;real x=n;exibir(x);retorne 0;}',
        'realzero.lp':'inicio(){real x=0.0;exibir(1.0/x);retorne 0;}',
        'arrays.lp':'funcao inteiro soma(inteiro n){inteiro v[3];inteiro m[2][2];v[1]=n;m[1][0]=2;retorne v[1]+m[1][0];} inicio(){real r[2];r[1]=1.25;exibir("arrays ");exibir(soma(40));exibir(" real ");exibir(r[1]*2);retorne 0;}',
        'vetorerro.lp':'inicio(){inteiro v[2];inteiro i=-1;v[i]=1;retorne 0;}',
        'matrizerro.lp':'inicio(){inteiro m[2][2];inteiro i=2;exibir(m[0][i]);retorne 0;}',
        'registro.lp':'registro item{inteiro n;real x;} funcao inteiro altera(item a){a.n=7;retorne a.n;} inicio(){item a;a.n=42;a.x=1.25;item b=a;exibir("reg ");exibir(altera(b));exibir(" ");exibir(a.n);exibir(" ");exibir(b.n);exibir(" ");exibir(b.x);retorne 0;}',
        'regvetor.lp':'registro d{inteiro n;} inicio(){d a[2];a[0].n=42;a[1]=a[0];a[0].n=7;exibir("copia ");exibir(a[1].n);retorne 0;}',
        'regret.lp':'registro item{inteiro n;real x;} funcao item criar(inteiro n){item r;r.n=n;r.x=1.25;retorne r;} inicio(){item a=criar(42);exibir("ret ");exibir(a.n);exibir(" ");exibir(a.x);retorne 0;}',
        'regrec.lp':'registro par{inteiro a;inteiro b;} funcao par cria(){par p;p.a=40;p.b=2;retorne p;} funcao par rec(inteiro n){se(n==0){retorne cria();}par p=rec(n-1);p.a+=1;retorne p;} inicio(){par q=rec(3);exibir("rec ");exibir(q.a);exibir(" ");exibir(q.b);retorne 0;}',
        'regerro.lp':'registro par{inteiro a;inteiro b;} funcao par cria(inteiro n){se(n==1){par p;retorne p;}} inicio(){par q=cria(0);retorne 0;}',
        'refs.lp':'funcao inteiro muda(inteiro n){inteiro a=n;inteiro b=1;inteiro *p=&a;inteiro **q=&p;**q=42;p=&b;*p=7;exibir("refs ");exibir(a);exibir(" ");exibir(**q);retorne b;} inicio(){real x=1.25;real *rp=&x;*rp=2.5;inteiro z=muda(40);exibir(" ");exibir(z);exibir(" ");exibir(x);retorne 0;}',
        'globais.lp':'inteiro base=40;constante inteiro delta=2;inteiro v[3];inteiro m[2][2];funcao inteiro soma(){v[1]=base;m[1][0]=delta;retorne v[1]+m[1][0];} inicio(){exibir("glob ");exibir(soma());base=7;exibir(" ");exibir(base);retorne 0;}',
        'globreg.lp':'registro item{inteiro n;real x;} item g;funcao item obter(){retorne g;} inicio(){item a;a.n=42;a.x=1.25;g=a;item b=obter();a.n=7;exibir("greg ");exibir(b.n);exibir(" ");exibir(g.x);retorne 0;}',
        'globerro.lp':'inteiro a[2][2];inicio(){inteiro i=-1;a[1][i]=1;retorne 0;}',
        'refina.lp':'inteiro{0..100} g=42;funcao inteiro{1..12} mes(inteiro{1..12} n){retorne n;} funcao real{0.0..10.0} nota(real{0.0..10.0} n){retorne n;} inicio(){exibir("refina ");exibir(mes(7));exibir(" ");exibir(nota(8.5));exibir(" ");exibir(g);retorne 0;}',
        'refinval.lp':'funcao inteiro{1..12} mes(inteiro{1..12} n){retorne n;} inicio(){inteiro n=13;exibir(mes(n));retorne 0;}',
        'refinret.lp':'funcao inteiro{1..12} mes(inteiro n){retorne n;} inicio(){exibir(mes(13));retorne 0;}',
        'refinsem.lp':'funcao inteiro{1..12} mes(inteiro n){se(n==1){retorne n;}} inicio(){exibir(mes(2));retorne 0;}',
        'textoops.lp':'funcao cadeia nome(cadeia a){retorne a;} inicio(){cadeia s=nome("furya os");exibir("txt ");exibir(tamanho_texto(s));exibir(" ");exibir(contem_texto(s,"os"));exibir(" ");exibir(s=="furya os");exibir(" ");exibir(s!="outro");exibir(" ");exibir(contem_texto(s,""));exibir(" ");exibir(contem_texto(s,"ausente"));exibir(" ");exibir(""=="");retorne 0;}',
        'dinamica.lp':'funcao cadeia monta(inteiro n){retorne juntar("id ",inteiro_para_cadeia(n));} inicio(){cadeia a=monta(-42);cadeia b=juntar(a," ok");exibir("din ");exibir(b);exibir(" ");exibir(tamanho_texto(b));exibir(" ");exibir(contem_texto(b,"-42"));exibir(" ");exibir(b==juntar(a," ok"));retorne 0;}',
        'arenagc.lp':'cadeia g="fixo";inicio(){cadeia a=inteiro_para_cadeia(42);g=juntar(g,a);inteiro i=0;enquanto(i<150){cadeia t=inteiro_para_cadeia(i);i+=1;}exibir("gc ");exibir(a);exibir(" ");exibir(g);retorne 0;}',
        'arenaerro.lp':'cadeia v[64];inicio(){inteiro i=0;enquanto(i<64){v[i]=inteiro_para_cadeia(i);i+=1;}cadeia a=inteiro_para_cadeia(65);exibir(a);retorne 0;}',
        'cadeiaerro.lp':'inicio(){cadeia a="'+letra+'";exibir(juntar(a,a));retorne 0;}',
        'converte.lp':'inicio(){cadeia a=real_para_cadeia(-12.5);exibir("conv ");exibir(a);real x=cadeia_para_real(a);inteiro n=cadeia_para_inteiro(" -2147483648 ");exibir(" ");exibir(x);exibir(" ");exibir(n);retorne 0;}',
        'convinterro.lp':'inicio(){exibir(cadeia_para_inteiro("2147483648"));retorne 0;}',
        'convrealerro.lp':'inicio(){exibir(cadeia_para_real("1.00001"));retorne 0;}',
    }
    fat=pasta/"fontes.img"
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    arquivos_fat={}
    for i,(nome,fonte) in enumerate(fontes.items()):
        curto=f"p{i:03d}.lp"
        arq=pasta/curto;arq.write_text(fonte,encoding="utf-8")
        subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+curto.upper()],check=True)
        arquivos_fat[nome]=curto
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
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
        def carregar(nome):
            # Os casos iniciais ainda exercitam edição real; os demais usam
            # fontes imutáveis FAT para acelerar a regressão sem mudar código.
            comando("fatcopiar /"+arquivos_fat[nome]+" /"+nome,"FAT: copiado para /"+nome)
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
        editar("soma.lp",'blood test externo{prover relogio=1;afirmar(agora()==1);}inicio(){retorne 0;}')
        comando("compilar-p /soma.lp soma --substituir","P nativo: Blood test inicial aceita apenas operações puras")
        rodar("soma","resultado 21")
        carregar('erro.lp')
        comando("compilar-p /erro.lp erro","P nativo: código x86 gerado no Furya")
        rodar("erro","P nativo: divisão por zero",1)
        carregar('overflow.lp')
        comando("compilar-p /overflow.lp overflow","P nativo: código x86 gerado no Furya")
        rodar("overflow","P nativo: inteiro fora do limite",1)
        longo="a"*255+"fim"+"b"*16
        carregar('texto.lp')
        comando("compilar-p /texto.lp texto","P nativo: código x86 gerado no Furya")
        rodar("texto",longo)
        carregar('funcoes.lp')
        comando("compilar-p /funcoes.lp funcoes","P nativo: código x86 gerado no Furya")
        rodar("funcoes","funcoes 42 fat 720")
        print("OK P funções escalares em ring3: parâmetros na ordem, locais distintos, fatorial 720.")
        carregar('recursao.lp')
        comando("compilar-p /recursao.lp recursao","P nativo: código x86 gerado no Furya")
        rodar("recursao","P nativo: limite de pilha de chamadas",1)
        print("OK recursão excedente termina com retorno 1, sem falha do kernel.")
        carregar('reais.lp')
        comando("compilar-p /reais.lp reais","P nativo: código x86 gerado no Furya")
        rodar("reais","real 2.5 raiz 2.0 pot 8.0 arred -2 ok")
        carregar('realerro.lp')
        comando("compilar-p /realerro.lp realerro","P nativo: código x86 gerado no Furya")
        rodar("realerro","P nativo: real inválido ou fora do limite",1)
        carregar('realzero.lp')
        comando("compilar-p /realzero.lp realzero","P nativo: código x86 gerado no Furya")
        rodar("realzero","P nativo: divisão por zero",1)
        print("OK reais P compilados: promoção, função, operações, raiz/potência/arredondamento, comparação mista, overflow e zero.")
        # Somente arquivos de prova já exercitados, dentro do disco temporário.
        # BRFS tem 64 entradas; evitar que o teste cresça além do volume.
        for velho in ("soma","erro","overflow","texto","funcoes","recursao","reais","realerro","realzero"):
            comando("apagar /apps/"+velho+".brx","Removido.")

        carregar('arrays.lp')
        comando("compilar-p /arrays.lp arrays","P nativo: código x86 gerado no Furya")
        rodar("arrays","arrays 42 real 2.5")
        carregar('vetorerro.lp')
        comando("compilar-p /vetorerro.lp vetorerro","P nativo: código x86 gerado no Furya")
        rodar("vetorerro","P nativo: índice fora do vetor ou matriz",1)
        carregar('matrizerro.lp')
        comando("compilar-p /matrizerro.lp matrizerro","P nativo: código x86 gerado no Furya")
        rodar("matrizerro","P nativo: índice fora do vetor ou matriz",1)
        print("OK vetor e matriz nativos em frame privado: 42, reais 2.5, negativos/eixo inválido retorno 1.")
        carregar('registro.lp')
        comando("compilar-p /registro.lp registro","P nativo: código x86 gerado no Furya")
        rodar("registro","reg 7 42 42 1.25")
        carregar('regvetor.lp')
        comando("compilar-p /regvetor.lp regvetor","P nativo: código x86 gerado no Furya")
        rodar("regvetor","copia 42")
        print("OK registros P nativos: campos, cópia snapshot, parâmetro por valor e vetor de registros.")
        carregar('regret.lp')
        comando("compilar-p /regret.lp regret","P nativo: código x86 gerado no Furya")
        rodar("regret","ret 42 1.25")
        carregar('regrec.lp')
        comando("compilar-p /regrec.lp regrec","P nativo: código x86 gerado no Furya")
        rodar("regrec","rec 43 2")
        carregar('regerro.lp')
        comando("compilar-p /regerro.lp regerro","P nativo: código x86 gerado no Furya")
        rodar("regerro","P nativo: função de registro terminou sem retorno",1)
        print("OK retorno agregado ring3: real, zero argumentos, recursão, ausência de retorno controlada.")
        carregar('refs.lp')
        comando("compilar-p /refs.lp refs","P nativo: código x86 gerado no Furya")
        rodar("refs","refs 42 7 7 2.5")
        print("OK referências P nativas locais: um/dois níveis, reatribuição, função e real.")
        for velho in ("arrays","vetorerro","matrizerro","registro","regvetor","regret","regrec","regerro","refs"):
            comando("apagar /apps/"+velho+".brx","Removido.")

        carregar('globais.lp')
        comando("compilar-p /globais.lp globais","P nativo: código x86 gerado no Furya")
        rodar("globais","glob 42 7")
        rodar("globais","glob 42 7")
        carregar('globreg.lp')
        comando("compilar-p /globreg.lp globreg","P nativo: código x86 gerado no Furya")
        rodar("globreg","greg 42 1.25")
        carregar('globerro.lp')
        comando("compilar-p /globerro.lp globerro","P nativo: código x86 gerado no Furya")
        rodar("globerro","P nativo: índice fora do vetor ou matriz",1)
        print("OK globais P nativas: escalares/constantes, vetor/matriz, registro, execução independente e erro de índice.")
        carregar('refina.lp')
        comando("compilar-p /refina.lp refina","P nativo: código x86 gerado no Furya")
        rodar("refina","refina 7 8.5 42")
        carregar('refinval.lp')
        comando("compilar-p /refinval.lp refinval","P nativo: código x86 gerado no Furya")
        rodar("refinval","P nativo REF001: valor fora do intervalo refinado",1)
        carregar('refinret.lp')
        comando("compilar-p /refinret.lp refinret","P nativo: código x86 gerado no Furya")
        rodar("refinret","P nativo REF001: valor fora do intervalo refinado",1)
        carregar('refinsem.lp')
        comando("compilar-p /refinsem.lp refinsem","P nativo: código x86 gerado no Furya")
        rodar("refinsem","P nativo REF001: função refinada terminou sem retorno",1)
        print("OK refinamentos P nativos: inteiro/real, global, argumento e retorno inválidos, falta de retorno.")
        carregar('textoops.lp')
        comando("compilar-p /textoops.lp textoops","P nativo: código x86 gerado no Furya")
        rodar("textoops","txt 8 1 1 1 1 0 1")
        print("OK literais P nativos: função cadeia por valor, tamanho, igualdade, diferença e busca sem alocação.")
        carregar('dinamica.lp')
        comando("compilar-p /dinamica.lp dinamica","P nativo: código x86 gerado no Furya")
        rodar("dinamica","din id -42 ok 9 1 1")
        rodar("dinamica","din id -42 ok 9 1 1")
        carregar('arenagc.lp')
        comando("compilar-p /arenagc.lp arenagc","P nativo: código x86 gerado no Furya")
        rodar("arenagc","gc 42 fixo42")
        carregar('arenaerro.lp')
        comando("compilar-p /arenaerro.lp arenaerro","P nativo: código x86 gerado no Furya")
        rodar("arenaerro","P nativo: cadeia excede 511 bytes ou arena de 64 cadeias esgotada",1)
        letra="a"*260
        carregar('cadeiaerro.lp')
        comando("compilar-p /cadeiaerro.lp cadeiaerro","P nativo: código x86 gerado no Furya")
        rodar("cadeiaerro","P nativo: cadeia excede 511 bytes ou arena de 64 cadeias esgotada",1)
        print("OK cadeias P nativas: concatenação, inteiro negativo, igualdade, coleta conservadora, raízes globais/locais e limites.")
        carregar('converte.lp')
        comando("compilar-p /converte.lp converte","P nativo: código x86 gerado no Furya")
        rodar("converte","conv -12.5 -12.5 -2147483648")
        carregar('convinterro.lp')
        comando("compilar-p /convinterro.lp convinterro","P nativo: código x86 gerado no Furya")
        rodar("convinterro","P nativo: conversão de cadeia inválida ou fora do limite",1)
        carregar('convrealerro.lp')
        comando("compilar-p /convrealerro.lp convrealerro","P nativo: código x86 gerado no Furya")
        rodar("convrealerro","P nativo: conversão de cadeia inválida ou fora do limite",1)
        print("OK conversão nativa cadeia/inteiro/real: INT_MIN, negativo, overflow e precisão inválida.")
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
