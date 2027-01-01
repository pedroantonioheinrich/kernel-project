#!/usr/bin/env python3
"""Busca gráfica no explorador BRFS e revelação sem execução automática."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-explorador-busca-") as tmp:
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
        comando("criar-pasta /alfa","Pasta criada.")
        comando("criar-pasta /beta","Pasta criada.")
        comando("criar-arquivo /alfa/nota.txt","Arquivo criado.")
        comando("criar-arquivo /beta/nota.txt","Arquivo criado.")
        q.tecla("f8");t.exigir("JANELA: Arquivos")
        q.tecla("ctrl+f");t.exigir("EXPLORADOR: busca aberta")
        q.digitar("nota");q.imagem("198-explorador-busca")
        q.tecla("down");q.tecla("ret");t.exigir("EXPLORADOR: localizado /beta/nota.txt")
        q.imagem("199-explorador-revelar")
        q.tecla("ret");t.exigir("EDITOR: aba ativa /beta/nota.txt")
        q.tecla("f8");q.tecla("ctrl+f");q.digitar("inexistente");q.tecla("ret");q.tecla("esc")
        q.tecla("ret");t.aguardar(lambda:t.ler_serial().count("JANELA: Editor")>=2)
        assert "EXPLORADOR: localizado /alfa/nota.txt" not in t.ler_serial()
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Explorer BRFS busca: filtro, ordenação, seleção, revelar na pasta, abrir, ausência e cancelamento.")
