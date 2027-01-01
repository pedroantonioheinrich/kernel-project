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
        editar("soma.lp",'inicio(){real x=1.25;exibir(x);retorne 0;}')
        comando("compilar-p /soma.lp soma --substituir","P nativo: reais")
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
