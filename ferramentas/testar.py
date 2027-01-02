#!/usr/bin/env python3
"""Teste de integração em QEMU, sem rede/discos físicos, com teclado e mouse virtuais."""
import json
import os
import pathlib
import socket
import subprocess
import sys
import time
import tempfile

ISO = pathlib.Path(sys.argv[1]).resolve()
SAIDA = ISO.parent / "diagnostico"
SAIDA.mkdir(exist_ok=True)
SERIAL = SAIDA / "serial.txt"

def aguardar(condicao, limite=12):
    fim = time.monotonic() + limite
    while time.monotonic() < fim:
        if condicao():
            return
        time.sleep(.08)
    raise RuntimeError("Tempo limite de teste.")

def ler_serial():
    try:
        return SERIAL.read_text(encoding="utf-8", errors="replace")
    except FileNotFoundError:
        return ""

def quadros_totais():
    import re
    m=re.search(r"RAM FISICA: (\d+) quadros gerenciados",ler_serial())
    if not m: raise RuntimeError("Contador físico de RAM não encontrado.")
    return int(m.group(1))

def quadros_texto(ocupados=0):
    total=quadros_totais()
    return f"Quadros livres: {total-ocupados} / {total}"

class Monitor:
    def __init__(self, caminho):
        self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.sock.settimeout(4)
        self.sock.connect(caminho)
        self.arq = self.sock.makefile("rwb")
        self.arq.readline()
        self.enviar("qmp_capabilities")
    def enviar(self, nome, args=None):
        self.arq.write((json.dumps({"execute":nome, "arguments":args or {}})+"\n").encode())
        self.arq.flush()
        while True:
            resposta=json.loads(self.arq.readline())
            if "error" in resposta:
                raise RuntimeError(resposta["error"])
            if "return" in resposta:
                return resposta["return"]
    def fechar(self):
        self.arq.close()
        self.sock.close()
    def tecla(self, nome):
        partes=nome.split("+")
        self.enviar("send-key", {"keys":[{"type":"qcode","data":p} for p in partes],"hold-time":35})
        time.sleep(.075)
    def digitar(self, texto):
        especiais={" ":"spc","-":"minus","+":"shift+equal","/":"slash","=":"equal",
                   "*":"shift+8","\n":"ret","(":"shift+9",")":"shift+0","[":"bracket_left","]":"bracket_right","{":"shift+bracket_left","}":"shift+bracket_right","%":"shift+5","&":"shift+7","|":"shift+backslash",";":"semicolon",",":"comma",".":"dot",'"':"shift+apostrophe","<":"shift+comma",">":"shift+dot","!":"shift+1","_":"shift+minus"}
        for c in texto:
            self.tecla(especiais.get(c,c))
    def comando(self, texto):
        self.digitar(texto+"\n")
    def imagem(self, nome):
        time.sleep(.25)
        self.enviar("screendump", {"filename":str(SAIDA/(nome+".ppm"))})
    def mover(self, dx, dy):
        while dx or dy:
            x=max(-60,min(60,dx)); y=max(-60,min(60,dy)); dx-=x;dy-=y
            e=[]
            if x:e.append({"type":"rel","data":{"axis":"x","value":x}})
            if y:e.append({"type":"rel","data":{"axis":"y","value":y}})
            self.enviar("input-send-event",{"events":e})
            time.sleep(.06)
    def botao(self, apertado):
        self.enviar("input-send-event",{"events":[{"type":"btn","data":{"down":apertado,"button":"left"}}]})
        time.sleep(.15)

def exigir(texto):
    aguardar(lambda:texto in ler_serial())
    print("OK",texto)

