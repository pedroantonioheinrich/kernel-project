#!/usr/bin/env python3
"""RTL8139 virtual: apenas ARP ao gateway QEMU em rede restrita."""
import pathlib,subprocess,sys,tempfile,time
iso=pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="furya64-rtl-") as tmp:
    for rede in (False,True):
        log=pathlib.Path(tmp)/("rede.txt" if rede else "sem.txt")
        args=["-netdev","user,id=rede,restrict=on","-device","rtl8139,netdev=rede"] if rede else ["-nic","none"]
        vm=subprocess.Popen(["qemu-system-x86_64","-cpu","qemu64,+rdrand","-m","64M","-accel","tcg","-boot","d","-cdrom",str(iso),*args,"-display","none","-serial","file:"+str(log),"-monitor","none","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        try:
            ate=time.monotonic()+30
            while time.monotonic()<ate:
                txt=log.read_text(errors="replace") if log.exists() else ""
                if "FURYA64: LABORATORIO CONCLUIDO OK" in txt:break
                if "falha na validacao" in txt or vm.poll() is not None:raise AssertionError(txt)
                time.sleep(.1)
            else:raise AssertionError("tempo: "+txt)
            esperado="PCI RTL8139 DMA TX RX ARP GATEWAY VIRTUAL OK" if rede else "PCI RTL8139 AUSENTE SEM DMA OK"
            assert esperado in txt,txt
            print("OK RTL64:",esperado)
        finally:
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=5)
