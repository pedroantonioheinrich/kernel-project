"""Gateway de leitura pública do Furya Web. Sem proxy genérico, cookies ou credenciais."""
import io
import math
import codecs
import http.client
import ipaddress
import re
import socket
import ssl
import zlib
import json
import pathlib
import struct
import signal
import subprocess
import sys
import leitor_html
from urllib.parse import urlsplit, urlunsplit, urljoin

MAX_URL = 255
MAX_CORPO = 28 * 1024
MAX_IMAGEM_ORIG = 1024 * 1024
MAX_HTML_ORIG = 1024 * 1024
MAX_COMP = MAX_HTML_ORIG + 64 * 1024
TIPOS_JSON = ("application/json", "application/problem+json")
TIPOS_IMAGEM = ("image/png", "image/jpeg", "image/webp", "image/gif", "image/bmp")
TIMEOUT = 5
PRAZO_FETCH = 9.0
LIMITES_WORKER = (64,128,MAX_CORPO,768)
CAB_WORKER = struct.Struct('!4H')

class Bloqueado(ValueError):
    pass

class CompressaoGrande(Bloqueado):
    pass

def validar(url):
    if not isinstance(url, str) or not 0 < len(url) <= MAX_URL:
        raise Bloqueado("Endereço muito longo ou vazio.")
    if any(not 33 <= ord(c) <= 126 for c in url) or "\\" in url:
        raise Bloqueado("Caracteres inválidos no endereço.")
    p = urlsplit(url)
    if p.scheme not in ("http", "https") or not p.hostname or p.username is not None or p.password is not None:
        raise Bloqueado("Somente endereços HTTP/HTTPS públicos, sem credenciais.")
    if not re.fullmatch(r"[A-Za-z0-9.-]+", p.hostname) or p.hostname.endswith("."):
        raise Bloqueado("Nome de servidor inválido.")
    porta = 443 if p.scheme == "https" else 80
    if p.port not in (None, porta) or p.netloc.lower() not in (p.hostname, f"{p.hostname}:{porta}"):
        raise Bloqueado("Somente portas HTTP/HTTPS padrão.")
    destino = (p.path or "/") + ("?" + p.query if p.query else "")
    canon = urlunsplit((p.scheme, p.hostname, p.path or "/", p.query, ""))
    if len(canon) > MAX_URL:
        raise Bloqueado("Endereço muito longo.")
    return p.scheme, p.hostname, porta, destino, canon

def ip_publico(ip):
    a = ipaddress.ip_address(ip)
    return a.is_global and not (a.is_multicast or a.is_reserved or a.is_unspecified or a.is_loopback or a.is_link_local)

def resolver(host, porta):
    # Recusar todo conjunto misto, inclusive quando a primeira resposta for pública.
    ips = list(dict.fromkeys(x[4][0] for x in socket.getaddrinfo(host, porta, socket.AF_INET, socket.SOCK_STREAM)))
    if not ips or not all(ip_publico(i) for i in ips):
        raise Bloqueado("Destino privado, reservado ou não público bloqueado.")
    return ips[0]

class HTTPSFixado(http.client.HTTPConnection):
    def __init__(self, ip, porta, host):
        super().__init__(ip, porta, timeout=TIMEOUT)
        self.host_certificado = host
    def connect(self):
        super().connect()
        try:
            self.sock = ssl.create_default_context().wrap_socket(self.sock, server_hostname=self.host_certificado)
        except BaseException:
            self.close()
            raise

def imagem_ppm(dados):
    # Decodificação opcional no host. A VM recebe apenas PPM P6 pequeno,
    # sem metadados, animação, SVG, scripts ou formato comprimido.
    if not dados or len(dados)>MAX_IMAGEM_ORIG:
        raise Bloqueado("Imagem acima do limite de transferência.")
    try:
        from PIL import Image
    except ImportError as exc:
        raise Bloqueado("Decodificador de imagens indisponível no host.") from exc
    try:
        with Image.open(io.BytesIO(dados), formats=["PNG","JPEG","WEBP","GIF","BMP"]) as im:
            w,h=im.size
            if not 0<w<=2048 or not 0<h<=2048 or w*h>4_000_000:
                raise Bloqueado("Imagem acima do limite de pixels.")
            # Apenas o primeiro quadro. Transparência composta sobre branco.
            rgba=im.convert("RGBA")
            rgba.thumbnail((112,80))
            fundo=Image.new("RGB",rgba.size,"white")
            fundo.paste(rgba,mask=rgba.getchannel("A"))
            w,h=fundo.size
            corpo=f"P6\n{w} {h}\n255\n".encode("ascii")+fundo.tobytes()
            if len(corpo)>MAX_CORPO:raise Bloqueado("Imagem convertida acima do limite.")
            return corpo
    except (OSError, ValueError, Image.DecompressionBombError) as exc:
        raise Bloqueado("Imagem pública inválida ou não suportada.") from exc

