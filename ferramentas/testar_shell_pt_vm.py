#!/usr/bin/env python3
"""Comandos estilo brsh original e gramática dentro do Furya, disco descartável."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-pt-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(cmd,msg):
            especiais={"$":"shift+4","?":"shift+slash",":":"shift+semicolon", "'":"apostrophe",",":"comma"}
            for c in cmd:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.exigir(msg)
        comando("criar-pasta notas; ir-para notas; mostrar-dir","\n/notas\n")
        comando("criar-pasta sub && imprimir criada || imprimir falhou","\ncriada\n")
        comando("criar-pasta sub && imprimir jamais || imprimir falhou","\nfalhou\n")
        assert "\njamais\n" not in t.ler_serial()
        comando("variaveis NOME=\"Ana Silva\"; imprimir \"$NOME\"","\nAna Silva\n")
        comando("ir-para /ausente; imprimir $?","\n1\n")
        comando("imprimir '$?'","\n$?\n")
        comando("imprimir --separador ',' a b c","\na,b,c\n")
        comando("criar-arquivo nota.txt","Arquivo criado.")
        q.comando("editor nota.txt");t.exigir("JANELA: Editor");q.digitar("abc");q.tecla("f5");t.exigir("EDITOR: documento guardado no disco")
        q.tecla("f1");comando("ir-para /; copiar-pasta /notas /copia","Copiado: /copia")
        comando("ler-arquivo /copia/nota.txt","\nabc\n")
        comando("adicionar-no-arquivo /notas/nota.txt /copia/nota.txt; ler-arquivo /copia/nota.txt","\nabcabc\n")
        comando("sobrescrever-arquivo /notas/nota.txt /copia/nota.txt","Gravado: /copia/nota.txt")
        comando("mover-arquivo /copia/nota.txt /copia/renomeado.txt","Movido: /copia/renomeado.txt")
        comando("remover-arquivo /copia/renomeado.txt","Removido.")
        comando("ler resposta","brsh> ler resposta")
        q.comando("valor escolhido");comando("imprimir $resposta","\nvalor escolhido\n")
        comando("remover-variavel resposta; imprimir x$resposta","\nx\n")
        comando("ajuda ir-para","IR-PARA [pasta|-]")
        q.digitar("linha errada");q.tecla("ctrl+u");comando("imprimir limpa","\nlimpa\n")
        q.digitar("cancelar");q.tecla("ctrl+c");t.exigir("^C")
        comando("imprimir $?","\n130\n")
        q.imagem("84-brsh-portugues")
        comando("sair 0","Sessão do terminal recolhida.")
        q.tecla("f1");comando("imprimir ativo","\nativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK brsh PT: gramática, status, variáveis, entrada, comandos de arquivos/pastas, edição de linha e sessão.")
