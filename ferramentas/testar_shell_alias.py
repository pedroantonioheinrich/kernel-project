#!/usr/bin/env python3
"""Apelidos pessoais BRSH, ajuda, pipes, completar, proteção."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-alias-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(cmd,esperado):
            antes=len(t.ler_serial())
            especiais={"$":"shift+4","?":"shift+slash",":":"shift+semicolon","'":"apostrophe"}
            for c in cmd:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.aguardar(lambda:esperado in t.ler_serial()[antes:]);print("OK",esperado)
        comando("apelido","Nenhum apelido pessoal")
        comando("apelido diga imprimir","Apelido definido: diga -> IMPRIMIR")
        comando("diga ola furya","\nola furya\n")
        comando("qual diga","Apelido pessoal -> IMPRIMIR")
        comando("ajuda diga","Apelido: diga -> IMPRIMIR")
        comando("apelido ache filtrar","Apelido definido: ache -> BUSCAR")
        comando("diga -e texto | ache texto","\ntexto\n")
        comando("apelido ls listar-pasta","Apelido definido: ls -> LISTAR-PASTA")
        comando("ls /","Conteúdo de /")
        comando("apelido diga historico","Apelido definido: diga -> HISTORICO")
        comando("diga","apelido diga imprimir")
        comando("apelido emitir diga","Apelidos pessoais não podem apontar")
        comando("apelido listar-diretorio imprimir","Nome reservado")
        comando("apelido imprimir listar","Nome reservado")
        comando("apelido diga imprimir","Apelido definido: diga -> IMPRIMIR")
        q.digitar("dig");q.tecla("tab");q.digitar("atalho real");q.tecla("ret");t.exigir("\natalho real\n")
        comando("apelido","diga -> IMPRIMIR")
        q.imagem("193-brsh-alias")
        comando("remover-apelido diga","Apelido removido.")
        comando("diga teste","Comando desconhecido: diga")
        comando("imprimir $?","\n127\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH aliases pessoais: criar, listar, reatribuir, QUAL, ajuda, prefixo, pipes, legado, conflito, ciclo e remoção.")
