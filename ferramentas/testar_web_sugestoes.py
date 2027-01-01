#!/usr/bin/env python3
"""Favorito, URL sugerida sem GET, reabertura de aba e proteção local."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-sugestoes-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("imprimir nota de teste > /nota.txt")
        q.tecla("f11")
        def endereco(s):
            q.tecla("ctrl+l")
            for ch in s:
                if ch==":":q.tecla("shift+semicolon")
                else:q.digitar(ch)
            q.tecla("ret")
        endereco("brfs:/nota.txt");t.exigir("NAVEGADOR: BRFS /nota.txt | nota.txt")
        q.tecla("ctrl+d");t.exigir("NAVEGADOR: favorito salvo")
        q.tecla("ctrl+t");t.exigir("NAVEGADOR: nova aba")
        q.digitar("br");q.tecla("down");q.imagem("295-web-sugestoes")
        antes=t.ler_serial().count("NAVEGADOR: BRFS /nota.txt | nota.txt")
        q.tecla("tab");t.exigir("NAVEGADOR: sugestão preenchida sem navegar")
        assert t.ler_serial().count("NAVEGADOR: BRFS /nota.txt | nota.txt")==antes
        q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: BRFS /nota.txt | nota.txt")==antes+1)
        q.tecla("ctrl+w");t.exigir("NAVEGADOR: aba fechada")
        q.tecla("ctrl+shift+t");t.exigir("NAVEGADOR: aba reaberta")
        t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: BRFS /nota.txt | nota.txt")==antes+2)
        q.imagem("296-web-aba-reaberta")
        assert "NAVEGADOR: GET" not in t.ler_serial()
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK navegador: favorito Ctrl+D, sugestão local e Tab sem navegação, reabertura Ctrl+Shift+T.")
