#!/usr/bin/env python3
"""Testa a ABI gráfica, o menu, o jogo e recorde persistente em VM temporária."""
import os,pathlib,re,subprocess,sys,tempfile
import testar as t
ROOT=pathlib.Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory(prefix="teste-cobra-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(ROOT/"ferramentas/criar_disco.py"),str(disco)],check=True)
    qmp=str(pasta/"qmp")
    def ligar():
        return subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    vm=ligar();q=None
    def conectar():
        t.aguardar(lambda:os.path.exists(qmp));return t.Monitor(qmp)
    def recorde():
        q.comando("ver /dados-apps/cobra/recorde.txt")
        t.aguardar(lambda:re.search(r"brsh> ver /dados-apps/cobra/recorde.txt\n([1-9][0-9]*)\n",t.ler_serial()))
        return int(re.findall(r"brsh> ver /dados-apps/cobra/recorde.txt\n([1-9][0-9]*)\n",t.ler_serial())[-1])
    try:
        q=conectar();t.exigir("SISTEMA: pronto")
        q.comando("nativo teste_grafico");t.exigir("GRAFICO: contexto e ponteiros validados.");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        q.tecla("f1")
        # O menu é acionado pelo mouse virtual, não pelo mouse do host.
        q.mover(-330,-277);q.botao(True);q.botao(False);q.imagem("30-menu-iniciar")
        q.mover(30,328);q.botao(True);q.botao(False)
        t.exigir("[NATIVO 101] Criado em modo usuário: cobra");t.exigir("GRÁFICO: superfície privada PID 101")
        q.imagem("31-cobra-inicio");q.tecla("p");t.exigir("COBRA: ponto!");q.imagem("32-cobra-jogando");q.tecla("p")
        q.tecla("f1");q.comando("imprimir terminal ativo");t.exigir("\nterminal ativo\n")
        q.tecla("f10");q.tecla("r");q.imagem("33-cobra-reinicio");q.tecla("q");t.exigir("[NATIVO 101] Encerrado, retorno 0")
        q.tecla("f1");q.comando("instalar cobra");t.exigir("Aplicativo instalado: /apps/cobra.brx")
        q.comando("jogar");t.exigir("[NATIVO 102] Carregado do disco BRX: cobra");t.exigir("GRÁFICO: superfície privada PID 102")
        q.tecla("p");t.aguardar(lambda:t.ler_serial().count("COBRA: ponto!")>=2);q.tecla("p");q.imagem("34-cobra-recorde")
        q.tecla("q");t.exigir("[NATIVO 102] Encerrado, retorno 0");q.tecla("f1")
        melhor=recorde();print("OK recorde salvo:",melhor)
        q.comando("jogar");t.exigir("[NATIVO 103] Carregado do disco BRX: cobra");t.exigir("GRÁFICO: superfície privada PID 103")
        q.mover(625,-281);q.botao(True);q.botao(False);t.exigir("[NATIVO 103] Interrompido, código -1")
        q.tecla("f1");q.comando("processos");t.exigir("103 | Parado | cobra")
        q.enviar("quit");q.fechar();q=None;vm.communicate(timeout=4)
        if os.path.exists(qmp):os.unlink(qmp)
        t.SERIAL.unlink(missing_ok=True);vm=ligar();q=conectar();t.exigir("SISTEMA: pronto")
        assert recorde()==melhor,"Recorde não persistiu"
        q.comando("jogar");t.exigir("[NATIVO 100] Carregado do disco BRX: cobra");t.exigir("GRÁFICO: superfície privada PID 100");q.imagem("35-cobra-recorde-reinicio")
        q.tecla("q");t.exigir("[NATIVO 100] Encerrado, retorno 0")
        assert q.enviar("query-status")["running"]
        print("OK menu, ABI gráfica, jogo, fechamento, instalação e recorde preservado após reinício.")
    except Exception:
        print("LOG SERIAL:\n"+t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
