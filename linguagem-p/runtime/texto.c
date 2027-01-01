/* Biblioteca textual comum ao código P residente e ao ELF hospedado. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "abi.h"
#include "lp_gc.h"
#define CAP 512u
static void falha(const char *mensagem){
    printf("P TEXTO: %s.\n",mensagem);sistema_sair(1);
}
static unsigned utf8_passo(const char *s,unsigned n){
    if(!n)return 0;
    uint8_t a=(uint8_t)s[0];if(a<128)return 1;
    unsigned k=a>=0xc2&&a<=0xdf?2:a>=0xe0&&a<=0xef?3:a>=0xf0&&a<=0xf4?4:0;
    if(!k||k>n)return 0;
    for(unsigned i=1;i<k;i++)if(((uint8_t)s[i]&0xc0)!=0x80)return 0;
    uint8_t b=(uint8_t)s[1];
    if((a==0xe0&&b<0xa0)||(a==0xed&&b>=0xa0)||(a==0xf0&&b<0x90)||(a==0xf4&&b>=0x90))return 0;
    return k;
}
static unsigned marcas(const char *s,unsigned *indices){
    if(!s)falha("Cadeia ausente");
    unsigned n=(unsigned)strlen(s),num=0;
    if(n>=CAP)falha("Cadeia excede 511 bytes");
    for(unsigned pos=0;pos<n;){
        unsigned k=utf8_passo(s+pos,n-pos);if(!k)falha("Cadeia UTF-8 invalida");
        if(indices)indices[num]=pos;
        pos+=k;num++;
    }
    if(indices)indices[num]=n;
    return num;
}
static char *resultado(const char *s,unsigned n){
    if(n>=CAP)falha("Resultado excede 511 bytes");
    char b[CAP];memcpy(b,s,n);b[n]=0;
    char *r=lp_gc_duplicar_texto(b);if(!r)falha("Memoria insuficiente");return r;
}
static bool igual_n(const char *a,const char *b,unsigned n){
    for(unsigned i=0;i<n;i++)if(a[i]!=b[i])return false;
    return true;
}
static bool branco(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
int tamanho_caracteres(const char *s){return (int)marcas(s,0);}
char *trecho_texto(const char *s,int inicio,int qtd){
    unsigned pos[CAP],n=marcas(s,pos);
    if(inicio<0||qtd<0||(unsigned)inicio>n||(unsigned)qtd>n-(unsigned)inicio)falha("Trecho de texto fora do limite");
    return resultado(s+pos[inicio],pos[(unsigned)inicio+(unsigned)qtd]-pos[inicio]);
}
bool contem_texto(const char *s,const char *termo){
    marcas(s,0);marcas(termo,0);unsigned n=(unsigned)strlen(s),m=(unsigned)strlen(termo);
    if(m>n)return false;
    for(unsigned i=0;i+m<=n;i++)if(igual_n(s+i,termo,m))return true;
    return false;
}
static char *caixa(const char *s,bool maiuscula){
    marcas(s,0);unsigned n=(unsigned)strlen(s);char b[CAP];
    for(unsigned j=0;j<n;){
        unsigned k=utf8_passo(s+j,n-j);uint8_t c=(uint8_t)s[j];memcpy(b+j,s+j,k);
        if(k==1){
            if(maiuscula&&c>='a'&&c<='z')b[j]=(char)(c-32);
            else if(!maiuscula&&c>='A'&&c<='Z')b[j]=(char)(c+32);
        }else if(k==2&&c==0xc3){
            uint8_t d=(uint8_t)s[j+1];
            if(maiuscula&&d>=0xa0&&d<=0xbe&&d!=0xb7)b[j+1]=(char)(d-32);
            else if(!maiuscula&&d>=0x80&&d<=0x9e&&d!=0x97)b[j+1]=(char)(d+32);
        }
        j+=k;
    }
    return resultado(b,n);
}
char *maiusculo(const char *s){return caixa(s,true);}
char *minusculo(const char *s){return caixa(s,false);}
char *substituir_texto(const char *s,const char *antes,const char *depois){
    marcas(s,0);marcas(antes,0);marcas(depois,0);
    unsigned n=(unsigned)strlen(s),m=(unsigned)strlen(antes),k=(unsigned)strlen(depois),w=0;
    if(!m)falha("Substituicao exige busca nao vazia");
    char b[CAP];
    for(unsigned i=0;i<n;){
        if(m<=n-i&&igual_n(s+i,antes,m)){
            if(k>=CAP-w)falha("Substituicao excede 511 bytes");
            memcpy(b+w,depois,k);w+=k;i+=m;
        }else{
            if(w+1>=CAP)falha("Substituicao excede 511 bytes");
            b[w++]=s[i++];
        }
    }
    return resultado(b,w);
}
char *aparar_texto(const char *s){
    marcas(s,0);unsigned ini=0,fim=(unsigned)strlen(s);
    while(ini<fim&&branco(s[ini]))ini++;
    while(fim>ini&&branco(s[fim-1]))fim--;
    return resultado(s+ini,fim-ini);
}
bool comeca_com(const char *s,const char *prefixo){
    marcas(s,0);marcas(prefixo,0);unsigned n=(unsigned)strlen(s),m=(unsigned)strlen(prefixo);
    return m<=n&&igual_n(s,prefixo,m);
}
bool termina_com(const char *s,const char *sufixo){
    marcas(s,0);marcas(sufixo,0);unsigned n=(unsigned)strlen(s),m=(unsigned)strlen(sufixo);
    return m<=n&&igual_n(s+n-m,sufixo,m);
}
char *repetir_texto(const char *s,int vezes){
    marcas(s,0);unsigned n=(unsigned)strlen(s);
    if(vezes<0||(n&&(unsigned)vezes>(CAP-1)/n))falha("Repeticao de texto fora do limite");
    if(!n||!vezes)return resultado("",0);
    char b[CAP];for(unsigned i=0;i<(unsigned)vezes;i++)memcpy(b+i*n,s,n);
    return resultado(b,(unsigned)vezes*n);
}
static unsigned partes(const char *s,const char *sep,int indice,char **saida){
    marcas(s,0);marcas(sep,0);unsigned n=(unsigned)strlen(s),m=(unsigned)strlen(sep),ini=0,q=0;
    if(!m||(saida&&indice<0))falha("Separador vazio ou indice de parte invalido");
    for(unsigned i=0;;){
        bool fim=i==n,delim=!fim&&m<=n-i&&igual_n(s+i,sep,m);
        if(fim||delim){
            if(saida&&q==(unsigned)indice){*saida=resultado(s+ini,i-ini);return q;}
            q++;if(fim)break;i+=m;ini=i;
        }else i++;
    }
    if(saida)falha("Indice de parte fora do texto");
    return q;
}
int contar_partes(const char *s,const char *sep){return (int)partes(s,sep,0,0);}
char *parte_texto(const char *s,const char *sep,int indice){
    char *r=0;partes(s,sep,indice,&r);return r;
}
