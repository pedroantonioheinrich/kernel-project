#!/usr/bin/env python3
"""IPC em anel 3: fila, espera real, isolamento, limpeza e ELF externo."""
import os, pathlib, subprocess, sys, tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory(prefix="teste-ipc-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";midia=pasta/"midia.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ferramentas/midia_importacao.py"),str(t.ISO.parent/"sdk/elf_ipc.elf"),str(midia)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    def comando(cmd,msg):q.comando(cmd);t.exigir(msg)
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        comando("nativo ipcteste","IPCTESTE: FIFO, binario, lotacao, ponteiros, timeout e limpeza OK.")
        t.exigir("[NATIVO 100] Encerrado, retorno 0")
        comando("ipc","IPC: nenhum canal aberto.")
        comando("nativo ipcdupla","IPC EMISSOR: resposta OK recebida e origem confirmada.")
        t.exigir("IPC RECEPTOR: mensagem OI recebida de outro processo.")
        t.exigir("[NATIVO 101] Encerrado, retorno 0");t.exigir("[NATIVO 102] Encerrado, retorno 0")
        q.imagem("57-ipc-dupla")
        comando("nativo ipcretencao","IPC RETENCAO: fila privada com uma mensagem.")
        comando("ipc","103 | retencao | mensagens: 1 / 8")
        q.tecla("f4");q.imagem("58-ipc-monitor");q.tecla("f1")
        comando("nativo ipcintruso","IPC INTRUSO: nome alheio e caixa alheia protegidos.")
        t.exigir("[NATIVO 104] Encerrado, retorno 0")
        q.comando("ipc");t.aguardar(lambda:t.ler_serial().count("103 | retencao | mensagens: 1 / 8")==2)
        comando("encerrar 103","[NATIVO 103] Interrompido")
        comando("nativo ipcretencao","[NATIVO 105] Criado em modo usuário: ipcretencao")
        t.aguardar(lambda:t.ler_serial().count("IPC RETENCAO: fila privada com uma mensagem.")==2)
        comando("ipc","105 | retencao | mensagens: 1 / 8")
        comando("encerrar 105","[NATIVO 105] Interrompido")
        comando("nativo ipcfalha","[NATIVO 106] Falha isolada: vetor 14 código 6")
        comando("nativo ipcfalha","[NATIVO 107] Falha isolada: vetor 14 código 6")
        comando("nativo ipcreceptor","[NATIVO 108] Criado em modo usuário: ipcreceptor")
        comando("encerrar 108","[NATIVO 108] Interrompido")
        comando("importar","Aplicativo instalado: /apps/elf_ipc.elf")
        comando("nativo ipcreceptor","[NATIVO 109] Criado em modo usuário: ipcreceptor")
        comando("executar /apps/elf_ipc.elf","ELF IPC: resposta recebida de programa nativo do catalogo.")
        t.exigir("[NATIVO 109] Encerrado, retorno 0");t.exigir("[NATIVO 110] Encerrado, retorno 0")
        q.comando("ipc");t.aguardar(lambda:t.ler_serial().count("IPC: nenhum canal aberto.")==2)
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK IPC em anel 3: FIFO binária, espera/timeout, canais únicos, limpeza após falha, encerramento e ELF externo.")
    except Exception:print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
