#!/usr/bin/env python3
"""Prova x64 exclusivamente QEMU, sem disco, sem rede."""
import pathlib,subprocess,sys,tempfile,time
iso=pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="furya64-teste-") as tmp:
    for cpu,esperado in (("qemu64","FURYA64: LABORATORIO CONCLUIDO OK"),("qemu32","FURYA64: CPU sem PAE/long mode; parada segura"),("qemu64,-nx","FURYA64: CPU sem NX; parada segura")):
        log=pathlib.Path(tmp)/(cpu+".txt")
        vm=subprocess.Popen(["qemu-system-x86_64","-cpu",cpu,"-m","64M","-accel","tcg","-boot","d","-cdrom",str(iso),"-nic","none","-display","none","-serial","file:"+str(log),"-monitor","none","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        try:
            ate=time.monotonic()+20
            while time.monotonic()<ate:
                texto=log.read_text(errors="replace") if log.exists() else ""
                if esperado in texto:break
                if vm.poll() is not None:raise RuntimeError("VM saiu: "+texto)
                time.sleep(.1)
            else:raise RuntimeError("Tempo limite: "+texto)
            if cpu=="qemu64":
                assert "FURYA64: LONG MODE ATIVO (LMA/PG/PAE)" in texto
                assert "FURYA64: registradores 64 bits OK" in texto
                assert "C FREESTANDING AMD64 ABI OK" in texto
                assert "IDT INT3 E UD2 COM RETORNO OK" in texto
                assert "IRQ0 PIT 5 TICKS OK" in texto
                assert texto.count("RING3 TSS SYSCALL E 3 FALTAS U/S R/W NX E I/O NEGADO OK") == 3
                assert "2 ESPACOS CR3 A-B-A DADOS PRIVADOS OK" in texto
                assert "ELF64 REAL PT_LOAD BSS E EXECUCAO C RING3 OK" in texto
                assert "ELF64 COM SYSCALL LINUX ESCREVEU OK" in texto
                assert "ABI LINUX SYSCALL WRITE GETPID EXIT E ERROS OK" in texto
                assert "MMAP MPROTECT MUNMAP SEM PAGINAS VAZADAS OK" in texto
                assert "BRK LIBERADO E ARCH_PRCTL TLS FS REAL OK" in texto
                assert "PILHA ELF ARGC ARGV ENVP AUXV OK" in texto
                assert "EXCECAO INESPERADA" not in texto
                assert "falha na validacao" not in texto
            else:
                assert "LONG MODE ATIVO" not in texto
                assert "C FREESTANDING AMD64 ABI OK" not in texto
            print("OK "+cpu+": "+esperado)
        finally:
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=4)
