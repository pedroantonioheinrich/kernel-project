#!/usr/bin/env python3
"""Navegação local BRFS sem rede: HTML, texto, links, seção, favoritos e exportação."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-explorador-web-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def digitar(s):
            for c in s:
                if c==":":q.tecla("shift+semicolon")
                elif c=="#":q.tecla("shift+3")
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
        def endereco(s):
            q.tecla("ctrl+l");digitar(s);q.tecla("ret")
        q.comando("editor /index.html");digitar('<html><title>Pagina local</title><h1>Furya offline</h1></html>')
        q.tecla("f5");q.tecla("f1");q.comando("editor /dados.json");digitar('{"ok":42}');q.tecla("f5")
        q.tecla("f8");q.tecla("ctrl+f");q.digitar("index.html");q.tecla("ctrl+ret")
        t.exigir("NAVEGADOR: BRFS /index.html | Pagina local");t.exigir("EXPLORADOR: aberto no Furya Web");q.imagem("344-explorador-html-web")
        q.tecla("f8");q.tecla("esc");q.tecla("ctrl+f");q.digitar("dados.json");q.tecla("ret");t.exigir("EXPLORADOR: localizado /dados.json")
        q.imagem("345-explorador-botao-web")
        # HD janela 900x590 em (62,71); botão no rodapé da área útil.
        q.mover(380,238);q.botao(True);q.botao(False)
        t.exigir("NAVEGADOR: BRFS /dados.json | dados.json");q.imagem("346-explorador-json-web")
        assert t.ler_serial().count("EXPLORADOR: aberto no Furya Web")==2 and "NAVEGADOR: GET" not in t.ler_serial()
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Explorador Web: Ctrl+Enter em busca HTML, botão gráfico para JSON BRFS, sem GET ou alteração.")
