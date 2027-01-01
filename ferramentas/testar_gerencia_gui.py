#!/usr/bin/env python3
"""Gerenciamento gráfico do BRFS com disco descartável e persistência."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-gerencia-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    def ligar():
        t.SERIAL.unlink(missing_ok=True);pathlib.Path(qmp).unlink(missing_ok=True)
        vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        try:
            t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto");return vm,q
        except Exception:
            vm.terminate();vm.communicate(timeout=4);raise
    def fechar(vm,q):
        try:q.enviar("quit")
        except Exception:pass
        q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    def acao(q,k):q.tecla("f7");q.tecla(k)
    vm,q=ligar()
    try:
        q.tecla("f8")
        # Botão Ações via mouse, a partir do centro da tela.
        q.mover(265,-178);q.botao(True);q.botao(False);q.imagem("80-explorador-acoes")
        q.tecla("n");q.digitar("projetos");q.tecla("ret");t.exigir("EXPLORADOR: Pasta criada: /projetos")
        acao(q,"t");q.digitar("nota.txt");q.tecla("ret");t.exigir("EXPLORADOR: Arquivo criado: /nota.txt")
        q.tecla("ret");q.digitar("conteudo demo");q.tecla("f5");t.exigir("EDITOR: documento guardado no disco")
        q.tecla("f8");acao(q,"c");t.exigir("EXPLORADOR: Arquivo copiado.")
        q.tecla("home");q.tecla("ret");t.exigir("EXPLORADOR: /projetos")
        acao(q,"p");t.exigir("EXPLORADOR: Copiado: /projetos/nota.txt")
        acao(q,"p");t.exigir("Destino já existe; cópia não sobrescreve");q.tecla("esc")
        acao(q,"r");q.tecla("home")
        for _ in range(len("nota.txt")):q.tecla("delete")
        q.digitar("copia.txt");q.tecla("ret");t.exigir("EXPLORADOR: Movido: /projetos/copia.txt")
        acao(q,"m");t.exigir("EXPLORADOR: Item recortado.")
        q.tecla("backspace");acao(q,"p");t.exigir("EXPLORADOR: Movido: /copia.txt")
        acao(q,"delete");q.imagem("81-explorador-confirmacao");q.tecla("n")
        assert "EXPLORADOR: Removido: /copia.txt" not in t.ler_serial()
        acao(q,"delete");q.tecla("s");t.exigir("EXPLORADOR: Removido: /copia.txt")
        q.tecla("end");acao(q,"delete");q.tecla("s");t.exigir("Abra outro documento no editor antes de excluir.");q.tecla("esc")
        q.tecla("f1");q.comando("ver /nota.txt");t.exigir("conteudo demo")
        q.comando("pasta /apps");t.exigir("Pasta criada.")
        q.tecla("f8");q.tecla("home");q.tecla("down");acao(q,"delete");t.exigir("Operação indisponível para arquivos ou pastas do sistema.");q.tecla("esc")
        # Uma confirmação antiga não pode apagar uma entrada substituída.
        q.tecla("home");acao(q,"delete")
        q.tecla("f1");q.comando("apagar /projetos");t.exigir("Removido.")
        q.comando("pasta /projetos");q.comando("pasta /projetos/nova")
        q.tecla("f8");q.tecla("s");t.exigir("Item alterado. Reabra o painel.");q.tecla("esc")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    vm,q=ligar()
    try:
        q.tecla("f1");q.comando("ver /nota.txt");t.exigir("conteudo demo")
        q.comando("ver /copia.txt");t.exigir("Arquivo não encontrado.")
        q.comando("listar /projetos");t.exigir("nova")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:fechar(vm,q)
    print("OK gerenciamento BRFS: mouse, criar pasta/texto, copiar, recortar, colar, renomear, excluir com confirmação, conflitos e persistência.")