def imagem_publica(dados):
    """PPM pequeno ou BMP indexado de até 26.880 pixels, sem metadados."""
    if not dados or len(dados)>MAX_IMAGEM_ORIG:raise Bloqueado("Imagem acima do limite de transferência.")
    try:from PIL import Image
    except ImportError as exc:raise Bloqueado("Decodificador de imagens indisponível no host.") from exc
    try:
        with Image.open(io.BytesIO(dados),formats=["PNG","JPEG","WEBP","GIF","BMP"]) as im:
            w,h=im.size
            if not 0<w<=2048 or not 0<h<=2048 or w*h>4_000_000:raise Bloqueado("Imagem acima do limite de pixels.")
            if w<=112 and h<=80:
                return "image/x-portable-pixmap",imagem_ppm(dados)
            rgba=im.convert("RGBA");rgba.thumbnail((224,224))
            w,h=rgba.size
            escala=min(1,math.sqrt(26500/(w*h)))
            if escala<1:rgba=rgba.resize((max(1,int(w*escala)),max(1,int(h*escala))),Image.Resampling.LANCZOS)
            w,h=rgba.size
            while 1078+((w+3)&~3)*h>MAX_CORPO:
                h=max(1,h-1);w=max(1,round(rgba.width*h/rgba.height))
            if (w,h)!=rgba.size:rgba=rgba.resize((w,h),Image.Resampling.LANCZOS)
            fundo=Image.new("RGB",rgba.size,"white");fundo.paste(rgba,mask=rgba.getchannel("A"))
            indexada=fundo.quantize(colors=256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.FLOYDSTEINBERG)
            b=io.BytesIO();indexada.save(b,format="BMP");corpo=b.getvalue()
            if len(corpo)>MAX_CORPO or w*h>26880:raise Bloqueado("Imagem indexada acima do limite.")
            return "image/bmp",corpo
    except (OSError,ValueError,Image.DecompressionBombError) as exc:
        raise Bloqueado("Imagem pública inválida ou não suportada.") from exc

def ler_corpo(r,limite):
    codificacao=(r.getheader("Content-Encoding","identity") or "identity").strip().lower()
    if codificacao=="identity":return r.read(limite+1)
    if codificacao not in ("gzip","deflate"):
        raise Bloqueado("Compressão HTTP não suportada.")
    # O host descomprime até 1 MiB de saída, nunca entrega compressão à VM.
    # Fluxos incompletos, múltiplos membros, lixo ao final e bombas são recusados.
    bruto=r.read(MAX_COMP+1)
    if len(bruto)>MAX_COMP:raise CompressaoGrande("Resposta comprimida acima do limite.")
    try:
        z=zlib.decompressobj(16+zlib.MAX_WBITS if codificacao=="gzip" else zlib.MAX_WBITS)
        dados=z.decompress(bruto,MAX_HTML_ORIG+1)
        if len(dados)>MAX_HTML_ORIG:
            raise CompressaoGrande("Resposta comprimida acima do limite.")
        if not z.eof or z.unused_data or z.unconsumed_tail:
            raise Bloqueado("Resposta comprimida inválida.")
        return dados[:limite+1]
    except zlib.error as exc:
        raise Bloqueado("Compressão HTTP inválida.") from exc

