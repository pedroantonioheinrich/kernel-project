#!/usr/bin/env python3
"""JSON P com API HTTP local real e diagnósticos."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-json-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {root/'servidor_http.py'}","-device","rtl8139,netdev=rede,id=placa","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        t.exigir("DHCP: ACK, IPv4")
        q.comando("exemplo json");t.exigir("Exemplo criado: /exemplo-json.lp")
        q.tecla("f7");t.exigir("Furya OS | JSON: 42");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /api.lp")
        fonte='inicio(){cadeia d=requisitar("/json");exibir(json_obter(d,"nome"));exibir(json_indice(json_obter(d,"itens"),2));retorne 0;}'
        for c in fonte:
            if c==",":q.tecla("comma")
            else:q.digitar(c)
        q.tecla("f7");t.exigir("Furya42");t.exigir("[P 2] Retorno: 0")
        q.imagem("206-p-json-api")
        q.comando("editor /json-erro.lp")
        fonte='inicio(){exibir(json_obter("{}","x"));}'
        for c in fonte:
            if c==",":q.tecla("comma")
            else:q.digitar(c)
        q.tecla("f7");t.exigir("JSON002: campo ou índice ausente")
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P JSON VM: exemplo local, GET application/json real, extração de campo/vetor, falha e recuperação.")
