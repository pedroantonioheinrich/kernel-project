#!/usr/bin/env python3
"""Migra um volume BRFS1 sintético no QEMU, sem tocar no disco do usuário."""
import os
import pathlib
import struct
import subprocess
import sys
import tempfile
import testar as t
from empacotar_brx import empacotar,fnv

ROOT=pathlib.Path(__file__).resolve().parent.parent
def fixture(p):
    disco=bytearray(1048576);disco[:6]=b"BRFS1\0"
    tabela=bytearray(51200)
    linhas=[
        (1,"/antigo.txt",b"preexistente"),
        (2,"/pasta",b""),
        (1,"/pasta/dados.txt",b"dados legados"),
        (2,"/apps",b""),
        (1,"/apps/diario.brx",(t.ISO.parent/"apps/diario.brx").read_bytes()),
        (2,"/dados-apps",b""),
        (2,"/dados-apps/diario",b""),
        (1,"/dados-apps/diario/contagem.txt",b"9"),
    ]
    for i,(tipo,nome,conteudo) in enumerate(linhas):
        pos=i*2120;struct.pack_into("<II",tabela,pos,tipo,len(conteudo))
        caminho=nome.encode();tabela[pos+8:pos+8+len(caminho)]=caminho
        tabela[pos+72:pos+72+len(conteudo)]=conteudo
    struct.pack_into("<III",disco,512,0x31465342,7,fnv(tabela))
    disco[1024:1024+len(tabela)]=tabela;p.write_bytes(disco)

with tempfile.TemporaryDirectory(prefix="brfs-migracao-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"legacy.img";fixture(disco)
    bruto=(t.ISO.parent/"apps/diario.bin").read_bytes().ljust(4096,b"\0")
    brx=pasta/"grande.brx";brx.write_bytes(empacotar(bruto))
    midia=pasta/"midia.img"
    subprocess.run([sys.executable,str(ROOT/"ferramentas/midia_importacao.py"),str(brx),str(midia)],check=True)
    socket_qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    def ligar(importacao):
        args=["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0"]
        if importacao:args.extend(["-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on"])
        return subprocess.Popen(args+["-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+socket_qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    vm=ligar(True);q=None
    try:
        t.aguardar(lambda:os.path.exists(socket_qmp));q=t.Monitor(socket_qmp);t.exigir("SISTEMA: pronto")
        t.exigir("ARQUIVOS: disco virtual montado (BRFS1")
        q.comando("volume");t.exigir("Entradas: 8 / 24");t.exigir("Limite por arquivo: 2047")
        q.comando("ver /antigo.txt");t.exigir("\npreexistente\n")
        q.comando("executar /apps/diario.brx");t.exigir("DIARIO externo: execucao 10");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("importar");t.exigir("Arquivo excede o limite do volume")
        original=disco.read_bytes()[:257*512]
        q.comando("migrar");t.exigir("Migração concluída: BRFS2");t.exigir("Entradas: 8 / 64");t.exigir("Limite por arquivo: 6143")
        assert disco.read_bytes()[:257*512]==original, "Região BRFS1 alterada durante migração"
        q.comando("importar");t.exigir("Aplicativo instalado: /apps/grande.brx")
        q.comando("ver /apps/grande.brx");t.exigir("Pacote BRX válido | código x86: 4096 bytes")
        q.comando("executar /apps/grande.brx");t.exigir("DIARIO externo: execucao 1\n");t.exigir("[NATIVO 101] Encerrado, retorno 0")
        q.comando("copiar /antigo.txt /copia.txt");t.exigir("Copiado: /copia.txt")
        q.comando("mover /pasta /renomeada");t.exigir("Movido: /renomeada")
        q.comando("ver /renomeada/dados.txt");t.exigir("\ndados legados\n")
        q.comando("copiar /copia.txt /antigo.txt");t.exigir("Destino já existe; cópia não sobrescreve")
        q.comando("volume");q.imagem("28-brfs2-volume")
        q.enviar("quit");q.fechar();q=None;vm.communicate(timeout=4)
        assert disco.read_bytes()[:257*512]==original
        if os.path.exists(socket_qmp):os.unlink(socket_qmp)
        t.SERIAL.unlink(missing_ok=True);vm=ligar(False)
        t.aguardar(lambda:os.path.exists(socket_qmp));q=t.Monitor(socket_qmp);t.exigir("SISTEMA: pronto");t.exigir("ARQUIVOS: disco virtual montado (BRFS2)")
        q.comando("executar /apps/diario.brx");t.exigir("DIARIO externo: execucao 11");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("ver /copia.txt");t.exigir("\npreexistente\n")
        q.comando("ver /apps/grande.brx");t.exigir("código x86: 4096 bytes")
        q.tecla("f8");q.imagem("29-brfs2-explorador")
        assert disco.read_bytes()[:257*512]==original
        assert q.enviar("query-status")["running"]
        print("OK BRFS1 preservado byte a byte, migração BRFS2, pacote de 4 KiB e persistência no QEMU.")
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
