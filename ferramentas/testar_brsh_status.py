#!/usr/bin/env python3
"""Cabeçalho BRSH: pasta e status real em terminal e IDE."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-status-") as tmp:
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
        comando("pasta /projetos","Pasta criada.")
        comando("ir-para /projetos","")
        comando("mostrar-dir","\n/projetos\n")
        q.imagem("222-brsh-status-ok")
        comando("testar -f /ausente","")
        q.imagem("223-brsh-status-falha")
        comando("imprimir $?","\n1\n")
        q.comando("editor /projetos/prog.lp");q.tecla("ctrl+grave_accent")
        comando("imprimir integrado","\nintegrado\n");q.imagem("224-brsh-status-integrado")
        before=(t.SAIDA/"222-brsh-status-ok.ppm").read_bytes()
        after=(t.SAIDA/"223-brsh-status-falha.ppm").read_bytes()
        assert after.count(bytes((248,125,136)))>before.count(bytes((248,125,136)))+5
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH cabeçalho: caminho real, status 1 em cor real e terminal integrado.")
