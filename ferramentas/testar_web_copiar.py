#!/usr/bin/env python3
"""Links em novas abas e cópia da página renderizada."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-leitura-2-") as tmp:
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
        q.tecla("tab");q.tecla("ctrl+ret");t.exigir("NAVEGADOR: link em nova aba");t.exigir("NAVEGADOR: BRFS /nota.txt | nota.txt")
        q.tecla("ctrl+tab");t.exigir("NAVEGADOR: aba ativa 1")
        q.tecla("tab");q.tecla("ctrl+ret");t.exigir("NAVEGADOR: aba ativa 3");t.exigir("NAVEGADOR: seção parte")
        q.tecla("ctrl+tab");q.tecla("ctrl+ret");t.exigir("NAVEGADOR: limite de abas")
        q.tecla("ctrl+shift+c");t.exigir("NAVEGADOR: página copiada");q.imagem("213-web-copiar")
        q.tecla("f1");q.comando("editor /pagina-copiada.txt");q.tecla("ctrl+v");q.tecla("f5");q.imagem("214-web-copia-editor")
        q.tecla("f1");antes=len(t.ler_serial());q.comando("ver /pagina-copiada.txt")
        t.aguardar(lambda:"Leitura BRFS sem rede." in t.ler_serial()[antes:])
        texto=t.ler_serial()[antes:];assert "Pagina local" in texto and "nao renderizar" not in texto and "<html>" not in texto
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
    print("OK Furya Web: link relativo e âncora em outra aba, limite, texto renderizado para editor sem rede.")
