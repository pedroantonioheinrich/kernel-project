#!/usr/bin/env python3
"""Entrada do console P em QEMU: foco, tentativa inválida, cancelamento e retorno."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-entrada-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PTESTE",str(fat),"32768"],check=True)
    subprocess.run(["mcopy","-i",str(fat),str(t.ISO.parent/"linguagem-p"/"entrada.elf"),"::/PIN.ELF"],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.comando("fatapp /pin.elf pin");t.exigir("Aplicativo instalado: /apps/pin.elf")
        def aguardar_entrada(n):t.aguardar(lambda:t.ler_serial().count("Entrada solicitada.")>=n,30)
        q.comando("executar /apps/pin.elf");t.exigir("P NOME?");aguardar_entrada(1)
        q.tecla("f3");t.exigir("JANELA: Calculadora")
        q.digitar("987");q.tecla("f1")
        q.digitar("pedro x");q.tecla("backspace");q.tecla("backspace");q.digitar(" heinrich")
        q.imagem("95-p-entrada")
        q.tecla("ret");t.exigir("P IDADE?");aguardar_entrada(2)
        q.comando("abc");t.exigir("numero invalido");aguardar_entrada(3)
        q.comando("38");t.exigir("P ALTURA?");aguardar_entrada(4)
        q.comando("1.73");t.exigir("P DADOS: pedro heinrich | 38 | 1.73")
        t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("executar /apps/pin.elf");t.aguardar(lambda:t.ler_serial().count("P NOME?")>=2)
        aguardar_entrada(5)
        q.tecla("esc");t.exigir("Entrada cancelada");t.exigir("[NATIVO 101] Encerrado, retorno 130")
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
    print("OK entrada P: nome completo, inteiro, real, validação, foco isolado, cancelamento e quadros recuperados.")
