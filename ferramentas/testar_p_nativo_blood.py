#!/usr/bin/env python3
"""P Blood e modelos código i386 real, fontes UTF-8 sintéticas via FAT descartável."""
import os,pathlib,subprocess,sys,tempfile,re,json
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-blood-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    with disco.open("r+b") as f:f.truncate(16777216) # somente fixture descartável
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    validos=['{}','[]','  true \t','-0.01e+3','"ação"','{"a":[1,false,null],"b":"\\uD83D\\uDE00"}','"\\u0000"','['*16+'0'+']'*16,'{"a":1,"a":2}']
    invalidos=['','[1,]','{"a":1,}','{"a" 1}','01','1.','1e+','-','"\\uD800"','"\\uDC00"','"\\uD800\\u1234"','"\\q"','true false','['*17+'0'+']'*17]
    def lit(s):return json.dumps(s,ensure_ascii=False)
    fonte='inicio(){exibir("json ");'+''.join('exibir(json_valido('+lit(j)+'));' for j in validos+invalidos)+'exibir(" ");exibir(json_tamanho('+lit('{"a":[1,2],"b":false}')+'));exibir(" ");exibir(json_tamanho('+lit('[0,[],{},null]')+'));retorne 0;}'
    doc='{"a":"ação","\\u00E9":"\\uD83D\\uDE00","empty":"","list":[1, {"k":true}],"\\u0000":"bad","":42}'
    consulta='inicio(){cadeia d='+lit(doc)+';exibir("campo ");exibir(json_obter(d,"a"));exibir(" ");exibir(json_existe(d,"é"));exibir(" ");exibir(json_obter(d,"é"));exibir(" ");exibir(json_existe(d,"ausente"));exibir(" ");exibir(json_obter(d,""));exibir(" ");exibir(tamanho_texto(json_obter(d,"empty")));exibir(" ");exibir(json_indice(json_obter(d,"list"),1));exibir(" ");exibir(json_indice('+lit('["\\u00e7","x"]')+',0));retorne 0;}'
    fontes={
      "blood.lp":'inteiro g=5;cadeia gtexto="raiz42";funcao inteiro dobro(inteiro n){retorne n*2;}blood test muda{g=7;gtexto=juntar(gtexto,"novo");inteiro i=0;enquanto(i<120){cadeia t=inteiro_para_cadeia(i);i+=1;}afirmar(g==7,"global");afirmar(gtexto=="raiz42novo");afirmar(dobro(21)==42);}blood test restaura{afirmar(g==5);afirmar(gtexto=="raiz42");}inicio(){exibir("apos ");exibir(g);exibir(" ");exibir(gtexto);retorne 0;}',
      "bfalha.lp":'funcao inteiro ruim(inteiro n){retorne 1/n;}blood test falha{afirmar(0,"falha esperada");}blood test erro{inteiro n=ruim(0);afirmar(n==0);}blood test segue{afirmar(1);}inicio(){exibir("NAO DEVE EXECUTAR");retorne 0;}',
      "prover.lp":'blood test externo{prover relogio=1;afirmar(agora()==1);}inicio(){retorne 0;}',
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
            comando(f"compilar-p /{nome} {n}","P nativo: Blood test inicial aceita apenas operações puras" if n=="prover" else "P nativo: código x86 gerado no Furya")
        comando("paginas",t.quadros_texto())
        executar("blood","apos 5 raiz42",0)
        t.exigir("BLOOD TEST [PASSOU]: muda");t.exigir("BLOOD TEST [PASSOU]: restaura");t.exigir("Blood tests: 2 passaram, 0 falharam.")
        antes=len(t.ler_serial());executar("bfalha","Blood tests: 1 passaram, 2 falharam.",1)
        txt=t.ler_serial()[antes:];assert "NAO DEVE EXECUTAR" not in txt
        t.exigir("BLOOD ASSERT: falha esperada");t.exigir("P nativo: divisão por zero");t.exigir("BLOOD TEST [PASSOU]: segue")
        executar("indext","Blood tests: 1 passaram, 1 falharam.",1)
        executar("modelo","P MODELO VALIDADO",0);t.exigir("MODELO [VERIFICADO NA COMPILACAO]: catraca | 2/3 estados")
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK Blood test P BRX: snapshot global/arena, asserts, recuperação após divisão/índice, bloqueio inicio, provedores recusados e modelo verificado.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
