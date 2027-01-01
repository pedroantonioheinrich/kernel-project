#!/usr/bin/env python3
"""Busca de comandos no PATH virtual do BRSH."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-completar-") as tmp:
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
        q.digitar("mostr");q.tecla("tab");q.tecla("ret");t.exigir("brsh> mostrar-dir ")
        comando("criar-pasta /notas","Pasta criada.")
        comando("criar-arquivo /notas/nota.txt","Arquivo criado.")
        q.digitar("qual imp");q.tecla("tab");q.tecla("ret")
        # QUAL é um comando interno, mas argumentos completam caminhos, não builtins.
        q.digitar("ver /not");q.tecla("tab");q.digitar("no");q.tecla("tab");q.tecla("ret");t.exigir("brsh> ver /notas/nota.txt ")
        q.digitar("cal");q.tecla("tab");q.tecla("tab");q.imagem("159-brsh-tab")
        q.tecla("ctrl+u")
        comando("instalar calculo","Aplicativo instalado: /apps/calculo.brx")
        q.digitar("calculo.b");q.tecla("tab");q.tecla("ret");t.exigir("brsh> calculo.brx ");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.digitar('imprimir "ver /not');q.tecla("tab");q.digitar('"');q.tecla("ret");t.exigir("brsh> imprimir \"ver /not\"")
        comando("imprimir terminal ativo","\nterminal ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH Tab: internos, caminhos, candidatos, aplicativos PATH e aspas protegidas.")
