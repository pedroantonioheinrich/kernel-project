#!/usr/bin/env python3
"""Modelos finitos P: certificado da compilação mostrado em ELF32 no Furya."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-modelos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    for nome,dest in (("modelo.elf","PMOD.ELF"),("modelo_max.elf","PMAX.ELF")):
        subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/"linguagem-p"/nome),"::/"+dest],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.comando("fatapp /pmod.elf pmod");t.exigir("Aplicativo instalado: /apps/pmod.elf")
        q.comando("executar /apps/pmod.elf")
        t.exigir("MODELO [VERIFICADO NA COMPILACAO]: catraca | 2/3 estados")
        t.exigir("P MODELO VALIDADO");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("fatapp /pmax.elf pmax");t.exigir("Aplicativo instalado: /apps/pmax.elf")
        q.comando("executar /apps/pmax.elf");t.exigir("MODELO [VERIFICADO NA COMPILACAO]: limite | 2/64 estados")
        t.exigir("[NATIVO 101] Encerrado, retorno 0")
        q.imagem("104-p-modelos");q.comando("paginas");t.exigir(t.quadros_texto())
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P modelos: invariante finita verificada na compilação, relatório no ELF, limite de 64 estados e quadros recuperados.")
