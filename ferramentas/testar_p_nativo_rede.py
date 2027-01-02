#!/usr/bin/env python3
"""GET cooperativo BRX P, exclusivamente fixture virtual restrita."""
import os,pathlib,re,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-brx-rede-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PWEB",str(fat),"32768"],check=True)
    fontes={
      "pweb.lp":r'funcao cadeia consulta(cadeia u) efeitos rede{retorne requisitar(u);}inicio(){cadeia a=consulta("/");exibir("P BRX HTTP: "+a);cadeia b=consulta("/longo");exibir(" BRX LONGA ");exibir(tamanho_texto(b));cadeia c=requisitar_trecho("/longo");exibir(" BRX TRECHO ");exibir(tamanho_texto(c));cadeia d=consulta("/redirecionar");exibir(" BRX REDIR ");exibir(tamanho_texto(d));cadeia invalida=consulta("file:///fake");exibir(" BRX INVALIDA ");exibir(tamanho_texto(invalida));cadeia imagem=consulta("/furya.ppm");exibir(" BRX IMAGEM ");exibir(tamanho_texto(imagem));retorne 0;}',
      "lento.lp":'inicio(){exibir(requisitar("/lento-p"));retorne 0;}',
      "curta.lp":'inicio(){cadeia a=requisitar("/");exibir("curta ");exibir(tamanho_texto(a));retorne 0;}',
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_text(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    def ligar(rede):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        opts=["-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {root/'servidor_http.py'}","-device","rtl8139,netdev=rede,id=placa"] if rede else ["-nic","none"]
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
            q.comando(f"compilar-p /{nome} {nome.split('.')[0]}");t.aguardar(lambda:t.ler_serial().count("P nativo: código x86 gerado no Furya")>=list(fontes).index(nome)+1)
        q.comando("executar-app /apps/pweb.brx")
        t.exigir("P BRX HTTP: Ola! Esta resposta HTTP chegou por TCP ao Furya OS.")
        t.exigir("P REDE: solicitação indisponível (-75)");t.exigir("BRX LONGA 0")
        t.exigir("P REDE: trecho parcial");t.exigir("BRX TRECHO 511")
        t.aguardar(lambda:re.search(r"BRX REDIR [1-9][0-9]*",t.ler_serial()) is not None)
        t.exigir("BRX INVALIDA 0");t.exigir("BRX IMAGEM 0")
        t.exigir("[NATIVO 100] Encerrado, retorno 0")
        antes=len(t.ler_serial())
        q.comando("executar-app /apps/lento.brx");t.exigir("[NATIVO 101] Carregado do disco BRX: lento")
        t.aguardar(lambda:"TCP: conexão estabelecida" in t.ler_serial()[antes:])
        q.comando("dhcp renovar")
        t.exigir("DHCP: renovação confirmada; endereço preservado.")
        t.aguardar(lambda:"Solicitacao P longa concluida." in t.ler_serial()[antes:])
        parte=t.ler_serial()[antes:]
        assert parte.index("TCP: conexão estabelecida")<parte.index("DHCP: renovação confirmada")<parte.index("Solicitacao P longa concluida."),parte
        t.exigir("[NATIVO 101] Encerrado, retorno 0")
        print("OK DHCP unicast confirmado durante socket TCP P BRX, mesma resposta integral")
        q.comando("executar-app /apps/lento.brx");t.exigir("[NATIVO 102] Carregado do disco BRX: lento")
        q.comando("executar /curta.lp");t.exigir("P REDE: solicitação indisponível (-16)");t.exigir("[P 1] Retorno: 0")
        q.comando("encerrar 102");t.exigir("Processo encerrado.")
        q.comando("executar-app /apps/curta.brx")
        t.aguardar(lambda:re.search(r"curta [1-9][0-9]*",t.ler_serial()) is not None)
        t.exigir("[NATIVO 103] Encerrado, retorno 0")
        q.comando("paginas");t.exigir(t.quadros_texto())
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar(0)
    try:
        q.comando("executar-app /apps/curta.brx");t.exigir("P REDE: solicitação indisponível (-100)");t.exigir("curta 0");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        assert q.enviar("query-status")["running"]
    finally:fechar(vm,q)
    print("OK P BRX rede: HTTP fixture, limite, trecho511, redirect, inválido/imagem, concorrência VM/BRX, cancelamento e offline.")
