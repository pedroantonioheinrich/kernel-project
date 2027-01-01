#!/usr/bin/env python3
"""Aritmética decimal, editor, console real e falhas na VM P."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-reais-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("exemplo reais");t.exigir("Exemplo criado: /exemplo-reais.lp")
        q.imagem("114-p-real-editor")
        q.tecla("f7");t.exigir("P REAL: total=43.5 | raiz=1.5 | arredondado=44");t.exigir("[P 1] Retorno: 0")
        q.comando("editor /lerreal.lp");q.digitar("inicio(){real x[2];ler(x[0]);exibir(real_para_cadeia(x[0]*2));retorne 0;}")
        q.tecla("f7");t.exigir("[P 2] Entrada solicitada.")
        q.comando("1.23456");t.exigir("Valor inválido. Digite novamente.")
        q.comando("-3.125");t.exigir("-6.25\n[P 2] Retorno: 0")
        q.comando("editor /erroreal.lp");q.digitar("inicio(){real x=1.0/0;exibir(x);}")
        q.tecla("f7");t.exigir("Falha: Divisão por zero")
        q.comando("editor /limreal.lp");q.digitar("inicio(){real x=214748.3647;x+=0.0001;}")
        q.tecla("f7");t.exigir("Falha: Real fora do limite")
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n");q.imagem("115-p-real-terminal")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK reais VM QEMU: editor, matemática, entrada inválida/repetida, divisão zero, overflow e recuperação.")
