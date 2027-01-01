#!/usr/bin/env python3
"""Paletas reais em QEMU e preferência persistente no BRFS temporário."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-papel-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    def ligar():
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");return vm,q
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    vm,q=ligar()
    try:
        q.comando("papel");t.exigir("Papel atual: aurora")
        q.tecla("f12");t.exigir("DESKTOP: área de trabalho visível");q.imagem("301-furya-aurora-fhd")
        q.tecla("f12");t.exigir("DESKTOP: janelas restauradas")
        q.comando("configuracoes");t.exigir("CONFIG: painel aberto")
        q.tecla("7");t.exigir("CONFIG: papel grade");q.imagem("302-furya-papel-config")
        q.tecla("esc");t.exigir("CONFIG: painel fechado")
        q.tecla("f12");q.imagem("303-furya-grade-fhd");q.tecla("f12")
        q.comando("papel minimal");t.exigir("Papel aplicado: minimal");t.exigir("Preferência gravada no disco virtual.")
        q.tecla("f12");q.imagem("304-furya-minimal-fhd")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar()
    try:
        q.comando("papel");t.exigir("Papel atual: minimal")
        q.comando("papel invalido");t.exigir("Uso: PAPEL")
        q.comando("papel aurora");t.exigir("Papel aplicado: aurora")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    imagens=[(t.SAIDA/(n+".ppm")).read_bytes() for n in ("301-furya-aurora-fhd","303-furya-grade-fhd","304-furya-minimal-fhd")]
    assert len(set(imagens))==3
    assert all(b"1920 1080" in d[:40] for d in imagens)
    assert imagens[1].count(bytes((31,48,55)))>100 and imagens[0].count(bytes((31,48,55)))>20
    print("OK Papel: três variantes reais, tecla 7, persistência BRFS, pixels Full HD.")
