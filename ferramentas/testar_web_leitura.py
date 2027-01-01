#!/usr/bin/env python3
"""Leitura de documentação local com preformatado, tabela, Unicode e pesquisa."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-leitura-") as tmp:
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
        q.comando("editor /manual-local.html")
        digitar('<html><head><title>Guia local</title></head><body><h1>Programar no Furya</h1><pre>inicio(){\n    exibir(&quot;OI&quot;);\n    retorne 0;\n}</pre><table><tr><th>Comando</th><th>Estado</th></tr><tr><td>P</td><td>Ativo</td></tr></table><p>Se&#231;ao de guia</p></body></html>')
        q.tecla("f5");q.tecla("f11");endereco("brfs:/manual-local.html")
        t.exigir("NAVEGADOR: BRFS /manual-local.html | Guia local");q.imagem("207-web-codigo")
        q.tecla("ctrl+f");q.digitar("retorne");t.exigir("NAVEGADOR: busca ocorrência 1/1");q.imagem("208-web-codigo-busca");q.tecla("esc")
        q.tecla("ctrl+s");q.digitar("guia-code");q.tecla("ret");t.exigir("NAVEGADOR: exportado /downloads/guia-code.txt")
        q.tecla("f1");q.comando("ler-arquivo /downloads/guia-code.txt");t.exigir("\n    retorne 0;\n");t.exigir("Comando | Estado");t.exigir("Seçao de guia")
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
    print("OK Furya Web leitura: código com recuo, tabela, entidade Unicode, busca e exportação fiel sem rede.")
