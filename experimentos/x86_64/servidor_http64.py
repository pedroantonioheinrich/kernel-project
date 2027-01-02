#!/usr/bin/env python3
"""Fixture HTTP exclusiva para guestfwd QEMU restrito: stdio, sem abrir socket ou arquivos."""
import sys,time
pedido=b""
while len(pedido)<4096 and b"\r\n\r\n" not in pedido:
    c=sys.stdin.buffer.read(1)
    if not c:break
    pedido+=c
if pedido.startswith(b"GET /prova64 HTTP/1.0\r\n"):
    corpo=b"FURYA-X64 HTTP OK\n"
    cab=(b"HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: "+str(len(corpo)).encode()+b"\r\nConnection: close\r\n\r\n")
    sys.stdout.buffer.write(cab);sys.stdout.buffer.flush()
    time.sleep(.05)
    sys.stdout.buffer.write(corpo);sys.stdout.buffer.flush()
