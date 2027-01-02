#!/usr/bin/env python3
"""P IPC código i386 real, fontes UTF-8 sintéticas via FAT descartável."""
import os,pathlib,subprocess,sys,tempfile,re
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-p-ipc-nativo-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "ipcself.lp":'inicio(){inteiro p=0;exibir("ipc ");exibir(ipc_publicar("p_self"));p=ipc_localizar("p_self");exibir(" ");exibir(p>0);exibir(" ");exibir(ipc_enviar(p,"olá"));exibir(" ");exibir(ipc_receber());exibir(" ");exibir(ipc_origem()==p);exibir(" ");exibir(ipc_status());exibir(" ");exibir(ipc_enviar_hex(p,"4f4B002a"));exibir(" ");exibir(ipc_receber_hex());exibir(" ");exibir(ipc_status());exibir(" ");exibir(ipc_enviar_hex(p,"0g"));exibir(" ");exibir(ipc_receber());exibir(ipc_status());exibir(" ");exibir(ipc_origem());exibir(" ");exibir(ipc_enviar_hex(p,"007f"));exibir(" ");exibir(ipc_receber());exibir(ipc_status());exibir(" ");exibir(ipc_origem());exibir(" ");exibir(ipc_fechar());retorne 0;}'.encode(),
      "ipccross.lp":'inicio(){ipc_publicar("p_cliente");inteiro d=ipc_localizar("receptor");ipc_enviar(d,"OI");cadeia m=ipc_receber_hex();enquanto(ipc_status()==-11){esperar(10);m=ipc_receber_hex();}se(m=="4f4b002a"&&ipc_origem()==d){exibir("P BRX IPC OK");retorne 0;}retorne 1;}'.encode(),
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_bytes(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            q.tecla("f1");antes=len(t.ler_serial());q.comando(s)
            t.aguardar(lambda:esperado in t.ler_serial()[antes:])
        def executar(nome,esperado,retorno):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("executar-app /apps/"+nome+".brx")
            t.aguardar(lambda:esperado in t.ler_serial()[antes:] and "Carregado do disco BRX: "+nome in t.ler_serial()[antes:] and "Encerrado, retorno "+str(retorno) in t.ler_serial()[antes:])
        for nome in fontes:
            comando(f"fatcopiar /{nome} /{nome}",f"FAT: copiado para /{nome}")
            n=nome.split(".")[0]
            comando(f"compilar-p /{nome} {n}","P nativo: código x86 gerado no Furya")
        comando("paginas",t.quadros_texto())
        executar("ipcself","ipc 0 1 4 olá 1 4 4 4f4b002a 4 -22 -11 0 2 -22 0 0",0)
        executar("ipcself","ipc 0 1 4 olá 1 4 4 4f4b002a 4 -22 -11 0 2 -22 0 0",0)
        comando("nativo ipcreceptor","IPC RECEPTOR: aguardando mensagem.")
        executar("ipccross","P BRX IPC OK",0)
        t.exigir("Encerrado, retorno 0")
        comando("ipc","IPC: nenhum canal aberto.")
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK P IPC nativo: autoenvio UTF-8/hex, inválidos, origem, fila vazia, BRX↔ELF, repetição e recuperação de quadros.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
