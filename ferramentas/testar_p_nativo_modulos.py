#!/usr/bin/env python3
"""Módulos BRFS, resolução segura, diagnóstico e execução nativa em QEMU."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-brx-modulos-") as tmp:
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
        comando("compilar-p /main.lp main","P nativo: código x86 gerado no Furya")
        comando("executar-app /apps/main.brx","42[NATIVO 100] Encerrado, retorno 0")
        comando("compilar-p /ciclo1.lp main --substituir","Dependência circular entre módulos P")
        comando("compilar-p /escape.lp main --substituir","Módulo fora da área autorizada")
        comando("compilar-p /faltante.lp main --substituir","Módulo não encontrado no BRFS")
        comando("compilar-p /raizerr.lp main --substituir","arquivo /erro.lp")
        comando("executar-app /apps/main.brx","42[NATIVO 101] Encerrado, retorno 0")
        comando("compilar-p /raizfal.lp raizfal","P nativo: código x86 gerado no Furya")
        comando("executar-app /apps/raizfal.brx","P nativo: divisão por zero")
        t.exigir("[NATIVO 102] Encerrado, retorno 1")
        comando("paginas",t.quadros_texto())
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P módulos BRX: importação/deduplicação, ciclo/confinamento/ausência, diagnóstico por arquivo, pacote preservado e execução CPL3.")
