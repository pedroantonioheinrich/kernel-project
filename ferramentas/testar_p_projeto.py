#!/usr/bin/env python3
"""Novo projeto P no BRFS, verificação, execução e proteção de destino."""
import os,pathlib,subprocess,sys,tempfile,hashlib
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-projeto-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("p --novo /aprenda");t.exigir("P: projeto criado: /aprenda")
        q.comando("p --verificar /aprenda/principal.lp");t.exigir("P: fonte verificado: /aprenda/principal.lp")
        q.comando("p /aprenda/principal.lp");t.exigir("[P 1] Entrada solicitada.");q.comando("pedro");t.exigir("Ola, pedro!");t.exigir("[P 1] Retorno: 0")
        q.imagem("238-p-novo-projeto")
        q.comando("p --novo /aprenda");t.exigir("P --NOVO exige pasta inexistente")
        q.digitar("ver /aprenda/");[q.tecla("shift+"+c.lower()) for c in "README"];q.comando(".txt");t.exigir("PROJETO LINGUAGEM P")
        q.comando("p --novo /ausente/projeto");t.aguardar(lambda:t.ler_serial().count("P --NOVO exige pasta inexistente")>=2)
        q.comando("editor /aprenda/principal.lp");q.imagem("239-p-projeto-editor")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    antes=hashlib.sha256(disco.read_bytes()).hexdigest()
    destino=pasta/"projeto-exportado"
    subprocess.run([sys.executable,str(root/"brfs_exportar.py"),"--imagem",str(disco),"--origem","/aprenda","--destino",str(destino)],check=True)
    assert {p.name for p in destino.iterdir()}=={"principal.lp","util.lp","README.txt"}
    assert 'usar "util.lp"' in (destino/"principal.lp").read_text()
    assert "aparar_texto" in (destino/"util.lp").read_text()
    assert hashlib.sha256(disco.read_bytes()).hexdigest()==antes
    print("OK P --NOVO: projeto modular BRFS, verificação, execução, guia, destino e pai protegidos; exportação real sem modificar imagem.")
