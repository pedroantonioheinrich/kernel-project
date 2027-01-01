#!/usr/bin/env python3
"""Imagem BMP indexada real: transporte, exportação exata e reabertura BRFS3."""
import os,pathlib,subprocess,sys,tempfile,struct
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-web-paleta-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ampliar_disco.py"),str(disco)],check=True)
    gateway="user,id=rede,restrict=on,guestfwd=tcp:10.0.2.100:8080-cmd:python3 "+str(root/"servidor_http.py")
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-netdev",gateway,"-device","rtl8139,netdev=rede","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");t.exigir("DHCP: ACK, IPv4")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        q.tecla("f11");t.exigir("NAVEGADOR: HTTP 200 | Furya Web")
        def endereco(s):
            q.tecla("ctrl+l")
            for ch in s:
                if ch==":":q.tecla("shift+semicolon")
                else:q.digitar(ch)
            q.tecla("ret")
        endereco("http://10.0.2.100:8080/paleta.bmp");t.exigir("NAVEGADOR: HTTP 200 | Imagem BMP indexada");t.exigir("NAVEGADOR: imagem 160x120")
        q.imagem("292-web-bmp-paleta")
        q.tecla("ctrl+s");q.digitar("paleta");q.tecla("ret");t.exigir("NAVEGADOR: exportado /downloads/paleta.bmp")
        endereco("brfs:/downloads/paleta.bmp");t.exigir("NAVEGADOR: BRFS /downloads/paleta.bmp | Imagem BMP local")
        q.imagem("293-web-bmp-paleta-local")
        assert q.enviar("query-status")["running"]
        q.enviar("quit");q.fechar();q=None;vm.communicate(timeout=4)
        destino=pasta/"copia"
        subprocess.run([sys.executable,str(root/"brfs_exportar.py"),"--imagem",str(disco),"--origem","/downloads/paleta.bmp","--destino",str(destino)],check=True)
        b=(destino/"paleta.bmp").read_bytes()
        w,h=160,120;pal=b"".join(bytes((i,(i*2)%256,255-i,0)) for i in range(256));pix=bytes((x+y)%256 for y in range(h) for x in range(w));off=54+len(pal)
        esperado=struct.pack("<2sIHHI",b"BM",off+len(pix),0,0,off)+struct.pack("<IiiHHIIiiII",40,w,h,1,8,0,len(pix),0,0,256,256)+pal+pix
        assert b==esperado,"BMP exportado deve ser idêntico byte a byte"
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BMP indexado: HTTP, 160x120, exportado/reaberto BRFS3 byte a byte.")
