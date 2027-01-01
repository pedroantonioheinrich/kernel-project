#!/usr/bin/env python3
"""Visualização raster em uma VM descartável, mídia FAT intacta e importação explícita."""
import hashlib, pathlib, subprocess, tempfile, sys, os, struct
import testar as t
with tempfile.TemporaryDirectory(prefix="teste-imagem-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"brfs.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp")
    t.SERIAL=pasta/"serial.txt";root=pathlib.Path(__file__).resolve().parent
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","IMAGENS",str(fat),"32768"],check=True)
    # Arte sintética original de teste: horizonte, sol e montanhas; exercício RGB.
    def cor(x,y,w,h):
        cx=(x-w*.72);cy=(y-h*.28)
        if cx*cx+cy*cy<(h*.145)**2:return (97,240,189)
        if y>h*.68+.13*abs(x-w*.22):return (19,48,66)
        if y>h*.52+.34*abs(x-w*.42):return (42,102,110)
        if y>h*.72-.14*abs(x-w*.7):return (28,65,83)
        return (11+int(20*y/h),20+int(32*y/h),38+int(35*y/h))
    w,h=160,100
    pixels=[cor(x,y,w,h) for y in range(h) for x in range(w)]
    passo=(w*3+3)&~3;corpo=b"".join(b"".join(bytes((b,g,r)) for r,g,b in pixels[y*w:(y+1)*w])+b"\0"*(passo-w*3) for y in range(h-1,-1,-1))
    bmp=struct.pack("<2sIHHI",b"BM",54+len(corpo),0,0,54)+struct.pack("<IiiHHIIiiII",40,w,h,1,24,0,len(corpo),0,0,0,0)+corpo
    (pasta/"horiz.bmp").write_bytes(bmp)
    w,h=40,30
    (pasta/"mini.ppm").write_bytes(f"P6\n{w} {h}\n255\n".encode()+b"".join(bytes(cor(x,y,w,h)) for y in range(h) for x in range(w)))
    (pasta/"ruim.bmp").write_bytes(b"BM\0")
    for name in ("horiz.bmp","mini.ppm","ruim.bmp"):
        subprocess.run(["mcopy","-i",str(fat),str(pasta/name),"::/"+name.upper()],check=True)
    antes=hashlib.sha256(fat.read_bytes()).digest()
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.tecla("f8");q.tecla("tab");t.exigir("EXPLORADOR FAT16: /")
        q.tecla("ret");t.exigir("EXPLORADOR: imagem /HORIZ.BMP");q.imagem("77-imagem-bmp")
        q.tecla("esc");q.tecla("down");q.tecla("ret");t.exigir("EXPLORADOR: imagem /MINI.PPM");q.imagem("78-imagem-ppm")
        q.tecla("f6");t.exigir("EXPLORADOR FAT: Importado: /mini.ppm")
        q.tecla("esc");q.tecla("down");q.tecla("ret");t.exigir("Imagem inválida ou formato")
        q.tecla("tab");q.tecla("end");q.tecla("ret");t.exigir("EXPLORADOR: imagem /mini.ppm");q.imagem("79-imagem-brfs")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    assert hashlib.sha256(fat.read_bytes()).digest()==antes
    # Prova de pixels da cor do sol, não apenas de que a GUI foi aberta.
    for nome in ("77-imagem-bmp","78-imagem-ppm","79-imagem-brfs"):
        data=(t.SAIDA/(nome+".ppm")).read_bytes()
        assert data.count(bytes((97,240,189)))>200,nome
    print("OK imagens reais: BMP/PPM em FAT, importação explícita PPM em BRFS, inválida recusada, pixels e FAT intacto.")
