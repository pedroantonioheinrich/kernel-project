#!/usr/bin/env python3
"""CLI P nativa: verificar, executar, argumentos, depurar e diagnóstico."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-cli-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(cmd,esperado):
            antes=len(t.ler_serial())
            especiais={"$":"shift+4","?":"shift+slash",":":"shift+semicolon","'":"apostrophe"}
            for c in cmd:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.aguardar(lambda:esperado in t.ler_serial()[antes:]);print("OK",esperado)
        comando("p --ajuda","P arquivo.lp [args]")
        comando("editor /cli.lp","EDITOR: aba ativa /cli.lp")
        q.digitar('inicio(){exibir(argumento(1));retorne 0;}');q.tecla("f5");q.tecla("f1")
        comando("p --verificar /cli.lp","P: fonte verificado: /cli.lp")
        assert "Compilado e iniciado" not in t.ler_serial()
        comando('p /cli.lp "cli nativa"',"cli nativa");t.exigir("[P 1] Retorno: 0")
        comando("p --depurar /cli.lp teste","[P 2] DEP: pausado")
        comando("dep-continuar 2","[P 2] Retorno: 0")
        comando("criar-arquivo /vazio.lp","Arquivo criado")
        comando("p /vazio.lp","P: fonte vazio")
        comando("editor /erro-cli.lp","EDITOR: aba ativa /erro-cli.lp")
        q.digitar("inicio(){exibir(inexistente);}");q.tecla("f5");q.tecla("f1")
        comando("p --verificar /erro-cli.lp","Variável não declarada")
        comando("imprimir $?","\n1\n")
        comando("p --verificar /ausente.lp","P exige um arquivo .lp existente.")
        comando("p --verificar /cli.lp","P: fonte verificado: /cli.lp")
        q.imagem("196-p-cli")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P CLI: ajuda, compilação sem executar, argumentos, depurar, fonte vazio, diagnóstico e status.")