def obter(url,info=None,forcar_leitura=False):
    identidade=False;redirecoes=0
    for _ in range(6):
        esquema, host, porta, destino, canon = validar(url)
        ip = resolver(host, porta)
        conexao = HTTPSFixado(ip, porta, host) if esquema == "https" else http.client.HTTPConnection(ip, porta, timeout=TIMEOUT)
        try:
            conexao.request("GET", destino, headers={"Host":host, "User-Agent":"Furya-Web/0.1", "Accept":"text/html, text/plain, application/json, application/problem+json, image/png, image/jpeg, image/webp, image/gif, image/bmp", "Accept-Encoding":"identity" if identidade else "gzip, deflate", "Connection":"close"})
            r = conexao.getresponse()
            if r.status in (301, 302, 303, 307, 308):
                local = r.getheader("Location")
                if not local:
                    raise Bloqueado("Redirecionamento sem destino.")
                novo = urljoin(canon, local)
                if esquema == "https" and validar(novo)[0] != "https":
                    raise Bloqueado("Redirecionamento HTTPS para HTTP bloqueado.")
                redirecoes+=1
                if redirecoes>4:raise Bloqueado("Limite de redirecionamentos atingido.")
                url = novo
                continue
            if not 200 <= r.status <= 599:
                raise Bloqueado("Resposta desconhecida.")
            tipo = r.headers.get_content_type()
            if not r.getheader("Content-Type"):
                raise Bloqueado("Conteúdo sem tipo.")
            if tipo in TIPOS_IMAGEM:
                if not 200<=r.status<300:raise Bloqueado("Imagem HTTP indisponível.")
                dados=ler_corpo(r,MAX_IMAGEM_ORIG)
                mime,corpo=imagem_publica(dados)
                return r.status, mime, corpo, canon, False
            if tipo not in ("text/html", "text/plain") + TIPOS_JSON:
                raise Bloqueado("O Furya Web aceita HTML, texto, JSON e imagens raster limitadas.")
            limite = MAX_HTML_ORIG if tipo == "text/html" else MAX_CORPO
            try:dados = ler_corpo(r,limite)
            except CompressaoGrande:
                # Um HTML legítimo pode exceder 1 MiB descomprimido (RFC,
                # enciclopédia). Repetir uma única vez pedindo identity,
                # para usar o leitor parcial já seguro. Não aceitar bombas,
                # JSON/imagem acima do limite nem fluxo comprimido inválido.
                if tipo=="text/html" and not identidade:
                    identidade=True;continue
                raise
            truncado = len(dados) > limite
            charset = r.headers.get_content_charset("utf-8").lower()
            if tipo in TIPOS_JSON:
                if charset not in ("utf-8", "utf8", "ascii"):
                    raise Bloqueado("JSON deve ser UTF-8.")
                # JSON não pode ser sanitizado textualmente: preservar bytes/escapes,
                # recusar UTF-8 inválido; só admitir prefixo cortado com aviso.
                dec = codecs.getincrementaldecoder("utf-8")("strict")
                corpo = dec.decode(dados[:MAX_CORPO], final=not truncado).encode("utf-8")
                if any(c < 32 and c not in (9, 10, 13) for c in corpo):
                    raise Bloqueado("JSON contém controle inválido.")
                return r.status, tipo, corpo, canon, truncado
            if charset not in ("utf-8", "utf8", "ascii", "iso-8859-1", "latin-1", "windows-1252", "cp1252"):
                charset = "utf-8"
            if tipo == "text/html" and (forcar_leitura or len(dados)>MAX_CORPO):
                texto = dados[:limite].decode(charset, errors="replace")
                texto = "".join(c if ord(c) >= 32 or c in "\r\n\t" else " " for c in texto)
                corpo, parcial = leitor_html.reduzir(texto, MAX_CORPO)
                if info is not None:info["leitura"]=True
                return r.status, tipo, corpo, canon, truncado or parcial
            texto = dados[:MAX_CORPO].decode(charset, errors="replace")
            texto = "".join(c if ord(c) >= 32 or c in "\r\n\t" else " " for c in texto)
            corpo = texto.encode("utf-8")
            if len(corpo) > MAX_CORPO:
                corpo = corpo[:MAX_CORPO].decode("utf-8", "ignore").encode("utf-8")
                truncado = True
            return r.status, tipo, corpo, canon, truncado
        finally:
            conexao.close()
    raise Bloqueado("Limite de redirecionamentos atingido.")

def resposta(url,forcar_leitura=False):
    try:
        info={}
        codigo, tipo, corpo, canon, truncado = obter(url,info,forcar_leitura)
        cab = ("X-Furya-URL: " + canon + "\r\nX-Furya-Truncated: " + str(int(truncado)) + "\r\n" + ("X-Furya-Reader: 1\r\n" if info.get("leitura") else "")).encode("ascii")
        return f"{codigo} Gateway".encode("ascii"), tipo.encode("ascii"), corpo, cab
    except (Bloqueado, ValueError, UnicodeError):
        return b"403 Forbidden", b"text/plain", "Endereço ou conteúdo bloqueado pelo gateway de segurança.".encode(), b""
    except (OSError, http.client.HTTPException):
        return b"502 Bad Gateway", b"text/plain", "Falha na conexão pública ou na verificação TLS.".encode(), b""

