#!/usr/bin/env python3
"""Biblioteca textual P hospedada: Unicode, limites e recuperação."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-conversoes-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    for src,dst in (("linguagem-p/conversoes.elf","PCONV.ELF"),("linguagem-p/conversao_erro.elf","IERR.ELF"),("linguagem-p/conversao_real_erro.elf","RERR.ELF"),("linguagem-p/conv_real_limite.elf","RLIM.ELF")):
        subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/src),"::/"+dst],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.comando("exemplo conversoes");t.exigir("Exemplo criado: /exemplo-conversoes.lp");q.tecla("f7")
        t.exigir("BLOOD TEST [PASSOU]: conversoes");t.exigir("CONVERSOES: 42 | 3.125");t.exigir("[P 1] Retorno: 0")
        for src,nome in (("pconv","pconv"),("ierr","ierr"),("rerr","rerr"),("rlim","rlim")):
            q.comando("fatapp /"+src+".elf "+nome);t.exigir("Aplicativo instalado: /apps/"+nome+".elf")
        q.comando("executar /apps/pconv.elf");t.aguardar(lambda:t.ler_serial().count("CONVERSOES: 42 | 3.125")==2,30);t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("executar /apps/ierr.elf");t.exigir("conversao de cadeia invalida ou fora do limite.");t.exigir("[NATIVO 101] Encerrado, retorno 1")
        q.comando("executar /apps/rerr.elf");t.exigir("conversao real invalida ou fora do limite.");t.exigir("[NATIVO 102] Encerrado, retorno 1")
        q.comando("executar /apps/rlim.elf");t.exigir("[NATIVO 103] Encerrado, retorno 1")
        assert t.ler_serial().count("conversao real invalida ou fora do limite.")==2
        assert "NAO CHEGAR AQUI" not in t.ler_serial()
        q.imagem("339-p-conversoes")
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
    print("OK conversões P VM/ELF: vírgula, limites, sinal, blood, falha isolada inteira/real e quadros recuperados.")
