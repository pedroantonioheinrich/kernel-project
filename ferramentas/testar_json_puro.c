#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "p_json.h"
int main(void){
    char b[512];
    const char *s="{\"nome\":\"Furya \\u00e7 \\ud83d\\ude00\",\"dados\":[1, true, {\"x\":null}],\"n\":-1.25e+2}";
    assert(p_json_valido(s)&&p_json_tamanho(s)==3);
    assert(p_json_campo(s,"nome",b,sizeof b)==0&&!strcmp(b,"Furya ç 😀"));
    assert(p_json_campo(s,"n",b,sizeof b)==0&&!strcmp(b,"-1.25e+2"));
    assert(p_json_campo(s,"dados",b,sizeof b)==0&&p_json_tamanho(b)==3);
    char a[512];assert(p_json_indice(b,2,a,sizeof a)==0&&p_json_campo(a,"x",b,sizeof b)==0&&!strcmp(b,"null"));
    assert(p_json_campo(s,"outro",b,sizeof b)==P_JSON_AUSENTE);
    assert(p_json_campo("{\"a\":1,\"a\":2}","a",b,sizeof b)==P_JSON_DUPLICADO);
    assert(p_json_valido("{\"x\":\"\\u0000\"}")&&p_json_campo("{\"x\":\"\\u0000\"}","x",b,sizeof b)==P_JSON_TEXTO);
    assert(p_json_campo("{\"a\\u0062\":3}","ab",b,sizeof b)==0&&!strcmp(b,"3"));
    assert(p_json_tamanho("[]")==0&&p_json_indice("[]",0,b,sizeof b)==P_JSON_AUSENTE);
    assert(p_json_tamanho("1")==P_JSON_TIPO&&p_json_campo("[]","a",b,sizeof b)==P_JSON_TIPO);
    const char *invalidos[]={"[1,]","{\"x\":}","01","1.","1e","-","true false","{\"x\":1,\"y\" 2}","\"\\ud800\"","\"\\udc00\"","\"\\uZZZZ\"","\"a\nb\""};
    for(unsigned i=0;i<sizeof invalidos/sizeof *invalidos;i++)assert(!p_json_valido(invalidos[i]));
    char prof[41];memset(prof,'[',20);memset(prof+20,']',20);prof[40]=0;assert(!p_json_valido(prof));
    char longo[513];memset(longo,' ',512);longo[512]=0;assert(!p_json_valido(longo));
    assert(p_json_campo("{\"a\":\"longo\"}","a",b,4)==P_JSON_TEXTO);
    puts("OK JSON P: parser estrito, Unicode, escapes, objetos/vetores, duplicata, limite, tipos e erros.");
}
