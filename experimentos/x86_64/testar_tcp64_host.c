/* Provas de parser TCP64 no host: sem DMA, portas I/O ou rede. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define TCP64_TEST 1
#include "rtl_prova64.c"

static struct rtl_result64 local={.mac={2,0,0,0,0,1},.gateway={2,0,0,0,0,2},.ip={10,0,2,15}};
static const u8 peer_mac[6]={2,0,0,0,0,3};
static u32 quadro(u8 *q,const u8 *opt,u32 len,u8 flags){
    assert(len<=40 && len%4==0);
    memset(q,0,94);
    memcpy(q,local.mac,6);memcpy(q+6,peer_mac,6);p16(q+12,0x800);
    u8 *h=q+14,*t=h+20;
    ip4(h,http_ip,local.ip,6,6,(u16)(20+len));
    p16(t,8080);p16(t+2,49216);p32(t+4,0x12345678);p32(t+8,0x87654321);
    t[12]=(u8)((20+len)/4<<4);t[13]=flags;p16(t+14,4096);
    if(len)memcpy(t+20,opt,len);
    p16(t+16,chk(soma(h+12,8)+6u+20u+len+soma(t,20+len)));
    return 54+len;
}
static const u8 ruins[][8]={
    {2,3,0,0}, {2,4,0,0}, {2,4,0,8,2,4,0,9},
    {0,1,0,0}, {1,1,1,2}, {30,1,0,0},
    {30,6,0,0}, {1,30,4,0},
};
int main(void){
    u8 q[94];struct tcp_seg seg={0},antes;
    for(unsigned i=0;i<sizeof ruins/sizeof ruins[0];i++){
        memset(&seg,0xa5,sizeof seg);memcpy(&antes,&seg,sizeof seg);
        u32 n=quadro(q,ruins[i],i==2?8:4,0x12);
        assert(!tcp_rx(q,n,&local,peer_mac,49216,8080,&seg));
        assert(!memcmp(&antes,&seg,sizeof seg));
    }
    u8 mss[]={1,2,4,0,8,30,2,0};
    u32 n=quadro(q,mss,8,0x12);
    assert(tcp_rx(q,n,&local,peer_mac,49216,8080,&seg));
    assert(seg.seq==0x12345678 && seg.ack==0x87654321 && seg.janela==4096 && seg.n==0 && seg.mss==8);
    n=quadro(q,mss,8,0x10);assert(!tcp_rx(q,n,&local,peer_mac,49216,8080,&seg));
    n=quadro(q,NULL,0,0x12);assert(tcp_rx(q,n,&local,peer_mac,49216,8080,&seg));
    assert(seg.mss==TCP64_SEG_MAX);
    u8 grande[]={2,4,5,180};
    n=quadro(q,grande,4,0x12);
    assert(tcp_rx(q,n,&local,peer_mac,49216,8080,&seg)&&seg.mss==512);
    /* Não publicar cabeçalho, ACK ou MSS ao rejeitar pacotes. */
    struct rtl_ctx64 ctx={0}, snapshot;
    ctx.r=local;memcpy(ctx.http_mac,peer_mac,6);
    ctx.tcp.estado=1;ctx.tcp.porta=49216;ctx.tcp.peer_port=8080;ctx.tcp.seq=0x87654321;
    ctx.tcp.mss=512;ctx.tcp.pendente=1;memcpy(&snapshot,&ctx,sizeof ctx);
    n=quadro(q,ruins[1],4,0x12);
    u64 ticks=0;
    assert(tcp_processar(&ticks,NULL,&ctx,q,n)==0 && !memcmp(&ctx,&snapshot,sizeof ctx));
    ctx.tcp.estado=2;ctx.tcp.ack=0x12345678;memcpy(&snapshot,&ctx,sizeof ctx);
    n=quadro(q,mss,8,0x10);
    assert(tcp_processar(&ticks,NULL,&ctx,q,n)==0 && !memcmp(&ctx,&snapshot,sizeof ctx));
    ctx.tcp.mss=8;ctx.tcp.janela=4096;
    u16 restante=17;
    for(unsigned i=0;i<3;i++){
        u16 envio=tcp_limite_envio(&ctx.tcp,restante);
        assert(envio==(i==2?1:8));restante-=envio;
    }
    assert(restante==0);ctx.tcp.janela=3;assert(tcp_limite_envio(&ctx.tcp,17)==3);
    ctx.tcp.janela=0;assert(!tcp_limite_envio(&ctx.tcp,17));
    /* Segmento acima do MSS é recusado antes de ler DMA. */
    ctx.tcp.pendente=0;
    assert(tcp_reservar_envio(&ticks,NULL,&ctx,0x18,(const u8*)"123456789",9,100)==-11);
    u8 saida[58+TCP64_SEG_MAX];const u8 *h=saida+14,*t=h+20;
    assert(tcp_montar(saida,&local,peer_mac,49216,8080,1024,5,0,2,NULL,0)==58);
    assert(b16(h+2)==44 && t[12]==0x60 && t[20]==2 && t[21]==4 && b16(t+22)==512);
    assert(!chk(soma(h,20))&&!chk(soma(h+12,8)+6+24+soma(t,24)));
    /* Retransmissões usam o mesmo gerador e payload limitado. */
    assert(tcp_montar(saida,&local,peer_mac,49216,8080,1024,6,7,0x18,(const u8*)"12345678",8)==62);
    assert(b16(h+2)==48 && t[12]==0x50 && !memcmp(t+20,"12345678",8));
    assert(!chk(soma(h,20))&&!chk(soma(h+12,8)+6+28+soma(t,28)));
    assert(!tcp_montar(saida,&local,peer_mac,49216,8080,1024,6,7,0x18,NULL,1));
    puts("OK TCP64: oito opções malformadas, SYN válido e MSS fora de SYN, estado intacto, limite 8+8+1, SYN TX e checksums");
}
