#!/usr/bin/env python3
"""Go-to-definition por módulos P, símbolo global, ambiguidade e ausência."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-definicao-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def abrir(nome):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("editor /"+nome)
            t.aguardar(lambda:"JANELA: Editor" in t.ler_serial()[antes:])
        def ver(nome,esperado):
            q.tecla("f1");antes=len(t.ler_serial());q.comando("ver /"+nome)
            t.aguardar(lambda:"\n"+esperado+"\n" in t.ler_serial()[antes:]);print("OK texto",nome,repr(esperado))
        def atalho(tecla,espera):
            antes=len(t.ler_serial());q.tecla(tecla);t.aguardar(lambda:espera in t.ler_serial()[antes:])
        abrir("util.lp");q.digitar("funcao inteiro dobro(inteiro n){retorne n*2;}");q.tecla("f5")
        abrir("principal.lp");q.digitar('usar "util.lp";\ninteiro base=21;\ninicio(){exibir(dobro(base));retorne 0;}');q.tecla("f5")
        q.tecla("ctrl+shift+o");t.exigir("EDITOR: símbolos 2");q.digitar("global");q.tecla("ret");t.exigir("EDITOR: símbolo base linha 2")
        q.tecla("ctrl+f");q.digitar("dobro");q.tecla("ret");q.tecla("esc");q.tecla("ctrl+shift+g");t.exigir("EDITOR: definição dobro /util.lp linha 1")
        q.imagem("204-ide-definicao")
        q.tecla("ctrl+tab");q.tecla("f7");t.exigir("42\n[P 1] Retorno: 0")
        abrir("mod-a.lp");q.digitar("funcao inteiro duplicado(){retorne 1;}");q.tecla("f5")
        abrir("mod-b.lp");q.digitar("funcao inteiro duplicado(){retorne 2;}");q.tecla("f5")
        abrir("ambiguidade.lp");q.digitar('usar "mod-a.lp";\nusar "mod-b.lp";\ninicio(){exibir(duplicado());}');q.tecla("f5")
        q.tecla("ctrl+f");[q.tecla("backspace") for _ in range(12)];q.digitar("duplicado");q.tecla("ret");q.tecla("esc");q.tecla("ctrl+shift+g");t.exigir("EDITOR: definição ambígua")
        q.tecla("ctrl+f");[q.tecla("backspace") for _ in range(12)];q.digitar("exibir");q.tecla("ret");q.tecla("esc");q.tecla("ctrl+shift+g");t.exigir("EDITOR: definição não encontrada")
        assert "EDITOR: definição duplicado " not in t.ler_serial()
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code definição: símbolos globais, módulo real, cursor, execução, ambiguidade e ausência.")
