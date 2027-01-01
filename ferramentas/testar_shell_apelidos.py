#!/usr/bin/env python3
"""Busca de comandos no PATH virtual do BRSH."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-apelidos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(cmd,esperado):
            antes=len(t.ler_serial())
            especiais={"$":"shift+4","?":"shift+slash",":":"shift+semicolon","'":"apostrophe","\\":"backslash"}
            for c in cmd:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.aguardar(lambda:esperado in t.ler_serial()[antes:]);print("OK",esperado)
        comando("criar-diretorio /teste","Pasta criada.")
        comando("criar-arquivo /teste/a.txt","Arquivo criado.")
        comando("imprimir-texto -e 'Furya\\nOS' > /teste/a.txt","brsh> imprimir-texto")
        comando("listar-diretorio -a /teste","/teste/a.txt")
        comando("copiar-para /teste/a.txt /teste/b.txt","Copiado: /teste/b.txt")
        comando("copiar-para /teste /copia","Copiado: /copia")
        comando("mover-para /copia/b.txt /copia/c.txt","Movido: /copia/c.txt")
        comando("ler-arquivo /copia/c.txt | filtrar --ignore-case furya","\nFurya\n")
        comando("ler-arquivo /copia/c.txt | filtrar -v Furya","\nOS\n")
        comando("qual filtrar","Comando interno: filtrar")
        comando("ajuda filtrar","Apelido: filtrar -> BUSCAR")
        comando("listar-processos","Programas P")
        q.imagem("168-brsh-apelidos")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH apelidos: diretórios, cópia/movimento, filtro ASCII e inversão, QUAL e ajuda.")
