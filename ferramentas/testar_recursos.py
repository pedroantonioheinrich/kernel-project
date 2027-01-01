#!/usr/bin/env python3
"""Testa recursos privados e sockets em VM sem disco, via QEMU restrito."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-recursos-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    servidor=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std",
        "-netdev","user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(servidor),"-device","rtl8139,netdev=rede,id=placa",
        "-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("DHCP: ACK, IPv4")
        def paginas():
            antes=t.ler_serial().count("Quadros livres: 512 / 512")
            q.comando("paginas");t.aguardar(lambda:t.ler_serial().count("Quadros livres: 512 / 512")==antes+1)
        paginas()
        q.comando("nativo memteste");t.exigir("MEMTESTE: páginas zero");t.exigir("[NATIVO 100] Encerrado, retorno 0");paginas()
        q.comando("nativo memfalha");t.exigir("[NATIVO 101] Falha isolada: vetor 14 código 6");paginas()
        q.comando("nativo memisolado");q.comando("nativo memisolado");q.comando("paginas");t.exigir("Quadros livres: 504 / 512")
        t.exigir("[NATIVO 102] Encerrado, retorno 0");t.exigir("[NATIVO 103] Encerrado, retorno 0");paginas()
        q.comando("nativo memisolado");q.comando("encerrar 104");t.exigir("[NATIVO 104] Interrompido");paginas()
        q.comando("nativo socketapp");t.exigir("SOCKETAPP: resposta HTTP recebida");t.exigir("Ola! Esta resposta HTTP chegou por TCP ao Furya OS.")
        q.comando("nativo socketintruso");t.exigir("SOCKET: descritor de outro processo rejeitado.");t.exigir("[NATIVO 106] Encerrado, retorno 0")
        t.exigir("[NATIVO 105] Encerrado, retorno 0");paginas()
        q.comando("http");t.exigir("HTTP: status 200");q.comando("nativo socketapp")
        t.aguardar(lambda:t.ler_serial().count("SOCKETAPP: resposta HTTP recebida")==2)
        q.comando("encerrar 107");t.exigir("[NATIVO 107] Interrompido");paginas()
        q.comando("http");t.aguardar(lambda:t.ler_serial().count("HTTP: status 200")==2)
        q.imagem("40-memoria-socket")
        assert q.enviar("query-status")["running"]
        print("OK quadros recuperados após saída, falha e encerramento; sockets privados e HTTP reutilizável.")
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
