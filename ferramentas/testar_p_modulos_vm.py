#!/usr/bin/env python3
"""Módulos BRFS, resolução segura, diagnóstico e execução nativa em QEMU."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-modulos-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","MODULOS",str(fat),"32768"],check=True)
    fontes={
      "base.lp":'registro dado{inteiro valor;}funcao inteiro dobro(inteiro n){retorne n*2;}',
      "util.lp":'# comentario\n usar "base.lp";\nfuncao inteiro soma(inteiro n){retorne dobro(n)+2;}',
      "main.lp":'usar "util.lp"\n usar "base.lp"; usar "util.lp"\ninicio(){dado d;d.valor=soma(20);exibir(d.valor);retorne 0;}',
      "ciclo1.lp":'usar "ciclo2.lp";inicio(){}',
      "ciclo2.lp":'usar "ciclo1.lp";',
      "escape.lp":'usar "../fora.lp";inicio(){}',
      "faltante.lp":'usar "nao.lp";inicio(){}',
      "erro.lp":'funcao inteiro ruim(){retorne inexistente;}',
      "raizerr.lp":'usar "erro.lp";inicio(){retorne ruim();}',
      "falhamod.lp":'funcao inteiro ruim(){retorne 1/0;}',
      "raizfal.lp":'usar "falhamod.lp";inicio(){retorne ruim();}',
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_text(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            q.comando(s);t.exigir(esperado)
        for nome in fontes:comando(f"fatcopiar /{nome} /{nome}",f"FAT: copiado para /{nome}")
        comando("executar /main.lp","42\n[P 1] Retorno: 0")
        comando("executar /ciclo1.lp","Dependência circular entre módulos P")
        comando("executar /escape.lp","Módulo fora da área autorizada")
        comando("executar /faltante.lp","Módulo não encontrado no BRFS")
        comando("executar /raizerr.lp","arquivo /erro.lp")
        comando("executar /raizfal.lp","arquivo /falhamod.lp")
        comando("editor /raizerr.lp","JANELA: Editor")
        q.tecla("ctrl+j");t.exigir("EDITOR: diagnostico P: Variável não declarada")
        q.imagem("112-p-modulos-problemas")
        q.tecla("f1");comando("editor /main.lp","EDITOR: aba ativa /main.lp");q.tecla("f7");t.exigir("42\n[P 3] Retorno: 0")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P módulos BRFS: dependências reais, deduplicação, ciclos, confinamento, ausência, diagnóstico e execução.")
