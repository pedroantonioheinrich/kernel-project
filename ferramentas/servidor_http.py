#!/usr/bin/env python3
"""Servidor HTTP de laboratório: execução por conexão QEMU guestfwd, sem sockets do host.
Não interpreta comandos, não abre arquivos, não aceita destinos externos."""
import os, signal, time
signal.alarm(6)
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
    if b"\r\n\r\n" not in dados:
        status=b"400 Bad Request";corpo=b"Pedido incompleto.\n"
    elif linha==b"GET / HTTP/1.0":
        status=b"200 OK";corpo=b"Ola! Esta resposta HTTP chegou por TCP ao Furya OS.\n"
    elif linha==b"GET /longo HTTP/1.0":
        status=b"200 OK";corpo=b"Resposta TCP em varios segmentos.\n"+b"0123456789"*140+b"\nFim.\n"
    else:
        status=b"404 Not Found";corpo=b"Pagina de laboratorio inexistente.\n"
    cab=b"HTTP/1.0 "+status+b"\r\nContent-Type: text/plain\r\nContent-Length: "+str(len(corpo)).encode("ascii")+b"\r\nConnection: close\r\n\r\n"
    # Fraciona escrita para testar a recepção em vários segmentos.
    escrever(cab[:17]);time.sleep(0.04);escrever(cab[17:])
    for off in range(0,len(corpo),400):
        time.sleep(0.04);escrever(corpo[off:off+400])
except (BrokenPipeError, ConnectionResetError, OSError):
    pass
