#!/usr/bin/env python3
"""Desliga somente VMs QEMU de teste, sem rede nem disco pessoal."""
import pathlib,tempfile,subprocess,sys,os
import testar as t

def probar(iso,w,h,disco=None,sem_acpi=False,reabrir=False):
    with tempfile.TemporaryDirectory(prefix="furya-energia-") as tmp:
        pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
        args=["qemu-system-i386","-cdrom",str(iso),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none",
              "-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot"]
        if disco:args+=["-drive",f"file={disco},format=raw,if=ide,index=0"]
        if sem_acpi:args+=["-cpu","qemu32,hypervisor=off"]
        vm=subprocess.Popen(args,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
            if disco:
                t.exigir("ARQUIVOS: disco virtual montado")
                if not reabrir:q.comando("imprimir teste > /energia.txt")
                # Verifica independentemente que o comando salvou mesmo.
                q.comando("ler-arquivo /energia.txt");t.exigir("\nteste\n")
            q.tecla("ctrl+esc");q.digitar("desligar");q.tecla("ret")
            t.exigir("ENERGIA: confirmação aberta")
            q.tecla("esc");t.exigir("ENERGIA: cancelado")
            assert q.enviar("query-status")["running"]
            q.mover(w-344-w//2,20-h//2);q.botao(True);q.botao(False)
            t.aguardar(lambda:t.ler_serial().count("ENERGIA: confirmação aberta")==2)
            q.imagem("desligamento-"+str(w))
            if sem_acpi:
                q.tecla("d");t.aguardar(lambda:"ENERGIA: ACPI indisponível" in t.ler_serial() or "ENERGIA: plataforma não suportada" in t.ler_serial())
                assert q.enviar("query-status")["running"]
                q.tecla("esc")
                print("OK plataforma não reconhecida: não desligou e voltou ao desktop")
            else:
                # Clique explícito no botão vermelho do diálogo.
                q.mover((w-490)//2+405-(w-344),(h-176)//2+143-20)
                q.botao(True)
                vm.wait(timeout=10)
                assert vm.returncode==0,vm.returncode
                t.exigir("ENERGIA: solicitando desligamento seguro do QEMU")
                if disco:t.exigir("ENERGIA: disco virtual sincronizado")
                print("OK desligamento real por clique em",w,"x",h)
                if reabrir:print("OK arquivo persistiu após religar a VM")
        except Exception:
            print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
        finally:
            if q:
                if vm.poll() is None:
                    try:q.enviar("quit")
                    except Exception:pass
                q.fechar()
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=4)

if __name__=="__main__":
    iso=pathlib.Path(sys.argv[1]).resolve()
    fhd=pathlib.Path(sys.argv[2]).resolve()
    probar(iso,800,600)
    probar(iso,800,600,sem_acpi=True)
    with tempfile.TemporaryDirectory(prefix="furya-energia-disco-") as tmp:
        disco=pathlib.Path(tmp)/"disco.img"
        subprocess.run([sys.executable,str(pathlib.Path(__file__).with_name("criar_disco.py")),str(disco)],check=True)
        probar(fhd,1920,1080,disco)
        probar(fhd,1920,1080,disco,reabrir=True)
