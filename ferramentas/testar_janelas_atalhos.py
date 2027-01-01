#!/usr/bin/env python3
"""Alt+Tab, Alt+F4 e clique duplo da barra de título em Full HD."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-janelas-atalhos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.aguardar(lambda:"SISTEMA: pronto" in t.ler_serial(),30)
        q.tecla("f11");t.exigir("NAVEGADOR: início interno")
        q.tecla("alt+tab");t.exigir("JANELA: Alt+Tab");q.comando("imprimir janela ativa");t.exigir("\njanela ativa\n")
        q.tecla("alt+tab");t.aguardar(lambda:t.ler_serial().count("JANELA: Alt+Tab")==2);q.imagem("335-janelas-alt-tab")
        q.tecla("alt+f4");t.exigir("JANELA: Alt+F4");q.comando("imprimir navegador fechado");t.exigir("\nnavegador fechado\n")
        q.tecla("f2");t.exigir("JANELA: Editor")
        q.mover(-760,-450);time.sleep(.5);q.imagem("336-janelas-antes-duplo")
        def botao(down,espera):
            q.enviar("input-send-event",{"events":[{"type":"btn","data":{"down":down,"button":"left"}}]})
            time.sleep(espera)
        botao(True,.12);botao(False,.10);botao(True,.12);botao(False,.10);q.imagem("336-janelas-depois-duplo")
        t.exigir("JANELA: maximizada Editor")
        q.imagem("336-janelas-duplo-clique")
        q.mover(0,-22);time.sleep(.35)
        botao(True,.12);botao(False,.10);botao(True,.12);botao(False,.10)
        t.exigir("JANELA: restaurada Editor");q.imagem("336-janelas-restaurada")
        q.tecla("ctrl+alt+up");t.aguardar(lambda:t.ler_serial().count("JANELA: maximizada Editor")==2)
        q.tecla("ctrl+alt+down");t.exigir("JANELA: encaixe restaurado")
        q.tecla("ctrl+esc");q.digitar("dev");q.tecla("ret");t.exigir("MENU: abrir Furya Dev")
        t.aguardar(lambda:"FURYA DEV: pronto, sem GET." in t.ler_serial(),30);q.tecla("q")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK janelas: Alt+Tab, Alt+F4, duplo clique, restauração e menu de apps.")
