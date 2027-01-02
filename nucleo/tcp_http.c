#include "tcp_http.h"
#include "arquitetura.h"
#include "brsh.h"
#define FIN 1u
#define SYN 2u
#define RST 4u
#define PSH 8u
#define ACK 16u
#define MSS 536u
#define SEG_MAX 512u
#define PEDIDO_MAX 1024u
#define CAP 32768u
enum {FECHADO,SYN_ENVIADO,ESTABELECIDO,ULTIMO_ACK};
static unsigned estado,tentativas,total,pedido_n,lido;
static bool modo_socket,enviou;
static int32_t resultado_socket;
static uint16_t porta,porta_contador,porta_remota,janela_remota,mss_remoto;
static uint8_t local[4],servidor[4];
static uint32_t inicial,una,nxt,rcv,prazo,limite,contador;
static unsigned envios,recebidos,invalidos,retransmissoes,concluidos,reordenados;
static uint8_t recebido_bits[CAP/8u];
static bool fin_pendente;static unsigned fin_pos;
static char pedido[PEDIDO_MAX],resposta[CAP+1];
static uint16_t ler16(const uint8_t *p){return (uint16_t)(((uint16_t)p[0]<<8)|p[1]);}
static uint32_t ler32(const uint8_t *p){return ((uint32_t)ler16(p)<<16)|ler16(p+2);}
static void por16(uint8_t *p,uint16_t x){p[0]=(uint8_t)(x>>8);p[1]=(uint8_t)x;}
static void por32(uint8_t *p,uint32_t x){por16(p,(uint16_t)(x>>16));por16(p+2,(uint16_t)x);}
static uint32_t somar(const uint8_t *p,unsigned n){uint32_t s=0;while(n>=2){s+=ler16(p);p+=2;n-=2;}if(n)s+=(uint16_t)p[0]<<8;return s;}
static uint16_t checksum(const uint8_t *p,unsigned n){
    uint32_t s=somar(local,4)+somar(servidor,4)+6u+n+somar(p,n);
    while(s>>16)s=(s&65535u)+(s>>16);
    return (uint16_t)~s;
}
/* RFC 9293: opções EOL/NOP ou tipo+comprimento completo; após EOL
   os bytes restantes são padding zero. Opções desconhecidas bem
   formadas são ignoradas. MSS é anunciado somente no SYN. */
