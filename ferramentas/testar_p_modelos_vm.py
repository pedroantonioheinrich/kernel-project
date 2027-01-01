#!/usr/bin/env python3
"""Modelos finitos nativos: fontes do frontend original, BFS e relatório em QEMU."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-modelos-vm-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","MODELOS",str(fat),"32768"],check=True)
    avancado=root.parent/"programas/p/avancado"
    for nome,src in (("modelo.lp","modelo.lp"),("falha.lp","modelo_falha.lp"),("maximo.lp","modelo_max.lp"),("ausente.lp","modelo_desconhecido.lp")):
        texto=(avancado/src).read_text()
        if "inicio()" not in texto:texto+="\ninicio(){retorne 0;}\n"
        arq=pasta/nome;arq.write_text(texto);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        for nome in ("modelo.lp","falha.lp","maximo.lp","ausente.lp"):
            q.comando(f"fatcopiar /{nome} /{nome}");t.exigir("FAT: copiado para /"+nome)
        q.comando("executar /modelo.lp");t.exigir("MODELO [VERIFICADO NA COMPILACAO]: catraca | 2/3 estados")
        t.exigir("P MODELO VALIDADO");t.exigir("[P 1] Retorno: 0")
        q.comando("executar /maximo.lp");t.exigir("MODELO [VERIFICADO NA COMPILACAO]: limite | 2/64 estados");t.exigir("[P 2] Retorno: 0")
        q.comando("executar /falha.lp");t.exigir("contraexemplo mínimo: trancada -> liberada -> erro");t.exigir("Compilação P: MODV001")
        q.imagem("142-p-modelo-vm-terminal")
        q.comando("editor /falha.lp");q.tecla("ctrl+j");t.exigir("EDITOR: diagnostico P: MODV001")
        q.imagem("143-p-modelo-vm-erro")
        q.tecla("f1");q.comando("executar /ausente.lp");t.exigir("Compilação P: MODV002")
        q.comando("exemplo modelo");t.exigir("Exemplo criado: /exemplo-modelo.lp");q.tecla("f7")
        t.exigir("[P 3] Retorno: 0");assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P modelos VM: 2/3 e 2/64 estados, contraexemplo mínimo, diagnóstico no editor e exemplo nativo.")
