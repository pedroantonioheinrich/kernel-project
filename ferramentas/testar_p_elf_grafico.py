#!/usr/bin/env python3
"""SDK C e Linguagem P hospedada: duas superfícies reais e clique isolado."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-elf-grafico-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    for src,dst in (("sdk/elf_grafico.elf","SDK.ELF"),("linguagem-p/grafico.elf","PGRAF.ELF")):
        subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/src),"::/"+dst],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.comando("fatapp /sdk.elf sdk");t.exigir("Aplicativo instalado: /apps/sdk.elf")
        q.comando("fatapp /pgraf.elf pgraf");t.exigir("Aplicativo instalado: /apps/pgraf.elf")
        q.comando("executar /apps/sdk.elf");t.exigir("SDK GRAFICO: pronto.")
        q.imagem("255-sdk-grafico")
        q.tecla("f1");q.comando("executar /apps/pgraf.elf")
        t.exigir("BLOOD TEST [PASSOU]: grafico_isolado");t.exigir("P ELF GRAFICO: pronto.")
        q.imagem("256-p-elf-grafico")
        cx,cy=400,300
        def clicar(x,y):
            global cx,cy
            q.mover(x-cx,y-cy);cx,cy=x,y;q.botao(True);time.sleep(.35);q.botao(False);time.sleep(.35)
        clicar(400,300);t.exigir("P ELF GRAFICO: clique confirmado.")
        assert "SDK GRAFICO: clique privado" not in t.ler_serial()
        q.imagem("257-p-elf-clique")
        q.tecla("q");t.exigir("P ELF GRAFICO: encerrado.");t.exigir("[NATIVO 101] Encerrado, retorno 0")
        clicar(400,300);t.exigir("SDK GRAFICO: clique privado, fechamento e reabertura OK.")
        t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.tecla("f1");q.comando("paginas");t.exigir(t.quadros_texto())
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK duas superfícies nativas isoladas: clique, cor, linha, círculo, blood e fechamento sem vazamento.")
