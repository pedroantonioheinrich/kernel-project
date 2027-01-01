#!/usr/bin/env python3
"""Fonte HTML inerte por aba e exportação fiel."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-fonte-") as tmp:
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
        html='<html><head><title>Teste fonte</title></head><body><h1>visivel</h1><script>segredo_local</script></body></html>'
        q.comando("editor /a.html");digitar(html);q.tecla("f5");q.tecla("f1")
        q.comando("editor /b.html");digitar("<html><title>Outra pagina</title><body>outro texto</body></html>");q.tecla("f5");q.tecla("f1")
        q.tecla("f11");endereco("brfs:/a.html");t.exigir("NAVEGADOR: BRFS /a.html | Teste fonte")
        q.tecla("ctrl+u");t.exigir("NAVEGADOR: fonte HTML aberta");q.imagem("253-web-fonte")
        q.tecla("ctrl+t");endereco("brfs:/b.html");t.exigir("NAVEGADOR: BRFS /b.html | Outra pagina")
        q.tecla("ctrl+u");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: fonte HTML aberta")==2)
        q.tecla("ctrl+tab");q.tecla("ctrl+f");q.digitar("segredo_local");t.exigir("NAVEGADOR: busca total 1");q.tecla("ret");t.exigir("NAVEGADOR: busca ocorrência 1/1")
        q.tecla("ctrl+s");q.digitar("fonte");q.tecla("ret");t.exigir("NAVEGADOR: exportado /downloads/fonte.txt")
        q.tecla("ctrl+u");t.exigir("NAVEGADOR: fonte HTML fechada");q.imagem("254-web-fonte-normal")
        q.tecla("f1");antes=len(t.ler_serial());q.comando("ver /downloads/fonte.txt")
        t.aguardar(lambda:html in t.ler_serial()[antes:])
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
    print("OK Furya Web fonte: HTML inerte, fonte por aba, busca, exportação exata e restauração offline.")
