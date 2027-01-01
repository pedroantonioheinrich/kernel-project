#!/usr/bin/env python3
"""Ownership da VM: fonte do frontend original, empréstimo, sombra, mover e recusas."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-ownership-vm-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","POSSE",str(fat),"32768"],check=True)
    avancado=root.parent/"programas/p/avancado"
    pares={"posse.lp":"ownership.lp","uso.lp":"ownership_uso.lp","alias.lp":"ownership_alias.lp","escopo.lp":"ownership_escopo.lp","retorna.lp":"ownership_retornar.lp"}
    for nome,src in pares.items():subprocess.run(["mcopy","-i",str(fat),str(avancado/src),"::/"+nome.upper()],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        for nome in pares:
            q.comando(f"fatcopiar /{nome} /{nome}");t.exigir("FAT: copiado para /"+nome)
        q.comando("executar /posse.lp");t.exigir("P EMPRESTIMO: Furya | sombra | P MOVIDO: Furya OS");t.exigir("[P 1] Retorno: 0")
        q.imagem("140-p-ownership-vm")
        for nome,codigo in (("uso.lp","OWN001"),("alias.lp","OWN002"),("escopo.lp","OWN005"),("retorna.lp","OWN004")):
            q.comando("executar /"+nome);t.exigir("Compilação P: "+codigo)
        q.comando("exemplo posse");t.exigir("Exemplo criado: /exemplo-posse.lp");q.imagem("141-p-ownership-editor")
        q.tecla("ctrl+j");t.exigir("EDITOR: verificacao P sem erros")
        q.tecla("f7");t.exigir("Leitura: Furya | P POSSE: Furya OS");t.exigir("[P 2] Retorno: 0")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P ownership VM: fonte original executada diretamente, mover, empréstimo, sombra, quatro diagnósticos e exemplo.")
