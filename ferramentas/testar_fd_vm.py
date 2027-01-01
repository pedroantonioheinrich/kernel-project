#!/usr/bin/env python3
"""Executável ELF em anel 3 acessa descritores privados e persiste dados binários."""
import os,pathlib,subprocess,sys,tempfile,hashlib
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-fd-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","FDTESTE",str(fat),"32768"],check=True)
    subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/"sdk/elf_arquivos.elf"),"::/ARQUIVOS.ELF"],check=True)
    antes=hashlib.sha256(fat.read_bytes()).digest()
    for fase in (1,2):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
            if fase==1:
                q.comando("fatapp /arquivos.elf arquivos");t.exigir("Aplicativo instalado: /apps/arquivos.elf")
            q.comando("executar /apps/arquivos.elf")
            t.exigir("ARQUIVOS ELF: 4096 bytes binários, snapshots, busca, conflito e aborto OK.")
            t.exigir("[NATIVO 100] Encerrado, retorno 0")
            if fase==2:t.exigir("ARQUIVOS ELF: persistência binária confirmada após reiniciar.")
            q.comando("paginas");t.exigir(t.quadros_texto())
            q.imagem("82-arquivos-descritores")
            assert q.enviar("query-status")["running"]
        except Exception:print(t.ler_serial(),file=sys.stderr);raise
        finally:
            if q:
                try:q.enviar("quit")
                except Exception:pass
                q.fechar()
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=4)
    assert hashlib.sha256(fat.read_bytes()).digest()==antes
    print("OK descritores anel 3: arquivo binário 4 KiB, isolamento de ponteiros, snapshot, conflito, aborto, limpeza e persistência.")
