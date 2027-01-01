#!/usr/bin/env python3
"""Explorador gráfico de mídias FAT no QEMU: mouse, teclado e importação."""
import hashlib, os, pathlib, subprocess, sys, tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
with tempfile.TemporaryDirectory(prefix="teste-explorador-fat-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"brfs.img";midia=pasta/"fat32.img";qmp=str(pasta/"qmp")
    t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ferramentas/criar_fat_exemplo.py"),str(midia),str(t.ISO.parent/"sdk"),"32","mbr"],check=True)
    def ligar(img=None):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        opts=["-drive",f"file={disco},format=raw,if=ide,index=0"]
        if img:opts+=["-drive",f"file={img},format=raw,if=ide,index=1,snapshot=on"]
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
    def clicar(q,dx,dy):q.mover(dx,dy);q.botao(True);q.botao(False)
    antes=digest(midia);vm,q=ligar(midia)
    try:
        q.tecla("f8");t.exigir("JANELA: Arquivos")
        # Tela 800x600, janela (60,71), corpo y=101. Mouse começa no centro.
        clicar(q,-60,-178);t.exigir("EXPLORADOR FAT32: /")
        q.imagem("52-explorador-fat")
        clicar(q,0,85);t.exigir("EXPLORADOR FAT32: /DOCS")
        q.tecla("ret");t.exigir("EXPLORADOR FAT: prévia /DOCS/NOTAS.TXT")
        q.imagem("53-explorador-previa")
        clicar(q,96,-85);t.exigir("EXPLORADOR FAT: Importado: /notas.txt")
        q.tecla("f6");t.exigir("EXPLORADOR FAT: FAT: destino já existe.")
        q.tecla("esc")
        clicar(q,-168,0);q.imagem("54-explorador-brfs")
        q.tecla("f1");q.comando("ver /notas.txt");t.exigir("Pasta externa do Furya OS.")
        q.tecla("f8");q.tecla("tab");q.tecla("backspace")
        q.tecla("end");q.tecla("ret");t.exigir("Aplicativo externo: use Importar")
        assert "PE32: Ola do Windows!" not in t.ler_serial()
        q.tecla("f6");t.exigir("EXPLORADOR FAT: Importado: /apps/ola.exe")
        q.tecla("up");q.tecla("f6");t.exigir("EXPLORADOR FAT: Importado: /apps/ola.elf")
        q.tecla("f5");q.tecla("down");q.tecla("down");q.tecla("ret")
        t.exigir("EXPLORADOR FAT: prévia /CADEIA.TXT")
        q.imagem("55-previa-antes");q.tecla("end");q.imagem("56-previa-depois")
        assert (t.SAIDA/"55-previa-antes.ppm").read_bytes()!=(t.SAIDA/"56-previa-depois.ppm").read_bytes()
        q.tecla("esc");q.tecla("tab");q.tecla("f1")
        q.comando("executar /apps/ola.elf");t.exigir("ELF32: código, dados e BSS carregados; resultado 42.")
        q.comando("executar /apps/ola.exe");t.exigir("WIN32: APIs de memoria, arquivos e tempo validadas.")
        assert q.enviar("query-status")["running"]
    except Exception:print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    assert digest(midia)==antes
    vm,q=ligar()
    try:
        q.tecla("f8");q.tecla("tab");t.exigir("EXPLORADOR FAT: FAT: mídia ausente.")
        q.tecla("tab");q.tecla("f1");q.comando("ver /notas.txt");t.exigir("Pasta externa do Furya OS.")
        q.comando("aplicativos");t.exigir("/apps/ola.elf");t.exigir("/apps/ola.exe")
        assert q.enviar("query-status")["running"]
    finally:fechar(vm,q)
    print("OK explorador FAT gráfico, mouse, prévia rolável, importação explícita, sem sobrescrita ou execução automática.")
