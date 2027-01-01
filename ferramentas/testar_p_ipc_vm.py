#!/usr/bin/env python3
"""IPC real entre P e ELF, texto/hex, fila e limpeza do processo."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-ipc-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo ipc-receptor");t.exigir("Exemplo criado: /exemplo-ipc-receptor.lp")
        q.tecla("f7");t.exigir("P IPC: receptor pronto")
        q.comando("ipc");t.exigir("P 1 | endpoint 1073741825 | p_receptor | mensagens:")
        q.imagem("202-p-ipc-receptor")
        q.comando("exemplo ipc-emissor");t.exigir("Exemplo criado: /exemplo-ipc-emissor.lp")
        q.tecla("f7");t.exigir("P IPC: OI recebido");t.exigir("P IPC: OK recebido")
        t.exigir("[P 1] Retorno: 0");t.exigir("[P 2] Retorno: 0")
        q.comando("ipc");t.exigir("IPC: nenhum canal aberto.")
        q.comando("editor /ipcnativo.lp")
        fonte='inicio(){ipc_publicar("p_cliente");inteiro d=ipc_localizar("receptor");ipc_enviar(d,"OI");cadeia m=ipc_receber_hex();enquanto(ipc_status()==-11){esperar(10);m=ipc_receber_hex();}se(m=="4f4b002a"&&ipc_origem()==d){exibir("P ELF IPC OK");retorne 0;}retorne 1;}'
        for c in fonte:
            if c==",":q.tecla("comma")
            elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
            else:q.digitar(c)
        q.tecla("f5");q.tecla("f1")
        q.comando("nativo ipcreceptor");t.exigir("IPC RECEPTOR: aguardando mensagem.")
        q.comando("p /ipcnativo.lp");t.exigir("P ELF IPC OK");t.exigir("[P 3] Retorno: 0");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("ipc");t.aguardar(lambda:t.ler_serial().count("IPC: nenhum canal aberto.")>=2)
        q.imagem("203-p-elf-ipc")
        q.comando("depurar /exemplo-ipc-receptor.lp");t.exigir("[P 4] DEP: pausado")
        q.comando("dep-continuar 4");t.aguardar(lambda:t.ler_serial().count("P IPC: receptor pronto")>=2)
        q.comando("parar 4");t.exigir("Programa parado.")
        q.comando("ipc");t.aguardar(lambda:t.ler_serial().count("IPC: nenhum canal aberto.")>=3)
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK IPC P VM: P↔P, P↔ELF binário em hex, lista de endpoints e limpeza após parar.")
