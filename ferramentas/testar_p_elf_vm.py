#!/usr/bin/env python3
"""Compilador P original -> ELF32 -> execução real de código P avançado em Furya."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-elf-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    for src,dst in (("demonstracao.elf","PDEMO.ELF"),("servicos.elf","PSERV.ELF"),("refinamento.elf","PREF.ELF"),("blood.elf","PBLOOD.ELF"),("blood_erro.elf","PFAIL.ELF")):
        subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/"linguagem-p"/src),"::/"+dst],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.comando("fatapp /pdemo.elf pdemo");t.exigir("Aplicativo instalado: /apps/pdemo.elf")
        q.comando("executar /apps/pdemo.elf");t.exigir("Pedro / Furya OS | media=9 | matriz=7");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("fatapp /pserv.elf pserv");t.exigir("Aplicativo instalado: /apps/pserv.elf")
        q.comando("executar /apps/pserv.elf");t.exigir("Furya P | dobro=14 | ultimo=300!")
        t.exigir("P GC: ");t.exigir("[NATIVO 101] Encerrado, retorno 0")
        q.comando("ver /dados-elf/pserv/nota.txt");t.exigir("\nFurya P\n")
        q.comando("fatapp /pref.elf pref");t.exigir("Aplicativo instalado: /apps/pref.elf")
        q.comando("executar /apps/pref.elf");t.exigir("REF001: mes fora de 1..12");t.exigir("[NATIVO 102] Encerrado, retorno 1")
        q.comando("fatapp /pblood.elf pblood");t.exigir("Aplicativo instalado: /apps/pblood.elf")
        q.comando("executar /apps/pblood.elf")
        t.exigir("BLOOD TEST [PASSOU]: servicos_controlados");t.exigir("BLOOD TEST [PASSOU]: provedores_limpos")
        t.exigir("Blood tests: 2 passaram, 0 falharam");t.exigir("P APOS TESTES");t.exigir("[NATIVO 103] Encerrado, retorno 0")
        q.imagem("94-p-blood-tests")
        q.comando("ver /dados-elf/pblood/nao_gravar.txt");t.exigir("Arquivo não encontrado.")
        q.comando("fatapp /pfail.elf pfail");t.exigir("Aplicativo instalado: /apps/pfail.elf")
        q.comando("executar /apps/pfail.elf")
        t.exigir("BLOOD TEST [FALHOU]: falha_controlada")
        t.exigir("Blood tests: 0 passaram, 1 falharam")
        t.exigir("[NATIVO 104] Encerrado, retorno 1")
        assert "NAO EXECUTAR MAIN" not in t.ler_serial()
        q.comando("paginas");t.exigir(t.quadros_texto());q.imagem("93-p-avancado-elf")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK frontend original: registros, reais x87, matrizes, módulos, efeitos FS, GC, refinamento e retorno isolado em ELF32.")
