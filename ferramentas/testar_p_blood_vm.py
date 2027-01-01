#!/usr/bin/env python3
"""Blood tests nativos: serviços simulados, GC, falha bloqueia inicio e nenhum acesso real."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-p-blood-vm-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";fat=pasta/"fat.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    subprocess.run(["mkfs.fat","-C","-F","16","-s","4","-n","PBLOOD",str(fat),"32768"],check=True)
    avancado=root.parent/"programas/p/avancado"
    # A VM também reserva o alias de tipo 'texto'; o exemplo original usa
    # esse identificador como variável. Adaptar apenas a fixture descartável.
    fonte=(avancado/"blood.lp").read_text().replace("cadeia texto =","cadeia conteudo =").replace("iguais(texto,","iguais(conteudo,")
    fontes={
      "blood.lp":fonte,
      "bfalha.lp":(avancado/"blood_erro.lp").read_text(),
      "bfora.lp":(avancado/"blood_fora.lp").read_text(),
      "binput.lp":'blood test proibido{inteiro x;ler(x);afirmar(1);}blood test depois{afirmar(1);}inicio(){exibir("NAO EXECUTAR CONSOLE");}',
    }
    for nome,fonte in fontes.items():
        arq=pasta/nome;arq.write_text(fonte);subprocess.run(["mcopy","-i",str(fat),str(arq),"::/"+nome.upper()],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-drive",f"file={fat},format=raw,if=ide,index=1,snapshot=on","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        for nome in fontes:
            q.comando(f"fatcopiar /{nome} /{nome}");t.exigir("FAT: copiado para /"+nome)
        q.comando("executar /blood.lp")
        t.exigir("BLOOD TEST [PASSOU]: servicos_controlados")
        t.exigir("BLOOD TEST [PASSOU]: provedores_limpos")
        t.exigir("Blood tests: 2 passaram, 0 falharam.")
        t.exigir("P APOS TESTES");t.exigir("[P 1] Retorno: 0")
        q.imagem("138-p-blood-vm")
        q.comando("ver /dados-p/blood.lp/nao_gravar.txt");t.exigir("Arquivo não encontrado.")
        q.comando("executar /bfalha.lp");t.exigir("BLOOD ASSERT: falha intencional")
        t.exigir("BLOOD TEST [FALHOU]: falha_controlada");t.exigir("[P 2] Inicio bloqueado por testes; Retorno: 1")
        assert "NAO EXECUTAR MAIN" not in t.ler_serial()
        q.comando("executar /bfora.lp");t.exigir("Compilação P: BLOOD001")
        q.comando("executar /binput.lp");t.exigir("Blood test não lê console real");t.exigir("BLOOD TEST [PASSOU]: depois")
        t.exigir("[P 3] Inicio bloqueado por testes; Retorno: 1")
        assert "Entrada solicitada." not in t.ler_serial() and "NAO EXECUTAR CONSOLE" not in t.ler_serial()
        q.comando("exemplo testes");t.exigir("Exemplo criado: /exemplo-testes.lp")
        q.tecla("ctrl+j");t.exigir("EDITOR: verificacao P sem erros");q.imagem("139-p-blood-editor")
        q.tecla("f7");t.exigir("[P 4] Retorno: 0")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK P blood VM: provedores sem FS/rede/console real, limpeza, falhas e bloqueio de inicio.")
