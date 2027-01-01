#!/usr/bin/env python3
"""Valida conversão RTC contra datetime UTC, sob UBSan por trap."""
import ctypes as c
import datetime as dt
import pathlib
import sys
f=c.CDLL(str(pathlib.Path(sys.argv[1]).resolve())).tempo_rtc64
f.argtypes=[c.c_void_p]
f.restype=c.c_uint64
def testar(v):
    b=(c.c_ubyte*8)(*v)
    return f(b)
def epoch(y,m,d,h=0,mi=0,s=0):
    return int(dt.datetime(y,m,d,h,mi,s,tzinfo=dt.timezone.utc).timestamp())
for v,e in [
    ([0,0,0,1,1,0x70,0x19,2],0),
    ([0x59,0x59,0x23,0x29,2,0x24,0x20,2],epoch(2024,2,29,23,59,59)),
    ([0,0,0x12,1,1,0x27,0x20,0],epoch(2027,1,1)),
    ([0,0,0x92,1,1,0x27,0x20,0],epoch(2027,1,1,12)),
    ([17,42,23,31,12,99,20,6],epoch(2099,12,31,23,42,17)),
]:
    assert testar(v)==e,(v,testar(v),e)
print("OK 5 conversões UTC: BCD/binário, 12/24h, ano bissexto")
for v in ([0,0,0,0,1,0x27,0x20,2],[0,0,0,0x29,2,0x27,0x20,2],
          [0x6a,0,0,1,1,0x27,0x20,2],[0,0,0,1,0x13,0x27,0x20,2],
          [0,0,0x80,1,1,0x27,0x20,2],[0,0,0,1,1,0x69,0x19,2]):
    assert testar(v)==2**64-1,v
print("OK 6 datas/BCD/horas/anos inválidos rejeitados")
