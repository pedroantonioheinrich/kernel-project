#!/usr/bin/env python3
"""Testa a imagem FAT16 real, cadeias fragmentadas/corrompidas e importação em QEMU."""
import hashlib
import pathlib
import os
import struct
import subprocess
import sys
import tempfile
import testar as t

root = pathlib.Path(__file__).resolve().parent.parent
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
with tempfile.TemporaryDirectory(prefix="teste-fat16-") as tmp:
    pasta=pathlib.Path(tmp)
    disco=pasta/"disco.img"
    img=pasta/"fat.img"
    ruim=pasta/"ciclo.img"
    truncada=pasta/"truncada.img"
    divergente=pasta/"divergente.img"
    invalida=pasta/"bpb.img"
    qmp=str(pasta/"qmp")
    t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ferramentas/criar_fat_exemplo.py"),str(img),str(t.ISO.parent/"sdk")],check=True)

    # Reorganiza o segundo grupo de um arquivo real para um grupo distante.
    # As duas tabelas ficam consistentes. As demais mutações simulam danos.
    d=bytearray(img.read_bytes())
    u16=lambda off:struct.unpack_from("<H",d,off)[0]
    spc=d[13];reservados=u16(14);nf=d[16];nfset=u16(22);entradas=u16(17)
    raiz=(reservados+nf*nfset)*512
    dados=raiz+((entradas+15)//16)*512
    total=len(d)//512
    grupos=(total-dados//512)//spc
    off=next(raiz+i*32 for i in range(entradas) if d[raiz+i*32:raiz+i*32+11]==b"CADEIA  TXT")
    g=u16(off+26)
    def fat_off(c,copia=0):return (reservados+copia*nfset)*512+2*c
    def setfat(c,v):
        for copia in range(nf):struct.pack_into("<H",d,fat_off(c,copia),v)
    segundo=u16(fat_off(g)); assert 2<=segundo<0xfff0
    livre=next(c for c in range(min(grupos+1,0xffef),2,-1) if u16(fat_off(c))==0)
    fim=u16(fat_off(segundo)); assert fim>=0xfff8
    start=dados+(segundo-2)*spc*512
    dest=dados+(livre-2)*spc*512
    d[dest:dest+spc*512]=d[start:start+spc*512]
    setfat(g,livre);setfat(livre,fim);setfat(segundo,0)
    img.write_bytes(d)
    setfat(g,g);ruim.write_bytes(d)
    setfat(g,0xffff);truncada.write_bytes(d)
    setfat(g,livre);struct.pack_into("<H",d,fat_off(g,1),0xffff);divergente.write_bytes(d)
    setfat(g,livre);d[11:13]=b"\x00\x00";invalida.write_bytes(d)

    def ligar(midia=None):
        t.SERIAL.unlink(missing_ok=True)
        pathlib.Path(qmp).unlink(missing_ok=True)
        opts=["-drive",f"file={disco},format=raw,if=ide,index=0"]
        if midia:opts+=["-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on"]
        vm=subprocess.Popen(["qemu-system-i386",*opts,"-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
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
    def comando(q,cmd,resultado):
        q.comando(cmd);t.exigir(resultado)
    original=digest(img)
    vm,q=ligar(img)
    try:
        comando(q,"fat","FAT16 | somente leitura | 32768 KiB")
        comando(q,"fatlistar","[PASTA] DOCS")
        t.exigir("[ARQ]   OLA.ELF")
        comando(q,"fatlistar /docs","NOTAS.TXT")
        comando(q,"fatver /docs/notas.txt","Pasta externa do Furya OS.")
        comando(q,"fatver /cadeia.txt","FIM DA CADEIA")
        t.exigir("INICIO DA CADEIA")
        assert t.ler_serial().count("0123456789")==350
        comando(q,"fatcopiar /ola.txt /fat.txt","FAT: copiado para /fat.txt")
        comando(q,"ver /fat.txt","Ola do FAT16! Arquivo externo lido pelo Furya OS.")
        comando(q,"fatcopiar /ola.txt /fat.txt","FAT: destino já existe.")
        comando(q,"fatcopiar /vazio.txt /vazio.txt","FAT: copiado para /vazio.txt")
        comando(q,"fatapp /ruim.exe ruim","PE32:")
        comando(q,"fatapp /ola.elf fatelf","Aplicativo instalado: /apps/fatelf.elf")
        comando(q,"fatapp /ola.exe fatwin","Aplicativo instalado: /apps/fatwin.exe")
        comando(q,"executar /apps/fatelf.elf","ELF32: código, dados e BSS carregados; resultado 42.")
        comando(q,"executar /apps/fatwin.exe","WIN32: APIs de memoria, arquivos e tempo validadas.")
        comando(q,"fatcopiar /ola.txt /apps/ruim.exe","FAT: destino reservado")
        q.imagem("50-fat16-furya")
        assert q.enviar("query-status")["running"]
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    assert digest(img)==original,"Mídia externa alterada"

    for midia,msg in [(ruim,"FAT: ciclo"),(truncada,"FAT: cadeia truncada"),(divergente,"FAT: cópias da tabela divergem"),(invalida,"FAT: cabeçalho inválido")]:
        antes=digest(midia)
        vm,q=ligar(midia)
        try:
            comando(q,"fatcopiar /cadeia.txt /corrup.txt",msg)
            comando(q,"ver /corrup.txt","Arquivo não encontrado.")
            comando(q,"ver /fat.txt","Ola do FAT16!")
            assert q.enviar("query-status")["running"]
        finally:fechar(vm,q)
        assert digest(midia)==antes
    vm,q=ligar()
    try:
        comando(q,"fat","FAT: mídia ausente.")
        comando(q,"ver /fat.txt","Ola do FAT16!")
        comando(q,"aplicativos","/apps/fatelf.elf")
        t.exigir("/apps/fatwin.exe")
    finally:fechar(vm,q)
    print("OK FAT16 real, subpastas, fragmentação, corrupção rejeitada, cópia persistente e execução ELF/PE.")
