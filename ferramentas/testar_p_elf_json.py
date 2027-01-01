#!/usr/bin/env python3
"""JSON P hospedado: parser comum, pureza e chave ambígua."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-elf-json-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    for src,dst in (("linguagem-p/json.elf","PJSON.ELF"),("linguagem-p/json_erro.elf","PERR.ELF")):
        subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/src),"::/"+dst],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.comando("fatapp /pjson.elf pjson");t.exigir("Aplicativo instalado: /apps/pjson.elf")
        q.comando("fatapp /perr.elf perr");t.exigir("Aplicativo instalado: /apps/perr.elf")
        q.comando("executar /apps/pjson.elf");t.exigir("BLOOD TEST [PASSOU]: json_puro")
        t.exigir("P ELF JSON: Furya OS | 42 | 100% %s %n");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.imagem("265-p-elf-json")
        q.comando("executar /apps/perr.elf");t.exigir("JSON004: chave ambigua duplicada")
        t.exigir("[NATIVO 101] Encerrado, retorno 1")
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
    print("OK JSON ELF: parser comum, UTF-8, escapes, vetores, duplicata recusada e memória recuperada.")
