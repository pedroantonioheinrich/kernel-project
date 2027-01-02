#!/usr/bin/env python3
"""RTL8139 virtual: DHCP DORA, ARP, ICMP e UDP/TFTP ao gateway QEMU em rede restrita."""
import pathlib,struct,subprocess,sys,tempfile,time
iso=pathlib.Path(sys.argv[1]).resolve()
def captura(pcap,udp_socket,tcp_fixture):
    data=pcap.read_bytes()
    assert len(data)>24 and data[:4] in (b"\xd4\xc3\xb2\xa1",b"\x4d\x3c\xb2\xa1",b"\xa1\xb2\xc3\xd4",b"\xa1\xb2\x3c\x4d"),"PCAP inválido"
    endian="<" if data[:1] in (b"\xd4",b"\x4d") else ">"
    assert struct.unpack_from(endian+"I",data,20)[0]==1,"Ethernet esperado"
    off=24;dhcp=[];dhcp_packets=[];arps=[];icmp=[];tftp=[];tftp_socket={};tcp=[];dns=[];syns={};mss_emitidos=set()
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
        if q[23]==6 and len(payload)>=20:
            sp=int.from_bytes(payload[:2],"big");dp=int.from_bytes(payload[2:4],"big")
            # Todos os SYN do Furya (inclusive retransmissão) anunciam MSS512.
            if tcp_fixture and (sp==49160 or 49216<=sp<=49231) and dp in (53,8080):
                th=(payload[12]>>4)*4
                assert 20<=th<=len(payload)
                if payload[13]&2:
                    assert th==24 and payload[20:24]==b"\x02\x04\x02\x00"
                    mss_emitidos.add((sp,dp))
                assert len(payload)-th<=512
            if 53 in (sp,dp):dns.append((sp,dp,payload[13],payload[(payload[12]>>4)*4:]))
            if 8080 in (sp,dp):
                tcp.append((sp,dp,payload[13],payload[(payload[12]>>4)*4:]))
                if dp==8080 and payload[13]==2:syns.setdefault(sp,[]).append(int.from_bytes(payload[4:8],"big"))
        if q[23]!=17 or len(payload)<8:continue
        sp=int.from_bytes(payload[:2],"big");dp=int.from_bytes(payload[2:4],"big")
        if 49152<=sp<=49215 or 49152<=dp<=49215:
            d=payload[8:];op=int.from_bytes(d[:2],"big")
            if op==1:assert dp==69 and d==b"\0\1prova64.txt\0octet\0"
            elif op==3:assert 49152<=dp<=49215 and d==b"\0\3\0\1FURYA-X64 UDP TFTP PROVA\n"
            elif op==4:assert 49152<=sp<=49215 and d==b"\0\4\0\1"
            else:raise AssertionError(op)
            porto=sp if 49152<=sp<=49215 else dp
            (tftp if porto==49152 else tftp_socket.setdefault(porto,[])).append(op)
        if len(payload)<249 or (sp,dp) not in ((67,68),(68,67)):continue
        d=payload[8:];i=240;opcoes={}
        assert d[236:240]==b"\x63\x82\x53\x63"
        while i<len(d):
            op=d[i];i+=1
            if op==255:break
            if not op:continue
            assert i<len(d);n=d[i];i+=1
            assert i+n<=len(d)
            opcoes[op]=d[i:i+n]
            if op==53:
                assert n==1;dhcp.append(d[i])
            i+=n
        if 53 in opcoes:dhcp_packets.append((d,q[26:30],q[30:34],opcoes))
    assert dhcp==([1,2,3,5,3,5] if udp_socket else [1,2,3,5]),dhcp
    if udp_socket:
        concedido=dhcp_packets[3][0][16:20]
        req,src,dst,opts=dhcp_packets[4]
        ack,src2,dst2,opts2=dhcp_packets[5]
        assert req[12:16]==concedido==src and dst==b"\x0a\0\x02\x02"
        assert req[10:12]==b"\0\0" and 50 not in opts and 54 not in opts
        assert ack[16:20]==concedido and req[4:8]==ack[4:8] and src2==dst
        assert 51 in opts2 and int.from_bytes(opts2[51],"big")>0
        print("OK PCAP DHCP: REQUEST unicast com ciaddr e ACK da mesma concessão")
    assert 1 in arps and 2 in arps,arps
    assert 8 in icmp and 0 in icmp,icmp
    assert tftp==[1,3,4],tftp
    if tcp_fixture:
        assert {(49160,8080),(49216,8080)}<=mss_emitidos,mss_emitidos
        if "--dns-tcp" in sys.argv:assert (49217,53) in mss_emitidos,mss_emitidos
        print("OK PCAP TCP: MSS512 nos SYN e limite de payload TX")
        for porta in (49160,49216):
            sessao=[(sp,dp,f,d) for sp,dp,f,d in tcp if porta in (sp,dp)]
            assert any(dp==8080 and f==2 for sp,dp,f,d in sessao),sessao
            assert any(sp==8080 and f&0x12==0x12 for sp,dp,f,d in sessao),sessao
            assert any(dp==8080 and b"GET /prova64 HTTP/1.0" in d for sp,dp,f,d in sessao),sessao
            assert b"FURYA-X64 HTTP OK\n" in b"".join(d for sp,dp,f,d in sessao if sp==8080 and d),sessao
            assert any(sp==8080 and f&1 for sp,dp,f,d in sessao) and any(dp==8080 and f&1 for sp,dp,f,d in sessao),sessao
        assert any(dp==8080 and f==2 for sp,dp,f,d in tcp)
        assert any(sp==8080 and f&0x12==0x12 for sp,dp,f,d in tcp)
        assert any(dp==8080 and b"GET /prova64 HTTP/1.0" in d for sp,dp,f,d in tcp)
        resposta=b"".join(d for sp,dp,f,d in tcp if sp==8080 and d)
        assert b"HTTP/1.0 200 OK" in resposta and b"FURYA-X64 HTTP OK\n" in resposta
        assert any(sp==8080 and f&1 for sp,dp,f,d in tcp) and any(dp==8080 and f&1 for sp,dp,f,d in tcp)
        if "--tcp-retry" in sys.argv:
            assert syns[49216] and len(set(syns[49216]))==1,syns
            print("OK PCAP TCP: SYN enviado pelo temporizador e handshake após descarte antes de DMA")
        print("OK PCAP virtual TCP: SYN/SYN-ACK, GET, resposta, FIN de ambos")
    if "--dns-tcp" in sys.argv:
        assert any(sp==49217 and dp==53 and f==2 for sp,dp,f,d in dns),dns
        pergunta=b"".join(d for sp,dp,f,d in dns if dp==53 and d)
        resposta=b"".join(d for sp,dp,f,d in dns if sp==53 and d)
        assert pergunta.startswith(b"\0\x21\x42\x42") and b"\x04demo\x05furya\x04test\0" in pergunta
        assert resposta.startswith(b"\0\x31\x42\x42\x81\x80") and resposta.endswith(b"\x0a\0\x02\x64")
        assert any(sp==53 and f&1 for sp,dp,f,d in dns) and any(dp==53 and f&1 for sp,dp,f,d in dns)
        print("OK PCAP DNS TCP: protocolo real, ID, pergunta, resposta A sintética e FIN")
    if udp_socket:
        esperados={49153:[1,3,4],49154:[1,3,4],49155:[1,3,4]}
        if tcp_fixture:esperados[49161]=[1,3,4]
        assert tftp_socket==esperados,tftp_socket
        print("OK PCAP virtual: transferências TFTP por sockets AF_INET de ring3, duas simultâneas" + (" e TCP/UDP multiplexados" if tcp_fixture else ""))
    print("OK PCAP virtual: DORA 1/2/3/5, ARP request/reply, ICMP echo/reply, TFTP RRQ/DATA/ACK")
