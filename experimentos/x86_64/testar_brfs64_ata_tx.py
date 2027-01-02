#!/usr/bin/env python3
"""ATA real em QEMU, somente imagem temporária marcada. Nunca dados/disco.img."""
import hashlib,pathlib,subprocess,sys,tempfile,time
from brfs64_fixture import *
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[2]/"ferramentas"))
from brfs_exportar import selecionar
import testar as t
MARCA=b"FURYA-TX-QEMU-ONLY-2027"

def preparar(marca=True,modo=0,conteudo=ANTIGO):
    d=imagem()
    if marca:
        d[16:16+len(MARCA)]=MARCA
        d[64]=modo
    banco(d,0,7,registros(ANTIGO))
    banco(d,1,8,registros(conteudo))
    return d

def prova(iso,d,ram,esperada,geracao,conteudo,alterou,cat_local,pthread_local,stable=None):
    with tempfile.TemporaryDirectory(prefix="furya-ata-tx-") as tmp:
        p=pathlib.Path(tmp);img=p/"teste-descartavel.img";img.write_bytes(d)
        log=p/"serial.txt"
        # Sem snapshot nesta imagem descartável: os comandos ATA/flush físicos
        # do guest precisam refletir no arquivo de teste para validar durabilidade.
        vm=subprocess.Popen(["qemu-system-x86_64","-cpu","qemu64,+rdrand","-m",ram,"-accel","tcg",
            "-drive",f"file={img},format=raw,if=ide,index=0,cache=writeback",
            "-boot","d","-cdrom",str(iso),"-nic","none","-display","none",
            "-serial","file:"+str(log),"-monitor","none","-no-reboot","-no-shutdown"],
            stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        try:
            ate=time.monotonic()+35
            while time.monotonic()<ate:
                txt=log.read_text(errors="replace") if log.exists() else ""
                if "FURYA64: LABORATORIO CONCLUIDO OK" in txt:break
                if "falha na validacao" in txt or vm.poll() is not None:raise AssertionError(txt)
                time.sleep(.1)
            else:raise AssertionError("tempo: "+txt)
            assert "ELF EXTERNO BRFS EXECUTADO" not in txt and "PE EXTERNO BRFS EXECUTADO" not in txt,txt
            assert esperada in txt,txt
            assert f"BRFS3 ATA LEITURA VALIDADO GERACAO {geracao}\n" in txt,txt
            tag="ATUAL" if conteudo==ATUAL else "ANTIGO"
            assert f"WIN64 VFS BRFS {tag} LEITURA REAL OK" in txt,txt
            assert f"GLIBC BRFS VFS {tag} OPEN FSTAT PREAD READ READDIR EROFS OK" in txt,txt
            assert "GLIBC EVENTFD CONTADOR POLL SEMAFORO DUP OK" in txt,txt
            assert "GLIBC EPOLL EVENTFD PIPE PRONTIDAO ALIASES OK" in txt,txt
            assert "GLIBC TIMERFD PIT POLL EPOLL PERIODICO ABSOLUTO OK" in txt,txt
            assert "GLIBC POLL EPOLL PWAIT TIMEOUT PIT EVENTO REAL OK" in txt,txt
            assert "GLIBC SOCKETPAIR UNIX STREAM SEND RECV PEEK SHUTDOWN RDHUP OK" in txt,txt
            if cat_local:assert "CAT LOCAL EXIT0 E 4096 QUADROS LIVRES OK" in txt
            if pthread_local:assert "PTHREAD GLIBC EXIT0 E 4096 QUADROS LIVRES OK" in txt
            if "--proc-preempt" in sys.argv[3:]:
                assert "PROCESSOS PREEMPT CR3 RAM TLS SSE PRIVADOS OK" in txt,txt
                assert "PROCESSOS PF GP UD RO NX ISOLADOS SOBREVIVENTE EXIT0 OK" in txt,txt
                assert "SCRATCH SUPERVISOR PF ISOLADO OK" in txt,txt
            if "--preempt" in sys.argv[3:]:
                assert "PREEMPT PTHREAD CPU SEM SYSCALL GPR SSE TLS OK" in txt
                assert "PREEMPT EXIT0 TRES SLOTS E 4096 QUADROS LIVRES OK" in txt
        finally:
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=5)
        lido=img.read_bytes()
        # Toda a mídia fora do banco inativo zero deve ser idêntica. Nem
        # setor de assinatura, nem bancos 1/2 antigos, nem banco ativo mudam.
        inicio=BASES[0]*512;fim=BASES[1]*512
        assert lido[:inicio]==d[:inicio] and lido[fim:]==d[fim:]
        if alterou:
            assert lido!=d
        else:assert hashlib.sha256(lido).digest()==hashlib.sha256(d).digest()
        v,g,itens=selecionar(lido)
        assert (v,g)==(3,geracao) and itens[CAMINHO]==(1,conteudo),(v,g,itens)
        if "FALHA INJETADA" in esperada or "PUBLICACAO INCERTA" in esperada:
            assert lido[inicio:inicio+512]==bytes(512)
        if "PUBLICACAO INCERTA" in esperada:
            assert lido[inicio+512:inicio+1024]!=d[inicio+512:inicio+1024]
        print("OK ATA TX",esperada,"geração",geracao,"RAM",ram,"banco ativo preservado")
        if stable:
            import os
            qmp=str(p/"qmp")
            t.SERIAL=p/"serial32.txt"
            vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={img},format=raw,if=ide,index=0,snapshot=on",
                "-cdrom",str(stable),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none",
                "-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none",
                "-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
            q=None
            try:
                t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
                t.exigir("ARQUIVOS: disco virtual montado (BRFS3)")
                q.comando("ler-arquivo "+CAMINHO);t.exigir("\n"+conteudo.decode())
            finally:
                if q:
                    if vm.poll() is None:
                        try:q.enviar("quit")
                        except Exception:pass
                    q.fechar()
                if vm.poll() is None:vm.terminate()
                vm.communicate(timeout=5)
            assert img.read_bytes()==lido
            print("OK Furya x86-32 leu banco confirmado por ATA x64; disco de prova inalterado após leitura")

