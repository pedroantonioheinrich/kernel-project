#!/usr/bin/env python3
"""Efeitos com diagnóstico e espera do relógio real sem bloquear o shell."""
import os,pathlib,re,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-efeitos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /efeitos.lp");q.digitar('funcao inteiro pausa() efeitos relogio');q.tecla('comma');q.digitar('hardware{inteiro t=agora();esperar(3000);retorne agora()-t;}inicio(){exibir("antes");inteiro d=pausa();exibir("depois=");exibir(d);retorne 0;}')
        q.tecla("ctrl+j");t.exigir("EDITOR: verificacao P sem erros");q.imagem("129-p-efeitos-editor")
        q.tecla("f7");t.exigir("antes")
        q.comando("imprimir terminal responsivo");t.exigir("\nterminal responsivo\n")
        t.exigir("[P 1] Retorno: 0")
        s=t.ler_serial();m=re.search(r"depois=(\d+)",s);assert m and int(m.group(1))>=3000
        assert s.index("antes")<s.index("\nterminal responsivo\n")<s.index("depois=")
        q.comando("editor /erroef.lp");q.digitar('funcao vazio f() efeitos nenhum{exibir(1);}inicio(){f();}')
        q.tecla("ctrl+j");t.exigir("EDITOR: diagnostico P: EFX001");q.imagem("130-p-efeitos-erro")
        q.tecla("f7");t.exigir("Compilação P: EFX001")
        q.comando("editor /rand.lp");q.digitar('funcao inteiro sorte() efeitos aleatorio{retorne aleatorio();}inicio(){inteiro a=sorte();inteiro b=sorte();se(a!=b&&a>=0&&b>=0){retorne 42;}retorne 0;}')
        q.tecla("f7");t.exigir("[P 2] Retorno: 42")
        q.imagem("131-p-efeitos-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P efeitos VM: anotação válida/inválida, tempo 3 s, terminal responsivo e pseudoaleatório.")
