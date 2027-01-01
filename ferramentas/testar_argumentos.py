#!/usr/bin/env python3
"""Argumentos de linha de comando nativos: ELF, filhos ad hoc, PE32."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-argumentos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","ARGTESTE",str(fat),"32768"],check=True)
    for src,dest in (("elf_argumentos.elf","ARGS.ELF"),("win_argumentos.exe","ARGSWIN.EXE")):
        subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/"sdk"/src),"::/"+dest],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("fatapp /args.elf args");t.exigir("Aplicativo instalado: /apps/args.elf")
        q.comando("fatapp /argswin.exe argswin");t.exigir("Aplicativo instalado: /apps/argswin.exe")
        q.comando('executar /apps/args.elf --modo teste "texto com espacos"');t.exigir("ARGUMENTOS ELF: linha do terminal intacta.");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("executar /apps/args.elf pai");t.exigir("ARGUMENTOS ELF: pai, filhos, limites e cópia privada OK.")
        for pid in range(101,105):t.exigir(f"[NATIVO {pid}] Encerrado, retorno 0")
        q.comando("executar /apps/argswin.exe --modo win");t.exigir("ARGUMENTOS PE32: GetCommandLineA e caminho do modulo OK.");t.exigir("[NATIVO 105] Encerrado, retorno 0")
        q.comando("executar /apps/args.elf");t.exigir("[NATIVO 106] Encerrado, retorno 0")
        q.comando("paginas");t.exigir(t.quadros_texto())
        q.imagem("83-argumentos-processos")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK argumentos nativos: terminal, filhos, 127 bytes, memória privada, ponteiros inválidos, PE32 e compatibilidade.")
