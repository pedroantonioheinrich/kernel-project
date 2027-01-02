#!/usr/bin/env python3
"""Rede virtual isolada: nenhum disco ou interface física do host."""
import os,pathlib,subprocess,tempfile,sys,re,shutil
import testar as t
ponte="--ponte" in sys.argv[2:]
stress="--stress-rx" in sys.argv[2:]
renovar="--renovar" in sys.argv[2:]

with tempfile.TemporaryDirectory(prefix="teste-rede-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    lab=pasta/"lab";lab.mkdir();servidor=pathlib.Path(__file__).resolve().with_name("servidor_http.py");shutil.copyfile(pathlib.Path(__file__).resolve().parent.parent/"programas/rede-lab/ola.txt",lab/"ola.txt")
    for rede in (False,True):
        t.SERIAL.unlink(missing_ok=True)
        if os.path.exists(qmp):os.unlink(qmp)
        opcoes=["-netdev","user,id=rede,restrict=on,tftp="+str(lab)+",guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(servidor),"-device","rtl8139,netdev=rede,id=placa"+(",bus=ponte" if ponte else ""),
                "-object","filter-dump,id=captura,netdev=rede,file="+str(pasta/"rede.pcap")] if rede else ["-nic","none"]
        if rede and ponte:opcoes=["-device","pci-bridge,id=ponte,chassis_nr=1"]+opcoes
        vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std",
              *opcoes,"-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
            q.comando("rede")
            if not rede:
                t.exigir("Rede desativada. No Nobara: make executar REDE=1")
            else:
                t.exigir("RTL8139: DMA após reset e endereços confirmados.");t.exigir("Ethernet RTL8139");t.exigir("IPv4 DHCP: 10.0.2.15/24");t.exigir("DHCP: OFFER 10.0.2.15");t.exigir("DHCP: ACK, IPv4 10.0.2.15/24")
                if ponte:
                    q.comando("pci");t.aguardar(lambda:re.search(r"^[1-9][0-9]*:\d+\.\d+ \| 10EC:8139",t.ler_serial(),re.M))
                    print("OK RTL8139 encontrado atrás de ponte PCI configurada.")
                q.comando("baixar outro.txt");t.exigir("BAIXAR: somente ola.txt")
                q.comando("baixar ola.txt");t.exigir("TFTP: recebido ola.txt");t.exigir("Ola! Este texto chegou ao Furya OS por UDP e TFTP.")
                q.comando("udp");t.exigir("UDP: TX 4 | RX 3 | inválidos 0")
                q.comando("http /externo");t.exigir("HTTP: somente /, /longo ou /erro")
                q.comando("http");t.exigir("TCP: conexão estabelecida");t.exigir("TCP: conexão encerrada (FIN/ACK).");t.exigir("HTTP: status 200");t.exigir("Ola! Esta resposta HTTP chegou por TCP ao Furya OS.")
                q.comando("http /longo");t.exigir("Resposta TCP em varios segmentos.");t.exigir("Texto abreviado na tela; resposta integral validada.")
                q.comando("http /erro");t.exigir("HTTP: status 404");t.exigir("Pagina de laboratorio inexistente.")
                q.comando("tcp");t.exigir("HTTP concluídos: 3");q.imagem("38-http")
                q.comando("ping 8.8.8.8");t.exigir("PING: somente 10.0.2.2")
                q.comando("ping");t.exigir("ARP resolvido:");t.exigir("Resposta ICMP de 10.0.2.2")
                q.comando("ping 10.0.2.2")
                t.aguardar(lambda:t.ler_serial().count("Resposta ICMP de 10.0.2.2")==2)
                q.comando("rede");t.exigir("Respostas ICMP: 2");q.imagem("36-rede")
                q.enviar("set_link",{"name":"placa","up":False})
                q.comando("http");t.exigir("HTTP: tempo limite ARP.")
                q.comando("ping");t.exigir("PING: tempo limite ARP.")
                q.comando("imprimir sistema ativo");t.exigir("\nsistema ativo\n")
                q.comando("dhcp");t.exigir("DHCP: tempo limite. Digite DHCP para tentar novamente.")
                q.enviar("set_link",{"name":"placa","up":True})
                q.comando("dhcp");t.aguardar(lambda:t.ler_serial().count("DHCP: ACK, IPv4 10.0.2.15/24")==2)
                q.comando("ping");t.aguardar(lambda:t.ler_serial().count("Resposta ICMP de 10.0.2.2")==3)
                q.comando("rede");t.exigir("Respostas ICMP: 3")
                (lab/"ola.txt").write_text("0123456789"*60+"\nFim do segundo bloco.\n",encoding="ascii")
                q.comando("baixar");t.aguardar(lambda:t.ler_serial().count("TFTP: recebido ola.txt")==2)
                t.exigir("Fim do segundo bloco.")
                t.exigir("TFTP: recebido ola.txt (623 bytes).")
                q.comando("http");t.aguardar(lambda:t.ler_serial().count("Ola! Esta resposta HTTP chegou por TCP ao Furya OS.")==2)
                q.comando("tcp");t.exigir("HTTP concluídos: 4");q.imagem("39-http-recuperado")
                if stress:
                    for i in range(8):
                        antes=t.ler_serial().count("Texto abreviado na tela; resposta integral validada.")
                        q.comando("http /longo")
                        t.aguardar(lambda:t.ler_serial().count("Texto abreviado na tela; resposta integral validada.")>antes)
                    q.comando("tcp");t.exigir("HTTP concluídos: 12")
                    antes=len(t.ler_serial());q.comando("rede")
                    t.aguardar(lambda:re.search(r"Voltas RX: (\d+)",t.ler_serial()[antes:]))
                    voltas=int(re.search(r"Voltas RX: (\d+)",t.ler_serial()[antes:])[1])
                    assert voltas>=2,voltas
                    t.aguardar(lambda:"Erros do driver: 0" in t.ler_serial()[antes:])
                    serial=t.ler_serial()[antes:]
                    tx=int(re.search(r"Quadros TX: (\d+)",serial)[1])
                    m=re.search(r"TX concluídos: (\d+) \| falhas: (\d+) \| interrompidos: (\d+) \| pendentes: (\d+)",serial)
                    assert m,m
                    ok,falhas,interrompidos,pendentes=map(int,m.groups())
                    assert tx==ok+falhas+interrompidos+pendentes and ok>0 and falhas==0 and pendentes==0,(tx,m.groups())
                    print("OK RTL TX confirmado por TSD OWN/TOK:",ok,"submissões concluídas, nenhum pendente")
                    print("OK anel RX sob carga HTTP: voltas reais",voltas,"sem erro")
                if renovar:
                    q.comando("dhcp renovar");t.exigir("DHCP: renovação confirmada; endereço preservado.")
                    q.enviar("set_link",{"name":"placa","up":False})
                    q.comando("dhcp renovar");t.exigir("DHCP: renovação sem resposta; concessão mantida.")
                    inicio=len(t.ler_serial());q.comando("rede")
                    t.aguardar(lambda:"IPv4 DHCP: 10.0.2.15/24" in t.ler_serial()[inicio:])
                    t.aguardar(lambda:"Renovações DHCP: 1" in t.ler_serial()[inicio:])
                    q.enviar("set_link",{"name":"placa","up":True})
                    q.comando("dhcp renovar")
                    t.aguardar(lambda:t.ler_serial().count("DHCP: renovação confirmada; endereço preservado.")==2)
                    q.comando("ping");t.aguardar(lambda:t.ler_serial().count("Resposta ICMP de 10.0.2.2")==4)
                    inicio=len(t.ler_serial());q.comando("rede")
                    t.aguardar(lambda:"Renovações DHCP: 2" in t.ler_serial()[inicio:])
                    t.aguardar(lambda:"Erros do driver: 0" in t.ler_serial()[inicio:])
                    print("OK DHCP renovação unicast, timeout preserva endereço, recuperação e ICMP")
                t.exigir("Erros do driver: 0")
            assert q.enviar("query-status")["running"]
        except Exception:
            print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);
            if rede:
                import shutil;shutil.copyfile(pasta/"rede.pcap",t.SAIDA/"rede-falha.pcap")
            raise
        finally:
            if q:
                try:q.enviar("quit")
                except Exception:pass
                q.fechar()
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=4)
    # A captura é temporária. Confirma que quadros passaram pela placa emulada.
    import struct
    dados=(pasta/"rede.pcap").read_bytes();assert dados[:4]==b'\xd4\xc3\xb2\xa1'
    pos=24;tipos=[];tcp=[];renovacoes=[];acks_dhcp=[]
    while pos+16<=len(dados):
        _,_,n,_=struct.unpack_from("<IIII",dados,pos);pos+=16
        q=dados[pos:pos+n];pos+=n
        if len(q)>=42:
            if q[12:14]==b'\x08\x06':tipos.append(("ARP",int.from_bytes(q[20:22],"big")))
            elif q[12:14]==b'\x08\x00':
                off=14+(q[14]&15)*4
                if q[23]==1:tipos.append(("ICMP",q[off]))
                elif q[23]==6 and len(q)>=off+20:
                    po,pd=struct.unpack_from(">HH",q,off);bits=q[off+13]
                    if po==8080 or pd==8080:
                        inicio=off+(q[off+12]>>4)*4
                        fim=14+int.from_bytes(q[16:18],"big")
                        tcp.append((po,pd,bits,q[inicio:fim]))
                elif q[23]==17 and len(q)>=off+8:
                    po,pd=struct.unpack_from(">HH",q,off)
                    if {po,pd}=={67,68}:
                        tipos.append(("DHCP",po))
                        dh=q[off+8:];opcoes={}
                        if len(dh)>=241:
                            k=240
                            while k<len(dh):
                                op=dh[k];k+=1
                                if op==255:break
                                if op==0:continue
                                if k>=len(dh):break
                                ln=dh[k];k+=1;opcoes[op]=dh[k:k+ln];k+=ln
                            if po==68 and dh[12:16]==bytes((10,0,2,15)):
                                assert opcoes.get(53)==b"\x03" and 50 not in opcoes and 54 not in opcoes
                                assert q[26:30]==bytes((10,0,2,15)) and q[30:34]==bytes((10,0,2,2)) and dh[10:12]==b"\0\0"
                                renovacoes.append(dh[4:8])
                            elif po==67 and opcoes.get(53)==b"\x05":acks_dhcp.append(dh[4:8])
                    elif po==69 or pd==69:tipos.append(("TFTP",int.from_bytes(q[off+8:off+10],"big")))
                    if (po==69 or pd==69) and int.from_bytes(q[off+8:off+10],"big")==4:
                        tipos.append(("ACK TFTP",int.from_bytes(q[off+10:off+12],"big")))
    for tipo in (("ARP",1),("ARP",2),("ICMP",8),("ICMP",0)):
        assert tipos.count(tipo)>=3,(tipo,tipos)
    for tipo in (("DHCP",67),("DHCP",68)):
        assert tipos.count(tipo)>=4,(tipo,tipos)
    assert tipos.count(("TFTP",1))>=2 and tipos.count(("TFTP",3))>=3 and tipos.count(("TFTP",4))>=3 and ("ACK TFTP",2) in tipos,tipos
    assert sum(pd==8080 and bits==2 for po,pd,bits,d in tcp)>=4,tcp
    assert sum(po==8080 and bits==18 for po,pd,bits,d in tcp)>=4,tcp
    assert sum(pd==8080 and bits&1!=0 for po,pd,bits,d in tcp)>=4,tcp
    assert sum(po==8080 and bits&1!=0 for po,pd,bits,d in tcp)>=4,tcp
    assert sum(bool(d) and po==8080 for po,pd,bits,d in tcp)>=8,tcp
    assert any(b"GET /longo HTTP/1.0" in d for po,pd,bits,d in tcp),tcp
    if renovar:
        assert len(set(renovacoes)&set(acks_dhcp))>=2, (renovacoes,acks_dhcp)
        print("OK PCAP: REQUEST unicast ciaddr e ACKs, sem opções50/54")
    print("OK captura real: DHCP, UDP/TFTP, ARP, ICMP, TCP/HTTP e recuperação do link.")
