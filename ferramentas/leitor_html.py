"""Redução estática de HTML de leitura. Sem rede, DOM, CSS ou execução."""
import re
from html import escape
from html.parser import HTMLParser
from urllib.parse import urlsplit
SKIP={"script","style","svg","iframe","object","embed","template","noscript","canvas","video","audio","nav","aside","footer","form","select","option","button"}
VOID={"area","base","br","col","embed","hr","img","input","link","meta","param","source","track","wbr"}
SHOW={"title","h1","h2","h3","h4","h5","h6","p","ul","ol","li","pre","code","blockquote","table","tr","td","th","br","hr","a","img","strong","em"}
OCULTAR_CLASSES={"mw-editsection","mw-jump-link","vector-menu","vector-page-toolbar","vector-column-start","vector-column-end","vector-header-container","navbox","mw-indicators"}
def oculto(tag,attrs):
    return tag in SKIP or "hidden" in attrs or str(attrs.get("aria-hidden","")).lower()=="true" or bool(OCULTAR_CLASSES.intersection(str(attrs.get("class") or "").split()))
class Localizar(HTMLParser):
    """Escolhe conteúdo sem executar a página: artigo conhecido > article > main."""
    def __init__(self):
        super().__init__(convert_charrefs=True);self.i=0;self.alvo=None;self.prioridade=0
    def handle_starttag(self,tag,attrs):
        self.i+=1;attrs=dict(attrs)
        if oculto(tag,attrs):return
        id_=str(attrs.get("id") or "").lower();role=str(attrs.get("role") or "").lower()
        prioridade=4 if id_=="mw-content-text" else 3 if tag=="article" or id_ in ("article-body","article-content") else 2 if tag=="main" or role=="main" else 1 if id_=="bodycontent" else 0
        if prioridade>self.prioridade:self.prioridade=prioridade;self.alvo=(self.i,tag)
    def handle_startendtag(self,tag,attrs):self.handle_starttag(tag,attrs)
def endereco(s):
    if not s or len(s)>255 or any(not 33<=ord(c)<=126 for c in s) or "\\" in s:return ""
    try:
        p=urlsplit(s)
        if p.scheme and p.scheme not in ("http","https"):return ""
        if p.username is not None or p.password is not None:return ""
        return s
    except ValueError:return ""
class Leitor(HTMLParser):
    def __init__(self,cap,alvo=None):
        super().__init__(convert_charrefs=True)
        self.cap=cap
        self.out=bytearray(b"<html><body>")
        self.ignorar=[]
        self.abertas=[]
        self.parcial=False
        self.alvo=alvo;self.i=0;self.ativo=alvo is None;self.profundidade=0;self.titulo=False
    def add(self,s):
        b=s.encode("utf-8")
        if len(b)>self.cap-len(self.out)-512:
            self.parcial=True
            return False
        self.out.extend(b);return True
    def handle_starttag(self,tag,attrs):
        self.i+=1
        if self.parcial:return
        if self.alvo:
            if self.i==self.alvo[0]:
                self.ativo=True;self.profundidade=1
            elif self.ativo and tag==self.alvo[1]:self.profundidade+=1
            elif not self.ativo:
                if tag=="title":self.titulo=True;self.add("<title>")
                return
        if self.ignorar:
            if tag==self.ignorar[-1] and tag not in VOID:
                if len(self.ignorar)>=64:self.parcial=True
                else:self.ignorar.append(tag)
            return
        attrs=dict(attrs)
        if oculto(tag,attrs):
            if tag not in VOID:self.ignorar=[tag]
            return
        if tag not in SHOW:return
        campos=[]
        if tag=="a":
            href=endereco(attrs.get("href"))
            if href:campos.append('href="'+escape(href,quote=True)+'"')
        elif tag=="img":
            src=endereco(attrs.get("src") or attrs.get("data-src"))
            if not src:return
            campos.append('src="'+escape(src,quote=True)+'"')
            alt=str(attrs.get("alt") or "Abrir imagem")[:110]
            campos.append('alt="'+escape(alt,quote=True)+'"')
        id_=attrs.get("id")
        if id_ and len(id_)<=47 and all(c.isascii() and (c.isalnum() or c in "_-.") for c in id_):
            campos.append('id="'+escape(id_,quote=True)+'"')
        if len(self.abertas)>=24:self.parcial=True;return
        if self.add("<"+tag+(" "+" ".join(campos) if campos else "")+">") and tag not in VOID:self.abertas.append(tag)
    def handle_startendtag(self,tag,attrs):
        self.handle_starttag(tag,attrs)
        if tag not in VOID:self.handle_endtag(tag)
    def handle_endtag(self,tag):
        if self.alvo:
            if not self.ativo:
                if self.titulo and tag=="title":self.add("</title>");self.titulo=False
                return
            if tag==self.alvo[1]:
                self.profundidade-=1
                if not self.profundidade:self.ativo=False;return
        if self.ignorar:
            if tag==self.ignorar[-1]:self.ignorar.pop()
            return
        if self.parcial or tag not in self.abertas:return
        while self.abertas:
            t=self.abertas.pop()
            if not self.add("</"+t+">"):break
            if t==tag:break
    def handle_data(self,data):
        if (self.ativo or self.titulo) and not self.ignorar and not self.parcial:
            if "pre" not in self.abertas and "code" not in self.abertas:data=re.sub(r"\s+", " ", data)
            # Fatiar por caracteres para não cortar UTF-8 ou entidades escapadas.
            for off in range(0,len(data),256):
                if not self.add(escape(data[off:off+256],quote=False)):break
    def resultado(self):
        for tag in reversed(self.abertas):self.out.extend(("</"+tag+">").encode("ascii"))
        self.out.extend(b"</body></html>")
        assert len(self.out)<=self.cap
        return bytes(self.out),self.parcial
def reduzir(texto,cap=28*1024):
    if cap<512:raise ValueError("Limite de leitor insuficiente")
    l=Localizar();l.feed(texto);l.close()
    p=Leitor(cap,l.alvo);p.feed(texto);p.close();return p.resultado()
