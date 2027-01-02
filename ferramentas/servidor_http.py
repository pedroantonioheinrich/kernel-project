#!/usr/bin/env python3
"""Servidor HTTP de laboratório: execução por conexão QEMU guestfwd, sem portas de escuta no host.
A opção --internet ativa somente leitura pública pelo gateway seguro."""
import os, signal, time, sys
from urllib.parse import unquote, unquote_plus
import gateway_web
internet = sys.argv[1:] == ["--internet"]
prazo_processo=time.monotonic()+(12 if internet else 6)
signal.alarm(12 if internet else 6)
def escrever(dados):
    while dados:
        n=os.write(1,dados)
        dados=dados[n:]
try:
    dados=b""
    while b"\r\n\r\n" not in dados and len(dados)<1024:
        bloco=os.read(0, min(256,1024-len(dados)))
        if not bloco: break
        dados+=bloco
    linha=dados.split(b"\r\n",1)[0]
    tipo=b"text/plain";extra=b""
    if b"\r\n\r\n" not in dados:
        status=b"400 Bad Request";corpo=b"Pedido incompleto.\n"
    elif (linha.startswith(b"GET /abrir?url=") or linha.startswith(b"GET /ler?url=")) and linha.endswith(b" HTTP/1.0"):
        if not internet:
            status=b"403 Forbidden";corpo="Acesso externo desativado. Inicie o Furya OS com REDE=2 ou REDE=3.".encode()
        else:
            try:
                leitura=linha.startswith(b"GET /ler?url=")
                prefixo=b"GET /ler?url=" if leitura else b"GET /abrir?url="
                endereco=unquote(linha[len(prefixo):-len(b" HTTP/1.0")].decode("ascii"),errors="strict")
                # Reservar 1,5 s do watchdog externo para devolver HTTP 504/resultado.
                tempo=min(gateway_web.PRAZO_FETCH,prazo_processo-time.monotonic()-1.5)
                status,tipo,corpo,extra=gateway_web.resposta_limitada(endereco,leitura,tempo)
            except (ValueError,UnicodeError):
                status=b"400 Bad Request";corpo=b"Endereco invalido."
    elif linha==b"GET / HTTP/1.0":
        status=b"200 OK";corpo=b"Ola! Esta resposta HTTP chegou por TCP ao Furya OS.\n"
    elif linha==b"GET /longo HTTP/1.0":
        status=b"200 OK";corpo=b"Resposta TCP em varios segmentos.\n"+b"0123456789"*140+b"\nFim.\n"
    elif linha==b"GET /lento-p HTTP/1.0":
        time.sleep(4)
        status=b"200 OK";corpo=b"Solicitacao P longa concluida."
    elif linha==b"GET /fila-lenta HTTP/1.0":
        time.sleep(4)
        status=b"200 OK";tipo=b"text/html";corpo=b'<html><head><title>Fila lenta</title></head><body><h1>Fila lenta</h1></body></html>'
    elif linha==b"GET /lento HTTP/1.0":
        time.sleep(0.8)
        status=b"200 OK";tipo=b"text/html";corpo=b'<html><head><title>Pagina lenta</title></head><body><h1>Pagina lenta</h1><a href="/web">Inicio</a></body></html>'
    elif linha==b"GET /grande HTTP/1.0":
        status=b"200 OK";tipo=b"text/html";corpo=b"<html><head><title>Documento grande</title></head><body>"+b"<p>Linha de teste da recepcao TCP ampliada.</p>"*200+b"</body></html>"
    elif linha==b"GET /galeria HTTP/1.0":
        status=b"200 OK";tipo=b"text/html";corpo=b'<html><head><title>Galeria Furya</title></head><body><h1>Galeria de imagens</h1><img alt="Marca Furya" src="/furya.ppm"><a href="/imagem-ruim">Imagem invalida</a></body></html>'
    elif linha==b"GET /furya.ppm HTTP/1.0":
        w,h=96,64
        pixels=bytearray()
        for y in range(h):
            for x in range(w):
                marca=(20<=x<29 and 14<=y<51) or (20<=x<74 and 14<=y<23) or (20<=x<59 and 30<=y<38)
                pixels.extend((95,241,190) if marca else (10+x//4,20+y//3,31+x//5))
        status=b"200 OK";tipo=b"image/x-portable-pixmap";corpo=b"P6\n96 64\n255\n"+pixels
    elif linha==b"GET /paleta.bmp HTTP/1.0":
        import struct
        w,h=160,120
        pal=b"".join(bytes((i,(i*2)%256,255-i,0)) for i in range(256))
        pixels=bytes((x+y)%256 for y in range(h) for x in range(w))
        off=54+len(pal);tam=off+len(pixels)
        corpo=struct.pack("<2sIHHI",b"BM",tam,0,0,off)+struct.pack("<IiiHHIIiiII",40,w,h,1,8,0,len(pixels),0,0,256,256)+pal+pixels
        status=b"200 OK";tipo=b"image/bmp"
    elif linha==b"GET /imagem-ruim HTTP/1.0":
        status=b"200 OK";tipo=b"image/x-portable-pixmap";corpo=b"P6\n9999 9999\n255\n\x00"
    elif linha==b"GET /json HTTP/1.0":
        status=b"200 OK";tipo=b"application/json";corpo=b'{"nome":"Furya","itens":[10,20,42]}'
    elif linha==b"GET /secoes HTTP/1.0":
        status=b"200 OK";tipo=b"text/html";corpo=("<html><head><title>Seções Furya</title></head><body><h1>Índice</h1><a href=\"#capitulo\">Abrir capítulo</a><a href=\"#ausente\">Seção ausente</a><a href=\"/secoes2#destino\">Outro documento</a>"+"<p>Introdução com conteúdo antes da seção.</p>"*12+"<h2 id=\"capitulo\">Capítulo destacado</h2><p>"+"ação e sessão "*12+"</p><a href=\"#\">Voltar ao topo</a></body></html>").encode("utf-8")
    elif linha==b"GET /secoes2 HTTP/1.0":
        status=b"200 OK";tipo=b"text/html";corpo=("<html><head><title>Seções adicionais</title></head><body><h1>Outro índice</h1>"+"<p>Antes do alvo.</p>"*9+"<a name=\"destino\"></a><h2>Destino verificado</h2><a href=\"/secoes#capitulo\">Voltar ao capítulo</a></body></html>").encode("utf-8")
    elif linha==b"GET /web HTTP/1.0":
        status=b"200 OK";tipo=b"text/html";corpo=b"""<!doctype html><html><head><title>Furya Web</title><style>hidden</style></head><body><h1>Furya Web</h1><p>Uma nova maneira de explorar o Furya OS.</p><p>Esta pagina veio de um servidor HTTP real pela rede virtual.</p><h2>Explore</h2><a href="/guia">Guia de navegacao</a><a href="/sobre">Sobre o sistema</a><a href="/longo">Documento de texto</a><a href="/erro">Pagina de erro</a><a href="/redirecionar">Redirecionamento</a><script>NAO_RENDERIZAR_SCRIPT</script></body></html>"""
    elif linha==b"GET /consulta HTTP/1.0":
        status=b"200 OK";tipo=b"text/html";corpo=b'<html><head><title>Consulta Furya</title></head><body><h1>Consulta local</h1><form action="/resultado" method="get"><input name="q" type="search"><button type="submit">Buscar</button></form><form method="post" action="/resultado"><input name="segredo" type="password"></form><a href="/web">Inicio</a></body></html>'
    elif linha.startswith(b"GET /resultado?q=") and linha.endswith(b" HTTP/1.0"):
        status=b"200 OK";tipo=b"text/plain";corpo=("Resultado: "+unquote_plus(linha[len(b"GET /resultado?q="):-len(b" HTTP/1.0")].decode("ascii"))).encode()
    elif linha==b"GET /guia HTTP/1.0":
        status=b"200 OK";tipo=b"text/html";corpo=b"""<html><head><title>Guia Furya</title></head><body><h1>Guia Furya</h1><p>Navegue com o mouse ou Tab e Enter.</p><p>F6 abre o campo de endereco, F5 atualiza. Backspace volta.</p><a href="/web">Inicio</a><a href="/sobre">Conheca o sistema</a></body></html>"""
    elif linha==b"GET /sobre HTTP/1.0":
        status=b"200 OK";tipo=b"text/html";corpo=b"""<html><head><title>Sobre o Furya OS</title></head><body><h1>Sobre o Furya OS</h1><p>Sistema independente em C e Assembly x86, com interface em portugues &amp; aplicativos nativos.</p><a href="/web">Voltar ao inicio</a></body></html>"""
    elif linha==b"GET /redirecionar HTTP/1.0":
        status=b"302 Found";corpo=b"Redirecionando.";extra=b"Location: /sobre\r\n"
    else:
        status=b"404 Not Found";corpo=b"Pagina de laboratorio inexistente.\n"
    cab=b"HTTP/1.0 "+status+b"\r\nContent-Type: "+tipo+b"\r\n"+extra+b"Content-Length: "+str(len(corpo)).encode("ascii")+b"\r\nConnection: close\r\n\r\n"
    # Fraciona escrita para testar a recepção em vários segmentos.
    escrever(cab[:17]);time.sleep(0.04);escrever(cab[17:])
    for off in range(0,len(corpo),400):
        if not internet: time.sleep(0.04)
        escrever(corpo[off:off+400])
except (BrokenPipeError, ConnectionResetError, OSError):
    pass
