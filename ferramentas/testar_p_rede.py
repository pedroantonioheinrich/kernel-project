#!/usr/bin/env python3
"""HTTP da LinguagemP no guest; rede pública somente com --internet."""
import os,pathlib,re,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-rede-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/"linguagem-p"/"rede.elf"),"::/PREDE.ELF"],check=True)
    def ligar(rede):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        opts=["-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {root/'servidor_http.py'}"+(" --internet" if rede==2 else ""),"-device","rtl8139,netdev=rede,id=placa"] if rede else ["-nic","none"]
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std",*opts,"-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        if rede:t.exigir("DHCP: ACK, IPv4")
        return vm,q
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    vm,q=ligar(1)
    try:
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.comando("fatapp /prede.elf prede");t.exigir("Aplicativo instalado: /apps/prede.elf")
        q.comando("executar /apps/prede.elf")
        t.exigir("P LAB: Ola! Esta resposta HTTP chegou por TCP ao Furya OS.")
        t.exigir("P LONGA: "+str(len(b"Resposta TCP em varios segmentos.\n"+b"0123456789"*140+b"\nFim.\n")))
        t.aguardar(lambda:re.search(r"P REDIR: [1-9][0-9]*",t.ler_serial()) is not None)
        t.exigir("P REDE: HTTP 404");t.exigir("P ERRO: 0");t.exigir("P REDE: HTTP 403");t.exigir("P PUBLICO: 0")
        t.exigir("P REDE: endereco invalido (-22)");t.exigir("P INVALIDO: 0");t.exigir("P REDE: requisitar aceita somente texto (-22)");t.exigir("P IMAGEM: 0")
        t.exigir("[NATIVO 100] Encerrado, retorno 0");q.imagem("101-p-rede-laboratorio")
        q.comando("paginas");t.exigir(t.quadros_texto())
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar(0)
    try:
        q.comando("executar /apps/prede.elf");t.exigir("P REDE: rede indisponivel (-100)")
        t.exigir("[NATIVO 100] Encerrado, retorno 0");q.comando("paginas");t.exigir(t.quadros_texto())
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    print("OK P HTTP: socket real, resposta longa, redirecionamento, 404, externo bloqueado, URL inválida, offline, quadros recuperados.")
    if "--internet" in sys.argv:
        vm,q=ligar(2)
        try:
            q.comando("executar /apps/prede.elf");t.exigir("P LAB: Ola! Esta resposta HTTP chegou por TCP ao Furya OS.")
            t.aguardar(lambda:re.search(r"P PUBLICO: [1-9][0-9]*",t.ler_serial()) is not None,limite=35)
            t.exigir("[NATIVO 100] Encerrado, retorno 0");q.imagem("102-p-https-publica")
            q.comando("paginas");t.exigir(t.quadros_texto())
        except Exception:print(t.ler_serial(),file=sys.stderr);raise
        finally:fechar(vm,q)
        print("OK P HTTPS público: GET pelo gateway opt-in, TLS verificado no host, corpo em cadeia no guest.")
