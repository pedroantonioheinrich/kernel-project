#!/usr/bin/env python3
"""Ambiente privado: shell, ELF32, filhos e VM P, em disco virtual."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ambiente-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","AMBIENTE",str(fat),"32768"],check=True)
    for src,dst in ((t.ISO.parent/"sdk/elf_ambiente.elf","AMB.ELF"),(t.ISO.parent/"linguagem-p/ambiente.elf","PAMB.ELF"),(root.parent/"programas/p/avancado/ambiente.lp","ENV.LP")):
        subprocess.run(["mcopy","-i",str(fat),str(src),"::/"+dst],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            especiais={"$":"shift+4","?":"shift+slash","'":"apostrophe","!":"shift+1"}
            for c in s:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.exigir(esperado)
        comando("migrar3","Migração concluída: BRFS3")
        comando("fatapp /amb.elf amb","Aplicativo instalado: /apps/amb.elf")
        comando("fatapp /pamb.elf pamb","Aplicativo instalado: /apps/pamb.elf")
        comando("criar-pasta notas","Pasta criada.")
        comando("fatcopiar /env.lp /notas/env.lp","FAT: copiado para /notas/env.lp")
        comando("ir-para /notas","\n/notas\n")
        comando("variaveis NAO_EXPORTADA=ficticio","brsh> variaveis NAO_EXPORTADA=ficticio")
        comando("exportar APP_MODE=primeiro VAZIO=''","Variáveis exportadas para novos processos do Furya.")
        comando("executar /apps/amb.elf","AMBIENTE: pai snapshot")
        comando("exportar APP_MODE=segundo; ir-para /","\n/\n")
        t.exigir("AMBIENTE: filho herdou o snapshot do pai.")
        t.exigir("AMBIENTE: pai preservado e filho confirmado.")
        t.exigir("[NATIVO 100] Encerrado, retorno 0")
        serial=t.ler_serial();assert serial.index("brsh> exportar APP_MODE=segundo")<serial.index("AMBIENTE: filho herdou")
        comando("executar /apps/amb.elf segundo","AMBIENTE: novo processo recebe novo snapshot.")
        t.exigir("[NATIVO 102] Encerrado, retorno 0")
        inicio=len(t.ler_serial())
        comando("exportar","\nAPP_MODE=segundo\n")
        assert "\nNAO_EXPORTADA=" not in t.ler_serial()[inicio:]
        comando("executar /notas/env.lp","P AMBIENTE: segundo | privado=0")
        t.exigir("[P 1] Retorno: 0")
        comando("executar /apps/pamb.elf","[NATIVO 103] Encerrado, retorno 0")
        assert t.ler_serial().count("P AMBIENTE: segundo | privado=0")==2
        comando("editor /notas/env.lp","JANELA: Editor");q.tecla("f7");t.exigir("[P 2] Retorno: 0")
        assert t.ler_serial().count("P AMBIENTE: segundo | privado=0")==3
        q.imagem("106-ambiente-p")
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
    print("OK ambiente privado: exportação, snapshot, herança, isolamento, ponteiros, VM P e ELF P.")
