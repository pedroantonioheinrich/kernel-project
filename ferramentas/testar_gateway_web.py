"""Teste de segurança determinístico: nenhum tráfego externo."""
import io
import json
import pathlib
import gzip
import zlib
import unittest
from unittest.mock import patch, Mock
import socket
import subprocess
import sys
import time
import ssl
import gateway_web as g

class Gateway(unittest.TestCase):
    def test_enderecos(self):
        for url in ("file:///etc/passwd","http://u:p@example.com","http://example.com:8080","http://example.com/\r\nA","http://example.com\\@127.0.0.1","https://[::1]/"):
            with self.subTest(url=url), self.assertRaises(ValueError):
                g.validar(url)
        self.assertEqual(g.validar("https://example.com/a?q=x#frag")[-1],"https://example.com/a?q=x")
        for ip in ("0.0.0.0","127.0.0.1","10.0.0.1","192.168.0.1","172.16.0.1","169.254.169.254","100.64.0.1","224.0.0.1","240.0.0.1","192.0.2.1"):
            self.assertFalse(g.ip_publico(ip),ip)
    def test_dns_misto(self):
        with patch("socket.getaddrinfo",return_value=[(socket.AF_INET,0,0,"",("93.184.215.14",443)),(socket.AF_INET,0,0,"",("127.0.0.1",443))]):
            with self.assertRaises(g.Bloqueado):g.resolver("example.com",443)
    def test_redirect(self):
        r=Mock(status=302);r.getheader.return_value="https://127.0.0.1/"
        c=Mock();c.getresponse.return_value=r
        with patch.object(g,"resolver",side_effect=["93.184.215.14",g.Bloqueado("privado")]) as resolver, patch.object(g,"HTTPSFixado",return_value=c):
            self.assertEqual(g.resposta("https://example.com")[0],b"403 Forbidden")
            self.assertEqual(resolver.call_count,2)
            c.close.assert_called_once()
    def test_downgrade(self):
        r=Mock(status=302);r.getheader.return_value="http://example.com/"
        c=Mock();c.getresponse.return_value=r
        with patch.object(g,"resolver",return_value="93.184.215.14"),patch.object(g,"HTTPSFixado",return_value=c):
            self.assertEqual(g.resposta("https://example.com")[0],b"403 Forbidden")
    def test_imagem(self):
        try:from PIL import Image
        except ImportError:self.skipTest("Pillow opcional ausente")
        buf=io.BytesIO();Image.new("RGBA",(224,112),(32,100,200,128)).save(buf,format="PNG")
        corpo=g.imagem_ppm(buf.getvalue())
        self.assertTrue(corpo.startswith(b"P6\n112 56\n255\n"))
        self.assertEqual(len(corpo.split(b"\n",3)[3]),112*56*3)
        r=Mock(status=200);r.headers.get_content_type.return_value="image/png"
        r.getheader.side_effect=lambda k,default=None: ("image/png" if k=="Content-Type" else default)
        r.read.return_value=buf.getvalue()
        c=Mock();c.getresponse.return_value=r
        with patch.object(g,"resolver",return_value="93.184.215.14"),patch.object(g,"HTTPSFixado",return_value=c):
            status,tipo,dados,extra=g.resposta("https://example.com/logo.png")
            self.assertEqual(status,b"200 Gateway");self.assertEqual(tipo,b"image/bmp")
            with Image.open(io.BytesIO(dados)) as bmp:
                self.assertEqual(bmp.mode,"P");self.assertEqual(bmp.size,(224,112))
            self.assertLessEqual(len(dados),g.MAX_CORPO)
        buf=io.BytesIO();Image.new("RGB",(2049,1)).save(buf,format="PNG")
        for invalido in (b"nao imagem",buf.getvalue(),b"x"*(g.MAX_IMAGEM_ORIG+1)):
            with self.assertRaises(g.Bloqueado):g.imagem_ppm(invalido)
    def test_json(self):
        r=Mock(status=200);r.headers.get_content_type.return_value="application/json"
        r.headers.get_content_charset.return_value="utf-8"
        r.getheader.side_effect=lambda k,default=None: "application/json" if k=="Content-Type" else default
        c=Mock();c.getresponse.return_value=r
        original='{"nome":"Furya ç","n":42,"escape":"\\n"}'.encode()
        with patch.object(g,"resolver",return_value="93.184.215.14"),patch.object(g,"HTTPSFixado",return_value=c):
            r.read.return_value=original
            status,tipo,dados,extra=g.resposta("https://example.com/api")
            self.assertEqual(status,b"200 Gateway");self.assertEqual(tipo,b"application/json");self.assertEqual(dados,original)
            r.read.return_value=b'{"x":"'+bytes([0xff])+b'"}'
            self.assertEqual(g.resposta("https://example.com/api")[0],b"403 Forbidden")
            r.read.return_value=b'{"x":"'+bytes([1])+b'"}'
            self.assertEqual(g.resposta("https://example.com/api")[0],b"403 Forbidden")
            r.read.return_value=b' '* (g.MAX_CORPO-1)+"ç".encode()
            status,tipo,dados,extra=g.resposta("https://example.com/api")
            self.assertEqual(status,b"200 Gateway");self.assertEqual(len(dados),g.MAX_CORPO-1);self.assertIn(b"X-Furya-Truncated: 1",extra)
    def test_compressao(self):
        r=Mock(status=200);r.headers.get_content_type.return_value="application/json"
        r.headers.get_content_charset.return_value="utf-8"
        c=Mock();c.getresponse.return_value=r
        original=b'{"teste":42}'
        with patch.object(g,"resolver",return_value="93.184.215.14"),patch.object(g,"HTTPSFixado",return_value=c):
            for encoding,bruto in (("gzip",gzip.compress(original)),("deflate",zlib.compress(original))):
                r.getheader.side_effect=lambda k,default=None: ("application/json" if k=="Content-Type" else encoding if k=="Content-Encoding" else default)
                r.read.return_value=bruto
                status,tipo,dados,extra=g.resposta("https://example.com/api")
                self.assertEqual((status,tipo,dados),(b"200 Gateway",b"application/json",original))
                self.assertEqual(c.request.call_args.kwargs["headers"]["Accept-Encoding"],"gzip, deflate")
            r.getheader.side_effect=lambda k,default=None: ("application/json" if k=="Content-Type" else "gzip" if k=="Content-Encoding" else default)
            for inseguro in (gzip.compress(original)[:-4],gzip.compress(original)+b"lixo",gzip.compress(original)*2,gzip.compress(b"x"*(g.MAX_HTML_ORIG+1)),b"x"*(g.MAX_COMP+1)):
                r.read.return_value=inseguro
                self.assertEqual(g.resposta("https://example.com/api")[0],b"403 Forbidden")
            r.read.return_value=gzip.compress(b" "* (g.MAX_CORPO+50))
            status,tipo,dados,extra=g.resposta("https://example.com/api")
            self.assertEqual(status,b"200 Gateway");self.assertEqual(len(dados),g.MAX_CORPO);self.assertIn(b"X-Furya-Truncated: 1",extra)
            r.getheader.side_effect=lambda k,default=None: ("application/json" if k=="Content-Type" else "br" if k=="Content-Encoding" else default)
            self.assertEqual(g.resposta("https://example.com/api")[0],b"403 Forbidden")
    def test_html_grande_comprimido_reduzido(self):
        html=b"<html><head><title>RFC</title></head><body><h1>RFC</h1><p>Texto.</p>"+b"x"*(g.MAX_HTML_ORIG+50)+b"</body></html>"
        r1=Mock(status=200);r2=Mock(status=200)
        for r,ce in ((r1,"gzip"),(r2,"identity")):
            r.headers.get_content_type.return_value="text/html";r.headers.get_content_charset.return_value="utf-8"
            r.getheader.side_effect=lambda k,default=None,ce=ce: ("text/html" if k=="Content-Type" else ce if k=="Content-Encoding" else default)
        r1.read.return_value=gzip.compress(html);r2.read.return_value=html[:g.MAX_HTML_ORIG+1]
        c1=Mock();c2=Mock();c1.getresponse.return_value=r1;c2.getresponse.return_value=r2
        with patch.object(g,"resolver",return_value="93.184.215.14"),patch.object(g,"HTTPSFixado",side_effect=[c1,c2]):
            status,tipo,dados,extra=g.resposta("https://example.com/rfc.html")
            self.assertEqual(status,b"200 Gateway");self.assertIn(b"X-Furya-Reader: 1",extra);self.assertIn(b"X-Furya-Truncated: 1",extra)
            self.assertLessEqual(len(dados),g.MAX_CORPO)
            self.assertEqual(c1.request.call_args.kwargs["headers"]["Accept-Encoding"],"gzip, deflate")
            self.assertEqual(c2.request.call_args.kwargs["headers"]["Accept-Encoding"],"identity")
            c1.close.assert_called_once();c2.close.assert_called_once()
    def test_leitor(self):
        html=("<html><head><title>Artigo</title><script>"+"x"*40000+"</script></head><body>"
              "<nav>MENU OCULTO</nav><h1>Notícia</h1><p>Conteúdo útil.</p>"
              '<a href="/guia" onclick="ERRO()">Abrir</a><img src="/a.png" alt="foto">'
              '<a href="javascript:alert(1)">proibido</a><form>FORMULARIO</form></body></html>').encode()
        r=Mock(status=200);r.headers.get_content_type.return_value="text/html"
        r.headers.get_content_charset.return_value="utf-8"
        r.getheader.side_effect=lambda k,default=None: "text/html" if k=="Content-Type" else default
        c=Mock();c.getresponse.return_value=r;r.read.return_value=html
        with patch.object(g,"resolver",return_value="93.184.215.14"),patch.object(g,"HTTPSFixado",return_value=c):
            status,tipo,dados,extra=g.resposta("https://example.com/artigo")
            self.assertEqual(status,b"200 Gateway");self.assertIn(b"X-Furya-Reader: 1",extra)
            self.assertIn("Conteúdo útil.".encode(),dados);self.assertIn(b'href="/guia"',dados)
            self.assertIn(b'src="/a.png"',dados)
            for x in (b"<script",b"MENU OCULTO",b"onclick",b"javascript:",b"FORMULARIO"):self.assertNotIn(x,dados)
            self.assertLess(len(dados),g.MAX_CORPO)
            r.read.return_value=b"<h1>pequeno</h1>"
            self.assertNotIn(b"X-Furya-Reader",g.resposta("https://example.com")[3])
            self.assertIn(b"X-Furya-Reader: 1",g.resposta("https://example.com",True)[3])
    def test_leitor_conteudo(self):
        html="<html><head><title>Guia</title></head><body><div>MENU ANTES</div><main><article><div id='mw-content-text'><h1>Conteúdo principal</h1><p>Texto útil</p><span class='mw-editsection'>EDITAR</span></div></article></main><div>MENU DEPOIS</div></body></html>"
        dados,parcial=g.leitor_html.reduzir(html)
        self.assertFalse(parcial);self.assertIn(b"<title>Guia</title>",dados);self.assertIn("Texto útil".encode(),dados)
        self.assertNotIn(b"MENU ANTES",dados);self.assertNotIn(b"MENU DEPOIS",dados);self.assertNotIn(b"EDITAR",dados)
    def test_worker_bloqueado_real(self):
        # O processo real termina pela validação local, sem DNS ou rede.
        dados=g.executar_worker([sys.executable,g.__file__,"--worker"],json.dumps(["file:///etc/passwd",False]).encode(),2)
        status,tipo,corpo,extra=g.desempacotar_worker(dados)
        self.assertEqual((status,tipo,extra),(b"403 Forbidden",b"text/plain",b""))
        self.assertTrue(corpo)
        with patch.object(g,"executar_worker") as exec_:
            self.assertEqual(g.resposta_limitada("file:///etc/passwd")[0],b"403 Forbidden")
            exec_.assert_not_called()
    def test_worker_prazo_real(self):
        # Simular uma origem que nunca termina, sem abrir sockets.
        t=time.monotonic()
        with self.assertRaises(subprocess.TimeoutExpired):
            g.executar_worker([sys.executable,"-c","import time; print('parcial',flush=True); time.sleep(30)"],b"",0.15)
        self.assertLess(time.monotonic()-t,5)
    def test_timeout_sem_publicar_parcial(self):
        with patch.object(g,"executar_worker",side_effect=subprocess.TimeoutExpired("worker",0.1,output=b"parcial")) as exec_:
            status,tipo,corpo,extra=g.resposta_limitada("https://example.com",tempo=0.1)
            self.assertEqual((status,tipo,extra),(b"504 Gateway Timeout",b"text/plain",b""))
            self.assertNotIn(b"parcial",corpo)
            self.assertEqual(exec_.call_args.args[2],0.1)
        with patch.object(g,"executar_worker") as exec_:
            self.assertEqual(g.resposta_limitada("https://example.com",tempo=0)[0],b"504 Gateway Timeout")
            exec_.assert_not_called()
    def test_worker_envelope(self):
        resultado=(b"200 Gateway",b"text/plain",b"\x00\xff",b"X-Furya-URL: https://example.com/\r\n")
        dados=g.empacotar_worker(resultado)
        self.assertEqual(g.desempacotar_worker(dados),resultado)
        for ruim in (dados[:-1],dados+b"x",b"",b"0"* (g.MAX_CORPO+2048)):
            with self.assertRaises(ValueError):g.desempacotar_worker(ruim)
        with patch.object(g,"executar_worker",return_value=b"quebrado"):
            self.assertEqual(g.resposta_limitada("https://example.com")[0],b"502 Bad Gateway")
        with patch.object(g,"executar_worker",return_value=dados) as exec_:
            self.assertEqual(g.resposta_limitada("https://example.com",tempo=90),resultado)
            self.assertEqual(exec_.call_args.args[2],g.PRAZO_FETCH)
    def test_servidor_worker_sem_rede_externa(self):
        # Endereço literal privado: resolução local, recusa antes de conectar.
        servidor=pathlib.Path(g.__file__).with_name("servidor_http.py")
        p=subprocess.run([sys.executable,str(servidor),"--internet"],
                         input=b"GET /abrir?url=http%3A%2F%2F127.0.0.1%2F HTTP/1.0\r\n\r\n",
                         capture_output=True,timeout=6,check=True)
        cab,corpo=p.stdout.split(b"\r\n\r\n",1)
        self.assertTrue(cab.startswith(b"HTTP/1.0 403 Forbidden\r\n"))
        self.assertNotIn(b"X-Furya-URL:",cab)
        self.assertIn(b"Content-Length: "+str(len(corpo)).encode(),cab)
    def test_certificado(self):
        self.assertEqual(ssl.create_default_context().verify_mode,ssl.CERT_REQUIRED)
        self.assertTrue(ssl.create_default_context().check_hostname)

if __name__=="__main__":unittest.main()