udp_socket="--udp-socket" in sys.argv
tcp_fixture="--tcp-fixture" in sys.argv
ponte="--ponte" in sys.argv
with tempfile.TemporaryDirectory(prefix="furya64-rtl-") as tmp:
    pathlib.Path(tmp,"prova64.txt").write_bytes(b"FURYA-X64 UDP TFTP PROVA\n")
    for rede,tcg in ((False,True),(True,True),(True,False)):
        log=pathlib.Path(tmp)/("rede.txt" if rede and tcg else "sem.txt" if not rede else "sem-tcg.txt")
        pcap=pathlib.Path(tmp)/("rede.pcap" if tcg else "sem-tcg.pcap")
        netarg="user,id=rede,restrict=on,tftp="+tmp
        if tcp_fixture:netarg+=",guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(pathlib.Path(__file__).resolve().with_name("servidor_http64.py"))
        if "--dns-tcp" in sys.argv:netarg+=",guestfwd=tcp:10.0.2.100:53-cmd:python3 "+str(pathlib.Path(__file__).resolve().with_name("servidor_dns64.py"))
        args=["-netdev",netarg,"-device","rtl8139,netdev=rede"+(",bus=ponte" if ponte else ""),"-object","filter-dump,id=captura,netdev=rede,file="+str(pcap)] if rede else ["-nic","none"]
        if rede and ponte:args=["-device","pci-bridge,id=ponte,chassis_nr=1"]+args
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
            if rede and tcg:
                import re
                bus=re.search(r"RTL PCI BUS (\d+)",txt);assert bus and (int(bus[1])>0 if ponte else int(bus[1])==0),txt
                if ponte:print("OK RTL64 PCI secundário: barramento",bus[1])
            assert "REDE POOL SUPERVISOR RAM RW NX OK" in txt and "REDE POOL SUPERVISOR LIMPO OK" in txt,txt
            print("OK pool rede supervisor validado e zerado")
            if rede and tcg and tcp_fixture:
                assert "TCP HTTP VIRTUAL SYN ACK GET FIN REAL OK" in txt,txt
                print("OK TCP HTTP virtual, resposta e encerramento")
                if "--tcp-retry" in sys.argv:
                    assert "TCP SYN DESCARTE INJETADO RETRANSMISSAO REAL OK" in txt,txt
                    print("OK descarte inicial de SYN antes de DMA, temporizador recuperou conexão")
            if tcp_fixture:
                esperado_tcp="GLIBC TCP IP CONNECT SO_ERROR HTTP POLL EPOLL FIN MULTIPLEX REAL OK" if rede and tcg else "GLIBC TCP IP SEM PLACA SEGURO OK"
                assert esperado_tcp in txt,txt
                print("OK",esperado_tcp)
                if rede and tcg:
                    assert "SOCKET METADADOS IPv4 ENDERECOS REAIS OK" in txt,txt
                    print("OK metadados de sockets IPv4 e endereços reais")
            if "--dns-tcp" in sys.argv:
                esperado_dns="GLIBC DNS TCP VIRTUAL QUERY ANSWER A REAL OK" if rede and tcg else "GLIBC DNS TCP SEM PLACA SEGURO OK"
                assert esperado_dns in txt,txt
                print("OK",esperado_dns)
            if udp_socket:
                esperado_ip="GLIBC UDP IP TFTP MULTISOCKET POLL EPOLL REAL OK" if rede and tcg else "GLIBC UDP IP SEM PLACA SEGURO OK"
                assert esperado_ip in txt,txt
                if rede and tcg:
                    assert "GLIBC UDP PEEK TRUNC SOCKADDR REAL OK" in txt,txt
                    print("OK UDP PEEK/TRUNC, sockaddr parcial e cache retido")
                if rede and tcg:
                    assert "DHCP RENOVACAO OCIOSA REQUEST ACK MESMO IP OK" in txt,txt
                    print("OK DHCP renovação ociosa REQUEST/ACK antes da expiração")
                    assert "DHCP LEASE EXPIRADA DMA DESLIGADO ENETDOWN OK" in txt,txt
                    print("OK DHCP lease expirada: interface desativada antes do encerramento")
                print("OK",esperado_ip)
            print("OK RTL64:",esperado)
        finally:
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=5)
        if rede and tcg:captura(pcap,udp_socket,tcp_fixture)
        if rede and not tcg:
            assert len(pcap.read_bytes())==24,"Tráfego sem assinatura TCG"
            print("OK placa presente, assinatura TCG oculta: DMA e tráfego bloqueados")
