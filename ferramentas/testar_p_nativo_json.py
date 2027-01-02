#!/usr/bin/env python3
"""P JSON código i386 real, fontes UTF-8 sintéticas via FAT descartável."""
import os,pathlib,subprocess,sys,tempfile,re,json
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-json-nativo-") as tmp:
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
      "jsonok.lp":fonte.encode(),
      "jsonerr.lp":'inicio(){exibir(json_tamanho("[1,]"));retorne 0;}'.encode(),
      "jsontipo.lp":'inicio(){exibir(json_tamanho("42"));retorne 0;}'.encode(),
      "jsonutf.lp":b'inicio(){exibir("utf ");exibir(json_valido("\xc0\xaf"));retorne 0;}',
      "jsonget.lp":consulta.encode(),
      "jsondup.lp":('inicio(){exibir(json_existe('+lit('{"a":1,"\\u0061":2}')+',"a"));retorne 0;}').encode(),
      "jsonabs.lp":('inicio(){exibir(json_obter('+lit('{}')+',"x"));retorne 0;}').encode(),
      "jsonnul.lp":('inicio(){exibir(json_indice('+lit('["\\u0000"]')+',0));retorne 0;}').encode(),
      "jsonidx.lp":'inicio(){exibir(json_indice("[]",-1));retorne 0;}'.encode(),
      "jsongc.lp":('inicio(){cadeia d='+lit('{"a":"fixo"}')+';cadeia a=json_obter(d,"a");inteiro i=0;enquanto(i<130){cadeia b=json_obter(d,"a");i+=1;}exibir("gc ");exibir(a);retorne 0;}').encode(),
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_bytes(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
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
        executar("jsonok","json "+"1"*len(validos)+"0"*len(invalidos)+" 2 4",0)
        executar("jsonerr","P nativo JSON001: documento inválido",1)
        executar("jsontipo","P nativo JSON003: tipo de recipiente incompatível",1)
        executar("jsonutf","utf 0",0)
        executar("jsonget",'campo ação 1 😀 0 42 0 {"k":true} ç',0)
        executar("jsondup","P nativo JSON004: chave ambígua duplicada",1)
        executar("jsonabs","P nativo JSON002: campo ou índice ausente",1)
        executar("jsonnul","P nativo JSON005: texto contém NUL ou excede limite",1)
        executar("jsonidx","P nativo JSON002: campo ou índice ausente",1)
        executar("jsongc","gc fixo",0)
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK JSON P nativo: gramática, consulta chave/índice, duplicata, NUL, Unicode, profundidade16, GC e quadros recuperados.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
