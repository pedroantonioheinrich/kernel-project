#!/usr/bin/env python3
"""Serviços de arquivos privados P, persistência e confinamento, em VM descartável."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-arquivos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial1.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","DADOSP",str(fat),"32768"],check=True)
    fontes={
      "a.lp":'inicio(){se(arquivo_existe("nota.txt")){escrever_arquivo("nota.txt",ler_arquivo("nota.txt")+"-segundo");}senao{escrever_arquivo("nota.txt","furya");}exibir(ler_arquivo("nota.txt"));retorne arquivo_existe("nota.txt");}',
      "b.lp":'inicio(){exibir(arquivo_existe("nota.txt"));retorne 0;}',
      "libdados.lp":'funcao vazio gravar(){escrever_arquivo("nota.txt","biblioteca");}',
      "modmain.lp":'usar "libdados.lp";inicio(){gravar();exibir(ler_arquivo("nota.txt"));retorne 0;}',
      "escape.lp":'inicio(){escrever_arquivo("../a.lp/nota.txt","invalido");}',
      "absoluto.lp":'inicio(){escrever_arquivo("/nota.txt","invalido");}',
      "executa.lp":'inicio(){escrever_arquivo("mal.exe","invalido");}',
      "ausente.lp":'inicio(){exibir(ler_arquivo("nao.txt"));}',
      "fonte.lp":'inicio(){escrever_arquivo("novo.lp","invalido");}',
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_text(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    def iniciar():
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        return vm,q
    def parar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    vm,q=iniciar()
    try:
        def comando(s,esperado):
            antes=len(t.ler_serial())
            q.comando(s);t.aguardar(lambda:esperado in t.ler_serial()[antes:]);print("OK",esperado)
        for nome in fontes:comando(f"fatcopiar /{nome} /{nome}",f"FAT: copiado para /{nome}")
        comando("executar /a.lp","furya\n[P 1] Retorno: 1")
        comando("executar /b.lp","0\n[P 2] Retorno: 0")
        comando("executar /modmain.lp","biblioteca\n[P 3] Retorno: 0")
        for nome in ("escape.lp","absoluto.lp","executa.lp","fonte.lp"):
            comando("executar /"+nome,"Gravação de arquivo P recusada")
        comando("executar /ausente.lp","Leitura de arquivo P recusada")
        comando("ver /dados-p/a.lp/nota.txt","\nfurya\n")
        comando("ver /dados-p/modmain.lp/nota.txt","\nbiblioteca\n")
        comando("ver /dados-p/b.lp/nota.txt","Arquivo não encontrado")
        q.imagem("113-p-arquivos-privados")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:parar(vm,q)
    if os.path.exists(qmp):os.unlink(qmp)
    t.SERIAL=pasta/"serial2.txt";vm,q=iniciar()
    try:
        comando("executar /a.lp","furya-segundo\n[P 1] Retorno: 1")
        comando("ver /dados-p/a.lp/nota.txt","\nfurya-segundo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:parar(vm,q)
    print("OK P arquivos: persistência após reiniciar, módulo com identidade principal, confinamento, ausência e overwrite.")
