#!/usr/bin/env python3
"""Árvore, espaço lógico e busca de arquivos BRFS."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-arquivos-") as tmp:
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
        comando("criar-pasta /projeto","Pasta criada.")
        comando("criar-pasta /projeto/src","Pasta criada.")
        comando("criar-pasta /projeto2","Pasta criada.")
        comando("imprimir azul > /projeto/z.txt; imprimir $?","\n0\n")
        comando("imprimir teste > /projeto/src/Abc.txt; imprimir $?","\n0\n")
        comando("imprimir fora > /projeto2/Abc.txt; imprimir $?","\n0\n")
        comando("arvore /projeto","z.txt  (5 B)")
        log=t.ler_serial()
        assert "/projeto\n  src/\n    Abc.txt  (6 B)\n  z.txt  (5 B)" in log,log
        comando("espaco /projeto","Conteúdo lógico: 11 bytes")
        assert "Arquivos: 2 | Pastas: 1" in t.ler_serial()
        comando("espaco /projeto/src/Abc.txt","Conteúdo lógico: 6 bytes")
        comando("buscar-arquivo -i abc /projeto","/projeto/src/Abc.txt")
        comando("buscar-arquivo abc /projeto; imprimir $?","\n1\n")
        comando("buscar-arquivo -i abc /projeto | contar linhas","\n1\n")
        comando("buscar-arquivo -i abc /projeto > /achados.txt; imprimir $?","\n0\n")
        comando("ler-arquivo /achados.txt","/projeto/src/Abc.txt")
        comando("arvore /ausente; imprimir $?","\n1\n")
        comando("espaco /projeto z; imprimir $?","\n2\n")
        comando("arvore /projeto","z.txt  (5 B)")
        q.imagem("180-brsh-arvore")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH arquivos: árvore ordenada, subárvore exata, espaço lógico, busca, pipe e erros.")
