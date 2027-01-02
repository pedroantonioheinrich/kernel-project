/* Prova x64 RTL8139: DHCPv4, ARP, ICMP e UDP/TFTP ao gateway QEMU restrict=on.
 * TCP fixture opcional; sem DNS/TLS/rede externa.
 * DMA em quatro páginas supervisor já validadas, sem alterar disco real. */
typedef __UINT8_TYPE__ u8;
typedef __UINT16_TYPE__ u16;
typedef __UINT32_TYPE__ u32;
typedef __UINT64_TYPE__ u64;
#define RX_BYTES 8192u
#define TX_OFF 12288u
#define DMA_BYTES 16384u
struct rtl_result64 {u32 pci_count,pci_id,io,tx,rx;u8 mac[6],gateway[6],ip[4];u32 lease;};
_Static_assert(sizeof(struct rtl_result64)==40,"ABI RTL64");
struct udp_req64 {u16 porta,tamanho,origem,reservado;u8 dados[512];};
_Static_assert(sizeof(struct udp_req64)==520,"ABI UDP64");
struct tcp_state64 {u32 seq,ack,pendente,erro;u64 prazo,retry_at;u32 tx_seq;u16 porta,peer_port,n,janela,tx_n,mss;u8 estado,fin,fin_enviado,tx_flags,retries,prova_ignorada,prova_reenvio;u8 dados[1024],tx_data[512];};
struct rtl_ctx64 {struct rtl_result64 r;u32 pci_end,off;u16 base,anterior,porta_remota;u8 ativo;u64 lease_prazo,lease_renovar;
#ifdef TCP64_TEST
    u8 http_mac[6];u16 tcp_next;struct tcp_state64 tcp;
    struct udp_req64 udp_pend[4];u16 udp_ports[4];u8 udp_mask,tcp_retry_provado;
#endif
};
_Static_assert(__builtin_offsetof(struct rtl_ctx64,ativo)==54 && sizeof(struct rtl_ctx64)<=4000,"ABI estado RTL64");
static inline void out8(u16 p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p):"memory");}
static inline void out16(u16 p,u16 v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p):"memory");}
static inline void out32(u16 p,u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"Nd"(p):"memory");}
static inline u8 in8(u16 p){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static inline u16 in16(u16 p){u16 v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static inline u32 in32(u16 p){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static u32 pci_ler(u32 endereco,u32 reg){out32(0xcf8,endereco|(reg&0xfcu));return in32(0xcfc);}
static u16 pci_cmd(u32 end){out32(0xcf8,end|4);return in16(0xcfc);}
static void pci_cmd_gravar(u32 end,u16 v){out32(0xcf8,end|4);out16(0xcfc,v);}
static int reset(u16 base){
    out8(base+0x37,0x10);
    for(u32 i=0;i<1000000;i++){if(!(in8(base+0x37)&0x10))return 1;__asm__ volatile("pause");}
    return 0;
}
static u8 rx8(volatile const u8 *dma,u32 off){return dma[off&(RX_BYTES-1)];}
static u16 rx16(volatile const u8 *dma,u32 off){return (u16)(rx8(dma,off)|(u16)rx8(dma,off+1)<<8);}
static void tick(void){__asm__ volatile("sti; hlt; cli":::"memory");}
static int iguais(const u8 *a,const u8 *b,u32 n){for(u32 i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static void copiar(u8 *a,const u8 *b,u32 n){for(u32 i=0;i<n;i++)a[i]=b[i];}
static u16 b16(const u8 *a){return (u16)((u16)a[0]<<8|a[1]);}
static u32 b32(const u8 *a){return (u32)b16(a)<<16|b16(a+2);}
static void p16(u8 *a,u16 v){a[0]=(u8)(v>>8);a[1]=(u8)v;}
static void p32(u8 *a,u32 v){p16(a,(u16)(v>>16));p16(a+2,(u16)v);}
static u32 soma(const u8 *a,u32 n){u32 s=0;while(n>=2){s+=b16(a);a+=2;n-=2;}if(n)s+=(u16)a[0]<<8;return s;}
static u16 chk(u32 s){while(s>>16)s=(s&0xffff)+(s>>16);return (u16)~s;}
static const u8 gw[4]={10,0,2,2},bcip[4]={255,255,255,255},bcmac[6]={255,255,255,255,255,255},zero[4]={0};
static void eth(u8 *q,const struct rtl_result64 *r,const u8 *dest,u16 tipo){copiar(q,dest,6);copiar(q+6,r->mac,6);p16(q+12,tipo);}
static void ip4(u8 *h,const u8 *origem,const u8 *dest,u8 proto,u16 id,u16 n){
    h[0]=0x45;p16(h+2,(u16)(20+n));p16(h+4,id);h[8]=64;h[9]=proto;
    copiar(h+12,origem,4);copiar(h+16,dest,4);p16(h+10,chk(soma(h,20)));
}
static int ipval(const u8 *q,u32 n,u8 proto,const u8 **p,u32 *tam){
    if(n<34||b16(q+12)!=0x0800)return 0;
    const u8 *h=q+14;u32 ih=(h[0]&15u)*4u,t=b16(h+2);
    if((h[0]>>4)!=4||ih<20||ih>60||t<ih||t>n-14||h[9]!=proto||(b16(h+6)&0x3fffu)||chk(soma(h,ih)))return 0;
    *p=h+ih;*tam=t-ih;return 1;
}
/* Espera a posse do descritor, escreve buffer DMA e transmite.
 * Uma única fila é usada em sequência. */
static int enviar(u16 base,volatile u8 *dma,volatile u64 *ticks,struct rtl_result64 *r,const u8 *q,u32 n){
    if(n<14||n>1514)return 0;
    unsigned slot=r->tx&3u;u64 prazo=*ticks+100;
    // A placa avança circularmente entre os quatro TSD; o buffer único
    // só é reusado após a posse voltar ao host no descritor anterior.
    if(r->tx)while(!(in32(base+0x10+4*((slot+3)&3u))&(1u<<13))){if(*ticks>=prazo)return 0;tick();}
    while(!(in32(base+0x10+4*slot)&(1u<<13))){if(*ticks>=prazo)return 0;tick();}
    volatile u8 *t=dma+TX_OFF;
    for(u32 i=0;i<n;i++)t[i]=q[i];
    for(u32 i=n;i<60;i++)t[i]=0;
    __asm__ volatile("":::"memory");out32(base+0x10+4*slot,n<60?60:n);r->tx++;return 1;
}
/* Retorna 0 quando vazio, -1 em erro DMA, ou comprimento Ethernet sem FCS. */
static int receber(u16 base,volatile u8 *dma,struct rtl_result64 *r,u32 *off,u8 *q,u32 limite){
    if(in16(base+0x3e)&0x50)return -1;
    if(in8(base+0x37)&1)return 0;
    u16 st=rx16(dma,*off),n=rx16(dma,*off+2);
    if(n==0xfff0)return 0;
    if(n<18||n>1518||(limite&&r->rx>=limite))return -1;
    for(u32 i=0;i<n-4u;i++)q[i]=rx8(dma,*off+4+i);
    *off=(*off+4+n+3)&~3u;*off&=RX_BYTES-1;
    out16(base+0x38,(u16)(*off-16));out16(base+0x3e,3);r->rx++;
    return (st&1)?(int)n-4:-1;
}
static int dhcp_tx(u16 base,volatile u8 *dma,volatile u64 *ticks,struct rtl_result64 *r,u32 xid,u8 tipo,int renovar){
    u8 q[342];for(u32 j=0;j<sizeof q;j++)q[j]=0;
    eth(q,r,renovar?r->gateway:bcmac,0x0800);u8 *h=q+14,*u=h+20,*d=u+8;
    ip4(h,renovar?r->ip:zero,renovar?gw:bcip,17,(u16)tipo,308);
    p16(u,68);p16(u+2,67);p16(u+4,308);
    d[0]=1;d[1]=1;d[2]=6;p32(d+4,xid);if(renovar)copiar(d+12,r->ip,4);else p16(d+10,0x8000);copiar(d+28,r->mac,6);
    p32(d+236,0x63825363);u32 i=240;d[i++]=53;d[i++]=1;d[i++]=tipo;
    d[i++]=61;d[i++]=7;d[i++]=1;copiar(d+i,r->mac,6);i+=6;
    if(tipo==3&&!renovar){d[i++]=50;d[i++]=4;copiar(d+i,r->ip,4);i+=4;d[i++]=54;d[i++]=4;copiar(d+i,gw,4);i+=4;}
    d[i++]=55;d[i++]=3;d[i++]=1;d[i++]=3;d[i++]=51;d[i++]=255;
    u16 cs=chk(soma(h+12,8)+17u+308u+soma(u,308));p16(u+6,cs?cs:0xffff);
    return enviar(base,dma,ticks,r,q,sizeof q);
}
static int dhcp_rx(const u8 *q,u32 n,struct rtl_result64 *r,u32 xid,u8 esperado){
    const u8 *u;u32 m;if(!ipval(q,n,17,&u,&m)||m<8||!iguais(q+26,gw,4))return 0;
    if(!iguais(q,r->mac,6)&&!iguais(q,bcmac,6))return 0;
    u32 tam=b16(u+4);if(b16(u)!=67||b16(u+2)!=68||tam<249||tam!=m)return 0;
    if(b16(u+6)&&chk(soma(q+26,8)+17u+tam+soma(u,tam)))return 0;
    const u8 *d=u+8;u32 dn=tam-8;
    if(d[0]!=2||d[1]!=1||d[2]!=6||b32(d+4)!=xid||!iguais(d+28,r->mac,6)||b32(d+236)!=0x63825363||
       d[16]!=10||d[17]!=0||d[18]!=2||d[19]<4||d[19]==255||
       (!iguais(q+30,bcip,4)&&!iguais(q+30,d+16,4)))return 0;
    unsigned tipo=0,serv=0,masc=0,router=0,ls=0,fim=0;u32 lease=0;
    for(u32 i=240;i<dn;){
        u32 op=d[i++];if(!op)continue;if(op==255){fim=1;break;}
        if(i>=dn)return 0;
        u32 l=d[i++];if(l>dn-i)return 0;
        if(op==53){if(l!=1||tipo)return 0;tipo=d[i];}
        else if(op==54){if(l!=4||serv||!iguais(d+i,gw,4))return 0;serv=1;}
        else if(op==1){if(l!=4||masc||b32(d+i)!=0xffffff00u)return 0;masc=1;}
        else if(op==3){if(l<4||l%4||router||!iguais(d+i,gw,4))return 0;router=1;}
        else if(op==51){if(l!=4||ls)return 0;ls=1;lease=b32(d+i);}
        i+=l;
    }
    if(!fim||!serv||!masc||!ls||!lease||tipo!=esperado)return 0;
    if(esperado==5&&!iguais(d+16,r->ip,4))return 0;
    copiar(r->ip,d+16,4);r->lease=lease;return 1;
}
static int arp_rx(const u8 *q,u32 n,struct rtl_result64 *r){
    if(n<42||b16(q+12)!=0x806||b16(q+14)!=1||b16(q+16)!=0x800||
       q[18]!=6||q[19]!=4||b16(q+20)!=2||!iguais(q+28,gw,4)||!iguais(q+38,r->ip,4)||
       !iguais(q,r->mac,6)||!iguais(q+32,r->mac,6)||!iguais(q+6,q+22,6))return 0;
    unsigned nz=0,nf=0;for(unsigned i=0;i<6;i++){nz|=q[22+i];nf|=(u8)~q[22+i];}
    if(!nz||!nf||(q[22]&1))return 0;
    copiar(r->gateway,q+22,6);return 1;
}
static int icmp_rx(const u8 *q,u32 n,const struct rtl_result64 *r,u32 xid){
    const u8 *p;u32 m;
    return ipval(q,n,1,&p,&m)&&m==12&&iguais(q+26,gw,4)&&iguais(q+30,r->ip,4)&&
       iguais(q,r->mac,6)&&iguais(q+6,r->gateway,6)&&!p[0]&&!p[1]&&
       b16(p+4)==0x4252&&b16(p+6)==1&&b32(p+8)==xid&&!chk(soma(p,m));
}
/* TFTP de um bloco sintético, sem escrita em disco e sem servidor externo.
 * UDP válido, origem/destino amarrados ao mesmo gateway ARP/MAC. */
static const u8 tftp_dados[]="FURYA-X64 UDP TFTP PROVA\n";
static int udp_tx(u16 base,volatile u8 *dma,volatile u64 *ticks,struct rtl_result64 *r,u16 porta,u16 destino,const u8 *d,u32 n){
    if(n>512)return 0;
    u8 q[554];for(u32 j=0;j<42+n;j++)q[j]=0;
    eth(q,r,r->gateway,0x0800);u8 *h=q+14,*u=h+20;
    ip4(h,r->ip,gw,17,5,(u16)(8+n));p16(u,porta);p16(u+2,destino);p16(u+4,(u16)(8+n));copiar(u+8,d,n);
    u16 cs=chk(soma(h+12,8)+17u+8u+n+soma(u,8+n));p16(u+6,cs?cs:0xffff);
    return enviar(base,dma,ticks,r,q,42+n);
}
static u16 tftp_rx(const u8 *q,u32 n,const struct rtl_result64 *r,u16 porta){
    const u8 *u;u32 m;
    if(!ipval(q,n,17,&u,&m)||m!=12+sizeof(tftp_dados)-1||
       !iguais(q+26,gw,4)||!iguais(q+30,r->ip,4)||!iguais(q,r->mac,6)||!iguais(q+6,r->gateway,6))return 0;
    u16 origem=b16(u);
    if(!origem||b16(u+2)!=porta||b16(u+4)!=m||
       (b16(u+6)&&chk(soma(q+26,8)+17u+m+soma(u,m))))return 0;
    if(b16(u+8)!=3||b16(u+10)!=1||!iguais(u+12,tftp_dados,sizeof(tftp_dados)-1))return 0;
    return origem;
}
#ifdef TCP64_TEST
static const u8 http_ip[4]={10,0,2,100};
static const u8 http_req[]="GET /prova64 HTTP/1.0\r\nHost: 10.0.2.100\r\nConnection: close\r\n\r\n";
static const u8 http_resp[]="HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 18\r\nConnection: close\r\n\r\nFURYA-X64 HTTP OK\n";
static int arp_http_rx(const u8 *q,u32 n,const struct rtl_result64 *r,u8 mac[6]){
    if(n<42||b16(q+12)!=0x806||b16(q+14)!=1||b16(q+16)!=0x800||q[18]!=6||q[19]!=4||b16(q+20)!=2||
       !iguais(q+28,http_ip,4)||!iguais(q+38,r->ip,4)||!iguais(q,r->mac,6)||!iguais(q+32,r->mac,6)||!iguais(q+6,q+22,6))return 0;
    unsigned nz=0,nf=0;for(unsigned i=0;i<6;i++){nz|=q[22+i];nf|=(u8)~q[22+i];}
    if(!nz||!nf||(q[22]&1))return 0;
    copiar(mac,q+22,6);return 1;
}
/* 512 bytes: limite do buffer TX e MSS anunciado no SYN. */
#define TCP64_SEG_MAX 512u
static u32 tcp_montar(u8 *q,struct rtl_result64 *r,const u8 mac[6],u16 porta,u16 peer,u16 janela,u32 seq,u32 ack,u8 flags,const u8 *dados,u32 n){
    if(n>TCP64_SEG_MAX||(!dados&&n))return 0;
    u32 th=(flags&2)?24u:20u, total=34+th+n;
    for(u32 i=0;i<total;i++)q[i]=0;
    eth(q,r,mac,0x0800);u8 *h=q+14,*t=h+20;
    ip4(h,r->ip,http_ip,6,6,(u16)(th+n));
    p16(t,porta);p16(t+2,peer);p32(t+4,seq);p32(t+8,ack);t[12]=(u8)(th/4<<4);t[13]=flags;p16(t+14,janela);
    if(flags&2){t[20]=2;t[21]=4;p16(t+22,TCP64_SEG_MAX);}
    if(n)copiar(t+th,dados,n);
    p16(t+16,chk(soma(h+12,8)+6u+th+n+soma(t,th+n)));
    return total;
}
static int tcp_tx(u16 base,volatile u8 *dma,volatile u64 *ticks,struct rtl_result64 *r,const u8 mac[6],u16 porta,u16 peer,u16 janela,u32 seq,u32 ack,u8 flags,const u8 *dados,u32 n){
    u8 q[58+TCP64_SEG_MAX];
    u32 total=tcp_montar(q,r,mac,porta,peer,janela,seq,ack,flags,dados,n);
    return total&&enviar(base,dma,ticks,r,q,total);
}
struct tcp_seg {u32 seq,ack,n;u16 janela,mss;u8 flags;const u8 *dados;};
/* Não publicar opções parcialmente interpretadas. EOL exige padding
   zero; opções desconhecidas completas são ignoradas. MSS apenas SYN. */
static int tcp_opcoes(const u8 *t,u32 th,u16 *mss){
    u16 valor=TCP64_SEG_MAX;int visto=0;
    for(u32 i=20;i<th;){
        u8 tipo=t[i++];
        if(!tipo){while(i<th)if(t[i++])return 0;break;}
        if(tipo==1)continue;
        if(i==th)return 0;
        u32 len=t[i++];
        if(len<2||len-2>th-i)return 0;
        if(tipo==2){
            if(len!=4||!(t[13]&2)||visto)return 0;
            u16 anunciado=b16(t+i);
            if(!anunciado)return 0;
            if(anunciado<valor)valor=anunciado;
            visto=1;
        }
        i+=len-2;
    }
    *mss=valor;return 1;
}
static u16 tcp_limite_envio(const struct tcp_state64 *t,u16 n){
    if(n>t->janela)n=t->janela;
    if(n>t->mss)n=t->mss;
    return n;
}
static int tcp_rx(const u8 *q,u32 n,const struct rtl_result64 *r,const u8 mac[6],u16 porta,u16 peer,struct tcp_seg *seg){
    const u8 *t;u32 m;
    if(!ipval(q,n,6,&t,&m)||m<20||!iguais(q+26,http_ip,4)||!iguais(q+30,r->ip,4)||
       !iguais(q,r->mac,6)||(!iguais(q+6,mac,6)&&!iguais(q+6,r->gateway,6))||b16(t)!=peer||b16(t+2)!=porta||
       chk(soma(q+26,8)+6u+m+soma(t,m)))return 0;
    u32 th=(t[12]>>4)*4u;u16 mss;
    if(th<20||th>m||!tcp_opcoes(t,th,&mss))return 0;
    seg->mss=mss;seg->janela=b16(t+14);seg->seq=b32(t+4);seg->ack=b32(t+8);seg->flags=t[13];seg->n=m-th;seg->dados=t+th;
    return 1;
}
static int tcp_provar(u16 base,volatile u8 *dma,volatile u64 *ticks,struct rtl_result64 *r,u32 *off,u32 xid,u8 mac[6]){
    u8 q[1514];for(u32 j=0;j<42;j++)q[j]=0;
    eth(q,r,bcmac,0x0806);p16(q+14,1);p16(q+16,0x0800);q[18]=6;q[19]=4;p16(q+20,1);
    copiar(q+22,r->mac,6);copiar(q+28,r->ip,4);copiar(q+38,http_ip,4);
    if(!enviar(base,dma,ticks,r,q,42))return -21;
    u64 prazo=*ticks+200;int ok=0;
    while(*ticks<prazo){
        int n=receber(base,dma,r,off,q,48);if(n<0)return -21;
        if(n&&arp_http_rx(q,(u32)n,r,mac)){ok=1;break;}if(!n)tick();
    }
    if(!ok)return -21;
    u32 seq=xid^0x54435036u,ack=0;u16 mss=TCP64_SEG_MAX;
    if(!tcp_tx(base,dma,ticks,r,mac,49160,8080,4096,seq,0,2,0,0))return -22;
    prazo=*ticks+200;ok=0;struct tcp_seg seg;
    while(*ticks<prazo){
        int n=receber(base,dma,r,off,q,48);if(n<0)return -22;
        if(n&&tcp_rx(q,(u32)n,r,mac,49160,8080,&seg)){
            if(seg.flags&4)return -22;
            if((seg.flags&0x3f)==0x12&&seg.ack==seq+1&&!seg.n){ack=seg.seq+1;seq++;mss=seg.mss;ok=1;break;}
        }
        if(!n)tick();
    }
    if(!ok||!tcp_tx(base,dma,ticks,r,mac,49160,8080,4096,seq,ack,0x10,0,0))return -22;
    /* A prova fixa não segmenta pedidos; recusa peer com MSS menor. */
    if(sizeof(http_req)-1>mss||!tcp_tx(base,dma,ticks,r,mac,49160,8080,4096,seq,ack,0x18,http_req,sizeof(http_req)-1))return -23;
    seq+=sizeof(http_req)-1;u32 total=0;int fin=0;prazo=*ticks+300;
    while(*ticks<prazo){
        int n=receber(base,dma,r,off,q,48);if(n<0)return -23;
        if(n&&tcp_rx(q,(u32)n,r,mac,49160,8080,&seg)){
            if(seg.flags&4)return -23;
            if(!(seg.flags&0x10)||(seg.flags&2)||seg.ack!=seq){continue;}
            if(seg.seq==ack){
                if(seg.n>sizeof(http_resp)-1-total||!iguais(seg.dados,http_resp+total,seg.n))return -24;
                ack+=seg.n;total+=seg.n;
                if(seg.flags&1){ack++;fin=1;}
                if(seg.n||fin){if(!tcp_tx(base,dma,ticks,r,mac,49160,8080,4096,seq,ack,0x10,0,0))return -24;}
                if(fin)break;
            }else if(seg.n||seg.flags&1){if(!tcp_tx(base,dma,ticks,r,mac,49160,8080,4096,seq,ack,0x10,0,0))return -24;}
        }
        if(!n)tick();
    }
    if(!fin||total!=sizeof(http_resp)-1)return -24;
    if(!tcp_tx(base,dma,ticks,r,mac,49160,8080,4096,seq,ack,0x11,0,0))return -25;
    seq++;prazo=*ticks+200;
    while(*ticks<prazo){
        int n=receber(base,dma,r,off,q,48);if(n<0)return -25;
        if(n&&tcp_rx(q,(u32)n,r,mac,49160,8080,&seg)){if(seg.flags&4)return -25;if((seg.flags&0x10)&&seg.ack==seq&&!seg.n)return 1;}
        if(!n)tick();
    }
    return -25;
}
/* Somente uma conexão de usuário, portas próprias fora dos slots UDP.
 * Estado 0 fechado, 1 SYN_SENT, 2 estabelecido, 3 erro. Janela RX fixa.
 * Stop-and-wait com até três retransmissões, prazo finito. */
static int tcp_emitir(volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s,u8 flags,const u8 *dados,u32 n){
    struct tcp_state64 *t=&s->tcp;
    return tcp_tx(s->base,dma,ticks,&s->r,s->http_mac,t->porta,t->peer_port,(u16)(sizeof t->dados-t->n),t->seq,t->ack,flags,dados,n);
}
static int tcp_erro(struct tcp_state64 *t,int erro){t->erro=(u32)erro;t->estado=3;return -erro;}
static void tcp_confirmado(struct tcp_state64 *t){
    t->pendente=0;t->tx_seq=0;t->tx_n=0;t->tx_flags=0;t->retries=0;t->retry_at=0;
    for(unsigned i=0;i<sizeof t->tx_data;i++)t->tx_data[i]=0;
}
static int tcp_reservar_envio(volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s,u8 flags,const u8 *dados,u16 n,u64 limite){
    struct tcp_state64 *t=&s->tcp;
    if(n>sizeof t->tx_data||n>t->mss||t->pendente)return -11;
#ifdef TCP64_RETRY_PROOF
    /* Perda controlada antes de DMA: só o SYN do socket de teste. */
    if(flags==2&&!t->prova_ignorada)t->prova_ignorada=1;
    else
#endif
    if(!tcp_emitir(ticks,dma,s,flags,dados,n))return tcp_erro(t,5);
    t->tx_seq=t->seq;t->tx_n=n;t->tx_flags=flags;t->retries=0;
    if(n)copiar(t->tx_data,dados,n);
    t->seq+=n+((flags&3)?1u:0u);t->pendente=1;t->prazo=*ticks+limite;t->retry_at=*ticks+25;
    return 0;
}
static int tcp_retransmitir(volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s){
    struct tcp_state64 *t=&s->tcp;
    if(!t->pendente)return 0;
    if(*ticks>=t->prazo)return tcp_erro(t,110);
    if(*ticks<t->retry_at||t->retries>=3)return 0;
    if(!tcp_tx(s->base,dma,ticks,&s->r,s->http_mac,t->porta,t->peer_port,(u16)(sizeof t->dados-t->n),
               t->tx_seq,t->ack,t->tx_flags,t->tx_data,t->tx_n))return tcp_erro(t,5);
    if(t->tx_flags==2&&t->prova_ignorada)t->prova_reenvio=1;
    t->retries++;t->retry_at=*ticks+(25u<<t->retries);return 0;
}
/* Decodificador UDP compartilhado: só gateway virtual validado. */
static int udp_decodificar(const u8 *q,u32 n,struct rtl_ctx64 *s,struct udp_req64 *u){
    const u8 *p;u32 m;
    if(!ipval(q,n,17,&p,&m)||m<8||m>520||
       !iguais(q+26,gw,4)||!iguais(q+30,s->r.ip,4)||
       !iguais(q,s->r.mac,6)||!iguais(q+6,s->r.gateway,6)||
       b16(p+2)<49153||b16(p+2)>49215||b16(p+4)!=m||!b16(p)||
       (b16(p+6)&&chk(soma(q+26,8)+17u+m+soma(p,m))))return -11;
    unsigned slot=4;for(unsigned i=0;i<4;i++)if(s->udp_ports[i]==b16(p+2)){slot=i;break;}
    if(slot==4)return -11;
    u->origem=b16(p);u->reservado=b16(p+2);u->tamanho=(u16)(m-8);
    copiar(u->dados,p+8,m-8);return (int)(m-8);
}
static void udp_enfileirar(const u8 *q,u32 n,struct rtl_ctx64 *s){
    struct udp_req64 u;for(unsigned j=0;j<sizeof u;j++)((volatile u8*)&u)[j]=0;if(udp_decodificar(q,n,s,&u)<0)return;
    for(unsigned i=0;i<4;i++)if(s->udp_ports[i]==u.reservado){
        if(!(s->udp_mask&(1u<<i))){copiar((u8*)&s->udp_pend[i],(const u8*)&u,sizeof u);s->udp_mask|=1u<<i;}
        return;
    }
}
static int udp_desenfileirar(struct rtl_ctx64 *s,struct udp_req64 *u){
    for(unsigned i=0;i<4;i++)if(s->udp_mask&(1u<<i)){
        copiar((u8*)u,(const u8*)&s->udp_pend[i],sizeof *u);
        for(unsigned j=0;j<sizeof *u;j++)((u8*)&s->udp_pend[i])[j]=0;
        s->udp_mask&=(u8)~(1u<<i);return u->tamanho;
    }
    return -11;
}
static int tcp_processar(volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s,const u8 *q,u32 n){
    struct tcp_state64 *t=&s->tcp;struct tcp_seg seg;
    if(!t->estado||t->estado==3||!tcp_rx(q,n,&s->r,s->http_mac,t->porta,t->peer_port,&seg))return 0;
    if(t->estado==1){
        if((seg.flags&0x14)==0x14&&seg.ack==t->seq)return tcp_erro(t,111);
        if((seg.flags&0x3f)!=0x12||seg.ack!=t->seq||seg.n)return 0;
#ifdef TCP64_RETRY_PROOF
        if(t->prova_ignorada&&t->prova_reenvio)s->tcp_retry_provado=1;
#endif
        t->ack=seg.seq+1;t->janela=seg.janela;t->mss=seg.mss;tcp_confirmado(t);t->estado=2;
        if(!tcp_emitir(ticks,dma,s,0x10,0,0))return tcp_erro(t,5);
        return 0;
    }
    if(seg.seq!=t->ack){
        if((seg.n||seg.flags&1)&&!tcp_emitir(ticks,dma,s,0x10,0,0))return tcp_erro(t,5);
        return 0;
    }
    if(seg.flags&4)return tcp_erro(t,104);
    if(!(seg.flags&0x10)||(seg.flags&2)||seg.ack!=t->seq)return 0;
    if(t->pendente)tcp_confirmado(t);
    t->janela=seg.janela;
    if(seg.n>sizeof t->dados-t->n||((seg.n||seg.flags&1)&&t->fin)){
        if(!tcp_emitir(ticks,dma,s,0x10,0,0))return tcp_erro(t,5);
        return 0;
    }
    if(seg.n){copiar(t->dados+t->n,seg.dados,seg.n);t->n+=(u16)seg.n;t->ack+=seg.n;}
    if(seg.flags&1){t->fin=1;t->ack++;}
    if((seg.n||seg.flags&1)&&!tcp_emitir(ticks,dma,s,0x10,0,0))return tcp_erro(t,5);
    return 0;
}
static int tcp_pump(volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s){
    struct tcp_state64 *t=&s->tcp;u8 q[1514];
    if(!s->ativo)return -100;
    if(t->estado==3)return -(int)(t->erro?t->erro:107);
    if(!t->estado)return -107;
    for(unsigned i=0;i<8;i++){
        int n=receber(s->base,dma,&s->r,&s->off,q,0);
        if(n<0)return tcp_erro(t,5);
        if(!n)break;
        /* UDP já é validado antes de persistir na fila privada. */
        udp_enfileirar(q,(u32)n,s);
        int rc=tcp_processar(ticks,dma,s,q,(u32)n);if(rc<0)return rc;
    }
    return tcp_retransmitir(ticks,dma,s);
}
static int tcp_runtime(u32 op,volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s,struct udp_req64 *u){
    struct tcp_state64 *t=&s->tcp;
    if(!s->ativo)return -100;
    if(op==7){
        if(t->estado==1)return -114;
        if(t->estado==2)return -106;
        if(t->estado==3)return -(int)(t->erro?t->erro:107);
        if(!u)return -22;
        if(u->porta!=8080
#ifdef DNS64_TEST
           &&u->porta!=53
#endif
        )return -13;
        t->peer_port=u->porta;
        if(++s->tcp_next<49216||s->tcp_next>49231)s->tcp_next=49216;
        t->porta=s->tcp_next;t->seq=(u32)*ticks^((u32)t->porta<<16)^0xf0643572u;
        t->estado=1;t->mss=TCP64_SEG_MAX;
        int rc=tcp_reservar_envio(ticks,dma,s,2,0,0,200);return rc<0?rc:-115;
    }
    if(op==11){
        if(t->estado==2&&!t->pendente&&!t->fin_enviado){
            if(tcp_reservar_envio(ticks,dma,s,0x11,0,0,100)==0)t->fin_enviado=1;
        }
        if(t->fin_enviado)while(t->pendente&&*ticks<t->prazo&&tcp_pump(ticks,dma,s)==0){if(t->pendente)tick();}
        for(unsigned i=0;i<sizeof *t;i++)((u8*)t)[i]=0;
        return 0;
    }
    int rc=tcp_pump(ticks,dma,s);
    if(op==8){
        if(!t->estado)return 0;
        if(rc<0)return 0x0c;
        if(t->estado!=2)return 0;
        return (t->n||t->fin?1:0)|(!t->pendente&&!t->fin_enviado&&t->janela?4:0)|(t->fin?0x2000:0);
    }
    if(op==12){int e=(int)t->erro;t->erro=0;return e;}
    if(rc<0)return rc;
    if(t->estado!=2)return -107;
    if(op==21)return t->n; /* FIONREAD: bytes contíguos, sem consumo */
    if(op==13){
        if(t->fin_enviado)return 0;
        if(t->pendente)return -11;
        int rc=tcp_reservar_envio(ticks,dma,s,0x11,0,0,100);if(rc<0)return rc;t->fin_enviado=1;return 0;
    }
    if(!u||u->tamanho>512)return -22;
    if(op==9){
        if(!u->tamanho)return 0;
        if(t->fin_enviado)return -32;
        if(t->pendente||!t->janela)return -11;
        u16 n=tcp_limite_envio(t,u->tamanho);
        int rc=tcp_reservar_envio(ticks,dma,s,0x18,u->dados,n,200);return rc<0?rc:n;
    }
    if(op==10){
        if(!u->tamanho)return 0;
        if(!t->n)return t->fin?0:-11;
        u16 n=u->tamanho;if(n>t->n)n=t->n;
        copiar(u->dados,t->dados,n);
        if(!u->origem){for(unsigned i=0;i<(unsigned)(t->n-n);i++)t->dados[i]=t->dados[i+n];
            t->n-=n;for(unsigned i=t->n;i<sizeof t->dados;i++)t->dados[i]=0;
            if(!tcp_emitir(ticks,dma,s,0x10,0,0))tcp_erro(t,5);
        }
        return n;
    }
    return -22;
}

#endif
static int plataforma_tcg(void){
    u32 a=1,b,c=0,d;
    __asm__ volatile("cpuid":"+a"(a),"=b"(b),"+c"(c),"=d"(d));
    if(!(c&(1u<<31)))return 0;
    a=0x40000000u;c=0;
    __asm__ volatile("cpuid":"+a"(a),"=b"(b),"+c"(c),"=d"(d));
    return a>=0x40000000u&&b==0x54474354u&&c==0x43544743u&&d==0x47435447u;
}
static void lease_atualizar(struct rtl_ctx64 *s,u64 agora){
    u64 janela=(u64)(s->r.lease>86400u?86400u:s->r.lease)*100u;
    s->lease_prazo=agora+janela;if(s->lease_prazo<agora)s->lease_prazo=~(u64)0;
    s->lease_renovar=agora+janela/2;if(s->lease_renovar<agora)s->lease_renovar=~(u64)0;
}
/* Renovação exclusivamente ociosa: solicitante ASM verifica ausência de
 * FDs UDP/TCP. Não drena dados pertencentes a aplicação. */
static int lease_renovar(volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s){
    if(!s->ativo)return -100;
    if(*ticks<s->lease_renovar)return 0;
    u64 agora=*ticks;s->lease_renovar=agora+1000;
    if(s->lease_renovar<agora||s->lease_renovar>s->lease_prazo)s->lease_renovar=s->lease_prazo;
    struct rtl_result64 *r=&s->r;
    u32 xid=0x52454e36u^(u32)agora^((u32)r->mac[5]<<8);
    if(!dhcp_tx(s->base,dma,ticks,r,xid,3,1))return -5;
    u64 prazo=*ticks+200;if(prazo>s->lease_prazo)prazo=s->lease_prazo;
    u8 q[1514];
    while(*ticks<prazo){
        int n=receber(s->base,dma,r,&s->off,q,0);if(n<0)return -5;
        if(n>=42&&iguais(q+6,r->gateway,6)&&dhcp_rx(q,(u32)n,r,xid,5)){
            lease_atualizar(s,*ticks);return 1;
        }
        if(!n)tick();
    }
    return -110;
}
static int rtl_abrir(volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s,int keep){
    for(unsigned i=0;i<sizeof *s;i++)((u8*)s)[i]=0;
    struct rtl_result64 *r=&s->r;
    if(!plataforma_tcg())return 0;
    u32 end=0;
    /* Enumeração limitada a barramentos configurados pelo firmware:
     * fila/bitmap de256, ponte classe0604 tipo1, sem reprogramar portas. */
    u8 fila[256];u32 vistos[8]={1,0,0,0,0,0,0,0};unsigned inicio=0,fim=1;
    fila[0]=0;
    while(inicio<fim){
        unsigned bus=fila[inicio++];
        for(unsigned d=0;d<32;d++)for(unsigned f=0;f<8;f++){
            u32 a=0x80000000u|(bus<<16)|(d<<11)|(f<<8),id=pci_ler(a,0);
            if((id&0xffffu)==0xffffu){if(!f)break;continue;}
            ++r->pci_count;
            u32 cab=(pci_ler(a,0x0c)>>16)&255u,classe=pci_ler(a,8)>>16;
            if(id==0x813910ecu&&!end){end=a;r->pci_id=id;}
            if(classe==0x0604u&&(cab&0x7fu)==1u){
                u32 reg=pci_ler(a,0x18),prim=reg&255u,sec=(reg>>8)&255u,sub=(reg>>16)&255u;
                if(prim==bus&&sec&&sec!=bus&&sec<=sub){
                    u32 bit=1u<<(sec%32u);
                    if(!(vistos[sec/32u]&bit)&&fim<sizeof fila){vistos[sec/32u]|=bit;fila[fim++]=(u8)sec;}
                }
            }
            if(!f&&!(cab&0x80u))break;
        }
    }
    if(!r->pci_count)return -2;
    if(!end)return 0;
    s->pci_end=end; /* metadado BDF disponível na prova, mesmo sem manter NIC ativa */
    if((pci_ler(end,8)>>16)!=0x0200u)return -3;
    u32 bar=pci_ler(end,0x10);
    if(!(bar&1)||!(bar&0xfffcu)||(bar&~0xffffu)||(bar&0xfffcu)>0xff00u)return -4;
    u16 base=(u16)(bar&0xfffcu);r->io=base;
    u16 anterior=pci_cmd(end);int rc=-5;
    pci_cmd_gravar(end,(u16)(anterior|5));
    if((pci_cmd(end)&5)!=5)goto fim_pci;
    out8(base+0x52,0);
    if(!reset(base)){pci_cmd_gravar(end,(u16)(anterior&~4u));return rc;}
    for(unsigned i=0;i<DMA_BYTES;i++)dma[i]=0;
    unsigned nz=0,nf=0;
    for(unsigned i=0;i<6;i++){r->mac[i]=in8(base+i);nz|=r->mac[i];nf|=(u8)~r->mac[i];}
    if(!nz||!nf||(r->mac[0]&1)){rc=-6;goto fim_dma;}
    out16(base+0x3c,0);
    out16(base+0x3e,0xffff);
    out32(base+0x30,(u32)(u64)dma);
    for(unsigned slot=0;slot<4;slot++)out32(base+0x20+4*slot,(u32)(u64)(dma+TX_OFF));
    out16(base+0x38,0xfff0);
    out8(base+0x37,0x0c);
    out32(base+0x44,(7u<<13)|(7u<<8)|0x0au);
    out32(base+0x40,(3u<<24)|(6u<<8));
    /* DORA real com validação de checksum, xid, MAC, lease, máscara e router. */
    u8 q[1514];u32 off=0,xid=0x46555259u^(u32)*ticks^((u32)r->mac[5]<<8);
    for(unsigned fase=0;fase<2;fase++){
        rc=-7-(int)fase;
        if(!dhcp_tx(base,dma,ticks,r,xid,fase?3:1,0))goto fim_dma;
        u64 prazo=*ticks+200;int ok=0;
        while(*ticks<prazo){int n=receber(base,dma,r,&off,q,32);if(n<0)goto fim_dma;
            if(n&&dhcp_rx(q,(u32)n,r,xid,fase?5:2)){ok=1;break;}if(!n)tick();}
        if(!ok)goto fim_dma;
    }
    /* ARP usa o endereço concedido, não um IP presumido. */
    for(u32 j=0;j<42;j++)q[j]=0;
    eth(q,r,bcmac,0x0806);p16(q+14,1);p16(q+16,0x0800);q[18]=6;q[19]=4;p16(q+20,1);
    copiar(q+22,r->mac,6);copiar(q+28,r->ip,4);copiar(q+38,gw,4);
    rc=-9;if(!enviar(base,dma,ticks,r,q,42))goto fim_dma;
    u64 prazo=*ticks+200;int ok=0;
    while(*ticks<prazo){int n=receber(base,dma,r,&off,q,32);if(n<0)goto fim_dma;
        if(n&&arp_rx(q,(u32)n,r)){ok=1;break;}if(!n)tick();}
    if(!ok)goto fim_dma;
    /* ICMP echo de 12 bytes, nonce/endereço/MAC/checksum conferidos. */
    for(u32 j=0;j<46;j++)q[j]=0;
    eth(q,r,r->gateway,0x0800);ip4(q+14,r->ip,gw,1,4,12);
    u8 *p=q+34;p[0]=8;p16(p+4,0x4252);p16(p+6,1);p32(p+8,xid);p16(p+2,chk(soma(p,12)));
    rc=-10;if(!enviar(base,dma,ticks,r,q,46))goto fim_dma;
    prazo=*ticks+200;
    while(*ticks<prazo){int n=receber(base,dma,r,&off,q,32);if(n<0)goto fim_dma;
        if(n&&icmp_rx(q,(u32)n,r,xid)){rc=1;break;}if(!n)tick();}
    if(rc!=1)goto fim_dma;
    const u8 pedido[]={0,1,'p','r','o','v','a','6','4','.','t','x','t',0,'o','c','t','e','t',0};
    u16 porta=49152,origem=0;rc=-13;
    if(!udp_tx(base,dma,ticks,r,porta,69,pedido,sizeof pedido))goto fim_dma;
    prazo=*ticks+200;
    while(*ticks<prazo){int n=receber(base,dma,r,&off,q,32);if(n<0)goto fim_dma;
        if(n&&(origem=tftp_rx(q,(u32)n,r,porta)))break;
        if(!n)tick();
    }
    if(!origem)goto fim_dma;
    const u8 ack[]={0,4,0,1};rc=-14;
    if(!udp_tx(base,dma,ticks,r,porta,origem,ack,sizeof ack))goto fim_dma;
    prazo=*ticks+100;unsigned slot=(r->tx-1)&3u;
    while(!(in32(base+0x10+4*slot)&(1u<<13))){if(*ticks>=prazo)goto fim_dma;tick();}
    rc=1;
#ifdef TCP64_TEST
    rc=tcp_provar(base,dma,ticks,r,&off,xid,s->http_mac);
    if(rc!=1)goto fim_dma;
#endif
    if(keep){
        s->pci_end=end;s->off=off;s->base=base;s->anterior=anterior;s->ativo=1;
        lease_atualizar(s,*ticks);
        return 1;
    }
fim_dma:
    out16(base+0x3c,0);
    out8(base+0x37,0);
    if(!reset(base)){
        pci_cmd_gravar(end,(u16)(anterior&~4u));
        if(rc==1)rc=-12;
    }else pci_cmd_gravar(end,anterior);
    for(unsigned i=0;i<DMA_BYTES;i++)dma[i]=0;
    return rc;
fim_pci:
    pci_cmd_gravar(end,anterior);
    return rc;
}

/* Serviço residente opt-in: só o gateway da rede de laboratório.
 * Dados do syscall são copiados/validados em buffer supervisor pela camada
 * Assembly. Uma porta local para a prova, sem endereço público. */
static int runtime_send(volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s,struct udp_req64 *u){
    if(!s->ativo)return -100; /* ENETDOWN */
    if(!u||u->tamanho>512||u->reservado<49153||u->reservado>49215)return -22;
    if(u->porta!=69&&(!u->origem||u->porta!=u->origem))return -13;
    unsigned slot=s->r.tx&3u;
    if(!(in32(s->base+0x10+4*slot)&(1u<<13)))return -11;
    if(s->r.tx&&!(in32(s->base+0x10+4*((slot+3)&3u))&(1u<<13)))return -11;
    if(!udp_tx(s->base,dma,ticks,&s->r,u->reservado,u->porta,u->dados,u->tamanho))return -5;
    return u->tamanho;
}
static int runtime_recv(volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s,struct udp_req64 *u){
    if(!s->ativo)return -100;
    if(!u)return -22;
#ifdef TCP64_TEST
    int pend=udp_desenfileirar(s,u);if(pend>=0)return pend;
#else
    (void)ticks;
#endif
    u8 q[1514];
    for(unsigned i=0;i<8;i++){
        int n=receber(s->base,dma,&s->r,&s->off,q,0);
        if(n<0)return -5;
        if(!n)return -11;
#ifdef TCP64_TEST
        int rc=udp_decodificar(q,(u32)n,s,u);if(rc>=0)return rc;
        (void)tcp_processar(ticks,dma,s,q,(u32)n);
        continue;
#else
        const u8 *p;u32 m;
        if(!ipval(q,(u32)n,17,&p,&m)||m<8||m>520||
           !iguais(q+26,gw,4)||!iguais(q+30,s->r.ip,4)||
           !iguais(q,s->r.mac,6)||!iguais(q+6,s->r.gateway,6)||
           b16(p+2)<49153||b16(p+2)>49215||b16(p+4)!=m||!b16(p)||
           (b16(p+6)&&chk(soma(q+26,8)+17u+m+soma(p,m))))continue;
        u->origem=b16(p);u->reservado=b16(p+2);u->tamanho=(u16)(m-8);
        copiar(u->dados,p+8,m-8);return (int)(m-8);
#endif
    }
    return -11;
}
static int rtl_fechar(volatile u8 *dma,struct rtl_ctx64 *s){
    if(!s->ativo)return 0;
    u16 base=s->base;unsigned limite=1000000;
    if(s->r.tx){unsigned slot=(s->r.tx-1)&3u;
        while(!(in32(base+0x10+4*slot)&(1u<<13))&&--limite)__asm__ volatile("pause");}
    out16(base+0x3c,0);out8(base+0x37,0);
    int ok=reset(base);pci_cmd_gravar(s->pci_end,ok?s->anterior:(u16)(s->anterior&~4u));
    for(unsigned i=0;i<DMA_BYTES;i++)dma[i]=0;
    for(unsigned i=0;i<sizeof *s;i++)((u8*)s)[i]=0;
    return ok&&limite?0:-5;
}
__attribute__((used,section(".text.entrada64")))
int rtl_prova64(u32 op,volatile u64 *ticks,volatile u8 *dma,struct rtl_ctx64 *s,struct udp_req64 *u){
    if(!ticks||!dma||!s||(u64)dma!=0x213000)return -1;
    if(op<=1)return rtl_abrir(ticks,dma,s,op==1);
    if(op==4)return rtl_fechar(dma,s);
    /* Injeção exclusivamente do laboratório, após todas as aplicações. */
    if(op==6){if(!s->ativo)return 0;s->lease_prazo=*ticks;return 1;}
    if(s->ativo&&*ticks>=s->lease_prazo){int rc=rtl_fechar(dma,s);return rc?rc:-100;}
    if(op==18)return lease_renovar(ticks,dma,s);
    if(op==19){if(!s->ativo)return -100;s->lease_renovar=*ticks;return 1;}
#ifdef TCP64_TEST
    if((op>=7&&op<=13)||op==21)return tcp_runtime(op,ticks,dma,s,u);
    if(op==17)return s->tcp_retry_provado;
    if(op==20){
        if(!s->ativo)return -100;
        if(!u)return -22;
        u->porta=s->tcp.porta;u->origem=s->tcp.estado==2?s->tcp.peer_port:0;
        for(unsigned i=0;i<4;i++)u->dados[i]=s->tcp.porta?s->r.ip[i]:0;
        return 0;
    }
    if(op==14){
        for(unsigned i=0;i<sizeof s->udp_pend;i++)((u8*)s->udp_pend)[i]=0;
        for(unsigned i=0;i<4;i++)s->udp_ports[i]=0;
        s->udp_mask=0;return 0;
    }
    if(op==15||op==16){
        if(!s->ativo)return -100;
        if(!u||u->porta>=4||u->reservado<49153||u->reservado>49215)return -22;
        unsigned k=u->porta;
        if(op==15){
            if(s->udp_ports[k])return -16;
            for(unsigned i=0;i<4;i++)if(s->udp_ports[i]==u->reservado)return -16;
            s->udp_ports[k]=u->reservado;
        }else{
            if(s->udp_ports[k]!=u->reservado)return -22;
            s->udp_ports[k]=0;
        }
        s->udp_mask&=(u8)~(1u<<k);for(unsigned i=0;i<sizeof *u;i++)((u8*)&s->udp_pend[k])[i]=0;
        return 0;
    }
#endif
    if(op==2)return runtime_send(ticks,dma,s,u);
    if(op==3)return runtime_recv(ticks,dma,s,u);
    if(op==5){
        if(!s->ativo)return -100;
        unsigned slot=s->r.tx&3u;
        if(!(in32(s->base+0x10+4*slot)&(1u<<13)))return 0;
        if(s->r.tx&&!(in32(s->base+0x10+4*((slot+3)&3u))&(1u<<13)))return 0;
        return 1;
    }
    return -22;
}
