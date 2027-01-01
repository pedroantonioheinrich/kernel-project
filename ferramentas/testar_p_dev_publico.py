#!/usr/bin/env python3
"""App P gráfico: escolha explícita, JSON público verdadeiro e barras reais."""
import os,pathlib,subprocess,sys,tempfile,time
import testar as t
root=pathlib.Path(__file__).resolve().parent
online=len(sys.argv)>2 and sys.argv[2]=="--internet"
with tempfile.TemporaryDirectory(prefix="teste-p-dev-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PDEV",str(fat),"32768"],check=True)
    subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/"linguagem-p/dev.elf"),"::/DEV.ELF"],check=True)
    rede=["-netdev","user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(root/"servidor_http.py")+" --internet","-device","rtl8139,netdev=rede"] if online else ["-nic","none"]
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std",*rede,"-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.aguardar(lambda:"SISTEMA: pronto" in t.ler_serial(),30)
        if online:t.exigir("DHCP: ACK, IPv4")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3");q.comando("fatapp /dev.elf dev");t.exigir("Aplicativo instalado: /apps/dev.elf")
        q.tecla("ctrl+esc");q.digitar("dev");q.tecla("ret");t.exigir("MENU: abrir Furya Dev")
        t.aguardar(lambda:"FURYA DEV: pronto, sem GET." in t.ler_serial(),30)
        assert "TCP: SYN enviado." not in t.ler_serial()
        q.tecla("r")
        resultado="FURYA DEV: resposta publica valida." if online else "FURYA DEV: consulta indisponivel."
        t.aguardar(lambda:resultado in t.ler_serial(),30);q.imagem("330-furya-dev-vm" if online else "330-furya-dev-offline")
        if online:
            d=(t.SAIDA/"330-furya-dev-vm.ppm").read_bytes()
            assert d.count(bytes((95,241,190)))>1000 and d.count(bytes((112,191,220)))>300
        q.tecla("q");t.aguardar(lambda:"[P 1] Retorno: 0" in t.ler_serial(),30)
        q.tecla("f1");q.comando("executar /apps/dev.elf");t.aguardar(lambda:t.ler_serial().count("FURYA DEV: pronto, sem GET.")==2,30)
        q.mover(428,-321);time.sleep(.4);q.botao(True);time.sleep(.6);q.botao(False);t.aguardar(lambda:t.ler_serial().count(resultado)==2,30)
        q.imagem("331-furya-dev-elf" if online else "331-furya-dev-elf-offline");q.tecla("q");t.exigir("[NATIVO 100] Encerrado, retorno 0")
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
    print("OK Furya Dev: P VM/ELF, solicitação explícita, "+("dados públicos reais" if online else "falha offline controlada")+", gráficos e RAM recuperada.")
