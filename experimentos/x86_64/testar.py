#!/usr/bin/env python3
"""Prova x64 exclusivamente QEMU, sem disco, sem rede."""
import pathlib,subprocess,sys,tempfile,time,re,datetime
proc_preempt="--proc-preempt" in sys.argv[2:]
if proc_preempt:sys.argv.remove("--proc-preempt")
preempt_local="--preempt" in sys.argv[2:]
if preempt_local:sys.argv.remove("--preempt")
pthread_local="--pthread" in sys.argv[2:]
if pthread_local:sys.argv.remove("--pthread")
cat_local="--cat" in sys.argv[2:]
if cat_local:sys.argv.remove("--cat")
iso=pathlib.Path(sys.argv[1]).resolve()
versao=None
modulo=None
if len(sys.argv) in (4,5):
    copia=pathlib.Path(sys.argv[2]).resolve()
    original=pathlib.Path(sys.argv[3]).resolve()
    versao=subprocess.check_output([str(copia),"--version"],text=True).strip()
    assert versao==subprocess.check_output([str(original),"--version"],text=True).strip()
    # O Makefile remove somente seções de debug do original. Validar a
    # mesma transformação em arquivo temporário, sem alterar o original
    # ou relaxar a igualdade binária (Fedora pode ter seções de debug).
    with tempfile.TemporaryDirectory(prefix="furya-ld-so-referencia-") as tmp:
        referencia=pathlib.Path(tmp)/"ld.so"
        subprocess.run(["objcopy","--strip-debug",str(original),str(referencia)],check=True)
        assert copia.read_bytes()==referencia.read_bytes()
    # A mensagem de versão varia por distribuição.
    assert "GNU libc" in versao or re.search(r"\bGLIBC \d+\.\d+\b",versao)
    print("OK ld.so genuíno: cópia local e original têm a mesma saída --version")
    if len(sys.argv)==5:
        modulo=pathlib.Path(sys.argv[4]).resolve()
        hash_mod=0xcbf29ce484222325
        for b in modulo.read_bytes():hash_mod=((hash_mod^b)*0x100000001b3)&0xffffffffffffffff
        esperado_mod=f"FURYA64: LIBC PRIVADA READ MMAP FNV {hash_mod:016x}"
        host=subprocess.check_output([str(iso.parent/"aplicativo_vm_ampla64.elf")],cwd=iso.parent,text=True)
        assert esperado_mod in host
        print("OK libc módulo: hash completo host e leitura privada")
        app=iso.parent/"aplicativo_glibc64.elf"
        saida_app=subprocess.check_output([str(app),"--host"],cwd=iso.parent,text=True).strip()
        assert saida_app=="FURYA64: APLICATIVO LINUX GLIBC WRITE STRLEN OK\nFURYA64: GLIBC MALLOC CALLOC REALLOC FREE HEAP MMAP OK"
        elf=subprocess.check_output(["readelf","-l","-d","-r",str(app)],text=True)
        assert "/lib64/ld-linux-x86-64.so.2" in elf and "libc.so.6" in elf
        assert all(x+"@" in elf for x in ("strlen","write","malloc","calloc","realloc","free","mallopt","sbrk"))
        print("OK aplicativo host é ELF PT_INTERP e NEEDED libc, símbolos dinâmicos")
elif len(sys.argv)!=2:
    raise SystemExit("uso: testar.py ISO [LD_SO_COPIA LD_SO_ORIGINAL [LIBC_MODULO]]")
if cat_local:
    cat=iso.parent/"cat-local.elf"
    host=iso.parent/"furya-fixture.txt"
    assert subprocess.check_output([str(cat),str(host)])==host.read_bytes()
    assert "libc.so.6" in subprocess.check_output(["readelf","-d",str(cat)],text=True)
    print("OK cat local não recompilado, execução host e dados de referência")
