#!/usr/bin/env python3
"""BRX2 de prova tenta escrever em sua segunda página RO; processo isolado."""
import os,pathlib,struct,subprocess,sys,tempfile
import testar as t
from empacotar_brx import empacotar
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="furya-brx-console-limite-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";midia=pasta/"midia.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    fonte=pasta/"limite.asm";binario=pasta/"limite.bin";arq=pasta/"limite.brx"
    fonte.write_text("""bits 32
org 0x40000000
mov eax,1
mov ebx,buf
mov ecx,257
int 0x80
cmp eax,-22
jne falha
mov eax,1
mov ebx,buf
mov ecx,1024
int 0x80
cmp eax,-22
jne falha
mov eax,1
mov ebx,0x100000
xor ecx,ecx
int 0x80
test eax,eax
jne falha
mov eax,1
mov ebx,0x100000
mov ecx,1
int 0x80
cmp eax,-14
jne falha
mov eax,1
mov ebx,buf
mov ecx,256
int 0x80
cmp eax,256
jne falha
mov eax,1
mov ebx,msg
mov ecx,msg_fim-msg
int 0x80
cmp eax,msg_fim-msg
jne falha
xor ebx,ebx
xor eax,eax
int 0x80
falha:
mov ebx,1
xor eax,eax
int 0x80
msg: db " CONSOLE LIMITE OK",10
msg_fim:
buf: times 1024 db 65
""")
    subprocess.run(["nasm","-f","bin",str(fonte),"-o",str(binario)],check=True)
    arq.write_bytes(empacotar(binario.read_bytes(),1))
    subprocess.run([sys.executable,str(root/"midia_importacao.py"),str(arq),str(midia)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={midia},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            q.tecla("f1");antes=len(t.ler_serial());q.comando(s)
            t.aguardar(lambda:esperado in t.ler_serial()[antes:])
        comando("importar","Aplicativo instalado: /apps/limite.brx")
        comando("paginas",t.quadros_texto())
        comando("executar-app /apps/limite.brx","CONSOLE LIMITE OK")
        t.exigir("Encerrado, retorno 0")
        comando("paginas",t.quadros_texto())
        comando("imprimir console ativo","console ativo")
        assert q.enviar("query-status")["running"]
        print("OK syscall1 console: 257/1024 recusados, zero sem ponteiro, EFAULT, 256 bytes válidos, kernel ativo.")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
