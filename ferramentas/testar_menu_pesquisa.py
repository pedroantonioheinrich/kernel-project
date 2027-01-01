#!/usr/bin/env python3
"""Menu Iniciar pesquisável e teclado com isolamento de foco."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-menu-pesquisa-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("Furya OS | inicialização");t.exigir("Furya OS | terminal brsh")
        q.tecla("ctrl+esc");t.exigir("MENU: aberto");q.imagem("228-menu-pesquisa")
        q.digitar("web");q.imagem("229-menu-filtrado");q.tecla("ret");t.exigir("MENU: abrir Furya Web");t.exigir("JANELA: Navegador")
        q.tecla("f1");q.tecla("ctrl+esc");q.digitar("zzzz");q.tecla("ret");q.imagem("230-menu-vazio")
        q.tecla("esc");q.comando("imprimir terminal ativo");t.exigir("\nterminal ativo\n")
        assert "Comando desconhecido: zzzz" not in t.ler_serial()
        q.tecla("ctrl+esc");q.digitar("graf");q.tecla("ret");t.exigir("MENU: abrir Gráficos")
        # Desligar é a última ação desde a inclusão da saída segura.
        q.tecla("f1");q.tecla("ctrl+esc");q.tecla("end");q.tecla("ret")
        t.exigir("ENERGIA: confirmação aberta");q.tecla("esc");t.exigir("ENERGIA: cancelado")
        q.tecla("ctrl+esc");q.tecla("end");q.tecla("up");q.tecla("ret")
        t.aguardar(lambda:t.ler_serial().count("MENU: abrir Furya Web")==2)
        assert q.enviar("query-status")["running"]
        print("OK menu Iniciar: Ctrl+Esc, busca, ausência, acentos, Enter e foco preservado.")
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
