#!/usr/bin/env python3
"""SDK: modelo sem sobrescrita e driver PCI/MMIO EDU em VM descartável."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
from novo_driver import criar
with tempfile.TemporaryDirectory(prefix="teste-driver-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    modelo=criar("exemplo_teste",pasta)
    assert 'REGISTRAR_DRIVER(exemplo_teste' in modelo.read_text()
    for nome in ("exemplo_teste","../fora"):
        try:criar(nome,pasta)
        except (FileExistsError,ValueError):pass
        else:raise AssertionError("gerador sobrescreveu ou aceitou caminho inválido")
    root=pathlib.Path(__file__).resolve().parent.parent
    subprocess.run(["gcc","-m32","-std=c11","-ffreestanding","-fno-pie","-I",str(root/"nucleo"),"-c",str(modelo),"-o",str(pasta/"exemplo.o")],check=True)
    print("OK gerador: modelo compilável, sem sobrescrita ou caminho arbitrário.")
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-device","edu",
          "-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("EDU: PCI/MMIO e inversão verificados.")
        q.comando("drivers");t.exigir("edu | ativo");t.exigir("rtl8139 | indisponível")
        q.comando("pci");t.exigir("1234:11E8")
        q.comando("driver edu");t.exigir("EDU: fatorial de 5 = 120")
        q.comando("nativo memteste");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("driver edu");t.aguardar(lambda:t.ler_serial().count("EDU: fatorial de 5 = 120")==2)
        q.comando("driver rtl8139");t.exigir("Driver indisponível neste hardware virtual.")
        q.comando("drivers");q.imagem("41-drivers")
        assert q.enviar("query-status")["running"]
        print("OK driver EDU real: PCI, BAR0 MMIO, inversão, cálculo assíncrono e integração com processos.")
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
