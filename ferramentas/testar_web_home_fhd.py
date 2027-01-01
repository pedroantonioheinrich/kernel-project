#!/usr/bin/env python3
"""Hero real do Furya Web: pesquisa sem GET antes do Enter, links e busca interna."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-web-home-fhd-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.aguardar(lambda:"SISTEMA: pronto" in t.ler_serial(),30)
        q.tecla("f11");t.exigir("NAVEGADOR: início interno");q.imagem("342-web-home-fhd")
        # Cursor sobre primeiro link; a prévia de destino muda o rodapé,
        # não inicia uma requisição. Coordenadas da janela FHD padrão.
        q.mover(-760,-78);time.sleep(.4);q.imagem("342-web-home-hover")
        def acento(nome):
            with (t.SAIDA/(nome+".ppm")).open("rb") as fd:
                fd.readline();fd.readline();fd.readline();d=fd.read()
            return sum(d[j*1920*3+24*3:j*1920*3+110*3].count(bytes((184,255,54))) for j in range(983,1001))
        assert acento("342-web-home-hover")>acento("342-web-home-fhd")
        assert "NAVEGADOR: GET" not in t.ler_serial()
        q.mover(790,-200);time.sleep(.4);q.botao(True);time.sleep(.4);q.botao(False);t.exigir("NAVEGADOR: pesquisa pelo início")
        q.digitar("linguagem c");q.imagem("343-web-home-pesquisa")
        assert "NAVEGADOR: GET" not in t.ler_serial() and "NAVEGADOR: pesquisa DuckDuckGo" not in t.ler_serial()
        q.tecla("esc");q.tecla("ctrl+f");q.digitar("sem internet");t.exigir("NAVEGADOR: busca total 1");q.tecla("esc")
        q.tecla("tab");q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: Rede indisponível")>=2)
        q.tecla("backspace");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: início interno")>=2)
        assert "NAVEGADOR: GET" not in t.ler_serial() and q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK início Web FHD: visual real, pesquisa por clique sem GET, busca e navegação interna preservadas.")
