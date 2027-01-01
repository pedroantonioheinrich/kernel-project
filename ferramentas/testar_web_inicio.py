#!/usr/bin/env python3
"""Página inicial interna do Furya Web sem rede."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-web-inicio-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("Furya OS | inicialização");t.exigir("Furya OS | terminal brsh")
        q.tecla("f11");t.exigir("NAVEGADOR: início interno");q.imagem("252-web-inicio-interno")
        q.tecla("ctrl+f");q.digitar("sem internet");t.exigir("NAVEGADOR: busca total 1");q.tecla("ret");t.exigir("NAVEGADOR: busca ocorrência 1/1");q.tecla("esc")
        q.tecla("tab");q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: Rede indisponível")>=2)
        q.tecla("backspace");t.aguardar(lambda:t.ler_serial().count("NAVEGADOR: início interno")>=2)
        assert "NAVEGADOR: GET" not in t.ler_serial()
        q.tecla("f1");q.comando("imprimir navegador ativo");t.exigir("\nnavegador ativo\n")
        assert q.enviar("query-status")["running"]
        print("OK Furya Web início interno: leitura e busca offline, link ao laboratório bloqueado sem rede e histórico.")
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
