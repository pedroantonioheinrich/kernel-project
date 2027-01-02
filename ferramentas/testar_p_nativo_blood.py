#!/usr/bin/env python3
"""P Blood e modelos código i386 real, fontes UTF-8 sintéticas via FAT descartável."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-blood-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    with disco.open("r+b") as f:f.truncate(16777216) # somente fixture descartável
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "blood.lp":'inteiro g=5;cadeia gtexto="raiz42";funcao inteiro dobro(inteiro n){retorne n*2;}blood test muda{g=7;gtexto=juntar(gtexto,"novo");inteiro i=0;enquanto(i<120){cadeia t=inteiro_para_cadeia(i);i+=1;}afirmar(g==7,"global");afirmar(gtexto=="raiz42novo");afirmar(dobro(21)==42);}blood test restaura{afirmar(g==5);afirmar(gtexto=="raiz42");}inicio(){exibir("apos ");exibir(g);exibir(" ");exibir(gtexto);retorne 0;}',
      "bfalha.lp":'funcao inteiro ruim(inteiro n){retorne 1/n;}blood test falha{afirmar(0,"falha esperada");}blood test erro{inteiro n=ruim(0);afirmar(n==0);}blood test segue{afirmar(1);}inicio(){exibir("NAO DEVE EXECUTAR");retorne 0;}',
      "prover.lp":'blood test externo{inteiro n;ler(n);}inicio(){retorne 0;}',
      "mock.lp":(root.parent/"programas/p/avancado/blood.lp").read_text().replace("cadeia texto =","cadeia conteudo =").replace("iguais(texto,","iguais(conteudo,").replace("https://example.com","http://demo.furya.test").replace('exibir("P APOS TESTES");','se(arquivo_existe("nao_gravar.txt")){retorne 12;} exibir("P APOS TESTES");'),
      "mocksvc.lp":'blood test efeitos{prover relogio=90061000;afirmar(data_hora()=="1970-01-02 01:01:01");prover relogio=2147483647;afirmar(data_hora()=="1970-01-25 20:31:23");afirmar(quantidade_argumentos()==0);afirmar(argumento(0)=="");afirmar(ambiente("chave")=="");afirmar(ipc_status()==0);afirmar(ipc_publicar("canal")==-13);afirmar(ipc_status()==-13);afirmar(ipc_localizar("canal")==-13);afirmar(ipc_enviar(42,"ola")==-13);afirmar(ipc_enviar_hex(42,"01")==-13);afirmar(ipc_receber()=="");afirmar(ipc_receber_hex()=="");afirmar(ipc_origem()==0);afirmar(ipc_fechar()==-13);afirmar(grafico_abrir()==-13);afirmar(grafico_limpar(0)==-13);afirmar(grafico_retangulo(0,0,1,1,0)==-13);afirmar(grafico_linha(0,0,1,1,0)==-13);afirmar(grafico_circulo(0,0,1,0)==-13);afirmar(grafico_texto(0,0,0,"x")==-13);afirmar(grafico_apresentar()==-13);afirmar(grafico_tecla()==-13);afirmar(grafico_clique()==-13);afirmar(grafico_ponteiro()==-13);afirmar(grafico_fechar()==-13);}blood test limpa{afirmar(ipc_status()==0);afirmar(ipc_origem()==0);afirmar(data_hora()=="1970-01-01 00:00:00");}inicio(){exibir("MOCK SERVICOS OK");retorne 0;}',
      "mockerr.lp":'blood test erro{prover relogio=-1;cadeia d=data_hora();}blood test arg{cadeia a=argumento(1);}blood test segue{afirmar(1);}inicio(){retorne 0;}',
      "mockfs.lp":'blood test fx{prover fs="AçB";afirmar(tamanho_arquivo("a")==4);afirmar(ler_trecho_arquivo("a",1,2)=="ç");afirmar(ler_trecho_arquivo("a",0,2)=="A");afirmar(ler_trecho_arquivo("a",4,8)=="");afirmar(ler_trecho_arquivo("a",1,0)=="");afirmar(anexar_arquivo("a","x")==-13);afirmar(remover_arquivo("a")==-13);afirmar(renomear_arquivo("a","b")==-13);afirmar(listar_arquivos()=="");}blood test limpa{afirmar(tamanho_arquivo("a")==-2);}inicio(){exibir("FS MOCK OK");retorne 0;}',
      "mockbad.lp":'blood test erro{prover fs="AçB";cadeia res=ler_trecho_arquivo("a",2,0);}blood test curto{prover fs="AçB";cadeia res=ler_trecho_arquivo("a",1,1);}blood test ausente{cadeia res=ler_trecho_arquivo("a",0,1);}blood test segue{afirmar(1);}inicio(){retorne 0;}',
      "mockgc.lp":'funcao inteiro clock() efeitos relogio{retorne agora();}blood test mocks{prover fs=juntar("no","vo");prover rede=juntar("pa","gina");prover relogio=42;prover aleatorio=7;inteiro i=0;enquanto(i<120){cadeia tmp=inteiro_para_cadeia(i);i+=1;}afirmar(ler_arquivo("a")=="novo");afirmar(requisitar("http://demo.furya.test")=="pagina");afirmar(clock()==42);afirmar(aleatorio()==7);afirmar(arquivo_existe("a"));esperar(600000);afirmar(clock()==42);}blood test limpa{afirmar(!arquivo_existe("a"));afirmar(ler_arquivo("a")=="");afirmar(clock()==0);afirmar(aleatorio()==0);}inicio(){se(clock()<=0){retorne 13;}exibir("MOCKS OK");retorne 0;}',
      "indext.lp":'blood test erro{inteiro v[2];inteiro i=2;afirmar(v[i]==0);}blood test segue{afirmar(1);}inicio(){retorne 0;}',
      "modelo.lp":(root.parent/"programas/p/avancado/modelo.lp").read_text(),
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
            comando(f"compilar-p /{nome} {n}","P nativo: efeito de Blood test ainda não simulado" if n=="prover" else "P nativo: código x86 gerado no Furya")
        comando("paginas",t.quadros_texto())
        executar("blood","apos 5 raiz42",0)
        t.exigir("BLOOD TEST [PASSOU]: muda");t.exigir("BLOOD TEST [PASSOU]: restaura");t.exigir("Blood tests: 2 passaram, 0 falharam.")
        antes=len(t.ler_serial());executar("bfalha","Blood tests: 1 passaram, 2 falharam.",1)
        txt=t.ler_serial()[antes:];assert "NAO DEVE EXECUTAR" not in txt
        t.exigir("BLOOD ASSERT: falha esperada");t.exigir("P nativo: divisão por zero");t.exigir("BLOOD TEST [PASSOU]: segue")
        executar("indext","Blood tests: 1 passaram, 1 falharam.",1)
        executar("mock","P APOS TESTES",0);t.exigir("BLOOD TEST [PASSOU]: servicos_controlados");t.exigir("BLOOD TEST [PASSOU]: provedores_limpos")
        executar("mocksvc","MOCK SERVICOS OK",0);t.exigir("BLOOD TEST [PASSOU]: efeitos")
        executar("mockerr","Blood tests: 1 passaram, 2 falharam.",1)
        executar("mockfs","FS MOCK OK",0);t.exigir("BLOOD TEST [PASSOU]: fx")
        executar("mockbad","Blood tests: 1 passaram, 3 falharam.",1)
        executar("mockgc","MOCKS OK",0);t.exigir("BLOOD TEST [PASSOU]: limpa");t.exigir("BLOOD TEST [PASSOU]: mocks")
        executar("modelo","P MODELO VALIDADO",0);t.exigir("MODELO [VERIFICADO NA COMPILACAO]: catraca | 2/3 estados")
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK Blood test P BRX: snapshot global/arena, asserts, recuperação após divisão/índice, bloqueio inicio, provedores simulados/GC e efeitos não implementados recusados, modelo verificado.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
