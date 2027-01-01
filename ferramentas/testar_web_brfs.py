#!/usr/bin/env python3
"""Navegação local BRFS sem rede: HTML, texto, links, seção, favoritos e exportação."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-brfs-") as tmp:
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
        q.comando("editor /index.html")
        digitar('<html><head><title>Pagina local</title></head><body><h1>Furya offline</h1><a href="nota.txt">Texto local</a><a href="#parte">Secao</a><h2 id="parte">Secao local</h2><p>Leitura BRFS sem rede.</p><script>nao renderizar</script></body></html>')
        q.tecla("f5");q.tecla("f1");q.comando('imprimir texto local > /nota.txt')
        q.tecla("f11")
        endereco("brfs:/index.html");t.exigir("NAVEGADOR: BRFS /index.html | Pagina local")
        q.imagem("205-web-brfs")
        q.tecla("tab");q.tecla("ret");t.exigir("NAVEGADOR: BRFS /nota.txt | nota.txt")
        q.tecla("backspace");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: BRFS /index.html | Pagina local")==2)
        endereco("#parte");t.exigir("NAVEGADOR: seção parte")
        q.tecla("f7");q.tecla("a");t.exigir("NAVEGADOR: favorito salvo");q.tecla("esc")
        q.tecla("ctrl+h");t.exigir("NAVEGADOR: histórico da aba aberto");q.tecla("esc")
        endereco("brfs:/ausente.txt");t.exigir("NAVEGADOR: arquivo BRFS ausente")
        endereco("brfs:/index.html");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: BRFS /index.html | Pagina local")==3)
        q.tecla("ctrl+s");q.digitar("offline");q.tecla("ret");t.exigir("NAVEGADOR: exportado /downloads/offline.txt")
        assert "NAVEGADOR: GET" not in t.ler_serial()
        q.tecla("f1");q.comando("ler-arquivo /downloads/offline.txt");t.exigir("Leitura BRFS sem rede.")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Web BRFS: HTML/texto real, link relativo, âncora, favoritos, histórico, exportação e nenhum GET.")