def prova_erro_fisico(iso,cat_local,pthread_local):
    """EIO real via QEMU blkdebug, sem falha simulada no núcleo.
    Invalida apenas banco zero, erro no payload, sem retry de escrita."""
    with tempfile.TemporaryDirectory(prefix="furya64-ata-eio-") as tmp:
        p=pathlib.Path(tmp);img=p/"teste-descartavel.img";cfg=p/"blkdebug.cfg";log=p/"serial.txt"
        d=preparar();img.write_bytes(d)
        lba=BASES[0]+1
        cfg.write_text('[inject-error]\nevent = "write_aio"\nerrno = "5"\nsector = "'+str(lba)+'"\nonce = "on"\nimmediately = "on"\n')
        vm=subprocess.Popen(["qemu-system-x86_64","-cpu","qemu64,+rdrand","-m","64M","-accel","tcg",
            "-drive",f"file=blkdebug:{cfg}:{img},format=raw,if=ide,index=0,cache=writeback,werror=report,rerror=report",
            "-boot","d","-cdrom",str(iso),"-nic","none","-display","none",
            "-serial","file:"+str(log),"-monitor","none","-no-reboot","-no-shutdown"],
            stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        try:
            ate=time.monotonic()+40
            while time.monotonic()<ate:
                txt=log.read_text(errors="replace") if log.exists() else ""
                if "FURYA64: LABORATORIO CONCLUIDO OK" in txt:break
                if vm.poll() is not None:raise AssertionError(txt)
                time.sleep(.1)
            else:raise AssertionError("tempo: "+txt)
            assert "BRFS TX TESTE ERRO NAO MONTADO STATUS 4294967295" in txt,txt
            assert "ATA FALHA FISICA OP 48" in txt and f"ATA FALHA FISICA LBA {lba}" in txt and "ATA FALHA FISICA FASE 3" in txt,txt
            assert "BRFS3 ATA LEITURA VALIDADO" not in txt,txt
            status=[int(x.rsplit(" ",1)[1]) for x in txt.splitlines() if "ATA FALHA FISICA STATUS " in x]
            assert status and all(x&1 and not x&0x80 for x in status),txt
        finally:
            if vm.poll() is None:vm.terminate()
            vm.communicate(timeout=5)
        lido=img.read_bytes();inicio=BASES[0]*512;fim=BASES[1]*512
        assert lido[:inicio]==d[:inicio] and lido[fim:]==d[fim:] and lido[inicio:inicio+512]==bytes(512)
        assert selecionar(lido)[1]==8
        print("OK EIO físico ATA AMD64: operação/LBA/fase, banco ativo preservado, não montagem.")
        prova(iso,lido,"64M","BRFS TX TESTE RECUSADO POR MARCADOR OU FIXTURE",8,ANTIGO,False,cat_local,pthread_local)

if __name__=="__main__":
    iso=pathlib.Path(sys.argv[1]).resolve()
    stable=pathlib.Path(sys.argv[2]).resolve()
    cat="--cat" in sys.argv[3:];pthread="--pthread" in sys.argv[3:]
    prova(iso,preparar(),"64M","BRFS TX ATA COMMIT FLUSH RELEITURA OK",9,ATUAL,True,cat,pthread,stable)
    prova(iso,preparar(modo=1),"64M","BRFS TX ATA FALHA INJETADA BANCO ATIVO RECUPERADO OK",8,ANTIGO,True,cat,pthread)
    prova(iso,preparar(modo=2),"64M","BRFS TX ATA PUBLICACAO INCERTA REMONTAGEM ANTIGA OK",8,ANTIGO,True,cat,pthread)
    prova(iso,preparar(marca=False),"64M","BRFS TX TESTE RECUSADO POR MARCADOR OU FIXTURE",8,ANTIGO,False,cat,pthread)
    prova(iso,preparar(conteudo=ATUAL),"64M","BRFS TX TESTE RECUSADO POR MARCADOR OU FIXTURE",8,ATUAL,False,cat,pthread)
    prova(iso,preparar(),"52M","BRFS TX TESTE RECUSADO RAM INSUFICIENTE",8,ANTIGO,False,cat,pthread)
    prova_erro_fisico(iso,cat,pthread)
