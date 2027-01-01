#!/usr/bin/env python3
"""Desenho real P VM e ELF em tela Full HD, cliques/arrastar e limpeza."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-desenho-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PDRAW",str(fat),"32768"],check=True)
    subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/"linguagem-p/desenho.elf"),"::/DRAW.ELF"],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.aguardar(lambda:"SISTEMA: pronto" in t.ler_serial(),30)
        t.exigir("VÍDEO: 1920x1080")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.comando("fatapp /draw.elf draw");t.exigir("Aplicativo instalado: /apps/draw.elf")
        q.comando("exemplo desenho");t.exigir("Exemplo criado: /exemplo-desenho.lp");q.tecla("f7")
        t.aguardar(lambda:"DESENHO: pronto." in t.ler_serial(),30)
        q.imagem("310-desenho-p-vm")
        def cor(nome):
            with (t.SAIDA/(nome+".ppm")).open("rb") as f:
                assert f.readline().strip()==b"P6";assert f.readline().strip()==b"1920 1080";assert f.readline().strip()==b"255"
                d=f.read()
            return sum(d[j*1920*3+850*3:j*1920*3+1200*3].count(bytes((142,67,211))) for j in range(480,730))
        def gesto(nome):
            q.botao(True);time.sleep(2.2);q.mover(140,70)
            def traçado():
                q.imagem(nome);return cor(nome)>200
            t.aguardar(traçado,20);q.botao(False);time.sleep(.8);q.imagem(nome)
            assert cor(nome)>200,nome
        gesto("311-desenho-p-vm-traco")
        q.mover(300,-390);time.sleep(.3);q.botao(True);time.sleep(1.5);q.botao(False);t.exigir("DESENHO: tela limpa.");q.imagem("312-desenho-p-vm-limpo")
        assert cor("312-desenho-p-vm-limpo")==0
        q.tecla("q");t.exigir("DESENHO: um traco.")
        q.tecla("f1");q.comando("executar /apps/draw.elf");t.aguardar(lambda:t.ler_serial().count("DESENHO: pronto.")==2,30)
        q.mover(-440,320);time.sleep(.3);gesto("313-desenho-elf-traco");q.tecla("q")
        t.exigir("[NATIVO 100] Encerrado, retorno 0");assert t.ler_serial().count("DESENHO: um traco.")==2
        q.tecla("f1");q.tecla("ctrl+esc");q.digitar("draw");q.tecla("ret");t.exigir("MENU: abrir Furya Draw");t.aguardar(lambda:t.ler_serial().count("DESENHO: pronto.")==3,30);q.tecla("q");t.exigir("DESENHO: outros tracos.");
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
    print("OK Furya Draw: P VM e ELF, traço arrastado real, limpeza, isolamento, ABI 89 e RAM recuperada.")
