#!/usr/bin/env python3
"""Perfis explícitos de apelidos BRSH e limpeza do histórico."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-brsh-perfil-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        def comando(cmd,esperado):
            antes=len(t.ler_serial())
            especiais={"$":"shift+4","?":"shift+slash",":":"shift+semicolon","'":"apostrophe"}
            for c in cmd:
                if c in especiais:q.tecla(especiais[c])
                elif "A"<=c<="Z":q.tecla("shift+"+c.lower())
                else:q.digitar(c)
            q.tecla("ret");t.aguardar(lambda:esperado in t.ler_serial()[antes:]);print("OK",esperado)
        comando("apelido","Nenhum apelido pessoal")
        comando("apelido diga imprimir","Apelido definido: diga -> IMPRIMIR")
        comando("apelido pasta-atual mostrar-dir","Apelido definido: pasta-atual -> MOSTRAR-DIR")
        comando("apelido --salvar /perfil.txt","Perfil de apelidos salvo.")
        comando("remover-apelido diga","Apelido removido.")
        comando("apelido --carregar /perfil.txt","Perfil de apelidos carregado.")
        comando("diga perfil ativo","\nperfil ativo\n")
        comando("imprimir invalido > /outro.txt","")
        comando("apelido --salvar /outro.txt","Destino já existe e não é um perfil válido")
        comando("ver /outro.txt","\ninvalido\n")
        comando("imprimir diga=listar >> /perfil.txt","")
        comando("apelido --carregar /perfil.txt","Perfil inválido; atalhos atuais preservados.")
        comando("diga preservado","\npreservado\n")
        comando("apelido --salvar /novo.txt","Perfil de apelidos salvo.")
        comando("apelido --carregar /novo.txt","Perfil de apelidos carregado.")
        q.imagem("212-brsh-perfil")
        comando("imprimir registro anterior","\nregistro anterior\n")
        comando("historico --limpar","Histórico da sessão limpo.")
        antes=len(t.ler_serial());q.comando("historico")
        t.exigir("1  historico")
        assert "registro anterior" not in t.ler_serial()[antes:]
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK BRSH perfis de atalhos: exportar/importar, rejeitar destino arbitrário e duplicado, preservar estado e limpar histórico.")
