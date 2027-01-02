#!/usr/bin/env python3
"""RTL8139 virtual: DHCP DORA, ARP, ICMP e UDP/TFTP ao gateway QEMU em rede restrita."""
import pathlib,struct,subprocess,sys,tempfile,time
iso=pathlib.Path(sys.argv[1]).resolve()
def captura(pcap,udp_socket):
    data=pcap.read_bytes()
    assert len(data)>24 and data[:4] in (b"\xd4\xc3\xb2\xa1",b"\x4d\x3c\xb2\xa1",b"\xa1\xb2\xc3\xd4",b"\xa1\xb2\x3c\x4d"),"PCAP inválido"
    endian="<" if data[:1] in (b"\xd4",b"\x4d") else ">"
    assert struct.unpack_from(endian+"I",data,20)[0]==1,"Ethernet esperado"
    off=24;dhcp=[];arps=[];icmp=[];tftp=[];tftp_socket=[]
    while off<len(data):
        assert len(data)-off>=16
        _,_,cap,orig=struct.unpack_from(endian+"IIII",data,off);off+=16
        assert cap<=orig and cap<=len(data)-off
        q=data[off:off+cap];off+=cap
        if len(q)<14:continue
        eth=int.from_bytes(q[12:14],"big")
        if eth==0x806 and len(q)>=42:
            arps.append(int.from_bytes(q[20:22],"big"))
        if eth!=0x800 or len(q)<34:continue
        ih=(q[14]&15)*4;payload=q[14+ih:14+int.from_bytes(q[16:18],"big")]
        if q[23]==1 and len(payload)>=8:icmp.append(payload[0])
        if q[23]!=17 or len(payload)<8:continue
        sp=int.from_bytes(payload[:2],"big");dp=int.from_bytes(payload[2:4],"big")
        if sp in (49152,49153) or dp in (49152,49153):
            d=payload[8:];op=int.from_bytes(d[:2],"big")
            if op==1:assert dp==69 and d==b"\0\1prova64.txt\0octet\0"
            elif op==3:assert dp in (49152,49153) and d==b"\0\3\0\1FURYA-X64 UDP TFTP PROVA\n"
            elif op==4:assert sp in (49152,49153) and d==b"\0\4\0\1"
            else:raise AssertionError(op)
            (tftp_socket if 49153 in (sp,dp) else tftp).append(op)
        if len(payload)<249 or (sp,dp) not in ((67,68),(68,67)):continue
        d=payload[8:];i=240
        assert d[236:240]==b"\x63\x82\x53\x63"
        while i<len(d):
            op=d[i];i+=1
            if op==255:break
            if not op:continue
            assert i<len(d);n=d[i];i+=1
            assert i+n<=len(d)
            if op==53:
                assert n==1;dhcp.append(d[i])
            i+=n
    assert dhcp==[1,2,3,5],dhcp
    assert 1 in arps and 2 in arps,arps
    assert 8 in icmp and 0 in icmp,icmp
    assert tftp==[1,3,4],tftp
    if udp_socket:
        assert tftp_socket==[1,3,4],tftp_socket
        print("OK PCAP virtual: segunda transferência TFTP por socket AF_INET de ring3")
    print("OK PCAP virtual: DORA 1/2/3/5, ARP request/reply, ICMP echo/reply, TFTP RRQ/DATA/ACK")
udp_socket="--udp-socket" in sys.argv
with tempfile.TemporaryDirectory(prefix="furya64-rtl-") as tmp:
    pathlib.Path(tmp,"prova64.txt").write_bytes(b"FURYA-X64 UDP TFTP PROVA\n")
    for rede,tcg in ((False,True),(True,True),(True,False)):
        log=pathlib.Path(tmp)/("rede.txt" if rede and tcg else "sem.txt" if not rede else "sem-tcg.txt")
        pcap=pathlib.Path(tmp)/("rede.pcap" if tcg else "sem-tcg.pcap")
        args=["-netdev","user,id=rede,restrict=on,tftp="+tmp,"-device","rtl8139,netdev=rede","-object","filter-dump,id=captura,netdev=rede,file="+str(pcap)] if rede else ["-nic","none"]
        vm=subprocess.Popen(["qemu-system-x86_64","-cpu","qemu64,+rdrand"+("" if tcg else ",-hypervisor"),"-m","64M","-accel","tcg","-boot","d","-cdrom",str(iso),*args,"-display","none","-serial","file:"+str(log),"-monitor","none","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        try:
            ate=time.monotonic()+30
            while time.monotonic()<ate:
                txt=log.read_text(errors="replace") if log.exists() else ""
                if "FURYA64: LABORATORIO CONCLUIDO OK" in txt:break
                if "falha na validacao" in txt or vm.poll() is not None:raise AssertionError(txt)
                time.sleep(.1)
            else:raise AssertionError("tempo: "+txt)
            esperado="PCI RTL8139 DMA DHCP DORA ARP ICMP UDP TFTP GATEWAY VIRTUAL OK" if rede and tcg else "PCI RTL8139 AUSENTE SEM DMA OK"
            assert esperado in txt,txt
            if udp_socket:
                esperado_ip="GLIBC UDP IP TFTP SOCKET POLL EPOLL REAL OK" if rede and tcg else "GLIBC UDP IP SEM PLACA SEGURO OK"
                assert esperado_ip in txt,txt
                print("OK",esperado_ip)
            print("OK RTL64:",esperado)
        finally:
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=5)
        if rede and tcg:captura(pcap,udp_socket)
        if rede and not tcg:
            assert len(pcap.read_bytes())==24,"Tráfego sem assinatura TCG"
            print("OK placa presente, assinatura TCG oculta: DMA e tráfego bloqueados")
