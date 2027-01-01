#!/usr/bin/env python3
"""Argumentos P hospedado: nome, aspas, vazio e isolamento."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-elf-argumentos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    for src,dst in (("linguagem-p/argumentos.elf","PARGS.ELF"),):
        subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/src),"::/"+dst],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.comando("fatapp /pargs.elf pargs");t.exigir("Aplicativo instalado: /apps/pargs.elf")
        q.comando('executar /apps/pargs.elf "dois nomes" "" fim')
        t.exigir("BLOOD TEST [PASSOU]: argumentos_isolados")
        t.exigir("P ELF ARG: pargs | dois nomes | vazio | fim");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.imagem("259-p-elf-argumentos")
        q.comando("executar /apps/pargs.elf");t.exigir("P ELF ARG: sem argumentos.")
        t.exigir("[NATIVO 101] Encerrado, retorno 0")
        q.comando("executar /apps/pargs.elf a b c d e f g h i j")
        t.exigir("P ARG: Limite de 9 argumentos.")
        t.exigir("[NATIVO 102] Encerrado, retorno 1")
        q.comando("paginas");t.exigir(t.quadros_texto())
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK argumentos ELF: nome próprio, aspas, argumento vazio, execução sem argumentos, blood e limite real.")
