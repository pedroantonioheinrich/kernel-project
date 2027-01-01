#!/usr/bin/env python3
"""Rodinha PS/2 real no QEMU: navegador, manual e terminal; cliques preservados."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-mouse-rolagem-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","SCROLL",str(fat),"32768"],check=True)
    (pasta/"PAGINA.TXT").write_text("\n".join("Linha %02d | Furya Web" % x for x in range(1,41))+"\n")
    subprocess.run(["mcopy","-i",str(fat),str(pasta/"PAGINA.TXT"),"::/PAGINA.TXT"],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("MOUSE: roda PS/2 ativa")
        def roda(direcao):
            b="wheel-down" if direcao>0 else "wheel-up"
            for down in (True,False):
                q.enviar("input-send-event",{"events":[{"type":"btn","data":{"down":down,"button":b}}]})
                time.sleep(.25)
        q.comando("fatcopiar /pagina.txt /pagina.txt");t.exigir("FAT: copiado para /pagina.txt")
        q.tecla("f11");q.tecla("ctrl+l");q.digitar("brfs");q.tecla("shift+semicolon");q.digitar("/pagina.txt");q.tecla("ret")
        t.exigir("NAVEGADOR: BRFS /pagina.txt | pagina.txt")
        q.imagem("261-web-antes-roda");roda(1);t.exigir("NAVEGADOR: rolagem 3")
        q.imagem("262-web-depois-roda");roda(-1);t.exigir("NAVEGADOR: rolagem 0")
        q.tecla("f9");roda(1);t.exigir("MANUAL: rolagem ")
        q.imagem("263-manual-roda")
        q.tecla("f1");q.comando("ver /pagina.txt");t.exigir("Linha 40 | Furya Web")
        roda(-1);t.exigir("BRSH: saída antiga");q.imagem("264-brsh-roda")
        roda(1);t.exigir("BRSH: saída ao vivo")
        # Depois da negociação de quatro bytes, movimento e clique ainda funcionam.
        q.mover(-350,-278);q.botao(True);q.botao(False)
        t.exigir("MENU: aberto")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK mouse roda PS/2: navegador, manual, scrollback terminal e clique preservado.")
