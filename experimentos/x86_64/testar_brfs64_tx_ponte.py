#!/usr/bin/env python3
"""Banco gravado por transação C injetada, lido pelas duas edições em QEMU."""
import hashlib,os,pathlib,subprocess,sys,tempfile
from brfs64_fixture import *
from testar_brfs64_tx import Motor,PUT,MKDIR,RENAME,OK
from testar_brfs64_vm import executar
root=pathlib.Path(__file__).resolve().parents[2]
stable=pathlib.Path(sys.argv[1]).resolve()
iso=pathlib.Path(sys.argv[2]).resolve()
m=Motor(sys.argv[3])
sys.path.insert(0,str(root/"ferramentas"))
import testar as t

d=duplo()
banco(d,1,8,registros(ANTIGO))
rc,d,_,(_,_,_)=m.executar(d,PUT,CAMINHO,ATUAL);assert rc==OK
rc,d,_,(_,_,_)=m.executar(d,MKDIR,"/programas/backup");assert rc==OK
rc,d,_,(b,g,itens)=m.executar(d,RENAME,"/programas/demo.lp",destino="/programas/backup/demo.lp");assert rc==OK
assert itens[CAMINHO]==(1,ATUAL) and itens["/programas/backup/demo.lp"]==(1,b"inicio(){}")
assert "/programas/demo.lp" not in itens
with tempfile.TemporaryDirectory(prefix="furya-ponte-tx-") as tmp:
    p=pathlib.Path(tmp);img=p/"volume.img";img.write_bytes(d)
    digest=hashlib.sha256(d).hexdigest();qmp=str(p/"qmp");t.SERIAL=p/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={img},format=raw,if=ide,index=0,snapshot=on",
        "-cdrom",str(stable),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none",
        "-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none",
        "-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        t.exigir("ARQUIVOS: disco virtual montado (BRFS3)")
        q.comando("ler-arquivo "+CAMINHO);t.exigir("\n"+ATUAL.decode())
        q.comando("ler-arquivo /programas/backup/demo.lp");t.exigir("\ninicio(){}")
    finally:
        if q:
            if vm.poll() is None:
                try:q.enviar("quit")
                except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=5)
    assert hashlib.sha256(img.read_bytes()).hexdigest()==digest
    print("OK Furya x86-32 leu arquivo e caminho renomeado do banco produzido pela transação")
    executar(iso,d,"64M",g,b,"ATUAL",img,com_libc="--com-libc" in sys.argv[4:],
             cat_local="--cat" in sys.argv[4:],pthread_local="--pthread" in sys.argv[4:])
    print("OK ponte transação C -> x86-32/x64: mesma imagem preservada")