perfis=(("qemu64,-rdrand","64M","FURYA64: LABORATORIO CONCLUIDO OK"),("qemu64,+rdrand","64M","FURYA64: LABORATORIO CONCLUIDO OK"),("qemu32","64M","FURYA64: CPU sem PAE/long mode; parada segura"),("qemu64,-nx","64M","FURYA64: CPU sem NX; parada segura"),("qemu64","24M","FURYA64: MAPA RAM INSUFICIENTE, PARADA SEGURA"),("qemu64,-sse2","64M","FURYA64: CPU sem FPU/FXSR/SSE2; parada segura"))
if modulo is not None:perfis+=(("qemu64,+rdrand","36M","FURYA64: MODULO LIBC INVALIDO, PARADA SEGURA"),)
with tempfile.TemporaryDirectory(prefix="furya64-teste-") as tmp:
    for cpu,mem,esperado in perfis:
        log=pathlib.Path(tmp)/(cpu+"-"+mem+".txt")
        vm=subprocess.Popen(["qemu-system-x86_64","-cpu",cpu,"-m",mem,"-accel","tcg","-boot","d","-cdrom",str(iso),"-rtc","base=2027-01-01T00:00:00,clock=vm","-nic","none","-display","none","-serial","file:"+str(log),"-monitor","none","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        try:
            ate=time.monotonic()+20
            while time.monotonic()<ate:
                texto=log.read_text(errors="replace") if log.exists() else ""
                if esperado in texto:break
                if "falha na validacao" in texto:raise RuntimeError(texto)
                if vm.poll() is not None:raise RuntimeError("VM saiu: "+texto)
                time.sleep(.1)
            else:raise RuntimeError("Tempo limite: "+texto)
            if cpu in ("qemu64,-rdrand","qemu64,+rdrand") and mem=="64M":
                assert "ELF EXTERNO BRFS EXECUTADO" not in texto and "PE EXTERNO BRFS EXECUTADO" not in texto
                assert "FURYA64: LONG MODE ATIVO (LMA/PG/PAE)" in texto
                assert "FPU FXSR SSE2 HABILITADOS, ESTADO LIMPO OK" in texto
                assert texto.count("SSE2 RING3 XMM LIMPO E PRESERVADO INT80 OK")==3
                assert "FPU SSE2 ESTADO PRESERVADO SYSCALL PIT OK" in texto
                assert "WRITEV VETORES VALIDADOS OK" in texto
                assert "STD FD FSTAT FCNTL CLOSE FADVISE E PROTECAO OK" in texto
                print("OK descritores padrão privados, fechamento, fstat e dicas de arquivo")
                assert "VFS DIRETORIOS ALIASES COOKIES E PROTECAO OK" in texto
                assert "FURYA64: registradores 64 bits OK" in texto
                assert "C FREESTANDING AMD64 ABI OK" in texto
                assert "IDT INT3 E UD2 COM RETORNO OK" in texto
                assert "IRQ0 PIT 5 TICKS OK" in texto
                assert texto.count("RING3 TSS SYSCALL E 3 FALTAS U/S R/W NX E I/O NEGADO OK") == 3
                assert "2 ESPACOS CR3 A-B-A DADOS PRIVADOS OK" in texto
                if proc_preempt:
                    assert "PROCESSOS PREEMPT CR3 RAM TLS SSE PRIVADOS OK" in texto
                    print("OK dois processos CPL3 CPU-bound, dois avanços por processo, CR3/TLS/SSE separados")
                    assert "PROCESSOS PF GP UD RO NX ISOLADOS SOBREVIVENTE EXIT0 OK" in texto
                    assert "SCRATCH SUPERVISOR PF ISOLADO OK" in texto
                    print("OK seis falhas reais (PF/GP/UD/RO/NX/scratch) isoladas e sobrevivente exit0")
                else:
                    assert "PROCESSOS PREEMPT CR3 RAM TLS SSE PRIVADOS OK" not in texto
                assert "ELF64 REAL PT_LOAD BSS E EXECUCAO C RING3 OK" in texto
                assert "ELF64 COM SYSCALL LINUX ESCREVEU OK" in texto
                assert "ABI LINUX SYSCALL WRITE GETPID EXIT E ERROS OK" in texto
                assert "MMAP MPROTECT MUNMAP SEM PAGINAS VAZADAS OK" in texto
                assert "BRK LIBERADO E ARCH_PRCTL TLS FS REAL OK" in texto
                assert "PILHA ELF ARGC ARGV ENVP AUXV OK" in texto
                assert "AUXV IDENTIDADE HWCAP EXECFN E RANDOM VERIFICADOS OK" in texto
                assert "MAPA MULTIBOOT RAM TIPO 1 16 MIB OK" in texto
                assert "TEMPORARIOS RAM SUPERVISOR RW NX OK" in texto
                assert "VFS PIE POOL SUPERVISOR RAM RW NX OK" in texto
                assert "VFS PIE POOL ZERADO OK" in texto
                assert "MMAP METADADOS SUPERVISOR 24 KIB LIMPOS OK" in texto
                assert "PLANOS ELF BRFS SUPERVISOR 12 KIB LIMPOS OK" in texto
                print("OK planos ELF/PE e BRFS em RAM supervisor, zerados ao final")
                print("OK pool supervisor mmap 24 KiB sem metadados vazados")
                print("OK pool VFS/PIE supervisor validado e zerado ao final")
                assert "4096 QUADROS FISICOS ALOCAR ZERAR REUSAR LIBERAR OK" in texto
                assert "MMAP E BRK DEVOLVERAM TODOS OS 4096 QUADROS OK" in texto
                assert "EXAUSTAO REAL MMAP BRK ROLLBACK E 4096 LIVRES OK" in texto
                assert "CLOCK_GETTIME RTC UTC PIT E NANOSLEEP REAIS OK" in texto
                assert "OPENAT READ FSTAT LSEEK CLOSE RAMFS SEM FD VAZADO OK" in texto
                assert "PIPE2 READ WRITE POLL EAGAIN EOF HUP OK" in texto
                assert "ELF64 MULTIPAGINA RX R RW E BSS EXECUTADO OK" in texto
                assert "ELF64 TRES PT_LOAD MULTIPAGINA E RECURSOS LIBERADOS OK" in texto
                assert "ABI LINUX 64 CHAMADAS E AUXV NA VM MULTIPAGINA OK" in texto
                assert "CR3 PML4 PDPT PD PT EXCLUSIVOS LIBERADOS OK" in texto
                assert "PE32+ DIR64 BSS ABI MS X64 PTE E 4096 QUADROS LIVRES OK" in texto
                print("OK PE32+ proprio ring3: DIR64, BSS, Microsoft x64 e PTEs")
                assert "PE32+ KERNEL32 IAT GETCURRENTPROCESSID EXITPROCESS STATUS37 RO NX RX E 4096 QUADROS LIVRES OK" in texto
                print("OK PE32+ importa duas APIs Win64 próprias, ExitProcess 37, IAT RO/NX e módulo RX")
                assert "CLONE YIELD THREADS TLS SSE PILHA FD COMPARTILHADO OK" in texto
                assert "THREADS CLONE RING3 E 4096 QUADROS LIVRES OK" in texto
                assert "FUTEX WAIT WAKE CLEAR_CHILD_TID REAIS OK" in texto
                assert "FUTEX RELATIVO WAKE ANTES PRAZO E TIMEOUT PIT OK" in texto
                assert "CLONE3 STACK MMAP GUARDA TID FUTEX E BLOQUEIOS OK" in texto
                assert "THREADS CLONE3 RING3 E 4096 QUADROS LIVRES OK" in texto
                print("OK clone3 real, stack mmap e guard protegidos durante vida da thread")
                print("OK clone real, seis trocas cooperativas, TLS/SSE/pilha, FD e futex wait/wake")
                assert "PE32+ IAT RO PF ESCRITA RING3 IMPORTS INTACTOS E 4096 QUADROS LIVRES OK" in texto
                print("OK PE32+ escrita IAT causa page fault real e não altera imports")
                assert texto.count("WIN64 STDOUT WRITEFILE REAL")==1 and texto.count("WIN64 STDERR WRITEFILE REAL")==1
                assert "ESCRITA WIN64 INDEVIDA" not in texto
                assert "WIN64 CONSOLE WRITEFILE VALIDADO IAT RO NX E 4096 QUADROS LIVRES OK" in texto
                print("OK PE32+ WriteFile real stdout/stderr, erros e IAT protegida")
                assert "WIN64 VFS RAMFS LEITURA REAL OK" in texto
                assert "WIN64 UTF16: ação Ω 😀" in texto and "WIN64 UTF16 opcional" in texto
                assert "WIN64 NAO EMITIR" not in texto
                print("OK Win64 WriteConsoleW UTF-16/UTF-8 e erro sem emissão parcial")
                assert "WIN64 VFS 28 IMPORTS IAT RO NX E 4096 QUADROS LIVRES OK" in texto
                print("OK Win64 CreateFileW/GetFileInformationByHandle/GetFileAttributesW e VirtualQuery: identidade VFS, regiões/PTEs e IAT RO")
                print("OK Win64 arquivo real via CreateFileA/ReadFile/CloseHandle/SetFilePointerEx/GetFileSizeEx/VirtualAlloc/VirtualFree/VirtualProtect/QPC/QPF/GetTickCount64/GetLastError/SetLastError/GetSystemTimeAsFileTime/Sleep/GetSystemInfo/GetNativeSystemInfo/GetFileType/GetCurrentThreadId")
                assert texto.count("PIPE2 READ WRITE POLL EAGAIN EOF HUP OK")==24+(versao is not None and cpu=="qemu64,+rdrand")+(modulo is not None)+(modulo is not None and cpu=="qemu64,+rdrand")+(cat_local and cpu=="qemu64,+rdrand")+(pthread_local and cpu=="qemu64,+rdrand")+(preempt_local and cpu=="qemu64,+rdrand")
                if modulo is not None:
                    assert f"MODULO LIBC RAMFS RO NX FNV {hash_mod}" in texto
                    assert esperado_mod in texto
                    assert "MODULO SUPERVISOR PF RING3 E 4096 QUADROS LIVRES OK" in texto
                    print("OK módulo libc integral, RO/NX e page fault de hardware")
                    if cpu=="qemu64,+rdrand":
                        assert "APP GLIBC PT_INTERP REAL ENTRADA RING3" in texto
                        assert "APP GLIBC BRK LIMITE 256 PAGINAS ROLLBACK PRESSAO E DADOS OK" in texto
                        assert saida_app in texto,texto[-16000:]
                        assert "GLIBC STATX GETCWD VFS REAL OK" in texto
                        assert "GLIBC UNAME IDENTIDADE FURYA E RLIMIT REAL OK" in texto
                        print("OK glibc statx/getcwd, identidade FuryaOS e limites reais")
                        assert "GLIBC CHDIR FCHDIR GETCWD CANONICO OK" in texto
                        assert "GLIBC FACCESSAT2 CWD EMPTY PATH OK" in texto
                        assert "GLIBC MINCORE MADVISE ANONIMO OK" in texto
                        assert "GLIBC IOCTL FIONREAD FIONBIO FD REAL OK" in texto
                        assert "GLIBC STATFS VFS QUOTA TEMPORARIA REAL OK" in texto
                        assert "GLIBC MREMAP CRESCER MOVER ENCOLHER OK" in texto
                        assert "GLIBC GETRANDOM PREFIXO 4096 RDRAND OK" in texto
                        print("OK glibc getrandom prefixo 4096, flags e sentinela real")
                        print("OK glibc mremap anônimo: crescer, mover, encolher e preservar dados")
                        print("OK glibc statfs/fstatfs quota real do VFS")
                        assert "GLIBC SYSINFO MEMORIA REAL BOOT TAREFAS OK" in texto
                        print("OK glibc sysinfo: pool físico e uptime reais, EFAULT transacional")
                        assert "GLIBC OPENAT2 HOW E CRIACAO TRANSACIONAL OK" in texto
                        print("OK openat2: struct extensível, resolução restrita, criação privada e EFAULT transacional")
                        assert "GLIBC STAT LSTAT UID GID NLINK VFS OK" in texto
                        print("OK stat/lstat legado, UID/GID privado, nlink DWORD statx e EFAULT transacional")
                        assert "GLIBC UID GID GRUPOS VIRTUAIS OK" in texto
                        print("OK glibc getresuid/getresgid/getgroups: identidade auxv, alias e EFAULT sem publicação parcial")
                        assert "GLIBC FSYNC FDATASYNC SYNCFS VFS RAM OK" in texto
                        print("OK glibc statvfs/fsync/fdatasync/syncfs: RAM, RO e erros sem I/O externo")
                        print("OK glibc ioctl consultas FD e nonblock compartilhado")
                        print("OK glibc mincore/madvise: residência real e descarte anônimo transacional")
                        print("OK glibc faccessat/faccessat2, AT_EMPTY_PATH e permissões VFS reais")
                        print("OK glibc chdir/fchdir, cwd canônico e caminhos relativos")
                        assert "GLIBC TEMPO PIT E CPU0 REAIS OK" in texto
                        print("OK glibc resolução PIT, time/gettimeofday e afinidade CPU0")
                        assert "GLIBC CLOCK RAW COARSE BOOTTIME PIT OK" in texto
                        print("OK glibc clocks RAW/COARSE/BOOTTIME com fonte PIT real")
                        assert "GLIBC TEMPORARIOS RAM CRIAR ESCREVER LER LIMITES OK" in texto
                        assert "GLIBC TEMPORARIOS RENAME UNLINK TRUNCATE FD VIVO OK" in texto
                        assert "GLIBC PWRITE READV WRITEV VALIDACAO E POSICAO OK" in texto
                        assert "GLIBC PREADV PWRITEV POSICAO ALIASES OK" in texto
                        print("OK glibc preadv/pwritev: posição compartilhada intacta, 64 bits, append e EFAULT transacional")
                        assert "GLIBC PREADV2 PWRITEV2 OFFSET CORRENTE FLAGS OK" in texto
                        print("OK glibc preadv2/pwritev2: posição corrente e explícita, flags recusadas e EFAULT")
                        assert "GLIBC RWF APPEND POR CHAMADA OK" in texto
                        print("OK glibc RWF_APPEND: posição explícita/corrente, alias, flags, EFAULT, ENOSPC, escrita parcial e isolamento writev")
                        assert "GLIBC RWF NOAPPEND POR CHAMADA OK" in texto
                        print("OK glibc RWF_NOAPPEND: O_APPEND preservado, read no-op, conflito EINVAL, parcial e isolamento writev")
                        assert "GLIBC DUP DESCRICAO COMPARTILHADA CLOEXEC PIPE OK" in texto
                        assert "GLIBC EVENTFD CONTADOR POLL SEMAFORO DUP OK" in texto
                        assert "GLIBC EPOLL EVENTFD PIPE PRONTIDAO ALIASES OK" in texto
                        assert "GLIBC TIMERFD PIT POLL EPOLL PERIODICO ABSOLUTO OK" in texto
                        assert "GLIBC POLL EPOLL PWAIT TIMEOUT PIT EVENTO REAL OK" in texto
                        assert "GLIBC PPOLL EPOLL PWAIT2 TIMESPEC PIT OK" in texto
                        print("OK ppoll e epoll_pwait2 timespec e timeout real")
                        assert "GLIBC SOCKETPAIR UNIX STREAM SEND RECV PEEK SHUTDOWN RDHUP OK" in texto
                        assert "APP GLIBC EXIT 0" in texto and "APP GLIBC VETOR 0" in texto
                        assert "APP GLIBC RELRO MAIN E INTERP RO NX OK" in texto
                        assert "APP GLIBC ENCERRADO E 4096 QUADROS LIVRES OK" in texto
                        texto_app=texto.split("FURYA64: CAT LOCAL ELF GENUINO ENTRADA RING3")[0].split("FURYA64: PTHREAD GLIBC GENUINO ENTRADA RING3")[0]
                        calls=[int(x) for x in re.findall(r"FURYA64: APP SYSCALL (\d+)",texto_app)]
                        assert all(x in calls for x in (12,257,17,18,19,20,5,9,158,218,302,318,39,1,290,291,232,233,283,286,287,281,231)),calls
                        assert calls.count(10)>=3 and calls.count(12)>=2 and calls.count(9)>=6 and 11 in calls and calls[-1]==231,calls
                        heap=re.search(r"APP GLIBC HEAP RW NX QUADROS (\d+)",texto)
                        assert heap and 8<int(heap.group(1))<=256,heap
                        assert "APP SYSCALL 11\nFURYA64: APP RET 0" in texto
                        print("OK alocador glibc genuíno: brk expandido RW/NX, mmap/munmap, calloc overflow, realloc e free")
                        print("OK brk 1 MiB: limites, falta física parcial e dados preservados")
                        # Três RELRO do loader antecedem uname do aplicativo;
                        # mais sete mprotect são das provas mincore/mremap/sysinfo/stat/openat2.
                        assert calls[:calls.index(63)].count(10)==3
                        assert texto_app.count("APP SYSCALL 10\nFURYA64: APP RET 0")==10
                        assert 27 in calls and 28 in calls
                        assert calls.count(118)==5 and calls.count(120)==3 and calls.count(115)==4,calls
                        assert calls.count(4)==5 and calls.count(6)==3,calls
                        assert calls.count(437)==14,calls
                        assert calls.count(295)>=10 and calls.count(296)>=6,calls
                        assert calls.count(327)>=10 and calls.count(328)>=7,calls
                        if cat_local:
                            cat_texto=texto.split("FURYA64: CAT LOCAL ELF GENUINO ENTRADA RING3",1)[1]
                            assert "Furya OS: arquivo de teste.\n" in cat_texto and "CAT LOCAL EXIT0 E 4096 QUADROS LIVRES OK" in cat_texto,cat_texto
                            print("OK cat Linux genuíno lê arquivo ramfs pelo caminho nativo")
                        if pthread_local:
                            pt_texto=texto.split("FURYA64: PTHREAD GLIBC GENUINO ENTRADA RING3",1)[1].split("FURYA64: PREEMPT GLIBC GENUINO ENTRADA RING3",1)[0]
                            assert "PTHREAD CREATE JOIN TLS E MEMORIA COMPARTILHADA OK" in pt_texto and "PTHREAD GLIBC EXIT0 E 4096 QUADROS LIVRES OK" in pt_texto,pt_texto
                            pt_calls=[int(x) for x in re.findall(r"FURYA64: APP SYSCALL (\d+)",pt_texto)]
                            assert pt_calls.count(435)==9 and pt_calls.count(202)>=6 and pt_calls.count(60)==8 and 231 in pt_calls,pt_calls
                            assert "PTHREAD TRES TIDS E REUSO SEQUENCIAL OK" in pt_texto
                            assert "PTHREAD TRES FILHAS SIMULTANEAS BARREIRA REAL OK" in pt_texto
                            assert "PTHREAD LIMITE EAGAIN SEM THREAD PARCIAL OK" in pt_texto
                            assert "PTHREAD SYSINFO QUATRO TAREFAS E UMA APOS JOIN OK" in pt_texto and pt_calls.count(99)==2
                            assert "PTHREAD COND TIMEDWAIT MONOTONICO REALTIME OK" in pt_texto
                            assert "PTHREAD NANOSLEEP COOPERATIVO OUTRA THREAD PROGREDIU OK" in pt_texto
                            assert "PTHREAD MASCARA SINAIS HERANCA ISOLAMENTO E ERROS OK" in pt_texto
                            assert 230 in pt_calls and pt_calls.count(14)>=45,pt_calls
                            assert "SINAL CLASSICO GLIBC HANDLER PENDENCIA SIGRETURN OK" in pt_texto
                            assert all(x in pt_calls for x in (13,14,15,127,234)),pt_calls
                            print("OK pthread_create/join genuínos, TLS e retorno da thread",pt_calls)
                        if preempt_local:
                            pr_texto=texto.split("FURYA64: PREEMPT GLIBC GENUINO ENTRADA RING3",1)[1]
                            assert "PREEMPT PTHREAD CPU SEM SYSCALL GPR SSE TLS OK" in pr_texto
                            assert "PREEMPT EXIT0 TRES SLOTS E 4096 QUADROS LIVRES OK" in pr_texto
                            trocas=re.search(r"PREEMPT IRQ TROCAS (\d+)",pr_texto)
                            assert trocas and int(trocas.group(1))>=3,pr_texto
                            pr_calls=[int(x) for x in re.findall(r"FURYA64: APP SYSCALL (\d+)",pr_texto)]
                            assert pr_calls.count(435)==2 and pr_calls.count(60)==2 and pr_calls.count(231)==1,pr_calls
                            assert all(x not in pr_calls for x in (24,35,230)),pr_calls
                            print("OK preempção real pelo PIT, três tarefas CPU-bound, GPR SSE TLS RFLAGS",trocas.group(1))

                        assert "APP GLIBC RECUSADO SEM ENTROPIA REAL" not in texto
                        print("OK aplicativo real via glibc -- exit0, três RELRO, syscalls",calls)
                    else:
                        assert "APP GLIBC RECUSADO SEM ENTROPIA REAL" in texto
                        assert "APP GLIBC PT_INTERP REAL ENTRADA RING3" not in texto
                        assert saida_app not in texto
                        print("OK aplicativo glibc não executado sem RNG")
                else:
                    assert "MODULO LIBC RAMFS RO NX FNV" not in texto
                    assert "LIBC PRIVADA READ MMAP FNV" not in texto
                if versao is not None:
                    if cpu=="qemu64,+rdrand":
                        assert "LD.SO GENUINO ENTRADA RING3" in texto
                        assert versao in texto
                        assert "LD.SO EXIT 0" in texto and "LD.SO VETOR 0" in texto
                        assert "LD.SO PROCESSO ENCERRADO E 4096 QUADROS LIVRES OK" in texto
                        assert "LD.SO RECUSADO SEM ENTROPIA REAL" not in texto
                        chamadas=[int(x) for x in re.findall(r"LD.SO SYSCALL (\d+)",texto)]
                        assert 20 in chamadas and chamadas[-1] in (60,231),chamadas
                        print("OK ld.so --version real em ring3, syscalls",chamadas)
                    else:
                        assert "LD.SO RECUSADO SEM ENTROPIA REAL" in texto
                        assert "LD.SO GENUINO ENTRADA RING3" not in texto
                        assert versao not in texto
                        print("OK ld.so recusado sem entropia real")
                else:
                    assert "LD.SO GENUINO ENTRADA RING3" not in texto
                assert "GUARDA 12 MIB PF NAO PRESENTE E 4096 LIVRES OK" in texto
                assert "NX EM PDE ALTA PF EXECUCAO E 4096 LIVRES OK" in texto
                assert "RO EM PDE DIFERENTE PF ESCRITA E 4096 LIVRES OK" in texto
                assert "BUFFER RO CONTIGUO ATRAVESSOU LIMITE PDE OK" in texto
                assert "VM AMPLA 12 MIB BSS E MMAP CRUZAM PDE OK" in texto
                assert "MMAP ARQUIVO PRIVADO OFFSET FIXED NOREPLACE CAUDA OK" in texto
                assert "MMAP EOF RESERVA GUARDA FIXED ANONIMO OK" in texto
                print("OK mmap arquivo: reserva além EOF guardada, mprotect, mincore e substituição fixa")
                assert "SEIS PDE PRIVADAS BSS MMAP GRANDE E 4096 QUADROS LIVRES OK" in texto
                assert "MMAP GRANDE EXAUSTAO 40 DE 64 ROLLBACK SEM VAZAMENTO OK" in texto
                assert "MMAP FIXED ROLLBACK MAPA ORIGINAL INTACTO OK" in texto
                assert "MREMAP PRESSAO RAM ORIGEM VIZINHO INTACTOS OK" in texto
                print("OK mremap sob pressão física: mapa original e vizinho intactos")
                assert "MMAP ARQUIVO EXAUSTAO EOF RWX E FD INTACTO OK" in texto
                assert texto.count("PT_INTERP REJEITOU ELF SEM RELOCACAO PARCIAL E 4096 QUADROS LIVRES OK")==3
                assert texto.count("INTERP FALHA 20")==2 and texto.count("INTERP FALHA 16")==1
                assert "INTERPRETADOR RING3 RESOLVEU RELATIVE GLOB_DAT JUMP_SLOT OK" in texto
                assert "PT_INTERP EXECUTOU APLICATIVO COM BIBLIOTECA SEPARADA OK" in texto
                assert "PT_INTERP AT_BASE AT_ENTRY BIBLIOTECA E 4096 QUADROS LIVRES OK" in texto
                assert "PIE TENTA ESCREVER EM RELRO" in texto
                assert "RELRO ESCRITA GEROU PF RING3 E 4096 QUADROS LIVRES OK" in texto
                assert "4 RELOCACOES INVALIDAS REJEITADAS NO GUEST SEM PUBLICAR PLANO OK" in texto
                assert texto.count("PIE ET_DYN RELOCADO E EXECUTADO OK")==2
                assert texto.count("PIE RELATIVE 2 ALVOS RELRO RO E 4096 QUADROS LIVRES OK")==2
                assert [int(x) for x in re.findall(r"FURYA64: PIE BASE (\d+)",texto)]==[0x440000,0x480000]
                assert "PROCESSO TERMINA COM RECURSOS ABERTOS OK" in texto
                assert "EXIT RECUPEROU MMAP BRK TLS FD PIPE E 4096 QUADROS OK" in texto
                assert "PF RING3 ENCERROU PROCESSO E RECUPEROU 4096 QUADROS OK" in texto
                assert "GP RING3 ENCERROU PROCESSO E RECUPEROU 4096 QUADROS OK" in texto
                assert "UD RING3 ENCERROU PROCESSO E RECUPEROU 4096 QUADROS OK" in texto
                assert texto.count("ELF64 COM SYSCALL LINUX ESCREVEU OK")==2
                ep=int(re.search(r"FURYA64: RTC EPOCH (\d+)",texto).group(1))
                base=int(datetime.datetime(2027,1,1,tzinfo=datetime.timezone.utc).timestamp())
                assert base<=ep<base+30,(base,ep)
                if cpu=="qemu64,+rdrand": assert "GETRANDOM RDRAND 32 BYTES OK" in texto
                else: assert "GETRANDOM SEM RDRAND ENOSYS OK" in texto
                assert "EXCECAO INESPERADA" not in texto
                assert "falha na validacao" not in texto
            elif mem=="36M":
                assert "MODULO LIBC RAMFS RO NX FNV" not in texto
                assert "RING3 TSS" not in texto
                assert "LABORATORIO CONCLUIDO" not in texto
            elif mem=="24M":
                assert "LONG MODE ATIVO" in texto
                assert "LABORATORIO CONCLUIDO" not in texto
                assert "4096 QUADROS FISICOS" not in texto
            elif cpu=="qemu64,-sse2":
                assert "LONG MODE ATIVO" in texto
                assert "FPU FXSR SSE2 HABILITADOS" not in texto
                assert "RING3 TSS" not in texto
                assert "LABORATORIO CONCLUIDO" not in texto
            else:
                assert "LONG MODE ATIVO" not in texto
                assert "C FREESTANDING AMD64 ABI OK" not in texto
            print("OK "+cpu+" "+mem+": "+esperado)
        finally:
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=4)

if modulo is not None:
    with tempfile.TemporaryDirectory(prefix="furya64-modulos-invalidos-") as tmp:
        pasta=pathlib.Path(tmp)
        raiz=pathlib.Path(__file__).resolve().parent
        invalido=pasta/"modulo-malformado.bin"
        invalido.write_bytes(b"FURYA: nao e ELF" + bytes(4096))
        for tipo in ("malformado","ausente","duplo"):
            lugar=pasta/tipo;lugar.mkdir()
            iso2=lugar/"teste.iso"
            if tipo=="ausente":
                subprocess.run(["sh",str(raiz/"../../ferramentas/gerar_iso.sh"),str(iso.parent/"furya64.bin"),str(iso2)],check=True,stdout=subprocess.DEVNULL)
            else:
                args=["sh",str(raiz/"gerar_iso_modulo.sh"),str(iso.parent/"furya64.bin"),str(iso2),str(invalido if tipo=="malformado" else modulo)]
                if tipo=="duplo":args+=["--duplo"]
                subprocess.run(args,check=True,stdout=subprocess.DEVNULL)
            log=lugar/"serial.txt"
            vm=subprocess.Popen(["qemu-system-x86_64","-cpu","qemu64,+rdrand","-m","64M","-accel","tcg","-boot","d","-cdrom",str(iso2),"-rtc","base=2027-01-01T00:00:00,clock=vm","-nic","none","-display","none","-serial","file:"+str(log),"-monitor","none","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
            try:
                ate=time.monotonic()+20
                while time.monotonic()<ate:
                    texto=log.read_text(errors="replace") if log.exists() else ""
                    if "MODULO LIBC INVALIDO, PARADA SEGURA" in texto:break
                    if vm.poll() is not None:raise RuntimeError(texto)
                    time.sleep(.1)
                else:raise RuntimeError(tipo+": "+texto)
                assert "RING3 TSS" not in texto and "MODULO LIBC RAMFS RO NX FNV" not in texto
                print("OK módulo",tipo,"recusado antes de executar ring3")
            finally:
                if vm.poll() is None:vm.terminate()
                vm.communicate(timeout=4)
