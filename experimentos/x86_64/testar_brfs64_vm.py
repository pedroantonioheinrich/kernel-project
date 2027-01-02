#!/usr/bin/env python3
"""ATA PIO verdadeiro e VFS BRFS3 somente leitura em QEMU com discos descartáveis."""
import hashlib,pathlib,subprocess,sys,tempfile,time
from brfs64_fixture import *

def executar(iso,d,ram,ger,banco_i,tag,imagem_existente=None,com_libc=False,cat_local=False,pthread_local=False,exec_esperado=False):
    with tempfile.TemporaryDirectory(prefix="furya64-brfs-") as tmp:
        p=pathlib.Path(tmp);img=imagem_existente or p/"volume.img"
        if imagem_existente is None:img.write_bytes(d)
        else:assert img.read_bytes()==d
        digest=hashlib.sha256(d).hexdigest();log=p/"serial.txt"
        vm=subprocess.Popen(["qemu-system-x86_64","-cpu","qemu64,+rdrand","-m",ram,"-accel","tcg",
            "-drive",f"file={img},format=raw,if=ide,index=0,snapshot=on",
            "-boot","d","-cdrom",str(iso),"-nic","none","-display","none","-serial","file:"+str(log),
            "-monitor","none","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        try:
            ate=time.monotonic()+30
            while time.monotonic()<ate:
                txt=log.read_text(errors="replace") if log.exists() else ""
                if "FURYA64: LABORATORIO CONCLUIDO OK" in txt:break
                if "falha na validacao" in txt or vm.poll() is not None:raise AssertionError(txt)
                time.sleep(.1)
            else:raise AssertionError("tempo: "+txt)
            if ger is None:
                assert "NAO MONTADO" in txt and "BRFS VFS " not in txt,txt
            else:
                assert f"BRFS3 ATA LEITURA VALIDADO GERACAO {ger}\n" in txt,txt
                assert f"BRFS3 BANCO {banco_i}\n" in txt,txt
                assert f"BRFS VFS {tag} LEITURA GETDENTS STAT MMAP PRIVADO OK" in txt,txt
                assert "BRFS3 SUPERVISOR RO NX PF RING3 E 4096 QUADROS LIVRES OK" in txt,txt
            if exec_esperado:
                assert "ELF EXTERNO BRFS EXECUTADO" in txt,txt
                assert "PE EXTERNO BRFS EXECUTADO" in txt,txt
                assert "ELF BRFS CPL3 EXIT0 E 4096 QUADROS LIVRES OK" in txt,txt
                assert "PE BRFS CPL3 EXIT0 IAT RO NX E 4096 QUADROS LIVRES OK" in txt,txt
                assert txt.count("BINARIO EXTERNO MALFORMADO RECUSADO SEM VM OK")==2,txt
                assert "EXECUCAO DE ARQUIVOS BRFS ELF PE E RECUSA SEGURA OK" in txt,txt
            else:
                assert "ELF EXTERNO BRFS EXECUTADO" not in txt and "PE EXTERNO BRFS EXECUTADO" not in txt,txt
            assert ("WIN64 VFS RAMFS LEITURA REAL OK" if ger is None else f"WIN64 VFS BRFS {tag} LEITURA REAL OK") in txt,txt
            assert "WIN64 VFS 28 IMPORTS IAT RO NX E 4096 QUADROS LIVRES OK" in txt,txt
            assert "PLANOS ELF BRFS SUPERVISOR 12 KIB LIMPOS OK" in txt,txt
            if com_libc:
                assert "APP GLIBC ENCERRADO E 4096 QUADROS LIVRES OK" in txt,txt
                assert "GLIBC TEMPORARIOS RAM CRIAR ESCREVER LER LIMITES OK" in txt,txt
                assert "GLIBC TEMPORARIOS RENAME UNLINK TRUNCATE FD VIVO OK" in txt,txt
                assert "GLIBC PWRITE READV WRITEV VALIDACAO E POSICAO OK" in txt,txt
                assert "GLIBC DUP DESCRICAO COMPARTILHADA CLOEXEC PIPE OK" in txt,txt
                assert "GLIBC EVENTFD CONTADOR POLL SEMAFORO DUP OK" in txt,txt
                assert "GLIBC EPOLL EVENTFD PIPE PRONTIDAO ALIASES OK" in txt,txt
                assert "GLIBC TIMERFD PIT POLL EPOLL PERIODICO ABSOLUTO OK" in txt,txt
                assert "GLIBC POLL EPOLL PWAIT TIMEOUT PIT EVENTO REAL OK" in txt,txt
                assert "GLIBC SOCKETPAIR UNIX STREAM SEND RECV PEEK SHUTDOWN RDHUP OK" in txt,txt
                assert "MODULO SUPERVISOR PF RING3 E 4096 QUADROS LIVRES OK" in txt,txt
                if ger is None:
                    assert "GLIBC BRFS VFS " not in txt,txt
                else:
                    assert f"GLIBC BRFS VFS {tag} OPEN FSTAT PREAD READ READDIR EROFS OK" in txt,txt
            if cat_local:
                trecho=txt.split("FURYA64: CAT LOCAL ELF GENUINO ENTRADA RING3",1)[1].split("FURYA64: CAT LOCAL EXIT0",1)[0]
                assert "FURYA64: CAT LOCAL EXIT0 E 4096 QUADROS LIVRES OK" in txt,txt
                assert (f"FURYA-BRFS3-{tag}\n" if ger is not None else "Furya OS: arquivo de teste.\n") in trecho,trecho
            if pthread_local:
                assert "PTHREAD CREATE JOIN TLS E MEMORIA COMPARTILHADA OK" in txt and "PTHREAD GLIBC EXIT0 E 4096 QUADROS LIVRES OK" in txt,txt
                assert "PTHREAD TRES FILHAS SIMULTANEAS BARREIRA REAL OK" in txt and "PTHREAD LIMITE EAGAIN SEM THREAD PARCIAL OK" in txt,txt
                assert "PTHREAD COND TIMEDWAIT MONOTONICO REALTIME OK" in txt,txt
                assert "PTHREAD NANOSLEEP COOPERATIVO OUTRA THREAD PROGREDIU OK" in txt,txt
                assert "PTHREAD MASCARA SINAIS HERANCA ISOLAMENTO E ERROS OK" in txt,txt
                assert "SINAL CLASSICO GLIBC HANDLER PENDENCIA SIGRETURN OK" in txt,txt
            if "--proc-preempt" in sys.argv[2:]:
                assert "PROCESSOS PREEMPT CR3 RAM TLS SSE PRIVADOS OK" in txt,txt
                assert "PROCESSOS PF GP UD RO NX ISOLADOS SOBREVIVENTE EXIT0 OK" in txt,txt
                assert "SCRATCH SUPERVISOR PF ISOLADO OK" in txt,txt
            if "--preempt" in sys.argv[2:]:
                assert "PREEMPT PTHREAD CPU SEM SYSCALL GPR SSE TLS OK" in txt,txt
                assert "PREEMPT EXIT0 TRES SLOTS E 4096 QUADROS LIVRES OK" in txt,txt
            assert "PE32+ DIR64 BSS ABI MS X64 PTE E 4096 QUADROS LIVRES OK" in txt
        finally:
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=5)
        assert hashlib.sha256(img.read_bytes()).hexdigest()==digest
        print(f"OK QEMU BRFS3 {tag}: geração {ger}, RAM {ram}, imagem preservada")

if __name__=="__main__":
    iso=pathlib.Path(sys.argv[1]).resolve()
    com_libc="--com-libc" in sys.argv[2:]
    cat_local="--cat" in sys.argv[2:]
    pthread_local="--pthread" in sys.argv[2:]
    if "--exec-brfs" in sys.argv[2:]:
        elf=(iso.parent/"externo_elf64.elf").read_bytes()
        pe=(iso.parent/"externo_pe64.exe").read_bytes()
        kernel=(iso.parent/"furya64.bin").read_bytes()
        assert b"ELF EXTERNO BRFS EXECUTADO" not in kernel and b"PE EXTERNO BRFS EXECUTADO" not in kernel
        extras=[(1,"/programas/furya-exec-prova.txt",b"FURYA-EXEC64-FIXTURE-ONLY\n"),(1,"/programas/externo64.elf",elf),
                (1,"/programas/externo64.exe",pe),(1,"/programas/ruim64.elf",elf[:16]),(1,"/programas/ruim64.exe",pe[:64])]
        d=imagem();banco(d,0,7,registros(ANTIGO)+extras);banco(d,1,8,registros(ATUAL)+extras)
    else:d=duplo()
    executar(iso,d,"64M",8,1,"ATUAL",com_libc=com_libc,cat_local=cat_local,pthread_local=pthread_local,exec_esperado="--exec-brfs" in sys.argv[2:])
    d[BASES[1]*512+8]^=1;executar(iso,d,"64M",7,0,"ANTIGO",com_libc=com_libc,cat_local=cat_local,pthread_local=pthread_local,exec_esperado="--exec-brfs" in sys.argv[2:])
    d[BASES[0]*512+8]^=1;executar(iso,d,"64M",None,None,"CORROMPIDO",com_libc=com_libc,cat_local=cat_local,pthread_local=pthread_local)
    executar(iso,duplo(),"44M" if com_libc else "36M",None,None,"SEM RESERVA RAM",com_libc=com_libc,cat_local=cat_local,pthread_local=pthread_local)
    pequeno=bytearray(1048576);pequeno[:6]=b"BRFS1\0"
    executar(iso,pequeno,"64M",None,None,"CAPACIDADE INCOMPATIVEL",com_libc=com_libc,cat_local=cat_local,pthread_local=pthread_local)

    if "--exec-brfs" in sys.argv[2:]:
        # Programas reais existem mas marcador incorreto: jamais executá-los.
        sem=imagem()
        extras[0]=(1,"/programas/furya-exec-prova.txt",b"X"*len(extras[0][2]))
        banco(sem,1,8,registros(ATUAL)+extras)
        executar(iso,sem,"64M",8,1,"ATUAL",com_libc=com_libc,cat_local=cat_local,pthread_local=pthread_local)
        print("OK arquivos executáveis presentes sem marcador autorizado: nenhum foi executado")
