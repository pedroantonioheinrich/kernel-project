#!/usr/bin/env python3
"""Comparação QMP: movimento de mouse não precisa recompor a cena.
Uso: testar_mouse_fluidez.py ISO [--antes]; QEMU isolado, sem disco/rede."""
import os,pathlib,re,statistics,subprocess,sys,tempfile,time
import testar as t

antes="--antes" in sys.argv[2:]
simbolos={}
for linha in subprocess.check_output(["nm","-an",str(t.ISO.with_suffix(".bin"))],text=True).splitlines():
    partes=linha.split()
    if len(partes)==3 and partes[2] in {"mouse_x","mouse_y","ultimo_quadro","cursor_x","cursor_y"}:
        simbolos[partes[2]]=int(partes[0],16)

with tempfile.TemporaryDirectory(prefix="furya-mouse-fluidez-") as tmp:
    pasta=pathlib.Path(tmp);qmp=str(pasta/"qmp");t.SERIAL=pasta/"serial.txt"
    vm=subprocess.Popen(["qemu-system-i386","-cdrom",str(t.ISO),"-boot","d","-m","64M",
        "-accel","tcg","-vga","std","-nic","none","-display","none","-serial","file:"+str(t.SERIAL),
        "-monitor","none","-qmp","unix:"+qmp+",server=on,wait=off","-no-reboot","-no-shutdown"],
        stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    q=None
    try:
        t.aguardar(lambda:os.path.exists(qmp));q=t.Monitor(qmp)
        t.exigir("SISTEMA: pronto");t.exigir("MOUSE: roda PS/2 ativa")
        time.sleep(.4)
        def ler(nome):
            msg=q.enviar("human-monitor-command",{"command-line":f"xp /1wx {simbolos[nome]:#x}"})
            return int(re.search(r":\s+(0x[0-9a-fA-F]+)",msg).group(1),16)
        def pos():return ler("mouse_x"),ler("mouse_y")
        def mov(dx,dy):
            ev=[{"type":"rel","data":{"axis":e,"value":v}} for e,v in (("x",dx),("y",dy)) if v]
            q.enviar("input-send-event",{"events":ev})
        def esperar_pos(x,y,limite=1):
            fim=time.monotonic()+limite
            while time.monotonic()<fim:
                if pos()==(x,y):return
                time.sleep(.005)
            raise AssertionError(("posição",pos(),(x,y)))
        def foto(nome):
            arquivo=pasta/(nome+".ppm")
            q.enviar("screendump",{"filename":str(arquivo)})
            with arquivo.open("rb") as f:
                assert f.readline()==b"P6\n"
                l,a=map(int,f.readline().split());assert f.readline().strip()==b"255"
                d=f.read();assert len(d)==l*a*3
            return l,a,d
        def pix(f,x,y):
            l,a,d=f
            assert 0<=x<l and 0<=y<a
            p=(y*l+x)*3
            return d[p:p+3]
        def cursor_em(f,x,y):
            return all(pix(f,x+i,y+j)==(b"\0\0\0" if i==0 or i==j//2 or j==15 else b"\xff\xff\xff")
                for j in range(16) for i in range(j//2+1))
        def foto_cursor(nome,x,y):
            inicio=time.monotonic()
            while time.monotonic()-inicio<2:
                f=foto(nome)
                if cursor_em(f,x,y):return f
                time.sleep(.02)
            raise AssertionError(("cursor visual não chegou",x,y))
        x,y=pos();inicial=foto_cursor("inicial",x,y)
        assert cursor_em(inicial,x,y)
        # Área neutra do terminal, longe dos controles/ícones.
        ref_x=x+64
        mov(64,0);esperar_pos(ref_x,y);time.sleep(.1)
        ref=foto_cursor("referencia",ref_x,y);assert cursor_em(ref,ref_x,y)
        assert not cursor_em(ref,x,y),"rastro no cursor anterior"
        mov(-64,0);esperar_pos(x,y);time.sleep(.1)
        sem=foto_cursor("sem-cursor-ref",x,y)
        assert cursor_em(sem,x,y)
        # Sob a seta existe exatamente a cena original, inclusive nas áreas sobrepostas.
        assert all(pix(sem,ref_x+i,y+j)==pix(inicial,ref_x+i,y+j) for j in range(16) for i in range(j//2+1))
        print("OK cursor real no framebuffer, área antiga restaurada sem rastros")
        visuais=[]
        for i in range(6):
            dx=20 if i%2==0 else -20
            inicio=time.monotonic()
            mov(dx,0);x+=dx
            foto_cursor("latencia",x,y)
            visuais.append((time.monotonic()-inicio)*1000)
        print(f"MEDIDA envio->captura com cursor na posição: mediana {statistics.median(visuais):.1f} ms, amostras {[round(v) for v in visuais]} (inclui QMP/captura)")
        quadros=0;intervalos=0;latencias=[]
        ultimo=ler("ultimo_quadro")
        for i in range(24):
            dx=4 if i%2==0 else -4
            inicio=time.monotonic()
            mov(dx,0);x+=dx;esperar_pos(x,y)
            if not antes:
                fim=time.monotonic()+.5
                while time.monotonic()<fim and (ler("cursor_x"),ler("cursor_y"))!=(x,y):
                    time.sleep(.002)
                assert (ler("cursor_x"),ler("cursor_y"))==(x,y)
                latencias.append((time.monotonic()-inicio)*1000)
            time.sleep(.045)
            atual=ler("ultimo_quadro")
            if atual!=ultimo:quadros+=1
            else:intervalos+=1
            ultimo=atual
        print(f"MEDIDA {inicial[0]}x{inicial[1]}: {quadros}/24 movimentos associados a nova composição completa; {intervalos}/24 sem nova composição")
        if not antes:
            assert intervalos>=12,(quadros,intervalos)
            print(f"OK cursor independente: mediana envio->posição apresentada {statistics.median(latencias):.1f} ms (QMP, sem captura de tela)")
        final=foto_cursor("final",x,y);assert cursor_em(final,x,y)
        if not antes:
            mov(200,-180);esperar_pos(x+200,y-180)
            mov(-200,180);esperar_pos(x,y)
            print("OK movimento rápido em ambos os sentidos e eixos")
        # Regressão de movimento e clique: fila rápida mantém o evento de
        # pressionar/soltar e a posição final, sem deixar o botão preso.
        q.mover(60-x,22-y);x,y=pos()
        assert (x,y)==(60,22),(x,y)
        for down in (True,False):
            q.enviar("input-send-event",{"events":[{"type":"btn","data":{"down":down,"button":"left"}}]})
            time.sleep(.015)
        t.exigir("MENU: aberto")
        q.tecla("esc")
        # Verifica o hover de fechar janela no ponto que a seta não cobre.
        l,a=inicial[:2]
        q.mover(l-42-x,68-y)
        esperar_pos(l-42,68)
        def cor_esperar(cor,nome):
            fim=time.monotonic()+2
            while time.monotonic()<fim:
                if pix(foto(nome),l-44,76)==bytes(cor):return
                time.sleep(.02)
            raise AssertionError(("hover",cor))
        cor_esperar((224,78,95),"hover")
        q.mover(-100,60)
        esperar_pos(l-142,128)
        cor_esperar((58,45,54),"hover-fora")
        x,y=pos()
        print("OK realce de controle reaparece e limpa corretamente")
        # O cursor é recortado sem escrever fora do framebuffer nas bordas.
        q.mover(inicial[0]-1-x,inicial[1]-1-y)
        esperar_pos(inicial[0]-1,inicial[1]-1);time.sleep(.1)
        fim=time.monotonic()+2
        while time.monotonic()<fim:
            borda=foto("borda")
            if pix(borda,borda[0]-1,borda[1]-1)==b"\0\0\0":break
            time.sleep(.02)
        else:raise AssertionError("cursor não chegou ao canto")
        assert q.enviar("query-status")["running"]
        print("OK clique curto, movimento contínuo e recorte no limite da tela")
    except Exception:
        print(t.ler_serial(),file=sys.stderr);raise
    finally:
        if q:
            try:q.enviar("quit")
            except Exception:pass
            q.fechar()
        if vm.poll() is None:vm.terminate()
        vm.communicate(timeout=4)
