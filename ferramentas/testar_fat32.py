#!/usr/bin/env python3
"""Volumes FAT32 reais: MBR, grupos altos, tabela ativa e corrupção."""
import hashlib, os, pathlib, struct, subprocess, sys, tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
with tempfile.TemporaryDirectory(prefix="teste-fat32-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"brfs.img";midia=pasta/"mbr.img";qmp=str(pasta/"qmp")
    t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ferramentas/criar_fat_exemplo.py"),str(midia),str(t.ISO.parent/"sdk"),"32","mbr"],check=True)
    d=bytearray(midia.read_bytes()); inicio=struct.unpack_from("<I",d,454)[0];base=inicio*512
    u16=lambda p:struct.unpack_from("<H",d,p)[0]
    u32=lambda p:struct.unpack_from("<I",d,p)[0]
    spc=d[base+13];r=u16(base+14);nf=d[base+16];sf=u32(base+36);raiz=u32(base+44)
    dados=base+(r+nf*sf)*512;grupos=(u32(base+32)-r-nf*sf)//spc
    def fat(g,c=0):return base+(r+c*sf)*512+g*4
    def val(g):return u32(fat(g))&0x0fffffff
    def setfat(g,v):
        for c in range(nf):struct.pack_into("<I",d,fat(g,c),v)
    def setor(g):return dados+(g-2)*spc*512
    raiz_off=setor(raiz)
    # O primeiro grupo de arquivo é deslocado para número acima de 16 bits.
    # A cadeia restante continua no local original: fragmentação real.
    busca=b"CADEIA  TXT"
    off=next(raiz_off+i*32 for i in range(spc*16) if d[raiz_off+i*32:raiz_off+i*32+11]==busca)
    antigo=(u16(off+20)<<16)|u16(off+26)
    livre=next(g for g in range(grupos+1,65535,-1) if val(g)==0)
    assert antigo<65536 and livre>65535
    d[setor(livre):setor(livre)+spc*512]=d[setor(antigo):setor(antigo)+spc*512]
    setfat(livre,0xa0000000|val(antigo));setfat(antigo,0)
    struct.pack_into("<H",d,off+20,livre>>16);struct.pack_into("<H",d,off+26,livre&65535)
    midia.write_bytes(d)
    # Superfloppy: mesma mídia sem MBR, BPB hidden sectors corrigidos.
    simples=pasta/"simples.img";b=bytearray(d[base:]);struct.pack_into("<I",b,28,0)
    backup=u16(base+50)
    if backup and backup!=0xffff:struct.pack_into("<I",b,backup*512+28,0)
    simples.write_bytes(b);del b
    # FAT ativa 1: espelhamento desativado; entrada da FAT 0 não é usada.
    ativa=pasta/"ativa.img";original=val(livre)
    struct.pack_into("<I",d,fat(livre,0),0)
    struct.pack_into("<H",d,base+40,0x81)
    if backup and backup!=0xffff:struct.pack_into("<H",d,base+backup*512+40,0x81)
    ativa.write_bytes(d)
    struct.pack_into("<H",d,base+40,0);struct.pack_into("<I",d,fat(livre,0),original)
    if backup and backup!=0xffff:struct.pack_into("<H",d,base+backup*512+40,0)
    ciclo=pasta/"ciclo.img";setfat(livre,livre);ciclo.write_bytes(d)
    setfat(livre,original)
    divergente=pasta/"divergente.img";struct.pack_into("<I",d,fat(livre,1),0);divergente.write_bytes(d)
    setfat(livre,original)
    fora=pasta/"fora.img";struct.pack_into("<I",d,458,len(d)//512);fora.write_bytes(d)
    del d
    def ligar(img):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={img},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");return vm,q
        except Exception:
            if q:q.fechar()
            vm.terminate();vm.communicate(timeout=4);raise
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    def comando(q,cmd,msg):q.comando(cmd);t.exigir(msg)
    for img in (midia,simples,ativa):
        antes=digest(img);vm,q=ligar(img)
        try:
            comando(q,"fat","FAT32 | somente leitura | 65536 KiB")
            if img!=simples:t.exigir("partição MBR")
            comando(q,"fatlistar /docs","NOTAS.TXT")
            comando(q,"fatver /cadeia.txt","FIM DA CADEIA")
            assert t.ler_serial().count("0123456789")==350
            if img==midia:
                comando(q,"fatcopiar /ola.txt /fat32.txt","FAT: copiado para /fat32.txt")
                comando(q,"ver /fat32.txt","Ola do FAT32!")
                comando(q,"fatapp /ola.elf f32elf","Aplicativo instalado: /apps/f32elf.elf")
                comando(q,"executar /apps/f32elf.elf","ELF32: código, dados e BSS carregados; resultado 42.")
                comando(q,"fatapp /ola.exe f32win","Aplicativo instalado: /apps/f32win.exe")
                comando(q,"executar /apps/f32win.exe","WIN32: APIs de memoria, arquivos e tempo validadas.")
                q.imagem("51-fat32-furya")
            assert q.enviar("query-status")["running"]
        except Exception:print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
        finally:fechar(vm,q)
        assert digest(img)==antes
    for img,msg in ((ciclo,"FAT: ciclo"),(divergente,"FAT: cópias da tabela divergem"),(fora,"FAT: partição MBR inválida")):
        antes=digest(img);vm,q=ligar(img)
        try:
            comando(q,"fatcopiar /cadeia.txt /erro.txt",msg)
            comando(q,"ver /erro.txt","Arquivo não encontrado.")
            comando(q,"ver /fat32.txt","Ola do FAT32!")
            assert q.enviar("query-status")["running"]
        finally:fechar(vm,q)
        assert digest(img)==antes
    print("OK FAT32, MBR, grupos de 32 bits, FAT ativa, rejeição de corrupção e proteção da mídia.")
