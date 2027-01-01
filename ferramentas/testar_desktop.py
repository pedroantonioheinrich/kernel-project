#!/usr/bin/env python3
"""Testa desktop modernizado com mouse virtual, sem disco pessoal."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-desktop-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("Furya OS | inicialização");t.exigir("Furya OS | terminal brsh")
        q.comando("sobre");t.exigir("Furya OS | x86 32 bits | C + Assembly + LinguagemP")
        q.mover(304,-224);q.botao(True);q.botao(False);t.exigir("JANELA: minimizada Terminal");q.imagem("46-desktop-furya")
        q.mover(-514,34);q.botao(True);q.botao(False);t.exigir("JANELA: Editor")
        q.mover(454,-19);q.botao(True);q.botao(False);t.exigir("JANELA: maximizada Editor");q.imagem("47-editor-maximizado")
        q.mover(100,-23);q.botao(True);q.botao(False);t.exigir("JANELA: restaurada Editor");q.imagem("48-editor-restaurado")
        q.mover(-674,506);q.botao(True);q.botao(False)
        q.comando("imprimir desktop ativo");t.exigir("\ndesktop ativo\n")
        q.mover(0,-552);q.botao(True);q.botao(False);q.imagem("49-menu-novo");q.tecla("esc")
        assert q.enviar("query-status")["running"]
        print("OK desktop, minimizar, atalhos, maximizar, restaurar, barra de tarefas e menu.")
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
