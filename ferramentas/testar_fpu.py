#!/usr/bin/env python3
"""FPU real em QEMU: x87/SSE, preempção, isolamento, PE/ELF e CPU sem FXSR."""
import os,pathlib,re,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory(prefix="teste-fpu-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"brfs.img";midia=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_disco.py"),str(disco)],check=True)
    sdk=t.ISO.parent/"sdk"
    subprocess.run([sys.executable,str(root/"ferramentas/criar_fat_exemplo.py"),str(midia),str(sdk)],check=True)
    for nome,alvo in (("elf_fpu.elf","FPU.ELF"),("win_fpu.exe","FPU.EXE")):
        subprocess.run(["mcopy","-i",str(midia),str(sdk/nome),"::/"+alvo],check=True)
    def ligar(cpu,imgs=True):
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        opts=["-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on"] if imgs else []
        vm=subprocess.Popen(["qemu-system-i386","-cpu",cpu,*opts,"-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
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
    vm,q=ligar("qemu32")
    try:
        t.exigir("FPU: x87, SSE e SSE2 com contexto privado.")
        comando(q,"fpu","FPU: x87, SSE, SSE2 | contexto privado por processo.")
        comando(q,"nativo flutuante","FLUTUANTE: 1.5 * 2.25 + 0.625 = 4; raiz = 2.")
        t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.comando("nativo fpudupla")
        t.aguardar(lambda:t.ler_serial().count("FPU CONTEXTO: x87, XMM, CW e MXCSR preservados.")==2)
        t.exigir("[NATIVO 101] Encerrado, retorno 0");t.exigir("[NATIVO 102] Encerrado, retorno 0")
        q.comando("processos")
        for pid in (101,102):
            t.aguardar(lambda:re.search(rf"{pid} \| Finalizado \| fpu_contexto \| fatias: [1-9][0-9]*",t.ler_serial()))
        q.imagem("59-fpu-concorrencia")
        comando(q,"nativo fpu_falha_x87","[NATIVO 103] Falha isolada: vetor 16 código 0")
        q.comando("nativo fpu_falha_sse")
        t.aguardar(lambda:"[NATIVO 104] Falha isolada: vetor 19 código 0" in t.ler_serial() or "FPU SSE: #XM nao entregue; resultado infinito." in t.ler_serial())
        if "FPU SSE: #XM nao entregue; resultado infinito." in t.ler_serial():
            t.exigir("[NATIVO 104] Encerrado, retorno 0")
            print("LIMITAÇÃO TCG: cálculo SSE validado, mas a entrega de #XM não foi validada.")
        else:print("OK exceção SIMD #XM isolada.")
        q.comando("nativo fpu_contexto");t.aguardar(lambda:t.ler_serial().count("FPU CONTEXTO: x87, XMM, CW e MXCSR preservados.")==3)
        t.exigir("[NATIVO 105] Encerrado, retorno 0")
        comando(q,"fatapp /fpu.elf fpuelf","Aplicativo instalado: /apps/fpuelf.elf")
        comando(q,"fatapp /fpu.exe fpuwin","Aplicativo instalado: /apps/fpuwin.exe")
        comando(q,"executar /apps/fpuelf.elf","ELF FPU: calculo com double validado.")
        t.exigir("[NATIVO 106] Encerrado, retorno 0")
        comando(q,"executar /apps/fpuwin.exe","PE32 FPU: calculo com double validado.")
        t.exigir("[NATIVO 107] Encerrado, retorno 0")
        comando(q,"paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
    except Exception:print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar("qemu32,-sse2,-sse,-fxsr",False)
    try:
        t.exigir("FPU: indisponível (CPU sem FXSR/SSE).")
        comando(q,"fpu","FPU: indisponível.")
        comando(q,"nativo flutuante","FLUTUANTE: FPU indisponivel.")
        t.exigir("[NATIVO 100] Encerrado, retorno 0")
        comando(q,"nativo fpu_bloqueio","[NATIVO 101] Falha isolada: vetor 7 código 0")
        comando(q,"nativo calculo","Calculo C nativo: 42")
        t.exigir("[NATIVO 102] Encerrado, retorno 0")
        assert q.enviar("query-status")["running"]
    except Exception:print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    print("OK FPU: cálculos reais, contexto x87/SSE privado, preempção, falhas isoladas, ELF/PE e fallback sem recursos.")
