#!/usr/bin/env python3
"""Lançamento real de BRX, ELF e PE por aplicativo, coleta, timeout e isolamento."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory(prefix="teste-filhos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"brfs.img";midia=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    sdk=t.ISO.parent/"sdk"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ferramentas/criar_fat_exemplo.py"),str(midia),str(sdk)],check=True)
    subprocess.run(["mcopy","-i",str(midia),str(sdk/"elf_lancador.elf"),"::/LANCA.ELF"],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    def comando(cmd,msg):q.comando(cmd);t.exigir(msg)
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        comando("instalar calculo","Aplicativo instalado: /apps/calculo.brx")
        comando("instalar falha","Aplicativo instalado: /apps/falha.brx")
        comando("instalar ipcretencao","Aplicativo instalado: /apps/ipcretencao.brx")
        comando("fatapp /ola.elf ola","Aplicativo instalado: /apps/ola.elf")
        comando("fatapp /ola.exe ola","Aplicativo instalado: /apps/ola.exe")
        comando("fatapp /lanca.elf lancador_elf","Aplicativo instalado: /apps/lancador_elf.elf")
        comando("nativo lancador","LANCADOR: filhos, resultados preservados, limite, falha e coleta OK.")
        t.exigir("[NATIVO 100] Encerrado, retorno 0")
        for pid in range(101,105):t.exigir(f"[NATIVO {pid}] Encerrado, retorno 0")
        t.exigir("[NATIVO 105] Falha isolada: vetor 14 código 5")
        comando("executar /apps/lancador_elf.elf","ELF LANCADOR: filhos ELF32 e PE32 encerrados com sucesso.")
        t.exigir("[NATIVO 106] Encerrado, retorno 0")
        t.exigir("[NATIVO 107] Encerrado, retorno 0");t.exigir("[NATIVO 108] Encerrado, retorno 0")
        comando("nativo lancador_espera","LANCADOR ESPERA: timeout OK; aguardando encerramento do filho.")
        t.exigir("IPC RETENCAO: fila privada com uma mensagem.")
        comando("processos"," | pai: 109")
        q.tecla("f4");q.imagem("61-processos-pai-filho");q.tecla("f1")
        comando("nativo lancador_intruso","LANCADOR INTRUSO: filho alheio protegido.")
        t.exigir("[NATIVO 111] Encerrado, retorno 0")
        comando("encerrar 110","LANCADOR ESPERA: encerramento externo confirmado.")
        t.exigir("[NATIVO 110] Interrompido");t.exigir("[NATIVO 109] Encerrado, retorno 0")
        comando("nativo lancador_orfao","[NATIVO 112] Encerrado, retorno 0")
        t.exigir("[NATIVO 113] Encerrado, retorno 0")
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
        print("OK filhos: BRX/ELF/PE, espera, resultado persistido, falha, cancelamento externo, órfão e recursos recuperados.")
    except Exception:print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
