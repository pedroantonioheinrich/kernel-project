#!/usr/bin/env python3
"""Roda PS/2 no Furya Code: visualização independente do cursor e abas."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-editor-rolagem-") as tmp:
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
        q.comando("editor /pagina.txt");t.exigir("EDITOR: documento recuperado")
        q.imagem("268-ide-final")
        roda(-1);t.exigir("EDITOR: rolagem visual ")
        q.imagem("269-ide-roda")
        # Cursor continua no fim: salvar sem editar não muda o arquivo;
        # inserir texto após rolar deve voltar ao cursor original.
        q.tecla("f5");t.exigir("EDITOR: documento guardado no disco")
        q.digitar("fim");q.tecla("f5")
        q.tecla("f1");q.comando("ver /pagina.txt")
        t.exigir("Linha 40 | Furya Web\nfim")
        q.tecla("f2");q.imagem("270-ide-cursor-final")
        q.tecla("ctrl+grave_accent");q.mover(0,150)
        roda(-1);t.exigir("BRSH: saída antiga")
        q.imagem("271-ide-terminal-roda")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK IDE roda: viewport independente do cursor, gravação sem deslocamento, cursor volta ao editar, rolagem terminal integrada.")
