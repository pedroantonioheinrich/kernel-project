#!/usr/bin/env python3
"""DNS/TCP sintético em stdio por guestfwd, sem resolver host/internet."""
import sys,struct
def ler(n):
    b=b""
    while len(b)<n:
        parte=sys.stdin.buffer.read(n-len(b))
        if not parte:break
        b+=parte
    return b
head=ler(2)
if len(head)==2:
    n=struct.unpack(">H",head)[0]
    if 12<=n<=512:
        q=ler(n)
        question=b"\x04demo\x05furya\x04test\0\0\x01\0\x01"
        if len(q)==n and q[2:12]==b"\x01\0\0\x01\0\0\0\0\0\0" and q[12:]==question:
            resp=q[:2]+b"\x81\x80\0\x01\0\x01\0\0\0\0"+question+b"\xc0\x0c\0\x01\0\x01\0\0\0\x3c\0\x04\x0a\0\x02\x64"
            sys.stdout.buffer.write(struct.pack(">H",len(resp))+resp);sys.stdout.buffer.flush()
