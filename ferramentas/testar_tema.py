#!/usr/bin/env python3
"""Paletas reais em QEMU e preferência persistente no BRFS temporário."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-tema-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    def ligar():
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");return vm,q
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    vm,q=ligar()
    try:
        q.comando("tema");t.exigir("Tema atual: furya")
        q.comando("tema nebula");t.exigir("Tema aplicado: nebula");t.exigir("Preferência gravada no disco virtual.")
        q.comando("exemplo estruturas");t.exigir("Exemplo criado: /exemplo-estruturas.lp");q.imagem("165-tema-nebula")
        q.tecla("f1");q.comando("tema ambar");t.exigir("Tema aplicado: ambar");q.tecla("f2");q.imagem("166-tema-ambar")
        q.tecla("f1");q.comando("tema inexistente");t.exigir("Uso: TEMA")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar()
    try:
        q.comando("tema");t.exigir("Tema atual: ambar");q.imagem("167-tema-persistente")
        q.comando("tema furya");t.exigir("Tema aplicado: furya")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    for nome,cor in (("165-tema-nebula",(195,158,255)),("166-tema-ambar",(255,204,99)),("167-tema-persistente",(255,204,99))):
        dados=(t.SAIDA/(nome+".ppm")).read_bytes();assert dados.count(bytes(cor))>200,nome
    print("OK Furya temas: padrão, Nebula, Âmbar, pixels reais e preferência persistente.")