def empacotar_worker(resultado):
    if len(resultado)!=4 or any(not isinstance(x,bytes) for x in resultado):
        raise ValueError("Resposta do worker inválida.")
    tamanhos=tuple(map(len,resultado))
    if any(n>lim for n,lim in zip(tamanhos,LIMITES_WORKER)):
        raise ValueError("Resposta do worker excede o limite.")
    return CAB_WORKER.pack(*tamanhos)+b"".join(resultado)

def desempacotar_worker(dados):
    if len(dados)<CAB_WORKER.size or len(dados)>CAB_WORKER.size+sum(LIMITES_WORKER):
        raise ValueError("Envelope inválido.")
    tamanhos=CAB_WORKER.unpack_from(dados)
    if any(n>lim for n,lim in zip(tamanhos,LIMITES_WORKER)) or CAB_WORKER.size+sum(tamanhos)!=len(dados):
        raise ValueError("Envelope inválido.")
    campos=[];p=CAB_WORKER.size
    for n in tamanhos:
        campos.append(dados[p:p+n]);p+=n
    if not re.fullmatch(rb"[2-5][0-9]{2} [ -~]+",campos[0]):
        raise ValueError("Status inválido.")
    if campos[1] not in (b"text/html",b"text/plain",b"application/json",b"application/problem+json",b"image/x-portable-pixmap",b"image/bmp"):
        raise ValueError("Tipo inválido.")
    # Metadados produzidos exclusivamente pelo worker local.
    if campos[3]:
        if not campos[3].endswith(b"\r\n"):raise ValueError("Metadados inválidos.")
        vistos=set()
        for linha in campos[3][:-2].split(b"\r\n"):
            nome,separador,valor=linha.partition(b": ")
            if nome in vistos or not separador or not valor or any(c<33 or c>126 for c in valor):
                raise ValueError("Metadados inválidos.")
            vistos.add(nome)
            if nome==b"X-Furya-URL":validar(valor.decode("ascii"))
            elif nome==b"X-Furya-Truncated" and valor in (b"0",b"1"):pass
            elif nome==b"X-Furya-Reader" and valor==b"1":pass
            else:raise ValueError("Metadados inválidos.")
    return tuple(campos)

def executar_worker(comando,entrada,tempo):
    # Sem shell. Popen.communicate aplica prazo total; run mata e recolhe
    # o filho em TimeoutExpired mesmo se preso no resolver ou em I/O C.
    return subprocess.run(comando,input=entrada,stdout=subprocess.PIPE,
                          stderr=subprocess.DEVNULL,timeout=tempo,check=True).stdout

def resposta_limitada(url,forcar_leitura=False,tempo=PRAZO_FETCH):
    """Isola a duração da busca do processo que atende o socket do guest."""
    if tempo<=0:
        return b"504 Gateway Timeout",b"text/plain","Tempo limite de consulta atingido.".encode(),b""
    try:validar(url)
    except (Bloqueado,ValueError,UnicodeError):
        return b"403 Forbidden",b"text/plain","Endereço ou conteúdo bloqueado pelo gateway de segurança.".encode(),b""
    try:
        entrada=json.dumps([url,bool(forcar_leitura)],ensure_ascii=True).encode("ascii")
        dados=executar_worker([sys.executable,str(pathlib.Path(__file__).resolve()),"--worker"],entrada,min(tempo,PRAZO_FETCH))
        return desempacotar_worker(dados)
    except subprocess.TimeoutExpired:
        return b"504 Gateway Timeout",b"text/plain","Tempo limite de consulta atingido.".encode(),b""
    except Bloqueado:
        return b"403 Forbidden",b"text/plain","Endereço ou conteúdo bloqueado pelo gateway de segurança.".encode(),b""
    except (OSError,ValueError,subprocess.SubprocessError):
        return b"502 Bad Gateway",b"text/plain","Falha no processo de consulta.".encode(),b""

def worker():
    # Watchdog próprio: se o pai perder o prazo ou morrer, não deixar
    # consulta órfã indefinidamente. Mantém ação padrão SIGALRM.
    signal.signal(signal.SIGALRM,signal.SIG_DFL)
    signal.alarm(math.ceil(PRAZO_FETCH)+1)
    entrada=sys.stdin.buffer.read(1025)
    if not entrada or len(entrada)>1024:raise ValueError("Pedido inválido.")
    url,leitura=json.loads(entrada)
    if not isinstance(url,str) or not isinstance(leitura,bool):raise ValueError("Pedido inválido.")
    sys.stdout.buffer.write(empacotar_worker(resposta(url,leitura)))

if __name__=="__main__":
    if sys.argv[1:]!=["--worker"]:sys.exit(2)
    worker()
