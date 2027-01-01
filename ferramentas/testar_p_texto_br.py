#!/usr/bin/env python3
"""Biblioteca de texto P: acentos PT-BR, partes, repetição e aparar."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-texto-br-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","BRSH",str(fat),"32768"],check=True)
    fontes={
      "texto.lp":"""inicio(){
    cadeia s=aparar_texto("  ação café  ");
    se(comeca_com(s,"ação")&&termina_com(s,"café")&&contar_partes("um||três|","|")==4){
        exibir(maiusculo(s));exibir(" / ");exibir(parte_texto("um|dois|três","|",1));exibir(" / ");exibir(repetir_texto("ç",3));retorne 0;
    }
    retorne 1;
}""",
      "bad.lp":'inicio(){exibir(parte_texto("a","x",1));}',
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
            comando(f"fatcopiar /{nome} /{nome}",f"FAT: copiado para /{nome}")
        q.comando("p /texto.lp");t.exigir("AÇÃO CAFÉ / dois / ççç");t.exigir("[P 1] Retorno: 0");q.imagem("227-p-texto-br")
        q.comando("p /bad.lp");t.exigir("Índice de parte fora do texto")
        q.comando("imprimir vm ativa");t.exigir("\nvm ativa\n")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P texto brasileiro: acentos UTF-8, aparar, prefixo/sufixo, partes, repetição, falha e recuperação.")