if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="kernel-br-teste-") as tmp:
        socket_qmp = os.path.join(tmp, "qmp")
        disco = os.path.join(tmp, "disco.img")
        subprocess.run([sys.executable, str(pathlib.Path(__file__).with_name("criar_disco.py")), disco], check=True)
        midia = os.path.join(tmp, "midia.img")
        pacote = ISO.parent / "apps/diario.brx"
        subprocess.run([sys.executable, str(pathlib.Path(__file__).with_name("midia_importacao.py")), str(pacote), midia], check=True)
        corrompida = os.path.join(tmp, "corrompida.img")
        alterada = bytearray(pathlib.Path(midia).read_bytes());alterada[512+24] ^= 1
        pathlib.Path(corrompida).write_bytes(alterada)
        def ligar(midia_caminho=None):
            args=["qemu-system-i386","-drive",f"file={disco},format=raw,if=ide,index=0"]
            if midia_caminho: args.extend(["-drive",f"file={midia_caminho},format=raw,if=ide,index=1,snapshot=on"])
            return subprocess.Popen(args+["-cdrom",str(ISO),"-boot","d","-m","64M","-accel","tcg",
            "-vga","std","-nic","none","-display","none","-serial","file:"+str(SERIAL),
            "-monitor","none","-qmp","unix:"+socket_qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],
            stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        vm=ligar(corrompida)
        q=None
        try:
            aguardar(lambda:os.path.exists(socket_qmp))
            q=Monitor(socket_qmp);exigir("SISTEMA: pronto")
            q.comando("importar");exigir("Checksum BRX inválido")
            q.comando("aplicativos");exigir("Nenhum aplicativo instalado.")
            q.enviar("quit");q.fechar();q=None;vm.communicate(timeout=4)
            if os.path.exists(socket_qmp):os.unlink(socket_qmp)
            SERIAL.unlink(missing_ok=True)
            vm=ligar(midia)
            aguardar(lambda:os.path.exists(socket_qmp))
            q=Monitor(socket_qmp)
            exigir("SISTEMA: pronto")
            exigir("MEMÓRIA: autoteste OK")
            exigir("VÍDEO: 800x600")
            exigir("MOUSE: PS/2 ativo")
            exigir("PROTEÇÃO: paginação e TSS ativos")
            exigir("ARQUIVOS: disco virtual montado")
            q.imagem("01-terminal")
            q.comando("ajuda"); exigir("FURYA BRSH | CATÁLOGO DE COMANDOS"); exigir("AJUDA --CATEGORIAS: consultar grupos.")
            q.comando("imprimir teste"); exigir("\nteste\n")
            q.comando("memoria"); exigir("Heap utilizado:")
            q.comando("tempo"); exigir("Tempo de atividade:")
            q.comando("tarefas"); exigir("Coleta do monitor | execuções:")
            q.comando("historico"); exigir("1  ajuda")
            q.comando("p"); exigir("Linguagem P executada no kernel: 42"); exigir("P: retorno=0")
            q.comando("teclado abnt2"); exigir("Teclado ABNT2 básico")
            q.comando("teclado us"); exigir("Teclado US.")
            q.imagem("02-terminal-programa-p")
            q.tecla("f2"); exigir("JANELA: Editor")
            q.digitar("ola mundo"); q.tecla("f5"); exigir("EDITOR: documento guardado no disco")
            q.tecla("f6"); exigir("EDITOR: documento recuperado"); q.imagem("03-editor")
            q.tecla("f3"); exigir("JANELA: Calculadora")
            q.digitar("12+30\n"); exigir("CALCULADORA: 42");q.imagem("04-calculadora")
            q.tecla("f4"); exigir("JANELA: Monitor");q.imagem("05-monitor")
            q.mover(-330,274);q.botao(True);q.botao(False)
            aguardar(lambda:ler_serial().count("JANELA: Terminal")>=2)
            print("OK mouse abre terminal pela barra de tarefas")
            q.imagem("06-mouse")
            q.comando("pasta programas"); exigir("Pasta criada.")
            q.comando("entrar programas"); exigir("\n/programas\n")
            q.comando("editor soma.lp"); exigir("JANELA: Editor")
            q.digitar('inicio(){inteiro x=19+23;exibir(x);retorne 0;}')
            q.tecla("f7"); exigir("Compilado e iniciado."); exigir("42\n[P 1] Retorno: 0")
            q.imagem("07-linguagem-p")
            q.comando("listar"); exigir("[ARQ]   /programas/soma.lp")
            q.comando("executar soma.lp"); exigir("42\n[P 2] Retorno: 0")
            q.comando("editor falha.lp")
            q.digitar('inicio(){exibir(1/0);retorne 0;}')
            q.tecla("f7"); exigir("Falha: Divisão por zero")
            q.comando("editor ciclo.lp")
            q.digitar('inicio(){inteiro x=0;enquanto(x<100000){x=x+1;}retorne x;}')
            q.tecla("f7"); exigir("[P 4] Compilado e iniciado.")
            q.comando("executar soma.lp"); exigir("42\n[P 5] Retorno: 0")
            q.comando("programas"); exigir("4 | Executando | /programas/ciclo.lp")
            q.comando("parar 4"); exigir("Programa parado.")
            q.comando("entrar /"); q.comando("apagar programas"); exigir("Pasta não vazia")
            q.comando("instalar calculo");exigir("Aplicativo instalado: /apps/calculo.brx")
            q.comando("executar /apps/calculo.brx");exigir("Carregado do disco BRX: calculo");exigir("Calculo C nativo: 42");exigir("[NATIVO 100] Encerrado, retorno 0")
            q.comando("importar");exigir("Aplicativo instalado: /apps/diario.brx")
            q.comando("aplicativos");exigir("[APP]   /apps/diario.brx")
            q.comando("executar /apps/diario.brx");exigir("DIARIO externo: execucao 1");exigir("DIARIO: limites de arquivos verificados.");exigir("[NATIVO 101] Encerrado, retorno 0")
            q.comando("ver /dados-apps/diario/contagem.txt");exigir("\n1\n")
            q.comando("importar");exigir("Aplicativo já instalado")
            q.imagem("21-brx-importado")
            assert "ERRO:" not in ler_serial()
            assert q.enviar("query-status")["running"]
            # Reinicia a VM mantendo somente o disco virtual temporário.
            q.enviar("quit");q.fechar();q=None;vm.communicate(timeout=4)
            if os.path.exists(socket_qmp):os.unlink(socket_qmp)
            SERIAL.unlink(missing_ok=True)
            vm=ligar()
            aguardar(lambda:os.path.exists(socket_qmp));q=Monitor(socket_qmp)
            exigir("SISTEMA: pronto");exigir("ARQUIVOS: disco virtual montado")
            q.comando("ver editor.txt");exigir("\nola mundo\n")
            q.comando("entrar programas");q.comando("ver soma.lp");exigir("inicio(){inteiro x=19+23;exibir(x);retorne 0;}")
            q.comando("executar soma.lp");exigir("42\n[P 1] Retorno: 0")
            q.comando("apagar falha.lp");exigir("Removido.")
            q.comando("ver falha.lp");exigir("Arquivo não encontrado.")
            q.imagem("08-arquivos-reinicio")
            q.tecla("f8");exigir("JANELA: Arquivos");q.imagem("09-explorador")
            q.tecla("ret");exigir("EXPLORADOR: /programas");q.imagem("10-explorador-p")
            q.tecla("ret");exigir("EDITOR: documento recuperado");q.imagem("11-editor-programa")
            q.tecla("f1")
            q.comando("editor invalido.lp");q.digitar('inicio(){exibir(z);}')
            q.tecla("f7");exigir("Compilação P: Variável não declarada")
            q.comando("imprimir sistema ativo");exigir("\nsistema ativo\n")
            q.tecla("f9");exigir("JANELA: Manual");q.imagem("12-manual-inicio")
            q.tecla("right");exigir("MANUAL: 02 | Kernel e sistema")
            q.tecla("pgdn");q.tecla("home")
            q.mover(-352,50);q.botao(True);q.botao(False)
            exigir("MANUAL: 12 | LinguagemP");q.imagem("13-manual-linguagem")
            q.tecla("slash");q.digitar("compilador");q.tecla("ret");exigir("MANUAL: busca encontrada");q.imagem("14-manual-busca")
            q.tecla("esc");q.tecla("f1");q.comando("manual memoria")
            aguardar(lambda:ler_serial().count("MANUAL: busca encontrada")>=2)
            q.imagem("15-manual-termo")
            q.tecla("f1");q.comando("tempo");exigir("Tempo de atividade:")
            q.comando("nativo ola");exigir("Ola! Programa x86 nativo em anel 3.");exigir("[NATIVO 100] Encerrado, retorno 0")
            q.comando("nativo falha");exigir("[NATIVO 101] Falha isolada: vetor 14 código 5")
            q.comando("nativo privilegio");exigir("[NATIVO 102] Falha isolada: vetor 13 código 0")
            q.comando("nativo ponteiro");exigir("PONTEIRO: endereco invalido rejeitado.")
            q.comando("nativo guarda");exigir("[NATIVO 104] Falha isolada: vetor 14 código 6")
            q.comando("nativo codigo");exigir("[NATIVO 105] Falha isolada: vetor 14 código 7")
            q.comando("nativo dupla");exigir("[NATIVO 106] Criado");exigir("[NATIVO 107] Criado")
            q.comando("processos");q.imagem("16-processos-nativos")
            q.tecla("f4");q.imagem("17-monitor-nativos")
            aguardar(lambda:ler_serial().count("ISOLAMENTO: memoria privada intacta.")>=2)
            exigir("[NATIVO 106] Encerrado, retorno 0");exigir("[NATIVO 107] Encerrado, retorno 0")
            q.tecla("f1");q.comando("processos")
            exigir("106 | Finalizado | isolamento | fatias:");exigir("107 | Finalizado | isolamento | fatias:")
            import re
            for pid in (106,107):
                m=re.search(rf"{pid} \| Finalizado \| isolamento \| fatias: (\d+)",ler_serial())
                assert m and int(m.group(1))>0, "Processo sem preempção observada"
            q.imagem("18-processos-final")
            q.tecla("f4");q.imagem("19-monitor-final")
            q.tecla("f1");q.comando("nativo calculo");exigir("Calculo C nativo: 42");exigir("[NATIVO 108] Encerrado, retorno 0")
            q.comando("nativo isolamento");exigir("[NATIVO 109] Criado")
            q.comando("encerrar 109");exigir("[NATIVO 109] Interrompido, código -1")
            q.comando("imprimir sistema sobrevivente");exigir("\nsistema sobrevivente\n")
            q.tecla("f9");q.imagem("20-manual-protecao")
            q.tecla("f1");q.comando("importar");exigir("Mídia BRIM ausente ou inválida")
            q.comando("executar /apps/diario.brx");exigir("DIARIO externo: execucao 2");exigir("[NATIVO 110] Encerrado, retorno 0")
            q.comando("ver /dados-apps/diario/contagem.txt");exigir("\n2\n")
            q.comando("editor /apps/diario.brx");exigir("BRX é executável; use EXECUTAR.")
            q.comando("ver /apps/diario.brx");exigir("Pacote BRX válido")
            q.imagem("22-brx-reinicio")
            q.tecla("f8");q.tecla("backspace");q.tecla("backspace")
            q.tecla("home");q.tecla("up");q.tecla("up");q.tecla("up")
            q.tecla("down");q.tecla("ret");exigir("EXPLORADOR: /apps")
            q.imagem("23-brx-explorador")
            q.tecla("down");q.tecla("ret");exigir("DIARIO externo: execucao 3");exigir("[NATIVO 111] Encerrado, retorno 0")
            print("OK executável externo e dados sobreviveram ao reinício sem mídia")
            q.comando("exemplo funcoes");exigir("Exemplo criado: /exemplo-funcoes.lp");q.imagem("24-p-funcoes")
            q.tecla("f7");exigir("Fatorial de 6: 720");q.imagem("25-p-fatorial")
            q.comando("exemplo vetores");exigir("Exemplo criado: /exemplo-vetores.lp");q.imagem("26-p-vetores")
            q.tecla("f7");exigir("Soma do vetor: 15")
            q.comando("exemplo textos");exigir("Exemplo criado: /exemplo-textos.lp")
            q.tecla("f7");exigir("Bem-vindo ao P!")
            q.comando("editor /cursor.txt");q.digitar("ac");q.tecla("left");q.digitar("b")
            q.tecla("f5");q.tecla("f1");q.comando("ver /cursor.txt");exigir("\nabc\n")
            q.comando("editor /cursor.txt");q.tecla("home");q.tecla("delete")
            q.tecla("f5");q.tecla("f1");q.comando("ver /cursor.txt");exigir("\nbc\n")
            q.comando("editor /erro-vetor.lp");q.digitar("inicio(){inteiro v[2];exibir(v[2]);}")
            q.tecla("f7");exigir("Falha: Índice fora do vetor (linha ");q.imagem("27-p-erro")
            q.comando("imprimir compilador ativo");exigir("\ncompilador ativo\n")
            assert "ERRO:" not in ler_serial()
            assert q.enviar("query-status")["running"]
            print("Todos os testes de integração passaram. Capturas:",SAIDA)
        except Exception:
            print("LOG SERIAL:\n"+ler_serial(),file=sys.stderr)
            raise
        finally:
            if q:
                try:q.enviar("quit")
                except Exception:pass
                q.fechar()
            if vm.poll() is None:vm.terminate()
            try:vm.communicate(timeout=4)
            except subprocess.TimeoutExpired:vm.kill();vm.communicate()
