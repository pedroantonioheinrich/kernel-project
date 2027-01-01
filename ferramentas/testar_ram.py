#!/usr/bin/env python3
"""Escala de RAM física real pela configuração da VM e arena privada grande."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory(prefix="teste-ram-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"brfs.img";midia=pasta/"midia.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    subprocess.run([sys.executable,str(root/"ferramentas/midia_importacao.py"),str(t.ISO.parent/"sdk/win_memgrande.exe"),str(midia)],check=True)
    def ligar(ram,imgs=True):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        opts=["-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on"] if imgs else []
        vm=subprocess.Popen(["qemu-system-i386",*opts,"-cdrom",str(t.ISO),"-boot","d","-m",f"{ram}M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");return vm,q
        except Exception:
            print(t.ler_serial(),file=sys.stderr)
            if q:q.fechar()
            vm.terminate();vm.communicate(timeout=4);raise
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    def comando(q,cmd,msg):q.comando(cmd);t.exigir(msg)
    vm,q=ligar(64)
    try:
        t.exigir("RAM FISICA: mapa Multiboot validado.")
        base=t.quadros_totais()
        assert 8000<base<9000,base
        comando(q,"paginas",t.quadros_texto())
        q.comando("nativo memdupla")
        t.aguardar(lambda:t.ler_serial().count("MEMGRANDE: 2 MiB privados mapeados.")==2)
        comando(q,"paginas",t.quadros_texto(2*(512+3)))
        q.imagem("60-ram-ampliada")
        comando(q,"encerrar 100","[NATIVO 100] Interrompido")
        comando(q,"paginas",t.quadros_texto(512+3))
        t.exigir("MEMGRANDE: isolamento, desalocacao e paginas zeradas confirmados.")
        t.exigir("[NATIVO 101] Encerrado, retorno 0")
        q.comando("paginas");t.aguardar(lambda:t.ler_serial().count(t.quadros_texto())==2)
        comando(q,"nativo memgrande_falha","[NATIVO 102] Falha isolada: vetor 14 código 6")
        q.comando("paginas");t.aguardar(lambda:t.ler_serial().count(t.quadros_texto())==3)
        comando(q,"importar","Aplicativo instalado: /apps/win_memgrande.exe")
        comando(q,"executar /apps/win_memgrande.exe","PE32 RAM: VirtualAlloc e HeapAlloc de 2 MiB validados.")
        t.exigir("[NATIVO 103] Encerrado, retorno 0")
        q.comando("paginas");t.aguardar(lambda:t.ler_serial().count(t.quadros_texto())==4)
        assert q.enviar("query-status")["running"]
    except Exception:print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    for ram in (128,256,320):
        vm,q=ligar(ram,False)
        try:
            total=t.quadros_totais(); esperado=base+(min(ram,256)-64)*256
            assert abs(total-esperado)<128,(ram,total,esperado)
            comando(q,"paginas",t.quadros_texto())
            assert q.enviar("query-status")["running"]
        finally:fechar(vm,q)
    print("OK RAM: capacidade variável, teto de 256 MiB, arena de 2 MiB, isolamento/limpeza e Win32.")
