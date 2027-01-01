#!/usr/bin/env python3
"""Scrollback BRSH com buffer circular, navegação e retorno ao vivo."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-rolagem-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={"rolar.brs":"""variaveis I=0
enquanto testar $I -LT 300
    imprimir linha-$I
    calcular I + 1
fim-enquanto
imprimir fim-da-saida
"""}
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
        comando("fatcopiar /rolar.brs /rolar.brsh","FAT: copiado para /rolar.brsh")
        q.comando("rodar-script /rolar.brsh")
        t.aguardar(lambda:"BRSH: script finalizado, status 0." in t.ler_serial(),limite=90)
        t.exigir("\nlinha-299\n");t.exigir("\nfim-da-saida\n")
        q.imagem("216-brsh-rolagem-live")
        for _ in range(20):q.tecla("ctrl+pgup")
        t.exigir("BRSH: saída antiga");q.imagem("217-brsh-rolagem-antiga")
        for _ in range(20):q.tecla("ctrl+pgdn")
        t.exigir("BRSH: saída ao vivo")
        q.tecla("ctrl+pgup");q.comando("imprimir retomado");t.exigir("\nretomado\n")
        q.comando("limpar");antes=len(t.ler_serial());q.tecla("ctrl+pgup")
        t.aguardar(lambda:"BRSH: saída ao vivo" in t.ler_serial()[antes:])
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH scrollback: 300 linhas reais, navegação anterior/ao vivo, buffer limitado e LIMPAR.")