static bool opcoes_validas(const uint8_t *p,unsigned h,unsigned flags,uint16_t *mss){
    uint16_t valor=SEG_MAX;bool visto=false;
    for(unsigned i=20;i<h;){
        unsigned tipo=p[i++];
        if(tipo==0){
            while(i<h)if(p[i++]!=0)return false;
            break;
        }
        if(tipo==1)continue;
        if(i==h)return false;
        unsigned len=p[i++];
        if(len<2||len-2>h-i)return false;
        if(tipo==2){
            if(len!=4||!(flags&SYN)||visto)return false;
            uint16_t anunciado=ler16(p+i);
            if(!anunciado)return false;
            if(anunciado<valor)valor=anunciado;
            visto=true;
        }
        i+=len-2;
    }
    *mss=valor;return true;
}
static bool antes(uint32_t a,uint32_t b){return (int32_t)(a-b)<0;}
static bool depois(uint32_t a,uint32_t b){return antes(b,a);}
static bool enviar(uint32_t seq,uint8_t flags,const uint8_t *dados,unsigned n){
    uint8_t p[24+SEG_MAX]={0};unsigned hdr=(flags&SYN)?24:20;
    if(n>SEG_MAX)return false;
    por16(p,porta);por16(p+2,porta_remota);por32(p+4,seq);
    if(flags&ACK)por32(p+8,rcv);
    p[12]=(uint8_t)((hdr/4)<<4);p[13]=flags;
    por16(p+14,(uint16_t)(CAP-total));
    if(flags&SYN){p[20]=2;p[21]=4;por16(p+22,MSS);}
    if(n)memcpy(p+hdr,dados,n);
    por16(p+16,checksum(p,hdr+n));
    if(!rede_tcp_enviar(p,hdr+n))return false;
    envios++;return true;
}
static void falhar(const char *msg){estado=FECHADO;if(modo_socket)resultado_socket=-5;brsh_linha(msg);}
bool tcp_http_ativo(void){return estado!=FECHADO;}
void tcp_http_cancelar(void){if(estado!=FECHADO){estado=FECHADO;if(modo_socket)resultado_socket=-5;brsh_linha("TCP: operação cancelada.");}}
static void agendar(void){prazo=relogio_pulsos()+100;tentativas=1;}
static bool enviar_pendente(void){
    if(!enviou||estado!=ESTABELECIDO)return true;
    unsigned desloc=(unsigned)(nxt-(inicial+1)),em_voo=(unsigned)(nxt-una);
    if(desloc>pedido_n)return false;
    unsigned livre=janela_remota>em_voo?janela_remota-em_voo:0;
    while(desloc<pedido_n&&livre){
        unsigned n=pedido_n-desloc;
        if(n>mss_remoto)n=mss_remoto;
        if(n>livre)n=livre;
        if(!enviar(nxt,ACK|PSH,(const uint8_t*)pedido+desloc,n))return false;
        nxt+=n;desloc+=n;livre-=n;
    }
    return true;
}
static bool reenvio(void){
    if(estado==SYN_ENVIADO)return enviar(inicial,SYN,0,0);
    if(estado==ULTIMO_ACK)return enviar(nxt-1,FIN|ACK,0,0);
    if(estado==ESTABELECIDO&&una!=nxt){
        unsigned desloc=(unsigned)(una-(inicial+1)),n=(unsigned)(nxt-una);
        if(desloc>pedido_n||n>pedido_n-desloc)return false;
        uint32_t seq=una;
        while(n){unsigned k=n>mss_remoto?mss_remoto:n;
            if(!enviar(seq,ACK|PSH,(const uint8_t*)pedido+desloc,k))return false;
            seq+=k;desloc+=k;n-=k;
        }
        return true;
    }
    return true;
}
static bool ack_vazio(void){return enviar(nxt,ACK,0,0);}
static int minusculo(int c){return c>='A'&&c<='Z'?c+32:c;}
static bool nome_igual(const char *p,unsigned n,const char *nome){
    if(n!=comprimento(nome))return false;
    for(unsigned i=0;i<n;i++)if(minusculo(p[i])!=nome[i])return false;
    return true;
}
static bool prefixo(const char *p,const char *s,unsigned n){for(unsigned i=0;i<n;i++)if(p[i]!=s[i])return false;return true;}
static int crlf(unsigned p,unsigned limite){
    for(unsigned i=p;i+1<limite;i++)if(resposta[i]=='\r'&&resposta[i+1]=='\n')return (int)i;
    return -1;
}
// Interpreta uma resposta HTTP completa somente após FIN, com framing explícito.
static bool mostrar_http(void){
    int linha=crlf(0,total);
    if(linha<12||linha>128||(!prefixo(resposta,"HTTP/1.0 ",9)&&!prefixo(resposta,"HTTP/1.1 ",9)))return false;
    unsigned codigo=0;
    for(unsigned i=9;i<12;i++){if(resposta[i]<'0'||resposta[i]>'9')return false;codigo=codigo*10u+(unsigned)(resposta[i]-'0');}
    if(codigo<200||codigo>599||(linha>12&&resposta[12]!=' '))return false;
    unsigned p=(unsigned)linha+2,tamanho=0;bool tem=false,fim=false;
    while(p<total&&p<1024){
        int e=crlf(p,total);if(e<0||e>1022)return false;
        if((unsigned)e==p){p+=2;fim=true;break;}
        unsigned i=p;while(i<(unsigned)e&&resposta[i]!=':'){
            char c=resposta[i];if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='-'||(c>='0'&&c<='9')))return false;i++;
        }
        if(i==p||i==(unsigned)e)return false;
        unsigned v=i+1;while(v<(unsigned)e&&(resposta[v]==' '||resposta[v]=='\t'))v++;
        if(nome_igual(resposta+p,i-p,"transfer-encoding"))return false;
        if(nome_igual(resposta+p,i-p,"content-length")){
            if(tem||v==(unsigned)e)return false;
            tem=true;unsigned digitos=0;while(v<(unsigned)e&&resposta[v]>='0'&&resposta[v]<='9'){
                if(tamanho>2048u/10u)return false;
                tamanho=tamanho*10u+(unsigned)(resposta[v++]-'0');if(tamanho>2048)return false;digitos++;
            }
            while(v<(unsigned)e&&(resposta[v]==' '||resposta[v]=='\t'))v++;
            if(!digitos||v!=(unsigned)e)return false;
        }
        p=(unsigned)e+2;
    }
    if(!fim||!tem||p>total||total-p!=tamanho)return false;
    for(unsigned i=0;i<tamanho;i++){unsigned char c=(unsigned char)resposta[p+i];if(c!=10&&(c<32||c>126))return false;}
    brsh_escrever("HTTP: status ");brsh_numero(codigo);brsh_escrever(" | ");brsh_numero(tamanho);brsh_linha(" bytes.");
    unsigned exibidos=tamanho>240?240:tamanho;resposta[p+exibidos]=0;brsh_linha(resposta+p);
    if(exibidos<tamanho)brsh_linha("(Texto abreviado na tela; resposta integral validada.)");
    concluidos++;return true;
}
static bool iniciar(const uint8_t *ip,const uint8_t *dest,unsigned rota,bool socket,uint16_t remoto){
    if(estado!=FECHADO||rota>2||(remoto!=8080&&remoto!=80))return false;
    porta_remota=remoto;
    memcpy(local,ip,4);memcpy(servidor,dest,4);janela_remota=0;mss_remoto=SEG_MAX;total=lido=0;modo_socket=socket;enviou=false;resultado_socket=0;
    memset(recebido_bits,0,sizeof recebido_bits);fin_pendente=false;fin_pos=0;
    static const char *pedidos[]={
        "GET / HTTP/1.0\r\nHost: laboratorio\r\nConnection: close\r\n\r\n",
        "GET /longo HTTP/1.0\r\nHost: laboratorio\r\nConnection: close\r\n\r\n",
        "GET /erro HTTP/1.0\r\nHost: laboratorio\r\nConnection: close\r\n\r\n"};
    pedido_n=0;if(!socket){copiar_texto(pedido,pedidos[rota],sizeof pedido);pedido_n=comprimento(pedido);}
    porta=(uint16_t)(40000u+(++porta_contador%10000u));
    inicial=0x42525443u+(++contador*65537u)+relogio_pulsos()*257u;
    una=inicial;nxt=inicial+1;rcv=0;estado=SYN_ENVIADO;
    limite=relogio_pulsos()+1500;agendar();
    brsh_linha("TCP: SYN enviado.");
    if(!enviar(inicial,SYN,0,0)){falhar("TCP: falha ao transmitir SYN.");return false;}
    return true;
}
bool tcp_http_iniciar(const uint8_t *ip,const uint8_t *dest,unsigned rota){return iniciar(ip,dest,rota,false,8080);}
bool tcp_socket_iniciar(const uint8_t *ip,const uint8_t *dest){return iniciar(ip,dest,0,true,8080);}
bool tcp_socket_iniciar_porta(const uint8_t *ip,const uint8_t *dest,uint16_t remoto){return iniciar(ip,dest,0,true,remoto);}
int32_t tcp_socket_estado(void){return modo_socket?resultado_socket:-9;}
int32_t tcp_socket_enviar(const uint8_t *dados,unsigned n){
    if(!modo_socket||resultado_socket<0)return -5;
    if(estado!=ESTABELECIDO)return resultado_socket==0?-11:-32;
    if(!n||n>sizeof pedido)return -22;
    if(enviou)return -32;
    memcpy(pedido,dados,n);pedido_n=n;enviou=true;agendar();
    if(!enviar_pendente()){falhar("TCP: falha no envio do socket.");return -5;}
    return (int32_t)n;
}
int32_t tcp_socket_ler(uint8_t *dados,unsigned n){
    if(!modo_socket||resultado_socket<0)return -5;
    if(!n||n>256)return -22;
    unsigned disponivel=total-lido;if(n>disponivel)n=disponivel;
    if(n){memcpy(dados,resposta+lido,n);lido+=n;return (int32_t)n;}
    return resultado_socket==2?0:-11;
}
void tcp_http_receber(const uint8_t *p,unsigned n){
    if(estado==FECHADO||n<20||ler16(p)!=porta_remota||ler16(p+2)!=porta){invalidos++;return;}
    unsigned h=(p[12]>>4)*4u;
    if(h<20||h>n||(p[12]&15u)||checksum(p,n)){invalidos++;return;}
    uint32_t seq=ler32(p+4),a=ler32(p+8);unsigned f=p[13],bytes=n-h;
    uint16_t novo_mss;
    if((f&0xe0u)||!opcoes_validas(p,h,f,&novo_mss)){invalidos++;return;}
    recebidos++;
    if(estado==SYN_ENVIADO){
        if((f&RST)&&(f&ACK)&&a==nxt){falhar("TCP: conexão recusada pelo servidor.");return;}
        if(f!=(SYN|ACK)||a!=nxt||bytes){invalidos++;return;}
        rcv=seq+1;una=nxt;estado=ESTABELECIDO;janela_remota=ler16(p+14);mss_remoto=novo_mss;
        if(!ack_vazio()){falhar("TCP: falha no ACK da conexão.");return;}
        brsh_linha("TCP: conexão estabelecida (SYN, SYN-ACK, ACK).");
        if(modo_socket){resultado_socket=1;return;}
        enviou=true;agendar();
        if(!enviar_pendente()){falhar("TCP: falha no pedido HTTP.");}
        return;
    }
    if(f&RST){if(seq==rcv)falhar("TCP: conexão reiniciada pelo servidor.");else invalidos++;return;}
    if(!(f&ACK)||(f&SYN)||depois(a,nxt)||antes(a,una)){invalidos++;ack_vazio();return;}
    if(estado==ULTIMO_ACK){
        if(seq==rcv&&a==nxt&&!bytes&&!(f&FIN)){
            estado=FECHADO;brsh_linha("TCP: conexão encerrada (FIN/ACK).");
            if(modo_socket)resultado_socket=2;else if(!mostrar_http())brsh_linha("HTTP: resposta inválida ou incompleta.");
        }else if(f&FIN)reenvio();else invalidos++;
        return;
    }
    /* Aceitar dados futuros somente dentro da janela de 32 KiB. O bitmap
       conserva bytes recebidos, mas TCP/HTTP só expõe o prefixo contíguo. */
    bool futuro=depois(seq,rcv);
    uint32_t distancia=futuro?seq-rcv:0;
    if((futuro&&(distancia>CAP-total||bytes>CAP-total-distancia))||
       (!futuro&&antes(seq+(uint32_t)bytes+((f&FIN)?1u:0u),rcv))){
        invalidos++;ack_vazio();return;
    }
    unsigned repetidos=futuro?0u:(unsigned)(rcv-seq);
    if(repetidos>bytes){if(bytes||f&FIN)ack_vazio();return;}
    unsigned pos=total+(unsigned)distancia,novos=bytes-repetidos;
    if(novos>CAP-pos){
        if(futuro){invalidos++;ack_vazio();return;}
        enviar(nxt,RST|ACK,0,0);falhar("HTTP: resposta maior que o limite.");return;
    }
    unsigned fim=pos+novos;
    if((fin_pendente&&fim>fin_pos)||(f&FIN&&fin_pendente&&fim!=fin_pos)){invalidos++;ack_vazio();return;}
    /* Bytes sobrepostos, inclusive prefixo já entregue, não podem
       contradizer o segmento anterior. Bytes antes do início são ignorados. */
    unsigned validos=repetidos<total?repetidos:total;
    for(unsigned i=0;i<validos;i++){
        if((uint8_t)resposta[total-validos+i]!=p[h+repetidos-validos+i]){
            invalidos++;ack_vazio();return;
        }
    }
    for(unsigned i=0;i<novos;i++){
        unsigned k=pos+i;
        if((recebido_bits[k/8]&(1u<<(k%8)))&&(uint8_t)resposta[k]!=p[h+repetidos+i]){
            invalidos++;ack_vazio();return;
        }
    }
    /* Validar o FIN antes de publicar ACK/janela ou transmitir pendências.
       O perfil de pedido único só aceita fechamento após reconhecer todo
       o pedido. FIN contraditório não pode impedir sua retransmissão. */
    if(f&FIN){
        if(a!=nxt||(enviou&&(unsigned)(nxt-(inicial+1))!=pedido_n)){
            invalidos++;ack_vazio();return;
        }
        for(unsigned k=fim;k<CAP;k++)if(recebido_bits[k/8]&(1u<<(k%8))){invalidos++;ack_vazio();return;}
    }
    if(depois(a,una)){una=a;agendar();}
    janela_remota=ler16(p+14);
    if(!enviar_pendente()){falhar("TCP: falha ao enviar segmento pendente.");return;}
    if(f&FIN){fin_pendente=true;fin_pos=fim;}
    if(futuro&&novos)reordenados++;
    for(unsigned i=0;i<novos;i++){
        unsigned k=pos+i;resposta[k]=(char)p[h+repetidos+i];recebido_bits[k/8]|=(uint8_t)(1u<<(k%8));
    }
    unsigned anterior=total;
    while(total<CAP&&(recebido_bits[total/8]&(1u<<(total%8))))total++;
    rcv+=total-anterior;
    if(fin_pendente&&total==fin_pos){
        rcv++;if(!ack_vazio()){falhar("TCP: falha no ACK do FIN.");return;}
        estado=ULTIMO_ACK;nxt++;agendar();
        if(!reenvio())falhar("TCP: falha no FIN.");
    }else if(bytes||f&FIN||futuro){if(!ack_vazio())falhar("TCP: falha no ACK dos dados.");}

}
void tcp_http_atualizar(void){
    if(!estado)return;
    uint32_t t=relogio_pulsos();
    if((int32_t)(t-limite)>=0){falhar("TCP: tempo limite da conexão.");return;}
    if((estado==SYN_ENVIADO||una!=nxt)&&(int32_t)(t-prazo)>=0){
        if(++tentativas>4){falhar("TCP: tempo limite de confirmação.");return;}
        retransmissoes++;prazo=t+100;
        if(!reenvio())falhar("TCP: falha na retransmissão.");
    }
}
void tcp_http_status(void){
    brsh_escrever("TCP: TX ");brsh_numero(envios);brsh_escrever(" | RX ");brsh_numero(recebidos);brsh_escrever(" | inválidos ");brsh_numero(invalidos);brsh_linha("");
    brsh_escrever("Retransmissões: ");brsh_numero(retransmissoes);brsh_escrever(" | segmentos reordenados: ");brsh_numero(reordenados);brsh_escrever(" | HTTP concluídos: ");brsh_numero(concluidos);brsh_linha("");
}
