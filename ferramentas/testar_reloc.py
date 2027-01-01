#!/usr/bin/env python3
"""PE de base tradicional realocado em QEMU; nenhum disco pessoal."""
import os,pathlib,subprocess,tempfile,sys,struct
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent
orig=t.ISO.parent/"sdk/win_dinamico_reloc.exe"
with tempfile.TemporaryDirectory(prefix="teste-reloc-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";midia=pasta/"midia.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    d=bytearray(orig.read_bytes());o=struct.unpack_from("<I",d,60)[0]+24
    assert struct.unpack_from("<I",d,o+28)[0]==0x400000
    off=struct.unpack_from("<I",d,o+224+3*40+20)[0]
    assert d[o+224+3*40:o+224+3*40+6]==b".reloc"
    # Mutação: trocar HIGHLOW por tipo incompatível, mas manter cabeçalhos intactos.
    e=struct.unpack_from("<H",d,off+8)[0];struct.pack_into("<H",d,off+8,(e&0xfff)|0xa000)
    ruim=pasta/"reloc_ruim.exe";ruim.write_bytes(d)
    def ligar(app):
        opts=[]
        if app:
            subprocess.run([sys.executable,str(root/"ferramentas/midia_importacao.py"),str(app),str(midia)],check=True)
            opts=["-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on"]
        t.SERIAL.unlink(missing_ok=True)
        if os.path.exists(qmp):os.unlink(qmp)
        return subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0",*opts,"-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    for app in (ruim,orig,None):
        vm=ligar(app);q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
            if app:q.comando("importar")
            if app==ruim:t.exigir("PE32: tabela de realocação inválida")
            else:
                if app:t.exigir("Aplicativo instalado: /apps/win_dinamico_reloc.exe")
                q.comando("executar /apps/win_dinamico_reloc.exe")
                t.exigir("PE32: referências realocadas:")
                t.exigir("PE32: realocacao convencional funcionando.")
                t.exigir("WIN32: modulos virtuais, GetProcAddress e heap validados.")
                t.exigir("WIN32: tamanho e busca em arquivo validados.")
                t.exigir("[NATIVO 100] Encerrado, retorno 0")
                q.comando("paginas");t.exigir("Quadros livres: 512 / 512");q.imagem("44-pe-relocado")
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
    print("OK PE32 base 0x00400000 realocado para 0x40020000, APIs dinâmicas, arquivo privado, reboot e recuperação de quadros.")
