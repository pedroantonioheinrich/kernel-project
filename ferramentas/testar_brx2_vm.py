#!/usr/bin/env python3
"""BRX2 de prova tenta escrever em sua segunda página RO; processo isolado."""
import os,pathlib,struct,subprocess,sys,tempfile
import testar as t
from empacotar_brx import empacotar
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-brx2-ro-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";midia=pasta/"midia.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    # MOV BYTE PTR [0x40021000], 0x90, seguido de exit0 (só se proteção quebrar).
    code=b"\xc6\x05"+struct.pack("<I",0x40021000)+b"\x90\x31\xc0\x31\xdb\xcd\x80"
    code=code.ljust(4100,b"\xcc");arq=pasta/"ro2.brx";arq.write_bytes(empacotar(code,2))
    subprocess.run([sys.executable,str(root/"midia_importacao.py"),str(arq),str(midia)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            q.tecla("f1");antes=len(t.ler_serial());q.comando(s)
            t.aguardar(lambda:esperado in t.ler_serial()[antes:])
        comando("importar","Aplicativo instalado: /apps/ro2.brx")
        comando("paginas",t.quadros_texto())
        comando("executar-app /apps/ro2.brx","Falha isolada: vetor 14 código 7")
        comando("paginas",t.quadros_texto())
        comando("imprimir brx2 ativo","brx2 ativo")
        assert q.enviar("query-status")["running"]
        print("OK BRX2: segunda página RO causa #PF ring3; kernel ativo e quadros recuperados.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
