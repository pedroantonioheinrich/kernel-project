#!/usr/bin/env python3
"""GET cooperativo da VM P, limites, concorrência, cancelamento e HTTPS público opcional."""
import os,pathlib,re,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-vm-rede-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PWEB",str(fat),"32768"],check=True)
    fontes={
      "pweb.lp":r'funcao cadeia consulta(cadeia u) efeitos rede{retorne requisitar(u);}inicio(){cadeia a=consulta("/");exibir("P VM HTTP: "+a);cadeia b=consulta("/longo");exibir("P VM LONGA: ");exibir(tamanho_texto(b));exibir("\n");cadeia c=requisitar_trecho("/longo");exibir("P VM TRECHO: ");exibir(tamanho_texto(c));exibir("\n");cadeia d=consulta("/redirecionar");exibir("P VM REDIR: ");exibir(tamanho_texto(d));exibir("\n");cadeia invalida=consulta("file:///etc/passwd");cadeia imagem=consulta("/furya.ppm");cadeia g=consulta("https://httpbin.org/robots.txt");exibir("P VM PUBLICO: ");exibir(tamanho_texto(g));retorne 0;}',
      "lento.lp":'inicio(){exibir(requisitar("/lento-p"));retorne 0;}',
      "curta.lp":'inicio(){cadeia a=requisitar("/");exibir(tamanho_texto(a));retorne 0;}',
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_text(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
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
        for nome in fontes:
            q.comando(f"fatcopiar /{nome} /{nome}");t.exigir("FAT: copiado para /"+nome)
        q.comando("executar /pweb.lp")
        t.exigir("P VM HTTP: Ola! Esta resposta HTTP chegou por TCP ao Furya OS.")
        t.exigir("P REDE: solicitação indisponível (-75)");t.exigir("P VM LONGA: 0")
        t.exigir("P REDE: trecho parcial");t.exigir("P VM TRECHO: 511")
        t.aguardar(lambda:re.search(r"P VM REDIR: [1-9][0-9]*",t.ler_serial()) is not None)
        t.exigir("P REDE: solicitação indisponível (-403)");t.exigir("P VM PUBLICO: 0");t.exigir("[P 1] Retorno: 0")
        q.imagem("132-p-vm-rede-local")
        q.comando("executar /lento.lp");t.exigir("[P 2] Compilado e iniciado.")
        q.comando("executar /curta.lp");t.exigir("P REDE: solicitação indisponível (-16)");t.exigir("[P 3] Retorno: 0")
        q.comando("parar 2");t.exigir("Programa parado.")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar(0)
    try:
        q.comando("executar /curta.lp");t.exigir("P REDE: solicitação indisponível (-100)");t.exigir("[P 1] Retorno: 0")
        assert q.enviar("query-status")["running"]
    finally:fechar(vm,q)
    print("OK P VM rede: GET real, trecho, limite, redirect, bloqueio, concorrência, parar libera socket e offline.")
    if "--internet" in sys.argv:
        vm,q=ligar(2)
        try:
            q.comando("executar /pweb.lp")
            t.aguardar(lambda:re.search(r"P VM PUBLICO: [1-9][0-9]*",t.ler_serial()) is not None,limite=30)
            t.exigir("[P 1] Retorno: 0");q.imagem("133-p-vm-https")
            assert q.enviar("query-status")["running"]
        except Exception:print(t.ler_serial(),file=sys.stderr);raise
        finally:fechar(vm,q)
        print("OK P VM HTTPS público: cadeia real recebida do gateway com TLS validado.")
