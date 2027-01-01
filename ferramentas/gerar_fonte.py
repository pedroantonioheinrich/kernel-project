from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
font=ImageFont.truetype("/usr/share/fonts/google-noto/NotoSansMono-Regular.ttf",13)
lines=["/* Bitmap 8x18, Latin-1, derivado de Noto Sans Mono (OFL-1.1). */","static const uint8_t fonte_bitmap[224][18] = {"]
for c in range(32,256):
    im=Image.new("L",(8,18),0)
    if c not in range(127,160):
        ImageDraw.Draw(im).text((0,0),chr(c),font=font,fill=255)
    rows=[sum((1<<(7-x)) for x in range(8) if im.getpixel((x,y))>=96) for y in range(18)]
    lines.append("    {"+",".join(f"0x{b:02x}" for b in rows)+"},")
lines.append("};")
Path("nucleo/fonte.inc").write_text("\n".join(lines)+"\n")
