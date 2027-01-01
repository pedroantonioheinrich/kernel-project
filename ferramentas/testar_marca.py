#!/usr/bin/env python3
"""Introdução e identidade visual: capturar boot, saltar com Enter, ver desktop."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-marca-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    for pular in (True,False):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("INTRODUCAO: Furya OS pronto para começar.")
            if pular:
                q.imagem("65-furya-introducao");q.tecla("ret")
            t.exigir("SISTEMA: pronto")
            if pular:
                q.mover(304,-224);q.botao(True);q.botao(False);t.exigir("JANELA: minimizada Terminal");q.imagem("66-furya-desktop")
                for tecla,nome in (("f2","67-furya-editor"),("f3","68-furya-calculadora"),("f4","69-furya-monitor"),("f8","70-furya-arquivos"),("f9","71-furya-manual")):
                    q.tecla(tecla);q.imagem(nome)
            q.tecla("f1");q.comando("sobre");t.exigir("Furya OS | x86 32 bits | C + Assembly + LinguagemP")
            assert q.enviar("query-status")["running"]
        except Exception:print(t.ler_serial(),file=sys.stderr);raise
        finally:
            if q:
                try:q.enviar("quit")
                except Exception:pass
                q.fechar()
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=4)
    print("OK introdução gráfica, salto por Enter, abertura automática e desktop.")
