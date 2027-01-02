// Teste determinístico da implementação real, sem rede do host.
#include "tcp_http.h"
#include "brsh.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const uint8_t ip[]={10,0,2,15},servidor[]={10,0,2,100};
static uint32_t tempo,seq_local,seq_remoto;
static uint16_t porta;
static uint8_t ultimo[256];
static unsigned tamanho,saidas;
static char log_saida[8192];
uint32_t relogio_pulsos(void){return tempo;}
void brsh_escrever(const char *p){assert(strlen(log_saida)+strlen(p)+1<sizeof log_saida);strcat(log_saida,p);}
void brsh_linha(const char *p){brsh_escrever(p);brsh_escrever("\n");}
void brsh_numero(uint32_t n){char buf[16];snprintf(buf,sizeof buf,"%u",n);brsh_escrever(buf);}
size_t comprimento(const char *p){return strlen(p);}
void copiar_texto(char *d,const char *s,size_t n){snprintf(d,n,"%s",s);}
bool rede_tcp_enviar(const uint8_t *p,unsigned n){assert(n<=sizeof ultimo);memcpy(ultimo,p,n);tamanho=n;saidas++;return true;}
static uint16_t u16(const uint8_t *p){return (uint16_t)(p[0]*256u+p[1]);}
static uint32_t u32(const uint8_t *p){return ((uint32_t)u16(p)<<16)|u16(p+2);}
static void w16(uint8_t *p,uint16_t v){p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v;}
static void w32(uint8_t *p,uint32_t v){w16(p,(uint16_t)(v>>16));w16(p+2,(uint16_t)v);}
static uint16_t soma(const uint8_t *p,unsigned n){
    uint32_t s=0x0a00+0x020f+0x0a00+0x0264+6+n;
    for(unsigned i=0;i<n;i+=2)s+=(unsigned)p[i]*256u+(i+1<n?p[i+1]:0);
    while(s>>16)s=(s&65535u)+(s>>16);
    return (uint16_t)~s;
}
static void seg_opcoes(uint32_t seq,uint32_t ack,unsigned flags,const char *dados,unsigned n,bool corrompido,const uint8_t *op,unsigned on){
    uint8_t p[1024]={0};assert(on<=40&&on%4==0&&n<=sizeof p-20-on);
    unsigned h=20+on;
    w16(p,8080);w16(p+2,porta);w32(p+4,seq);w32(p+8,ack);p[12]=(uint8_t)((h/4)<<4);p[13]=(uint8_t)flags;w16(p+14,4096);
    if(on)memcpy(p+20,op,on);
    if(n)memcpy(p+h,dados,n);
    w16(p+16,soma(p,n+h));if(corrompido)p[16]^=1;
    tcp_http_receber(p,n+h);
}
static void seg(uint32_t seq,uint32_t ack,unsigned flags,const char *dados,unsigned n,bool corrompido){
    seg_opcoes(seq,ack,flags,dados,n,corrompido,0,0);
}
static void conectar(bool testar_reenvio){
    assert(tcp_http_iniciar(ip,servidor,0));assert(ultimo[13]==2&&soma(ultimo,tamanho)==0);
    uint32_t syn=u32(ultimo+4);porta=u16(ultimo);
    if(testar_reenvio){
        unsigned antes=saidas;tempo+=100;tcp_http_atualizar();
        assert(saidas==antes+1&&ultimo[13]==2&&u32(ultimo+4)==syn);
        seg(999,syn+1,18,0,0,true);assert(saidas==antes+1);
    }
    seq_remoto=1000;seg(999,syn+1,18,0,0,false);
    assert(ultimo[13]==24&&u32(ultimo+8)==seq_remoto);
    seq_local=u32(ultimo+4)+(tamanho-(ultimo[12]>>4)*4);
    if(testar_reenvio){
        unsigned antes=saidas;tempo+=100;tcp_http_atualizar();
        assert(saidas==antes+1&&ultimo[13]==24&&u32(ultimo+4)==syn+1);
    }
    seg(seq_remoto,seq_local,16,0,0,false);
}
static void fechar(const char *resp,bool testar_duplicados){
    unsigned n=(unsigned)strlen(resp),metade=n/2;
    if(testar_duplicados){
        seg(seq_remoto+metade,seq_local,24,resp+metade,n-metade,false);
        assert(ultimo[13]==16&&u32(ultimo+8)==seq_remoto);
    }
    seg(seq_remoto,seq_local,24,resp,metade,false);
    uint32_t prox=seq_remoto+metade;uint32_t esperado=testar_duplicados?seq_remoto+n:prox;assert(u32(ultimo+8)==esperado);
    if(testar_duplicados){seg(seq_remoto,seq_local,24,resp,metade,false);assert(u32(ultimo+8)==esperado);}
    seg(prox,seq_local,25,resp+metade,n-metade,false);
    assert(ultimo[13]==17&&u32(ultimo+8)==seq_remoto+n+1);
    if(testar_duplicados){
        unsigned antes=saidas;tempo+=100;tcp_http_atualizar();
        assert(saidas==antes+1&&ultimo[13]==17&&u32(ultimo+4)==seq_local);
    }
    seg(seq_remoto+n+1,seq_local+1,16,0,0,false);assert(!tcp_http_ativo());
}
int main(void){
    conectar(true);fechar("HTTP/1.0 200 OK\r\nContent-Length: 3\r\n\r\nabc",true);
    assert(strstr(log_saida,"HTTP: status 200 | 3 bytes.")&&strstr(log_saida,"abc"));
    log_saida[0]=0;conectar(false);fechar("HTTP/1.0 200 OK\r\nContent-Length: 9\r\n\r\nabc",false);
    assert(strstr(log_saida,"HTTP: resposta inválida")&&!strstr(log_saida,"HTTP: status 200"));
    log_saida[0]=0;conectar(false);fechar("HTTP/1.0 200 OK\r\nContent-Length: 3\r\nContent-Length: 3\r\n\r\nabc",false);
    assert(strstr(log_saida,"HTTP: resposta inválida"));
    /* FIN futuro antes da primeira parte + sobreposição conflitante rejeitada. */
    log_saida[0]=0;conectar(false);
    const char *r="HTTP/1.0 200 OK\r\nContent-Length: 3\r\n\r\nxyz";
    unsigned n=(unsigned)strlen(r),m=n/2;
    seg(seq_remoto+m,seq_local,25,r+m,n-m,false);
    assert(ultimo[13]==16&&u32(ultimo+8)==seq_remoto);
    seg(seq_remoto+m,seq_local,24,"Z",1,false);
    assert(u32(ultimo+8)==seq_remoto);
    seg(seq_remoto+50000,seq_local,24,"z",1,false);
    assert(u32(ultimo+8)==seq_remoto);
    seg(seq_remoto,seq_local,24,r,m,false);
    assert(ultimo[13]==17&&u32(ultimo+8)==seq_remoto+n+1);
    seg(seq_remoto+n+1,seq_local+1,16,0,0,false);
    assert(!tcp_http_ativo()&&strstr(log_saida,"xyz"));
    /* A interface socket só entrega o prefixo em ordem, mesmo após FIN futuro. */
    log_saida[0]=0;assert(tcp_socket_iniciar(ip,servidor));porta=u16(ultimo);uint32_t syn=u32(ultimo+4);
    seg(999,syn+1,18,0,0,false);assert(tcp_socket_estado()==1);
    assert(tcp_socket_enviar((const uint8_t*)"GET",3)==3);seq_local=syn+4;
    seg(1003,seq_local,25,"def",3,false);
    uint8_t buf[8];assert(tcp_socket_ler(buf,sizeof buf)==-11&&u32(ultimo+8)==1000);
    seg(1000,seq_local,24,"abc",3,false);assert(tcp_socket_ler(buf,sizeof buf)==6&&!memcmp(buf,"abcdef",6));
    assert(tcp_socket_ler(buf,sizeof buf)==-11);
    seg(1007,seq_local+1,16,0,0,false);assert(tcp_socket_ler(buf,sizeof buf)==0&&!tcp_http_ativo());
    /* FIN contraditório com ACK novo não deve avançar UNA nem impedir retry.
       A resposta futura já válida ocupa seq1003..1006. */
    log_saida[0]=0;assert(tcp_socket_iniciar(ip,servidor));porta=u16(ultimo);syn=u32(ultimo+4);
    seg(999,syn+1,18,0,0,false);assert(tcp_socket_enviar((const uint8_t*)"GET",3)==3);
    seq_local=syn+4;
    seg(1003,syn+1,24,"def",3,false);assert(u32(ultimo+8)==1000);
    seg(1000,seq_local,17,0,0,false);assert(ultimo[13]==16&&u32(ultimo+8)==1000);
    unsigned antes=saidas;tempo+=100;tcp_http_atualizar();
    assert(saidas==antes+1&&ultimo[13]==24&&u32(ultimo+4)==syn+1);
    seg(1000,seq_local,24,"abc",3,false);
    assert(tcp_socket_ler(buf,sizeof buf)==6&&!memcmp(buf,"abcdef",6));
    /* Prefixo já entregue também é verificado; não publicar sufixo de sobreposição contraditória. */
    seg(1005,seq_local,24,"Zg",2,false);assert(u32(ultimo+8)==1006&&tcp_socket_ler(buf,sizeof buf)==-11);
    seg(1005,seq_local,24,"fg",2,false);assert(u32(ultimo+8)==1007&&tcp_socket_ler(buf,sizeof buf)==1&&buf[0]=='g');
    seg(1007,seq_local,17,0,0,false);assert(ultimo[13]==17&&u32(ultimo+8)==1008);
    seg(1008,seq_local+1,16,0,0,false);assert(!tcp_http_ativo()&&tcp_socket_ler(buf,sizeof buf)==0);
    /* Wrap de sequência remota: RX futuro após UINT32_MAX, FIN e ACK. */
    log_saida[0]=0;assert(tcp_socket_iniciar(ip,servidor));porta=u16(ultimo);syn=u32(ultimo+4);
    seg(0xfffffffdu,syn+1,18,0,0,false);
    assert(tcp_socket_enviar((const uint8_t*)"GET",3)==3);
    seq_local=syn+4;
    seg(0,seq_local,25,"cd",2,false);assert(u32(ultimo+8)==0xfffffffeu&&tcp_socket_ler(buf,sizeof buf)==-11);
    seg(0xfffffffeu,seq_local,24,"ab",2,false);assert(ultimo[13]==17&&u32(ultimo+8)==3);
    assert(tcp_socket_ler(buf,sizeof buf)==4&&!memcmp(buf,"abcd",4));
    seg(3,seq_local+1,16,0,0,false);assert(!tcp_http_ativo()&&tcp_socket_ler(buf,sizeof buf)==0);
    /* Opções malformadas nunca completam o handshake nem confirmam bytes.
       MSS negociado pequeno limita cada segmento, inclusive retransmissão. */
    log_saida[0]=0;assert(tcp_socket_iniciar(ip,servidor));porta=u16(ultimo);syn=u32(ultimo+4);
    static const uint8_t invalidas[][8]={
        {2,0,0,0},{2,3,0,0},{2,9,0,0},{2,4,0,0},
        {0,1,0,0},{99,1,0,0},{1,1,1,99},{2,4,0,8,2,4,0,8}};
    for(unsigned i=0;i<sizeof invalidas/sizeof invalidas[0];i++){
        unsigned anterior=saidas;
        seg_opcoes(999,syn+1,18,0,0,false,invalidas[i],i==7?8:4);
        assert(tcp_socket_estado()==0&&saidas==anterior);
    }
    static const uint8_t mss[]={2,4,0,8,1,99,2,0};
    seg_opcoes(999,syn+1,18,0,0,false,mss,sizeof mss);
    assert(tcp_socket_estado()==1);
    unsigned anterior=saidas;
    assert(tcp_socket_enviar((const uint8_t*)"abcdefghijklmnopq",17)==17);
    assert(saidas==anterior+3&&tamanho==21&&u32(ultimo+4)==syn+17);
    seq_local=syn+18;
    static const uint8_t mss_dados[]={2,4,0,8};
    seg_opcoes(1000,seq_local,24,"Z",1,false,mss_dados,sizeof mss_dados);
    assert(tcp_socket_ler(buf,sizeof buf)==-11&&u32(ultimo+8)==1000);
    anterior=saidas;tempo+=100;tcp_http_atualizar();
    assert(saidas==anterior+3&&tamanho==21&&u32(ultimo+4)==syn+17);
    seg(1000,seq_local,25,"x",1,false);
    assert(tcp_socket_ler(buf,sizeof buf)==1&&buf[0]=='x');
    seg(1002,seq_local+1,16,0,0,false);assert(!tcp_http_ativo());
    log_saida[0]=0;assert(tcp_http_iniciar(ip,servidor,0));
    for(unsigned i=0;i<4;i++){tempo+=100;tcp_http_atualizar();}
    assert(!tcp_http_ativo()&&strstr(log_saida,"tempo limite"));
    puts("OK TCP: SYN e GET retransmitidos, checksum inválido, reordenação e FIN antecipado sem expor lacunas, duplicata, FIN retransmitido, HTTP truncado/ambíguo recusado, FIN inválido não confirma pedido, sobreposição entregue preservada, wrap, opções TCP e MSS negociado na transmissão/retransmissão, timeout.");
}
