#!/usr/bin/env python3
"""Ampliação e migração BRFS2→BRFS3 em imagem temporária; executáveis reais grandes."""
import os,pathlib,subprocess,tempfile,sys
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent;sdk=t.ISO.parent/"sdk"
with tempfile.TemporaryDirectory(prefix="teste-brfs3-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";midia=pasta/"midia.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    assert (sdk/"elf_grande.elf").stat().st_size>24576 and (sdk/"win_grande_reloc.exe").stat().st_size>16384
    def ligar(app):
        opts=[]
        if app:
            subprocess.run([sys.executable,str(root/"ferramentas/midia_importacao.py"),str(app),str(midia)],check=True)
            opts=["-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on"]
        t.SERIAL.unlink(missing_ok=True)
        if os.path.exists(qmp):os.unlink(qmp)
        return subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0",*opts,"-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    original=None
    for fase,app in enumerate((sdk/"elf_ola.elf",sdk/"elf_grande.elf",sdk/"win_grande_reloc.exe",None)):
        if fase==1:
            original=disco.read_bytes();assert len(original)==1048576
            subprocess.run([sys.executable,str(root/"ferramentas/ampliar_disco.py"),str(disco)],check=True)
            assert disco.stat().st_size==16777216 and disco.read_bytes()[:len(original)]==original
            assert disco.with_name(disco.name+".brfs2-backup").read_bytes()==original
        vm=ligar(app);q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
            if fase==0:
                q.comando("importar");t.exigir("Aplicativo instalado: /apps/elf_ola.elf")
                q.comando("migrar3");t.exigir("BRFS3 requer imagem ampliada")
            elif fase==1:
                t.exigir("ARQUIVOS: disco virtual montado (BRFS2)")
                q.comando("importar");t.exigir("Arquivo excede o limite do volume")
                q.comando("migrar3");t.exigir("Migração concluída: BRFS3");t.exigir("Limite por arquivo: 65535")
                q.comando("importar");t.exigir("Aplicativo instalado: /apps/elf_grande.elf")
                q.comando("executar /apps/elf_grande.elf");t.exigir("ELF grande: arquivo de mais de 24 KiB e BSS de 128 KiB validados.");t.exigir("[NATIVO 100] Encerrado, retorno 0")
            elif fase==2:
                t.exigir("ARQUIVOS: disco virtual montado (BRFS3)")
                q.comando("importar");t.exigir("Aplicativo instalado: /apps/win_grande_reloc.exe")
                q.comando("executar /apps/win_grande_reloc.exe");t.exigir("PE32 grande: mais de 16 KiB carregados e realocados.");t.exigir("[NATIVO 100] Encerrado, retorno 0")
            else:
                t.exigir("ARQUIVOS: disco virtual montado (BRFS3)")
                q.comando("executar /apps/elf_ola.elf");t.exigir("[NATIVO 100] Encerrado, retorno 0")
                q.comando("executar /apps/elf_grande.elf");t.exigir("[NATIVO 101] Encerrado, retorno 0")
                q.comando("executar /apps/win_grande_reloc.exe");t.exigir("[NATIVO 102] Encerrado, retorno 0")
                q.comando("paginas");t.exigir("Quadros livres: 512 / 512");q.comando("volume");q.imagem("45-brfs3")
            assert q.enviar("query-status")["running"]
        except Exception:
            print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
        finally:
            if q:
                try:q.enviar("quit")
                except Exception:pass
                q.fechar()
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=4)
        if original is not None:assert disco.read_bytes()[:len(original)]==original
    print("OK BRFS3: backup e prefixo preservados, ELF de 24 KiB/BSS 128 KiB e PE32 de mais de 16 KiB, persistência e quadros recuperados.")
