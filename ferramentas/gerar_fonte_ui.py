#!/usr/bin/env python3
"""Gera atlas de cobertura 4-bit/RLE para UI do Furya a partir de fontes OFL locais."""
import argparse
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument("regular",type=Path);ap.add_argument("negrito",type=Path);ap.add_argument("saida",type=Path)
a=ap.parse_args()
dados=[];fontes=[]
for arquivo,tamanho in [(a.regular,15),(a.negrito,30)]:
    fonte=ImageFont.truetype(str(arquivo),tamanho)
    ascent,descent=fonte.getmetrics();glifos=[]
    for code in range(32,256):
        ch=chr(code)
        if code in range(127,160):ch="?"
        left,top,right,bottom=fonte.getbbox(ch,anchor="ls")
        w,h=right-left,bottom-top
        av=max(1,round(fonte.getlength(ch)))
        if w>63 or h>63:raise ValueError("Glifo acima do limite")
        start=len(dados)
        if w and h:
            im=Image.new("L",(w,h));ImageDraw.Draw(im).text((-left,-top),ch,font=fonte,fill=255,anchor="ls")
            px=[(x*15+127)//255 for x in im.getdata()]
            i=0
            while i<len(px):
                k=1
                while i+k<len(px) and k<16 and px[i+k]==px[i]:k+=1
                dados.append(((k-1)<<4)|px[i]);i+=k
        glifos.append((start,w,h,left,top,av))
    fontes.append((ascent,descent,glifos))
with a.saida.open("w",encoding="utf-8") as out:
    out.write("/* Derivado de fonte OFL Cantarell (c) 2009–2019, The Cantarell Authors.\n * Atlas Furya UI, cobertura 4 bits RLE; licença em licencas/Cantarell-OFL.txt. */\n")
    out.write("typedef struct {uint32_t inicio;uint8_t w,h;int8_t x,y;uint8_t av;} glifo_ui;\n")
    out.write("static const uint8_t fonte_ui_ascent[2]={"+",".join(str(x[0]) for x in fontes)+"};\n")
    out.write("static const glifo_ui fonte_ui_glifos[2][224]={\n")
    for _,_,glifos in fontes:
        out.write("{\n")
        for g in glifos:out.write("{"+",".join(map(str,g))+"},\n")
        out.write("},\n")
    out.write("};\nstatic const unsigned char fonte_ui_rle[]=\n")
    for i in range(0,len(dados),80):out.write('"'+''.join("\\x%02x"%x for x in dados[i:i+80])+'"\n')
    out.write(";\n")
