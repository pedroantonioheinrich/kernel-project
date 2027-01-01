#!/usr/bin/env python3
"""Furya Code: sugestões locais e diagnóstico real, sem salvar ou executar."""
import os,pathlib,subprocess,sys,tempfile
import testar as t
root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="teste-ide-diag-") as tmp:
    pasta=pathlib.Path(tmp);disco=pasta/"disco.img";qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    subprocess.run([sys.executable,str(root/"criar_disco.py"),str(disco)],check=True)
    vm=subprocess.Popen(["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0","-cdrom",str(t.ISO),"-boot","d","-m","64M","-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),"-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp);t.exigir("SISTEMA: pronto")
        q.comando("editor /completar.lp");t.exigir("JANELA: Editor")
        q.digitar("inicio(){\ninteiro contador=42;\nexibir(cont")
        q.tecla("ctrl+spc");q.imagem("98-furya-code-sugestoes")
        q.tecla("ret");t.exigir("EDITOR: sugestao aplicada contador")
        q.digitar(");retorne 0;}")
        q.tecla("ctrl+j");t.exigir("EDITOR: verificacao P sem erros");q.imagem("99-furya-code-sem-erros")
        assert "Compilado e iniciado." not in t.ler_serial()
        q.tecla("f7");t.exigir("42\n[P 1] Retorno: 0")
        q.comando("editor /diagnostico.lp");q.digitar("inicio(){\nexibir(z);\n}")
        q.tecla("ctrl+j");t.exigir("EDITOR: diagnostico P: Variável não declarada");q.imagem("100-furya-code-problemas")
        q.tecla("f1");q.comando("ver /diagnostico.lp");t.exigir("Arquivo não encontrado.")
        q.comando("editor /diagnostico.lp");q.tecla("f7");t.exigir("Compilação P: Variável não declarada")
        q.comando("imprimir compilador ativo");t.exigir("\ncompilador ativo\n")
        q.comando("ver /completar.lp");t.exigir("exibir(contador);retorne 0;}")
        assert q.enviar("query-status")["running"]
    except Exception:print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
    print("OK Furya Code: sugestão local, compilação sem salvar/executar, diagnóstico P real, execução compatível e recuperação após erro.")
