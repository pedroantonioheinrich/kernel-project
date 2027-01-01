#!/usr/bin/env python3
"""Importação e execução de ELF32 e PE32 em QEMU; disco dedicado temporário."""
import os,pathlib,subprocess,tempfile,sys,struct
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent
sdk=t.ISO.parent/"sdk"
with tempfile.TemporaryDirectory(prefix="teste-executaveis-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";midia=pasta/"midia.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    # Mutação de uma importação real; o PE continua reconhecível, mas deverá ser recusado.
    ruim=pasta/"ruim.exe";d=(sdk/"win_ola.exe").read_bytes();assert b"ExitProcess\0" in d;ruim.write_bytes(d.replace(b"ExitProcess\0",b"Unsupported\0",1))
    elf_ruim=pasta/"ruim.elf";d=bytearray((sdk/"elf_ola.elf").read_bytes());ph=struct.unpack_from("<I",d,28)[0];struct.pack_into("<I",d,ph+8,0x100000);elf_ruim.write_bytes(d)
    def ligar(app):
        t.SERIAL.unlink(missing_ok=True)
        if os.path.exists(qmp):os.unlink(qmp)
        opts=[]
        if app:
            subprocess.run([sys.executable,str(root/"ferramentas/midia_importacao.py"),str(app),str(midia)],check=True)
            opts=["-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on"]
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0",*opts,"-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none",
            "-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
            return vm,q
        except Exception:
            if q:q.fechar()
            vm.terminate();vm.communicate(timeout=4);raise
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    for app,expect in [(ruim,"PE32: tabela de importação ou API Win32 não suportada."),(elf_ruim,"ELF32: segmento inválido"),(sdk/"elf_ola.elf","Aplicativo instalado: /apps/elf_ola.elf"),(sdk/"win_ola.exe","Aplicativo instalado: /apps/win_ola.exe"),(sdk/"win_janela.exe","Aplicativo instalado: /apps/win_janela.exe"),(None,None)]:
        vm,q=ligar(app)
        try:
            if app:
                q.comando("importar");t.exigir(expect)
            if app==sdk/"elf_ola.elf":
                q.comando("ver /apps/elf_ola.elf");t.exigir("ELF32 válido")
                q.comando("executar /apps/elf_ola.elf");t.exigir("ELF32: código, dados e BSS carregados; resultado 42.");t.exigir("[NATIVO 100] Encerrado, retorno 0")
            if app==sdk/"win_ola.exe":
                q.comando("ver /apps/win_ola.exe");t.exigir("PE32 válido")
                q.comando("executar /apps/win_ola.exe");t.exigir("PE32: Ola do Windows! Resultado 42.");t.exigir("WIN32: APIs de memoria, arquivos e tempo validadas.");t.exigir("[NATIVO 100] Encerrado, retorno 0")
                q.comando("ver /dados-win/win_ola/ola.txt");t.exigir("Arquivo escrito via Win32.")
                q.imagem("42-pe32-terminal")
            if app==sdk/"win_janela.exe":
                q.comando("executar /apps/win_janela.exe");t.exigir("WIN32: MessageBoxA aguardando Enter.");q.imagem("43-win32-dialogo")
                q.tecla("ret");t.exigir("WIN32: MessageBoxA confirmou IDOK.");t.exigir("[NATIVO 100] Encerrado, retorno 0");q.tecla("f1")
            if not app:
                q.comando("aplicativos");t.exigir("/apps/elf_ola.elf");t.exigir("/apps/win_ola.exe");t.exigir("/apps/win_janela.exe")
                q.comando("ver /dados-win/win_ola/ola.txt");t.exigir("Arquivo escrito via Win32.")
                q.comando("executar /apps/elf_ola.elf");t.exigir("[NATIVO 100] Encerrado, retorno 0")
                q.comando("executar /apps/win_ola.exe");t.exigir("[NATIVO 101] Encerrado, retorno 0")
                q.comando("paginas");t.exigir("Quadros livres: 512 / 512")
                q.comando("imprimir sistema ativo");t.exigir("\nsistema ativo\n")
            assert q.enviar("query-status")["running"]
        except Exception:
            print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
        finally:fechar(vm,q)
    print("OK ELF32 real, PE32 real, Win32, janela modal, validação de arquivos inválidos, persistência e memória liberada.")
