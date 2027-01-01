#!/usr/bin/env python3
"""Exportação de texto e imagem carregados para o BRFS."""
import os,pathlib,subprocess,sys,tempfile,struct
import testar as t
server=pathlib.Path(__file__).resolve().with_name("servidor_http.py")
with tempfile.TemporaryDirectory(prefix="teste-web-salvar-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    root=server.parent.parent
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ferramentas/ampliar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",f"user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 {server}","-device","rtl8139,netdev=rede,id=placa","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        q.tecla("ctrl+s");q.imagem("162-web-exportar");q.tecla("ret");t.exigir("NAVEGADOR: exportado /downloads/pagina.txt")
        q.tecla("ctrl+s");q.tecla("ret");t.exigir("NAVEGADOR: exportação recusada, nome ocupado");q.tecla("esc")
        q.tecla("ctrl+s");q.digitar("guia");q.tecla("ret");t.exigir("NAVEGADOR: exportado /downloads/guia.txt")
        q.tecla("ctrl+l");q.digitar("/furya.ppm");q.tecla("ret");t.exigir("NAVEGADOR: HTTP 200 | Imagem PPM")
        q.tecla("ctrl+s");q.tecla("ret");t.exigir("NAVEGADOR: exportado /downloads/imagem.ppm")
        q.tecla("f1");q.comando("ver /downloads/guia.txt");t.exigir("Uma nova maneira de explorar o Furya OS.")
        q.comando("listar /downloads");t.exigir("/downloads/imagem.ppm")
        q.tecla("f8");q.imagem("163-web-exportar-arquivos")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    # Leitura do disco temporário após desligamento: conferir bytes, não apenas mensagem.
    imagem=disco.read_bytes();bancos=[]
    for setor in (2048,2048+8320):
        off=setor*512;marca,geracao,hash_esperado,n,qtd=struct.unpack_from("<IIIII",imagem,off)
        dados=imagem[off+512:off+512+n];h=2166136261
        for v in dados:h=((h^v)*16777619)&0xffffffff
        if marca==0x33465342 and h==hash_esperado and geracao:bancos.append((geracao,dados,qtd))
    _,dados,qtd=max(bancos,key=lambda b:b[0]);pos=0;arquivos={}
    for _ in range(qtd):
        tipo,n,cam=struct.unpack_from("<II64s",dados,pos);pos+=72
        if tipo==1:arquivos[cam.split(b"\0",1)[0].decode()]=dados[pos:pos+n]
        pos+=n
    assert pos==len(dados)
    original=arquivos["/downloads/pagina.txt"]
    assert original==arquivos["/downloads/guia.txt"] and b"Uma nova maneira de explorar o Furya OS." in original
    pixels=bytearray()
    for y in range(64):
        for x in range(96):
            marca=(20<=x<29 and 14<=y<51) or (20<=x<74 and 14<=y<23) or (20<=x<59 and 30<=y<38)
            pixels.extend((95,241,190) if marca else (10+x//4,20+y//3,31+x//5))
    assert arquivos["/downloads/imagem.ppm"]==b"P6\n96 64\n255\n"+pixels
    print("OK BRFS3: texto e pixels PPM persistidos byte a byte; hash verificado.")
    print("OK Furya Web exportação: texto, imagem, nome duplicado e disco virtual BRFS3.")
