#!/usr/bin/env python3
"""Painel gráfico de configuração, escolha por mouse/teclado e persistência."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-config-") as tmp:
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
        q.mover(300,-280);q.botao(True);q.botao(False);t.exigir("CONFIG: painel aberto")
        q.mover(-300,230);q.botao(True);q.botao(False);t.exigir("CONFIG: tema nebula")
        q.tecla("4");t.exigir("CONFIG: teclado ABNT2")
        q.imagem("186-config-nebula")
        q.tecla("5");t.exigir("CONFIG: teclado US")
        q.tecla("3");t.exigir("CONFIG: tema ambar")
        q.imagem("187-config-ambar")
        q.tecla("esc");t.exigir("CONFIG: painel fechado")
        q.comando("tema");t.exigir("Tema atual: ambar")
        q.comando("teclado");t.exigir("Teclado US.")
        q.comando("configuracoes");t.aguardar(lambda:t.ler_serial().count("CONFIG: painel aberto")==2)
        q.tecla("esc");t.aguardar(lambda:t.ler_serial().count("CONFIG: painel fechado")==2)
        q.comando("imprimir configuracao ativa");t.exigir("\nconfiguracao ativa\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar()
    try:
        q.comando("tema");t.exigir("Tema atual: ambar");q.imagem("188-config-persistente")
        q.comando("tema furya");t.exigir("Tema aplicado: furya")
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    for nome,cor in (("186-config-nebula",(195,158,255)),("187-config-ambar",(255,204,99)),("188-config-persistente",(255,204,99))):
        dados=(t.SAIDA/(nome+".ppm")).read_bytes();assert dados.count(bytes(cor))>200,nome
    print("OK Furya Configurações: painel mouse/shell, temas, layout, fechamento, pixels reais, persistência e terminal intacto.")
