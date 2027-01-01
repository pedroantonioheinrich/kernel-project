#include "p_json.h"
#define JSON_MAX_BYTES 511u
#define JSON_MAX_PROF 16u
typedef struct {const char *p,*fim;} leitor;
typedef enum {J_CADEIA,J_NUMERO,J_BOOL,J_NULO,J_OBJETO,J_VETOR} tipo_json;
typedef struct {const char *ini,*fim;tipo_json tipo;unsigned n;} valor;
static void branco(leitor *l){while(l->p<l->fim&&(*l->p==' '||*l->p=='\t'||*l->p=='\n'||*l->p=='\r'))l->p++;}
static bool tomar(leitor *l,char c){if(l->p>=l->fim||*l->p!=c)return false;l->p++;return true;}
static bool digito(char c){return c>='0'&&c<='9';}
static int hex(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
static bool unicode4(leitor *l,unsigned *v){
    if(l->fim-l->p<4)return false;
    *v=0;for(unsigned i=0;i<4;i++){int d=hex(*l->p++);if(d<0)return false;*v=*v*16+(unsigned)d;}return true;
}
static bool gravar(char *out,unsigned cap,unsigned *n,const uint8_t *s,unsigned k,bool *sem_nulo){
    for(unsigned i=0;i<k;i++)if(!s[i])*sem_nulo=false;
    if(out){
        if(!cap||*n>=cap||k>cap-1-*n)return false;
        memcpy(out+*n,s,k);
    }
    *n+=k;return true;
}
static unsigned utf8(unsigned v,uint8_t s[4]){
    if(v<128){s[0]=(uint8_t)v;return 1;}
    if(v<2048){s[0]=(uint8_t)(0xc0|(v>>6));s[1]=(uint8_t)(0x80|(v&63));return 2;}
    if(v<65536){s[0]=(uint8_t)(0xe0|(v>>12));s[1]=(uint8_t)(0x80|((v>>6)&63));s[2]=(uint8_t)(0x80|(v&63));return 3;}
    s[0]=(uint8_t)(0xf0|(v>>18));s[1]=(uint8_t)(0x80|((v>>12)&63));s[2]=(uint8_t)(0x80|((v>>6)&63));s[3]=(uint8_t)(0x80|(v&63));return 4;
}
static bool cadeia(leitor *l,char *out,unsigned cap,bool *sem_nulo){
    unsigned n=0;bool sem=true;if(!tomar(l,'"'))return false;
    while(l->p<l->fim){
        unsigned c=(uint8_t)*l->p++;uint8_t u[4];unsigned k=1;u[0]=(uint8_t)c;
        if(c=='"'){if(out)out[n]=0;if(sem_nulo)*sem_nulo=sem;return true;}
        if(c<32)return false;
        if(c=='\\'){
            if(l->p==l->fim)return false;
            c=(uint8_t)*l->p++;
            if(c=='"'||c=='\\'||c=='/')u[0]=(uint8_t)c;
            else if(c=='b')u[0]=8;else if(c=='f')u[0]=12;else if(c=='n')u[0]=10;else if(c=='r')u[0]=13;else if(c=='t')u[0]=9;
            else if(c=='u'){
                unsigned v;if(!unicode4(l,&v))return false;
                if(v>=0xd800&&v<=0xdbff){
                    unsigned w;if(!tomar(l,'\\')||!tomar(l,'u')||!unicode4(l,&w)||w<0xdc00||w>0xdfff)return false;
                    v=0x10000u+((v-0xd800u)<<10)+(w-0xdc00u);
                }else if(v>=0xdc00&&v<=0xdfff)return false;
                k=utf8(v,u);
            }else return false;
        }else if(c>=128){
            unsigned rest=c>=0xc2&&c<=0xdf?1:c>=0xe0&&c<=0xef?2:c>=0xf0&&c<=0xf4?3:0;
            if(!rest||l->fim-l->p<(ptrdiff_t)rest)return false;
            unsigned b=(uint8_t)*l->p;
            if((c==0xe0&&b<0xa0)||(c==0xed&&b>=0xa0)||(c==0xf0&&b<0x90)||(c==0xf4&&b>=0x90))return false;
            for(unsigned i=0;i<rest;i++){u[i+1]=(uint8_t)*l->p++;if((u[i+1]&0xc0)!=0x80)return false;}
            k=rest+1;
        }
        if(!gravar(out,cap,&n,u,k,&sem))return false;
    }
    return false;
}
static bool numero(leitor *l){
    (void)tomar(l,'-');if(l->p==l->fim)return false;
    if(!tomar(l,'0')){if(*l->p<'1'||*l->p>'9')return false;while(l->p<l->fim&&digito(*l->p))l->p++;}
    if(tomar(l,'.')){if(l->p==l->fim||!digito(*l->p))return false;while(l->p<l->fim&&digito(*l->p))l->p++;}
    if(tomar(l,'e')||tomar(l,'E')){
        if(!tomar(l,'+'))(void)tomar(l,'-');
        if(l->p==l->fim||!digito(*l->p))return false;
        while(l->p<l->fim&&digito(*l->p))l->p++;
    }
    return true;
}
static bool palavra(leitor *l,const char *s){
    while(*s){if(l->p>=l->fim||*l->p!=*s)return false;l->p++;s++;}return true;
}
static bool analisar(leitor *l,unsigned prof,valor *v){
    if(prof>JSON_MAX_PROF)return false;
    branco(l);if(l->p>=l->fim)return false;
    v->ini=l->p;v->n=0;char c=*l->p;
    if(c=='"'){v->tipo=J_CADEIA;if(!cadeia(l,0,0,0))return false;}
    else if(c=='{'||c=='['){
        bool obj=c=='{';char fim=obj?'}':']';v->tipo=obj?J_OBJETO:J_VETOR;l->p++;branco(l);
        if(!tomar(l,fim))for(;;){
            if(obj){if(!cadeia(l,0,0,0))return false;branco(l);if(!tomar(l,':'))return false;}
            valor sub;if(!analisar(l,prof+1,&sub))return false;v->n++;
            branco(l);if(tomar(l,fim))break;if(!tomar(l,','))return false;branco(l);
        }
    }else if(c=='t'){v->tipo=J_BOOL;if(!palavra(l,"true"))return false;}
    else if(c=='f'){v->tipo=J_BOOL;if(!palavra(l,"false"))return false;}
    else if(c=='n'){v->tipo=J_NULO;if(!palavra(l,"null"))return false;}
    else {v->tipo=J_NUMERO;if(!numero(l))return false;}
    v->fim=l->p;return true;
}
static bool documento(const char *s,valor *v){
    if(!s)return false;
    unsigned n=0;
    while(s[n]){if(n>=JSON_MAX_BYTES)return false;n++;}
    leitor l={s,s+n};if(!analisar(&l,0,v))return false;branco(&l);return l.p==l.fim;
}
bool p_json_valido(const char *s){valor v;return documento(s,&v);}
int p_json_tamanho(const char *s){valor v;if(!documento(s,&v))return P_JSON_INVALIDO;if(v.tipo!=J_OBJETO&&v.tipo!=J_VETOR)return P_JSON_TIPO;return (int)v.n;}
static int copiar_valor(valor v,char *saida,unsigned cap){
    if(!saida)return P_JSON_OK; // consulta de existência
    if(v.tipo==J_CADEIA){leitor l={v.ini,v.fim};bool sem;if(!cadeia(&l,saida,cap,&sem)||!sem)return P_JSON_TEXTO;return P_JSON_OK;}
    unsigned n=(unsigned)(v.fim-v.ini);if(n>=cap)return P_JSON_TEXTO;memcpy(saida,v.ini,n);saida[n]=0;return P_JSON_OK;
}
int p_json_campo(const char *s,const char *chave,char *saida,unsigned cap){
    valor v,achado={0};if(!chave||!documento(s,&v))return P_JSON_INVALIDO;
    if(v.tipo!=J_OBJETO)return P_JSON_TIPO;
    leitor l={v.ini+1,v.fim};unsigned n=0;branco(&l);
    for(unsigned i=0;i<v.n;i++){
        char k[JSON_MAX_BYTES+1];bool sem;valor x;
        if(!cadeia(&l,k,sizeof k,&sem)){return P_JSON_INVALIDO;}branco(&l);if(!tomar(&l,':')||!analisar(&l,1,&x))return P_JSON_INVALIDO;
        if(sem&&!strcmp(k,chave)){achado=x;n++;}
        branco(&l);if(i+1<v.n&&!tomar(&l,','))return P_JSON_INVALIDO;branco(&l);
    }
    if(!n)return P_JSON_AUSENTE;
    if(n>1)return P_JSON_DUPLICADO;
    return copiar_valor(achado,saida,cap);
}
int p_json_indice(const char *s,unsigned idx,char *saida,unsigned cap){
    valor v;if(!documento(s,&v))return P_JSON_INVALIDO;if(v.tipo!=J_VETOR)return P_JSON_TIPO;if(idx>=v.n)return P_JSON_AUSENTE;
    leitor l={v.ini+1,v.fim};valor x;
    for(unsigned i=0;i<=idx;i++){if(!analisar(&l,1,&x))return P_JSON_INVALIDO;if(i<idx){branco(&l);if(!tomar(&l,','))return P_JSON_INVALIDO;}}
    return copiar_valor(x,saida,cap);
}
