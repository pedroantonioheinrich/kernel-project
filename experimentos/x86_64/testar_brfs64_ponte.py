#!/usr/bin/env python3
"""Cria volume descartável pelo Furya x86-32 e lê o MESMO disco no x64."""
import os,pathlib,struct,subprocess,sys,tempfile
from brfs64_fixture import *
from testar_brfs64_vm import executar
root=pathlib.Path(__file__).resolve().parent.parent.parent
stable=pathlib.Path(sys.argv[1]).resolve()
x64=pathlib.Path(sys.argv[2]).resolve()
sys.path.insert(0,str(root/"ferramentas"))
import testar as t
from brfs_exportar import selecionar

with tempfile.TemporaryDirectory(prefix="furya-ponte-brfs-") as tmp:
    p=pathlib.Path(tmp);img=p/"persistente.img";qmp=str(p/"qmp");t.SERIAL=p/"serial.txt"
    for script in ("criar_disco.py","ampliar_disco.py"):
        subprocess.run([sys.executable,str(root/"ferramentas"/script),str(img)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={img},format=raw,if=ide,index=0",
        "-cdrom",str(stable),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none",
        "-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none",
        "-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("migrar3");t.exigir("Migração concluída: BRFS3")
        for i,nome in enumerate(("/usuarios","/usuarios/sessao","/usuarios/sessao/documentos"),1):
            q.comando("criar-pasta "+nome)
            t.aguardar(lambda:t.ler_serial().count("Pasta criada.")==i)
        cmd="imprimir "+ATUAL.decode().strip()+" > "+CAMINHO
        for c in cmd:
            if "A"<=c<="Z":q.tecla("shift+"+c.lower())
            else:q.digitar(c)
        q.tecla("ret")
        q.comando("ler-arquivo "+CAMINHO);t.exigir("\n"+ATUAL.decode())
        q.tecla("ctrl+esc");q.digitar("desligar");q.tecla("ret");t.exigir("ENERGIA: confirmação aberta")
        q.tecla("d");vm.wait(timeout=10);assert vm.returncode==0
        t.exigir("ENERGIA: disco virtual sincronizado")
    finally:
        if q:
            if vm.poll() is None:
                try:q.enviar("quit")
                except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=5)
    dados=img.read_bytes()
    versao,geracao,itens=selecionar(dados)
    assert versao==3 and itens[CAMINHO]==(1,ATUAL),(versao,geracao,itens)
    banco_i=next(i for i,b in enumerate(BASES) if struct.unpack_from("<I",dados,b*512+4)[0]==geracao)
    print("OK Furya x86-32 escreveu BRFS3 e desligou, dado conferido no disco")
    executar(x64,dados,"64M",geracao,banco_i,"ATUAL",img,com_libc="--com-libc" in sys.argv[3:],cat_local="--cat" in sys.argv[3:],pthread_local="--pthread" in sys.argv[3:])
    print("OK ponte persistente x86-32 -> x64: mesmo volume e bytes preservados")
