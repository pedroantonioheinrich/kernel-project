#!/usr/bin/env python3
"""BRSH: scripts estruturados cooperativos, teste, cálculo, validação e limite."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-controle-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "fluxo.brs":"""variaveis I=0 SUM=0
enquanto testar $I -LT 5
    calcular I + 1
    se testar $I -EQ 2
        continue
    senao
        se testar $I -EQ 4
            pare
        fim-se
    fim-se
    calcular SUM + $I
fim-enquanto
imprimir total=$SUM
se testar -F /ausente
    imprimir JAMAISEXECUTAR
senao
    imprimir senao-ok
fim-se
se testar abc = abc
    imprimir igual-ok
fim-se
executar /ret.lp
se aguardar $!
    imprimir JAMAISEXECUTAR
senao
    imprimir status-real-falso
fim-se
imprimir acabou
""",
      "erro.brs":"imprimir JAMAISEXECUTAR\nse testar 1 = 1\n    imprimir JAMAISEXECUTAR\nfim-enquanto\n",
      "infinito.brs":"enquanto testar 1 = 1\nfim-enquanto\n",
      "ret.lp":"inicio(){esperar(1000);retorne 7;}",
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_text(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(s,esperado):
            antes=len(t.ler_serial())
            for ch in s:
                if ch=="$":q.tecla("shift+4")
                elif ch=="?":q.tecla("shift+slash")
                else:q.digitar(ch)
            q.tecla("ret");t.aguardar(lambda:esperado in t.ler_serial()[antes:]);print("OK",esperado)
        for nome in fontes:
            dest=nome.replace(".brs",".brsh")
            comando(f"fatcopiar /{nome} /{dest}",f"FAT: copiado para /{dest}")
        comando("rodar-script /erro.brsh","Sintaxe inválida na linha 4. Script não executado.")
        comando("rodar-script /fluxo.brsh","\nacabou\n")
        t.exigir("\ntotal=4\n");t.exigir("\nsenao-ok\n");t.exigir("\nigual-ok\n");t.exigir("\nstatus-real-falso\n")
        t.exigir("BRSH: script finalizado, status 0.")
        assert "JAMAISEXECUTAR" not in t.ler_serial()
        q.imagem("146-brsh-controle")
        comando("testar -f /ret.lp","brsh> testar -f /ret.lp");comando("imprimir $?","\n0\n")
        comando("testar -d /ret.lp","brsh> testar -d /ret.lp");comando("imprimir $?","\n1\n")
        comando("variaveis limite=2147483647","brsh> variaveis limite=2147483647")
        comando("calcular limite + 1","CALCULAR: resultado fora do limite.");comando("imprimir $limite","\n2147483647\n")
        q.comando("rodar-script /infinito.brsh");t.aguardar(lambda:"limite de 4096 passos" in t.ler_serial(),limite=90)
        t.exigir("BRSH: script finalizado, status 2.")
        comando("imprimir sistema ativo","\nsistema ativo\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH controle: SE/SENAO, ENQUANTO, pare/continue, status real, pré-validação, cálculo e orçamento 4096.")
