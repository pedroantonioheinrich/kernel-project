#include "rede.h"
#include "tcp_http.h"
#include "dns.h"
#include "dhcp_prazos.h"
#include "rtl8139.h"
#include "rtl8139_fila.h"
#include "arquitetura.h"
#include "brsh.h"
// Laboratório QEMU restrito: DHCPv4, Ethernet, ARP, IPv4, ICMP e UDP/TFTP.
static uint8_t ip[4],oferta[4];
static const uint8_t roteador[4]={10,0,2,2},servidor_http[4]={10,0,2,100},zero[4]={0},todos[4]={255,255,255,255};
static const uint8_t mac_gateway_qemu[6]={0x52,0x55,0x0a,0,2,2};
static const uint8_t broadcast[6]={255,255,255,255,255,255};
static uint8_t mac_roteador[6],mac_http[6],quadro[RTL_QUADRO_MAX];
static const uint8_t servidor_dns[4]={10,0,2,3};
static uint8_t mac_dns[6],ultimo_dns_ip[4],tcp_destino[4];
static char nome_dns[DNS_NOME_MAX];
static uint16_t dns_id,dns_porta;
static unsigned dns_tentativas;
static bool dns_ok;
static dns_cache cache_dns;static unsigned cache_acertos;
static uint32_t inicio,prazo,nonce,xid,dhcp_prazo,expira,concessao,dhcp_proxima;
static bool dhcp_renovando;
static uint32_t dhcp_renovacoes;
static uint16_t sequencia,id_ip,porta_tftp,porta_servidor,ultimo_bloco;
static unsigned fase,dhcp_estado,dhcp_tentativas,tftp_tentativas,tftp_total;
// fase: 0 ocioso; 1 ARP ping; 2 Echo; 3 ARP TFTP; 4 TFTP; 5 ARP HTTP; 6 TCP/HTTP; 7 ARP socket; 8 ARP DNS; 9 DNS.
static bool resolvido,resolvido_http;
static unsigned rota_http;
static int socket_dono=-1;
static bool socket_falha,socket_direto;
static uint32_t respostas,ignorados,udp_tx,udp_rx,udp_invalidos;
static char texto_tftp[2049];
static uint32_t tftp_final;
static bool iguais(const uint8_t *a,const uint8_t *b,unsigned n){for(unsigned i=0;i<n;i++)if(a[i]!=b[i])return false;return true;}
static uint16_t ler16(const uint8_t *p){return (uint16_t)(((uint16_t)p[0]<<8)|p[1]);}
static uint32_t ler32(const uint8_t *p){return ((uint32_t)ler16(p)<<16)|ler16(p+2);}
static void por16(uint8_t *p,uint16_t x){p[0]=(uint8_t)(x>>8);p[1]=(uint8_t)x;}
static void por32(uint8_t *p,uint32_t x){por16(p,(uint16_t)(x>>16));por16(p+2,(uint16_t)x);}
static uint32_t somar(const uint8_t *p,unsigned n){
    uint32_t soma=0;while(n>=2){soma+=ler16(p);p+=2;n-=2;}if(n)soma+=(uint16_t)p[0]<<8;return soma;
}
static uint16_t finalizar_soma(uint32_t soma){
    while(soma>>16)soma=(soma&0xffffu)+(soma>>16);
    return (uint16_t)~soma;
}
static uint16_t checksum(const uint8_t *p,unsigned n){return finalizar_soma(somar(p,n));}
static uint16_t checksum_udp(const uint8_t *origem,const uint8_t *destino,const uint8_t *udp,unsigned n){
    return finalizar_soma(somar(origem,4)+somar(destino,4)+17u+n+somar(udp,n));
}
static void ethernet(uint8_t *q,const uint8_t *dest,uint16_t tipo){
    memcpy(q,dest,6);memcpy(q+6,rtl_mac(),6);por16(q+12,tipo);
}
static void ipv4(uint8_t *h,const uint8_t *orig,const uint8_t *dest,unsigned tamanho,uint8_t protocolo){
    memset(h,0,20);h[0]=0x45;por16(h+2,(uint16_t)(20+tamanho));por16(h+4,++id_ip);
    h[8]=64;h[9]=protocolo;memcpy(h+12,orig,4);memcpy(h+16,dest,4);por16(h+10,checksum(h,20));
}
static bool udp_enviar(const uint8_t *mac,const uint8_t *orig,const uint8_t *dest,uint16_t po,uint16_t pd,const uint8_t *dados,unsigned n){
    if(n>RTL_QUADRO_MAX-42u)return false;
    uint8_t q[RTL_QUADRO_MAX];uint8_t *h=q+14,*p=h+20;unsigned tam=n+8;
    ethernet(q,mac,0x0800);ipv4(h,orig,dest,tam,17);
    por16(p,po);por16(p+2,pd);por16(p+4,(uint16_t)tam);por16(p+6,0);memcpy(p+8,dados,n);
    uint16_t c=checksum_udp(orig,dest,p,tam);por16(p+6,c?c:0xffff);
    if(!rtl_enviar(q,42+n))return false;
    udp_tx++;return true;
}
bool rede_tcp_enviar(const uint8_t *segmento,unsigned n){
    if(!rede_pronta()||!resolvido_http||n<20||n>RTL_QUADRO_MAX-34)return false;
    uint8_t q[RTL_QUADRO_MAX];ethernet(q,mac_http,0x0800);ipv4(q+14,ip,tcp_destino,n,6);
    memcpy(q+34,segmento,n);return rtl_enviar(q,34+n);
}
static bool arp_enviar(unsigned op,const uint8_t *dest,const uint8_t *dip){
    uint8_t q[42]={0};
    ethernet(q,dest,0x0806);por16(q+14,1);por16(q+16,0x0800);q[18]=6;q[19]=4;por16(q+20,(uint16_t)op);
    memcpy(q+22,rtl_mac(),6);memcpy(q+28,ip,4);
    if(op==2)memcpy(q+32,dest,6);
    memcpy(q+38,dip,4);return rtl_enviar(q,sizeof q);
}
static void mac_texto(const uint8_t *m){
    const char *h="0123456789ABCDEF";char s[18];unsigned j=0;
    for(unsigned i=0;i<6;i++){if(i)s[j++]=':';s[j++]=h[m[i]>>4];s[j++]=h[m[i]&15];}s[j]=0;brsh_linha(s);
}
static void ip_texto(const uint8_t *p){for(unsigned i=0;i<4;i++){if(i)brsh_escrever(".");brsh_numero(p[i]);}}
static void falha(const char *msg){fase=0;resolvido=false;brsh_linha(msg);}
static bool endereco_valido(const uint8_t *p){return p[0]==10&&p[1]==0&&p[2]==2&&p[3]>=4&&p[3]<255;}
static bool dhcp_enviar(void){
    uint8_t d[300]={0};d[0]=1;d[1]=1;d[2]=6;por32(d+4,xid);memcpy(d+28,rtl_mac(),6);
    if(dhcp_renovando)memcpy(d+12,ip,4);else por16(d+10,0x8000);
    por32(d+236,0x63825363);unsigned i=240;
    d[i++]=53;d[i++]=1;d[i++]=dhcp_estado==1?1:3;
    d[i++]=61;d[i++]=7;d[i++]=1;memcpy(d+i,rtl_mac(),6);i+=6;
    if(dhcp_estado==2){d[i++]=50;d[i++]=4;memcpy(d+i,oferta,4);i+=4;d[i++]=54;d[i++]=4;memcpy(d+i,roteador,4);i+=4;}
    d[i++]=55;d[i++]=3;d[i++]=1;d[i++]=3;d[i++]=51;d[i++]=255;
    dhcp_prazo=relogio_pulsos()+200;
    if(dhcp_renovando)return udp_enviar(mac_gateway_qemu,ip,roteador,68,67,d,sizeof d);
    return udp_enviar(broadcast,zero,todos,68,67,d,sizeof d);
}
static void dhcp_programar(uint32_t segundos,uint32_t t1){
    dhcp_prazos p=dhcp_agendar(relogio_pulsos(),segundos,t1);
    concessao=segundos;expira=p.expira;dhcp_proxima=p.renova;
}
static void dhcp_falha_renovacao(void){
    dhcp_renovando=false;dhcp_proxima=dhcp_repetir(relogio_pulsos(),expira);
    brsh_linha("DHCP: renovação sem resposta; concessão mantida.");
}
static void dhcp_iniciar_renovacao(void){
    dhcp_renovando=true;
    xid+=0x9e3779b9u+relogio_pulsos()+((uint32_t)rtl_mac()[5]<<8);
    brsh_linha("DHCP: REQUEST unicast de renovação.");
    if(!dhcp_enviar())dhcp_falha_renovacao();
}
void rede_dhcp_renovar(void){
    if(!rtl_ativo()||dhcp_estado!=3||dhcp_vencido(relogio_pulsos(),expira)){
        brsh_linha("DHCP: sem concessão válida. Digite DHCP.");return;
    }
    if(dhcp_renovando){brsh_linha("DHCP: renovação em andamento.");return;}
    /* Renovação conserva IP e transporte, independentemente da fase. */
    dhcp_iniciar_renovacao();
}
static void dhcp_recomecar(void){
    if(socket_dono>=0)socket_falha=true;
    fase=0;resolvido=false;resolvido_http=false;dns_ok=false;dns_cache_limpar(&cache_dns);cache_acertos=0;tcp_http_cancelar();tftp_final=0;memset(ip,0,4);memset(oferta,0,4);concessao=0;dhcp_renovando=false;dhcp_proxima=0;dhcp_estado=1;dhcp_tentativas=1;
    xid+=0x9e3779b9u+relogio_pulsos()+((uint32_t)rtl_mac()[5]<<8);
    brsh_linha("DHCP: DISCOVER enviado.");
    if(!dhcp_enviar())brsh_linha("DHCP: transmissão pendente.");
}
void rede_dhcp(void){
    if(!rtl_ativo()){rede_status();return;}
    if(dhcp_estado==1||dhcp_estado==2){brsh_linha("DHCP: descoberta em andamento.");return;}
    if(fase||socket_dono>=0){brsh_linha("DHCP: aguarde a operação de rede.");return;}
    dhcp_recomecar();
}
static void receber_dhcp(const uint8_t *d,unsigned n,const uint8_t *dest){
    if((dhcp_estado!=1&&dhcp_estado!=2&&!(dhcp_estado==3&&dhcp_renovando))||n<241||d[0]!=2||d[1]!=1||d[2]!=6||
       ler32(d+4)!=xid||!iguais(d+28,rtl_mac(),6)||ler32(d+236)!=0x63825363){ignorados++;return;}
    unsigned tipo=0;bool fim=false,servidor=false,mascara=false,lease=false,t1_visto=false;uint32_t segundos=0,t1=0;
    for(unsigned i=240;i<n;){
        unsigned op=d[i++];if(op==0)continue;if(op==255){fim=true;break;}
        if(i>=n){ignorados++;return;}unsigned tam=d[i++];if(tam>n-i){ignorados++;return;}
        if(op==53){if(tam!=1||tipo){ignorados++;return;}tipo=d[i];}
        else if(op==54){if(tam!=4||servidor||!iguais(d+i,roteador,4)){ignorados++;return;}servidor=true;}
        else if(op==1){if(tam!=4||mascara||ler32(d+i)!=0xffffff00u){ignorados++;return;}mascara=true;}
        else if(op==3){if(tam<4||tam%4||!iguais(d+i,roteador,4)){ignorados++;return;}}
        else if(op==51){if(tam!=4||lease){ignorados++;return;}lease=true;segundos=ler32(d+i);}
        else if(op==58){if(tam!=4||t1_visto){ignorados++;return;}t1_visto=true;t1=ler32(d+i);}
        i+=tam;
    }
    if(!fim||!servidor){ignorados++;return;}
    if(dhcp_renovando){
        if(dhcp_vencido(relogio_pulsos(),expira)||(!iguais(dest,todos,4)&&!iguais(dest,ip,4))){ignorados++;return;}
        if(tipo==6){brsh_linha("DHCP: renovação recusada; nova descoberta.");dhcp_recomecar();return;}
        if(tipo!=5||!iguais(d+16,ip,4)||!mascara||!lease||!segundos){ignorados++;return;}
        dhcp_renovando=false;dhcp_programar(segundos,t1);dhcp_renovacoes++;
        brsh_linha("DHCP: renovação confirmada; endereço preservado.");return;
    }
    if(tipo==6&&dhcp_estado==2){dhcp_estado=0;brsh_linha("DHCP: endereço recusado; digite DHCP para tentar novamente.");return;}
    if(!endereco_valido(d+16)||(!iguais(dest,todos,4)&&!iguais(dest,d+16,4))||!mascara||!lease||!segundos){ignorados++;return;}
    if(tipo==2&&dhcp_estado==1){
        memcpy(oferta,d+16,4);dhcp_estado=2;dhcp_tentativas=1;
        brsh_escrever("DHCP: OFFER ");ip_texto(oferta);brsh_linha("");brsh_linha("DHCP: REQUEST enviado.");dhcp_enviar();return;
    }
    if(tipo==5&&dhcp_estado==2&&iguais(d+16,oferta,4)){
        memcpy(ip,oferta,4);dhcp_estado=3;dhcp_programar(segundos,t1);
        brsh_escrever("DHCP: ACK, IPv4 ");ip_texto(ip);brsh_linha("/24");return;
    }
    ignorados++;
}
static void eco_enviar(void){
    uint8_t q[14+20+12]={0};uint8_t *h=q+14,*p=h+20;
    ethernet(q,mac_roteador,0x0800);ipv4(h,ip,roteador,12,1);
    p[0]=8;por16(p+4,0x4252);por16(p+6,sequencia);por32(p+8,nonce);por16(p+2,checksum(p,12));
    fase=2;inicio=relogio_pulsos();prazo=inicio+200;
    if(!rtl_enviar(q,sizeof q))falha("PING: falha ao transmitir ICMP.");
}
static bool tftp_rrq(void){
    static const uint8_t pedido[]={0,1,'o','l','a','.','t','x','t',0,'o','c','t','e','t',0};
    return udp_enviar(mac_roteador,ip,roteador,porta_tftp,69,pedido,sizeof pedido);
}
static bool tftp_ack(void){
    uint8_t d[4]={0,4,0,0};por16(d+2,ultimo_bloco);
    return udp_enviar(mac_roteador,ip,roteador,porta_tftp,porta_servidor,d,4);
}
static void tftp_enviar(void){
    fase=4;porta_tftp=(uint16_t)(49152u+(++sequencia&16383u));porta_servidor=0;ultimo_bloco=0;tftp_total=0;tftp_final=0;tftp_tentativas=1;
    prazo=relogio_pulsos()+200;
    if(!tftp_rrq())falha("TFTP: falha no pedido UDP.");
}
static void receber_tftp(const uint8_t *p,unsigned n,uint16_t po,uint16_t pd){
    if(pd!=porta_tftp||n<4||!po||(!resolvido)|| (porta_servidor&&po!=porta_servidor)){ignorados++;return;}
    if(fase!=4){
        if(tftp_final&&(int32_t)(relogio_pulsos()-tftp_final)<0&&ler16(p)==3&&ler16(p+2)==ultimo_bloco&&n<=516)tftp_ack();
        else ignorados++;
        return;
    }
    unsigned op=ler16(p),bloco=ler16(p+2);
    if(op==5){falha("TFTP: servidor recusou o arquivo de demonstração.");return;}
    if(op!=3||n>516||(!porta_servidor&&bloco!=1)){ignorados++;return;}
    if(bloco==ultimo_bloco&&porta_servidor){tftp_ack();return;}
    if(bloco!=(unsigned)ultimo_bloco+1){ignorados++;return;}
    unsigned bytes=n-4;if(bytes>2048-tftp_total){falha("TFTP: limite do laboratório (2048 bytes).");return;}
    for(unsigned i=0;i<bytes;i++){uint8_t c=p[4+i];if(c!=10&&(c<32||c>126)){falha("TFTP: somente texto ASCII neste laboratório.");return;}}
    porta_servidor=po;ultimo_bloco=(uint16_t)bloco;memcpy(texto_tftp+tftp_total,p+4,bytes);tftp_total+=bytes;
    if(!tftp_ack()){falha("TFTP: falha no ACK.");return;}
    prazo=relogio_pulsos()+200;tftp_tentativas=1;
    if(bytes<512){texto_tftp[tftp_total]=0;fase=0;tftp_final=relogio_pulsos()+400;
        brsh_escrever("TFTP: recebido ola.txt (");brsh_numero(tftp_total);brsh_linha(" bytes).");brsh_linha(texto_tftp);}
}
void rede_iniciar(void){
    if(rtl_ativo()){serial_linha("REDE: RTL8139 ativa");dhcp_recomecar();}
    else serial_linha("REDE: sem placa RTL8139");
}
void rede_udp(void){
    brsh_escrever("UDP: TX ");brsh_numero(udp_tx);brsh_escrever(" | RX ");brsh_numero(udp_rx);brsh_escrever(" | inválidos ");brsh_numero(udp_invalidos);brsh_linha("");
}
void rede_status(void){
    if(!rtl_ativo()){brsh_linha("Rede desativada. No Nobara: make executar REDE=1");return;}
    brsh_linha("Ethernet RTL8139 | rede virtual QEMU");
    brsh_escrever("MAC: ");mac_texto(rtl_mac());
    if(rede_pronta()){brsh_escrever("IPv4 DHCP: ");ip_texto(ip);brsh_linha("/24 | Roteador virtual: 10.0.2.2");
        brsh_escrever("Concessão anunciada: ");brsh_numero(concessao);brsh_linha(" s");
        brsh_escrever("Renovações DHCP: ");brsh_numero(dhcp_renovacoes);brsh_linha("");}
    else brsh_linha(dhcp_estado?"DHCP: adquirindo endereço...":"DHCP: sem endereço. Digite DHCP.");
    if(resolvido){brsh_escrever("ARP do roteador: ");mac_texto(mac_roteador);}
    else brsh_linha("ARP do roteador: não resolvido");
    brsh_escrever("Cache DNS: ");brsh_numero(dns_cache_total(&cache_dns,relogio_pulsos()));brsh_escrever(" entradas | acertos: ");brsh_numero(cache_acertos);brsh_linha("");
    if(dns_ok){brsh_escrever("DNS: ");brsh_escrever(nome_dns);brsh_escrever(" = ");ip_texto(ultimo_dns_ip);brsh_linha("");}
    brsh_escrever("Quadros TX: ");brsh_numero(rtl_tx());brsh_escrever(" | RX: ");brsh_numero(rtl_rx());brsh_linha("");
    brsh_escrever("TX concluídos: ");brsh_numero(rtl_tx_ok());brsh_escrever(" | falhas: ");brsh_numero(rtl_tx_falhas());
    brsh_escrever(" | interrompidos: ");brsh_numero(rtl_tx_interrompidos());brsh_escrever(" | pendentes: ");brsh_numero(rtl_tx_pendentes());brsh_linha("");
    brsh_escrever("Voltas RX: ");brsh_numero(rtl_rx_voltas());brsh_linha("");
    brsh_escrever("Erros do driver: ");brsh_numero(rtl_erros());brsh_escrever(" | Ignorados: ");brsh_numero(ignorados);brsh_linha("");
    brsh_escrever("Respostas ICMP: ");brsh_numero(respostas);brsh_linha("");rede_udp();tcp_http_status();
}
static bool pronta(void){
    if(!rtl_ativo()){rede_status();return false;}
    if(!rede_pronta()){brsh_linha("Rede: aguarde o DHCP ou digite DHCP.");return false;}
    if(fase||socket_dono>=0){brsh_linha("Rede: aguarde a operação atual.");return false;}return true;
}
static bool dns_enviar(void){
    uint8_t dados[DNS_PACOTE_MAX];unsigned n=dns_pedido(nome_dns,dns_id,dados,sizeof dados);
    if(!n)return false;
    prazo=relogio_pulsos()+200;fase=9;
    return udp_enviar(mac_dns,ip,servidor_dns,dns_porta,53,dados,n);
}
static void dns_erro(const char *msg){fase=0;dns_ok=false;if(socket_dono>=0&&socket_direto)socket_falha=true;brsh_linha(msg);}
static bool direto_arp(void){
    memcpy(tcp_destino,ultimo_dns_ip,4);fase=10;prazo=relogio_pulsos()+200;
    brsh_escrever("HTTP DIRETO: IPv4 público ");ip_texto(tcp_destino);brsh_linha(":80");
    return arp_enviar(1,broadcast,roteador);
}
static bool dns_iniciar(const char *nome){
    copiar_texto(nome_dns,nome,sizeof nome_dns);dns_ok=false;
    dns_id=(uint16_t)(++sequencia^(uint16_t)relogio_pulsos()^0x4659u);
    dns_porta=(uint16_t)(53000u+(sequencia%10000u));dns_tentativas=1;
    fase=8;prazo=relogio_pulsos()+200;
    brsh_linha("DNS: resolvendo servidor virtual 10.0.2.3.");
    return arp_enviar(1,broadcast,servidor_dns);
}
void rede_dns(const char *nome){
    if(!dns_nome_valido(nome)){brsh_linha("DNS: use um domínio público, exemplo DNS example.com.");return;}
    if(!pronta())return;
    socket_direto=false;if(!dns_iniciar(nome))dns_erro("DNS: falha ARP.");
}
void rede_ping(const char *destino){
    if(*destino&&strcmp(destino,"10.0.2.2")){brsh_linha("PING: somente 10.0.2.2 (roteador virtual).");return;}
    if(!pronta())return;
    sequencia++;nonce=relogio_pulsos()^((uint32_t)sequencia<<16)^0x42525047u;
    resolvido=false;fase=1;prazo=relogio_pulsos()+200;
    brsh_linha("PING 10.0.2.2: resolvendo endereço por ARP...");
    if(!arp_enviar(1,broadcast,roteador))falha("PING: falha ao transmitir ARP.");
}
void rede_baixar(const char *nome){
    if(*nome&&strcmp(nome,"ola.txt")){brsh_linha("BAIXAR: somente ola.txt, arquivo público do laboratório.");return;}
    if(!pronta())return;
    resolvido=false;fase=3;prazo=relogio_pulsos()+200;
    brsh_linha("TFTP: solicitando ola.txt por UDP...");
    if(!arp_enviar(1,broadcast,roteador))falha("TFTP: falha ao transmitir ARP.");
}
void rede_http(const char *rota){
    unsigned escolha;
    if(!*rota||!strcmp(rota,"/"))escolha=0;
    else if(!strcmp(rota,"/longo"))escolha=1;
    else if(!strcmp(rota,"/erro"))escolha=2;
    else {brsh_linha("HTTP: somente /, /longo ou /erro do laboratório 10.0.2.100:8080.");return;}
    if(!pronta())return;
    rota_http=escolha;socket_direto=false;memcpy(tcp_destino,servidor_http,4);resolvido_http=false;fase=5;prazo=relogio_pulsos()+200;
    brsh_linha("HTTP: resolvendo servidor virtual 10.0.2.100:8080.");
    if(!arp_enviar(1,broadcast,servidor_http)){fase=0;brsh_linha("HTTP: falha ao enviar ARP.");}
}
void rede_tcp(void){tcp_http_status();}
bool rede_pronta(void){return rtl_ativo()&&dhcp_estado==3&&!dhcp_vencido(relogio_pulsos(),expira);}
void rede_informacoes(rede_info *saida){
    if(!saida)return;
    memset(saida,0,sizeof *saida);saida->placa=rtl_ativo();saida->dhcp=rede_pronta();
    saida->dns=dns_ok;saida->ocupada=fase||socket_dono>=0;
    saida->dns_cache_total=dns_cache_total(&cache_dns,relogio_pulsos());saida->dns_cache_acertos=cache_acertos;
    if(saida->dhcp){memcpy(saida->ipv4,ip,4);saida->lease=concessao;}
    if(dns_ok){memcpy(saida->dns_ipv4,ultimo_dns_ip,4);copiar_texto(saida->nome_dns,nome_dns,sizeof saida->nome_dns);}
    if(saida->placa){saida->tx=rtl_tx();saida->rx=rtl_rx();saida->erros=rtl_erros();saida->ignorados=ignorados;}
}
int32_t rede_socket_abrir(unsigned dono){
    if(socket_dono>=0||fase)return -16;
    if(!rede_pronta())return -100;
    socket_dono=(int)dono;socket_direto=false;memcpy(tcp_destino,servidor_http,4);socket_falha=false;resolvido_http=false;fase=7;prazo=relogio_pulsos()+200;
    if(!arp_enviar(1,broadcast,servidor_http)){fase=0;socket_dono=-1;return -5;}
    return 1;
}
int32_t rede_socket_abrir_direto(unsigned dono,const char *nome){
    if(socket_dono>=0||fase)return -16;
    if(!rede_pronta())return -100;
    uint8_t literal[4];bool numero=dns_ipv4_literal(nome,literal);
    if(numero&&!dns_ipv4_publico(literal))return -13;
    if(!numero&&!dns_nome_valido(nome))return -22;
    socket_dono=(int)dono;socket_falha=false;socket_direto=true;resolvido_http=false;
    bool ok;
    if(numero){dns_ok=false;memcpy(ultimo_dns_ip,literal,4);ok=direto_arp();}
    else if(dns_cache_ler(&cache_dns,nome,relogio_pulsos(),ultimo_dns_ip)){
        copiar_texto(nome_dns,nome,sizeof nome_dns);dns_ok=true;cache_acertos++;
        brsh_escrever("DNS: cache válido ");brsh_escrever(nome_dns);brsh_escrever(" = ");ip_texto(ultimo_dns_ip);brsh_linha("");
        ok=direto_arp();
    }else ok=dns_iniciar(nome);
    if(!ok){fase=0;socket_dono=-1;socket_direto=false;return -5;}
    return 1;
}
static bool socket_proprio(unsigned dono,uint32_t d){return socket_dono==(int)dono&&d==1;}
int32_t rede_socket_estado(unsigned dono,uint32_t d){
    if(!socket_proprio(dono,d))return -9;
    if(socket_falha||!rede_pronta())return -5;
    return fase==7||fase==8||fase==9||fase==10?0:tcp_socket_estado();
}
int32_t rede_socket_enviar(unsigned dono,uint32_t d,const uint8_t *dados,unsigned n){
    int32_t e=rede_socket_estado(dono,d);if(e<0)return e;if(!e)return -11;
    return tcp_socket_enviar(dados,n);
}
int32_t rede_socket_ler(unsigned dono,uint32_t d,uint8_t *dados,unsigned n){
    int32_t e=rede_socket_estado(dono,d);if(e<0)return e;if(!e)return -11;
    return tcp_socket_ler(dados,n);
}
void rede_socket_liberar(unsigned dono){
    if(socket_dono!=(int)dono)return;
    if(fase==6)tcp_http_cancelar();
    if(fase==6||fase==7||(socket_direto&&(fase==8||fase==9||fase==10)))fase=0;
    socket_dono=-1;socket_falha=false;socket_direto=false;resolvido_http=false;
}
int32_t rede_socket_fechar(unsigned dono,uint32_t d){
    if(!socket_proprio(dono,d))return -9;
    rede_socket_liberar(dono);return 0;
}
static void receber_arp(const uint8_t *q,unsigned n){
    if(!rede_pronta()||n<42||ler16(q+14)!=1||ler16(q+16)!=0x0800||q[18]!=6||q[19]!=4||
       !iguais(q+6,q+22,6)||(!iguais(q+28,roteador,4)&&!iguais(q+28,servidor_http,4)&&!iguais(q+28,servidor_dns,4))||!iguais(q+38,ip,4)){ignorados++;return;}
    unsigned op=ler16(q+20);
    if(op==1){if(!arp_enviar(2,q+22,q+28))ignorados++;return;}
    if(op!=2||!iguais(q+32,rtl_mac(),6)||!iguais(q,rtl_mac(),6)||(q[22]&1)){ignorados++;return;}
    if(fase==8&&iguais(q+28,servidor_dns,4)){
        memcpy(mac_dns,q+22,6);
        if(!dns_enviar())dns_erro("DNS: falha ao transmitir consulta.");
        return;
    }
    if(fase==10&&socket_direto&&socket_dono>=0&&iguais(q+28,roteador,4)){
        memcpy(mac_http,q+22,6);resolvido_http=true;fase=6;
        if(!tcp_socket_iniciar_porta(ip,tcp_destino,80)){fase=0;socket_falha=true;}
        return;
    }
    if((fase==5||fase==7)&&iguais(q+28,servidor_http,4)){
        bool socket=fase==7;
        memcpy(mac_http,q+22,6);resolvido_http=true;fase=6;
        brsh_escrever("ARP HTTP resolvido: ");mac_texto(mac_http);
        if(!(socket?tcp_socket_iniciar(ip,servidor_http):tcp_http_iniciar(ip,servidor_http,rota_http))){fase=0;if(socket)socket_falha=true;}
        return;
    }
    if((fase!=1&&fase!=3)||!iguais(q+28,roteador,4)){ignorados++;return;}
    memcpy(mac_roteador,q+22,6);resolvido=true;
    brsh_escrever("ARP resolvido: ");mac_texto(mac_roteador);
    if(fase==1)eco_enviar();else tftp_enviar();
}
static void receber_ip(const uint8_t *q,unsigned n){
    if(n<14+20||(!iguais(q,rtl_mac(),6)&&!iguais(q,broadcast,6))){ignorados++;return;}
    const uint8_t *h=q+14;unsigned ihl=(h[0]&15u)*4u,total=ler16(h+2);
    if((h[0]>>4)!=4||ihl<20||ihl>n-14||total<ihl||total>n-14||
       (!h[8])||(ler16(h+6)&0xbfffu)||(h[9]==6?!iguais(h+12,tcp_destino,4):(!iguais(h+12,roteador,4)&&!(h[9]==17&&iguais(h+12,servidor_dns,4))))||checksum(h,ihl)){ignorados++;return;}
    const uint8_t *p=h+ihl;unsigned bytes=total-ihl;
    if(h[9]==6){
        // O SLIRP anuncia o MAC virtual .100 por ARP, mas entrega TCP pelo MAC do gateway.
        if(fase==6&&rede_pronta()&&resolvido_http&&iguais(h+16,ip,4)&&iguais(q,rtl_mac(),6)&&(iguais(q+6,mac_http,6)||iguais(q+6,mac_gateway_qemu,6)))
            tcp_http_receber(p,bytes);
        else ignorados++;
        return;
    }
    if(h[9]==17){
        if(bytes<8||ler16(p+4)!=bytes||(ler16(p+6)&&checksum_udp(h+12,h+16,p,bytes))){udp_invalidos++;return;}
        udp_rx++;uint16_t po=ler16(p),pd=ler16(p+2);
        if(po==67&&pd==68){
            if(!iguais(h+12,roteador,4)||!iguais(q+6,mac_gateway_qemu,6)){ignorados++;return;}
            receber_dhcp(p+8,bytes-8,h+16);return;
        }
        if(!rede_pronta()){ignorados++;return;}
        if(fase==9&&po==53&&pd==dns_porta&&iguais(h+12,servidor_dns,4)&&iguais(h+16,ip,4)&&iguais(q,rtl_mac(),6)&&
           (iguais(q+6,mac_dns,6)||iguais(q+6,mac_gateway_qemu,6))){
            uint32_t ttl;int r=dns_resposta_ttl(p+8,bytes-8,dns_id,nome_dns,ultimo_dns_ip,&ttl);
            if(r==-22){ignorados++;return;}
            if(r<0){dns_erro(r==-11?"DNS: resposta truncada (TCP DNS não implementado).":"DNS: nenhum IPv4 público encontrado.");return;}
            dns_cache_gravar(&cache_dns,nome_dns,ultimo_dns_ip,relogio_pulsos(),(ttl>300u?300u:ttl)*FREQUENCIA_RELOGIO);
            fase=0;dns_ok=true;brsh_escrever("DNS: resposta A ");brsh_escrever(nome_dns);brsh_escrever(" = ");ip_texto(ultimo_dns_ip);brsh_linha("");
            if(socket_direto&&socket_dono>=0&&!direto_arp())dns_erro("HTTP direto: falha ARP do roteador.");
            return;
        }

        if(iguais(h+16,ip,4)&&iguais(q,rtl_mac(),6)&&iguais(q+6,mac_roteador,6))
            receber_tftp(p+8,bytes-8,po,pd);
        else ignorados++;
        return;
    }
    if(h[9]!=1||!rede_pronta()||fase!=2||!resolvido||bytes!=12||!iguais(h+16,ip,4)||!iguais(q,rtl_mac(),6)||!iguais(q+6,mac_roteador,6)){ignorados++;return;}
    uint8_t esperado[4];por32(esperado,nonce);
    if(p[0]!=0||p[1]||ler16(p+4)!=0x4252||ler16(p+6)!=sequencia||!iguais(p+8,esperado,4)||checksum(p,12)){ignorados++;return;}
    fase=0;respostas++;
    brsh_escrever("Resposta ICMP de 10.0.2.2 | ");brsh_numero((relogio_pulsos()-inicio)*10u);brsh_linha(" ms");
}
void rede_atualizar(void){
    /* Antes de RX, nenhuma conexão antiga pode aceitar dados com lease
       vencida. XID novo também invalida ACKs da concessão anterior. */
    if(rtl_ativo()&&dhcp_estado==3&&dhcp_vencido(relogio_pulsos(),expira)){
        brsh_linha("DHCP: concessão vencida; solicitando novamente.");dhcp_recomecar();
    }
    if(rtl_ativo())for(unsigned i=0;i<8;i++){
        unsigned n=rtl_receber(quadro,sizeof quadro);if(!n)break;
        if(!rtl_ethernet_local(quadro,n,rtl_mac())){ignorados++;continue;}
        uint16_t tipo=ler16(quadro+12);
        if(tipo==0x0806)receber_arp(quadro,n);else if(tipo==0x0800)receber_ip(quadro,n);else ignorados++;
    }
    uint32_t agora=relogio_pulsos();
    if((dhcp_estado==1||dhcp_estado==2)&&(int32_t)(agora-dhcp_prazo)>=0){
        if(++dhcp_tentativas>3){dhcp_estado=0;brsh_linha("DHCP: tempo limite. Digite DHCP para tentar novamente.");}
        else dhcp_enviar();
    }else if(dhcp_estado==3){
        switch(dhcp_proceder(agora,expira,dhcp_proxima,dhcp_prazo,dhcp_renovando)){
        case DHCP_EXPIRAR:brsh_linha("DHCP: concessão vencida; solicitando novamente.");dhcp_recomecar();break;
        case DHCP_TIMEOUT:dhcp_falha_renovacao();break;
        case DHCP_RENOVAR:dhcp_iniciar_renovacao();break;
        default:break;
        }
    }
    if(fase==6){tcp_http_atualizar();if(!tcp_http_ativo())fase=0;}
    else if(fase&&(int32_t)(agora-prazo)>=0){
        if(fase==8)dns_erro("DNS: tempo limite ARP; use REDE=3.");
        else if(fase==9){if(++dns_tentativas<=3){if(!dns_enviar())dns_erro("DNS: falha na retransmissão.");}else dns_erro("DNS: tempo limite; verifique REDE=3 e internet.");}
        else if(fase==4&&++tftp_tentativas<=3){prazo=agora+200;if(!(porta_servidor?tftp_ack():tftp_rrq()))falha("TFTP: falha na retransmissão.");}
        else if(fase==7||fase==10){fase=0;socket_falha=true;brsh_linha("Socket: tempo limite ARP.");}
        else falha(fase==1?"PING: tempo limite ARP.":fase==2?"PING: tempo limite ICMP.":fase==3?"TFTP: tempo limite ARP.":fase==5?"HTTP: tempo limite ARP.":"TFTP: tempo limite UDP.");
    }
    if(tftp_final&&(int32_t)(agora-tftp_final)>=0)tftp_final=0;
}
