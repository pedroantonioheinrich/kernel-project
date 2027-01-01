#!/usr/bin/env python3
"""Scripts e curingas BRFS: QEMU e disco temporário, sem acesso ao host."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-script-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","SCRIPT",str(fat),"32768"],check=True)
    fontes={
        "run":'''# script com comentários
imprimir "script:$1/$2/$#"
variaveis teste=valor
imprimir "$teste" # comentário inline ; imprimir jamais
imprimir -e 'uva\\Npera' | ordenar > /saida.txt
ler-arquivo /saida.txt
imprimir novo > /run.brsh
imprimir snapshot-ok
sair 7
imprimir jamais
''',
        "falha":"imprimir antes-falha\ncomando_inexistente\nimprimir jamais\n",
        "continua":"comando_inexistente\nimprimir status=$?\nimprimir continuo\n",
        "invalido":"imprimir jamais\nimprimir 'aspas\n",
        "entrada":"imprimir solicitacao\nler nome\nimprimir resposta=$nome\n",
    }
    for nome,conteudo in fontes.items():
        arq=pasta/(nome+".brs");arq.write_text(conteudo)
        subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()+".BRS"],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            especiais={"$":"shift+4","?":"shift+slash","'":"apostrophe","#":"shift+3",",":"comma",":":"shift+semicolon"}
            for c in s:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.exigir(esperado)
        for nome in fontes:comando(f"fatcopiar /{nome}.brs /{nome}.brsh",f"FAT: copiado para /{nome}.brsh")
        comando('rodar-script /run.brsh "ola mundo" furya',"script:ola mundo/furya/2")
        t.exigir("\nvalor\n");t.exigir("\npera\nuva\n");t.exigir("\nsnapshot-ok\n");t.exigir("BRSH: script finalizado, status 7.")
        comando("imprimir $?","\n7\n");comando("ver /run.brsh","\nnovo\n")
        comando("rodar-script /falha.brsh","BRSH: script finalizado, status 127.")
        comando("rodar-script --continuar /continua.brsh","\ncontinuo\n");t.exigir("\nstatus=127\n");t.exigir("BRSH: script finalizado, status 0.")
        comando("rodar-script /invalido.brsh","Sintaxe inválida na linha 2. Script não executado.")
        comando("rodar-script /entrada.brsh","\nsolicitacao\n")
        q.tecla("f3");q.digitar("123");q.tecla("f1");q.comando("pedro");t.exigir("\nresposta=pedro\n")
        comando("rodar-script /entrada.brsh","BRSH: iniciando script /entrada.brsh")
        q.tecla("esc");t.exigir("BRSH: script finalizado, status 130.")
        assert "\njamais\n" not in t.ler_serial()
        comando("imprimir b > /b.txt","brsh> imprimir b > /b.txt")
        comando("imprimir a > /a.txt","brsh> imprimir a > /a.txt")
        comando("imprimir c > /.oculto.txt","brsh> imprimir c > /.oculto.txt")
        comando("imprimir *.txt","\na.txt b.txt saida.txt\n")
        comando("imprimir /?.txt","\n/a.txt /b.txt\n")
        comando("imprimir '*.txt'","\n*.txt\n")
        comando("ler-arquivo /?.txt | contar linhas","\n2\n")
        comando("imprimir x > *.txt","Curingas não são aceitos em redirecionamentos.")
        comando("remover-arquivo /?.txt","Informe um nome válido.")
        comando("imprimir *.ausente","Curinga sem correspondência.")
        comando("imprimir /*/a.txt","Curingas somente no último componente")
        comando("ver /a.txt","\na\n")
        comando('imprimir --formato "%S %D %.2F" ana 27 9.5',"\nana 27 9.50\n")
        comando('imprimir --formato "%#X %.2E" 255 999.5',"\n0XFF 1.00E+03\n")
        comando('imprimir --formato "%D" abc > /nao.txt',"Valores não correspondem ao formato.")
        comando("ver /nao.txt","Arquivo não encontrado.")
        q.imagem("97-brsh-scripts-glob")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH scripts: snapshot, argumentos, status, entrada, abortar, comentários, pré-validação, curingas, proteção.")
