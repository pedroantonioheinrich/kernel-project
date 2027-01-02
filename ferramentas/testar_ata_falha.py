#!/usr/bin/env python3
"""Erro EIO real do blkdebug em imagem BRFS2 temporária; recuperação do banco ativo."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
raiz=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-ata-eio-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";cfg=pasta/"blkdebug.cfg"
    qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(raiz/"criar_disco.py"),str(disco)],check=True)
    def ligar(injetar=False):
        t.SERIAL.unlink(missing_ok=True)
        pathlib.Path(qmp).unlink(missing_ok=True)
        arquivo=f"blkdebug:{cfg}:{disco}" if injetar else str(disco)
        return subprocess.Popen(["qemu-system-i386","-drive",f"file={arquivo},format=raw,if=ide,index=0,werror=report,rerror=report",
            "-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none",
            "-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],
            stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    def sessao(injetar,acao):
        vm=ligar(injetar);q=None
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp)
            t.exigir("SISTEMA: pronto");acao(q)
            assert q.enviar("query-status")["running"]
        except Exception:
            print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
        finally:
            if q:
                try:q.enviar("quit")
                except Exception:pass
                q.fechar()
            if vm.poll() is None:vm.terminate()
            _,stderr=vm.communicate(timeout=5)
            if vm.returncode not in (0,-15):print(stderr,file=sys.stderr)
    def executar(q,comando,esperado):
        antes=len(t.ler_serial());q.comando(comando)
        t.aguardar(lambda:esperado in t.ler_serial()[antes:])
    def preparar(q):
        executar(q,"criar-arquivo /preservado","Arquivo criado")
    sessao(False,preparar)
    antigo=disco.read_bytes()
    def geracao(base):
        h=antigo[base*512:base*512+512]
        return int.from_bytes(h[4:8],"little")
    ativo=max((257,1152),key=geracao);candidato=1152 if ativo==257 else 257
    assert geracao(ativo)>=2
    # EIO apenas no primeiro setor de dados do banco inativo, não na montagem.
    cfg.write_text('[inject-error]\nevent = "write_aio"\nerrno = "5"\nsector = "'+str(candidato+1)+'"\nonce = "on"\nimmediately = "on"\n')
    def falhar(q):
        executar(q,"criar-arquivo /naopublicado","Falha ao gravar ou verificar; volume bloqueado")
        s=t.ler_serial()
        assert "ATA PIO: erro fase=fim escrita" in s and f"lba={candidato+1}" in s and "BRFS TX: dados" in s,s
        executar(q,"criar-arquivo /protegido","Disco protegido contra gravação")
    sessao(True,falhar)
    novo=disco.read_bytes()
    assert antigo[ativo*512:(ativo+895)*512]==novo[ativo*512:(ativo+895)*512]
    def recuperar(q):
        executar(q,"listar /","preservado")
        antes=len(t.ler_serial());q.comando("ver /naopublicado")
        t.aguardar(lambda:"Arquivo não encontrado" in t.ler_serial()[antes:])
        executar(q,"criar-arquivo /recuperado","Arquivo criado")
    sessao(False,recuperar)
    print("OK ATA PIO EIO real: fase/LBA, BRFS bloqueado sem retry, banco antigo idêntico e escrita após remontagem.")
