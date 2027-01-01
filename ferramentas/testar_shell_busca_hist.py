#!/usr/bin/env python3
"""Busca de comandos no PATH virtual do BRSH."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-busca-hist-") as tmp:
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
        comando("imprimir exemplo primeiro","\nexemplo primeiro\n")
        comando("imprimir exemplo segundo","\nexemplo segundo\n")
        q.tecla("ctrl+r");q.digitar("exemplo");q.imagem("175-brsh-busca-historico")
        q.tecla("ctrl+r");q.tecla("ret");t.exigir("BRSH: histórico recuperado para edição")
        assert t.ler_serial().count("\nexemplo primeiro\n")==1
        q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("\nexemplo primeiro\n")==2)
        q.digitar("imprimir preservado");q.tecla("ctrl+r");q.digitar("ausente-nunca");q.tecla("esc");q.tecla("ret");t.exigir("\npreservado\n")
        q.tecla("ctrl+r");q.digitar("exemplo");q.tecla("ctrl+r");q.tecla("ctrl+s");q.tecla("ret");q.tecla("ctrl+u")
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
    print("OK BRSH pesquisa de histórico: busca reversa, recuperação sem executar, cancelar e navegação.")
