#!/usr/bin/env python3
"""Testa a lógica BRFS real em um disco de 1 MiB mantido em RAM pelo teste."""
import pathlib, subprocess, tempfile

raiz=pathlib.Path(__file__).resolve().parent.parent
fonte=r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "arquivos.h"
#include "disco.h"
#define SETOR 512u
#define TOTAL 32768u
static uint32_t capacidade=2048;
static uint8_t disco[TOTAL*SETOR],preservado[257*SETOR];
static char grande[ARQ_BYTES];
static uint8_t preservado3[2048u*SETOR];
static bool falha;
static unsigned passo, falhar_passo, corromper_passo;
static const char *fase_tx;
static bool injetar(void){passo++;return falhar_passo&&passo==falhar_passo;}

uint32_t disco_capacidade(void){return capacidade;}
bool disco_ler(uint32_t s,void *b){if(s>=capacidade||injetar())return false;memcpy(b,disco+s*SETOR,SETOR);if(corromper_passo&&passo==corromper_passo)((uint8_t*)b)[0]^=1;return true;}
bool disco_gravar(uint32_t s,const void *b){if(s>=capacidade||falha||injetar())return false;memcpy(disco+s*SETOR,b,SETOR);return true;}
bool disco_sincronizar(void){return !falha&&!injetar();}
void serial_linha(const char *s){if(!strncmp(s,"BRFS TX:",8))fase_tx=s;puts(s);}
void copiar_texto(char *d,const char *s,size_t n){if(n){size_t i=0;while(i+1<n&&s[i]){d[i]=s[i];i++;}d[i]=0;}}
size_t comprimento(const char *s){return strlen(s);}
static uint32_t hash(const uint8_t *p,size_t n){uint32_t h=2166136261u;while(n--){h^=*p++;h*=16777619u;}return h;}
static void vazio(void){memset(disco,0,sizeof disco);memcpy(disco,"BRFS1",5);falha=false;passo=falhar_passo=corromper_passo=0;fase_tx=NULL;capacidade=2048;}
typedef struct {uint32_t tipo,tamanho;char caminho[64],dados[2048];} antigo;
typedef union {antigo entradas[24];uint8_t bytes[51200];} tabela1;
static tabela1 tabela;
static void legado(void){
    vazio();memset(&tabela,0,sizeof tabela);
    antigo *a=&tabela.entradas[0];a->tipo=2;strcpy(a->caminho,"/legado");
    a=&tabela.entradas[1];a->tipo=1;strcpy(a->caminho,"/legado/nota.txt");strcpy(a->dados,"texto antigo");a->tamanho=12;
    a=&tabela.entradas[3];a->tipo=1;strcpy(a->caminho,"/binario");a->tamanho=6;memcpy(a->dados,"A\0B\0CD",6);
    uint32_t h[128]={0x31465342,7,hash(tabela.bytes,sizeof tabela.bytes)};
    memcpy(disco+SETOR,h,SETOR);memcpy(disco+2*SETOR,tabela.bytes,sizeof tabela.bytes);
}
static const entrada_arquivo *obter(const char *p){const entrada_arquivo *e=arquivos_obter(p);assert(e);return e;}
static void conferir(const char *p,const char *s,size_t n){const entrada_arquivo *e=obter(p);assert(e->tamanho==n);assert(!memcmp(e->dados,s,n));}
static void teste_migracao(void){
    legado();arquivos_iniciar();assert(arquivos_versao()==1&&arquivos_entradas_limite()==24&&arquivos_limite_bytes()==2047);
    conferir("/legado/nota.txt","texto antigo",12);conferir("/binario","A\0B\0CD",6);
    assert(!arquivos_gravar("/grande",grande,6143));assert(arquivos_gravar("/antes.txt","antes",5));
    memcpy(preservado,disco,sizeof preservado);
    assert(arquivos_migrar());assert(arquivos_versao()==2&&!memcmp(preservado,disco,sizeof preservado));
    conferir("/legado/nota.txt","texto antigo",12);conferir("/binario","A\0B\0CD",6);conferir("/antes.txt","antes",5);
    assert(arquivos_gravar("/grande",grande,6143));arquivos_iniciar();assert(arquivos_versao()==2);
    conferir("/grande",grande,6143);conferir("/binario","A\0B\0CD",6);assert(!memcmp(preservado,disco,sizeof preservado));
    puts("OK migração e reinício preservam bytes dos dois bancos BRFS1");
    legado();arquivos_iniciar();memcpy(preservado,disco,sizeof preservado);falha=true;
    assert(!arquivos_migrar());assert(arquivos_versao()==1&&!memcmp(preservado,disco,sizeof preservado));
    falha=false;arquivos_iniciar();assert(arquivos_versao()==1);assert(arquivos_migrar());conferir("/legado/nota.txt","texto antigo",12);
    puts("OK falha durante migração permite recuperar e migrar novamente");
}
static void teste_volume(void){
    vazio();arquivos_iniciar();assert(arquivos_versao()==2&&arquivos_entradas_limite()==64&&arquivos_limite_bytes()==6143);
    assert(arquivos_gravar("/grande",grande,6143));assert(!arquivos_gravar("/erro",grande,6144));
    assert(arquivos_copiar("/grande","/copia"));assert(!arquivos_copiar("/grande","/copia"));conferir("/copia",grande,6143);
    assert(arquivos_criar_pasta("/orig"));assert(arquivos_criar_pasta("/orig/sub"));assert(arquivos_gravar("/orig/sub/nota","ola",3));
    assert(!arquivos_mover("/orig","/orig/sub/destino"));assert(!arquivos_mover("/orig","/copia"));
    assert(arquivos_mover("/orig","/dest"));assert(!arquivos_obter("/orig"));conferir("/dest/sub/nota","ola",3);
    assert(arquivos_mover("/dest/sub/nota","/dest/nota.txt"));assert(!arquivos_obter("/dest/sub/nota"));assert(!arquivos_apagar("/dest"));
    arquivos_iniciar();conferir("/grande",grande,6143);conferir("/dest/nota.txt","ola",3);
    for(unsigned i=0;arquivos_entradas_usadas()<ARQ_MAX;i++){char p[64];snprintf(p,sizeof p,"/item%u",i);assert(arquivos_gravar(p,grande,6143));}
    assert(arquivos_entradas_usadas()==64);assert(!arquivos_gravar("/cheio","x",1));arquivos_iniciar();assert(arquivos_entradas_usadas()==64);conferir("/copia",grande,6143);
    puts("OK 64 entradas, arquivos de 6143 bytes, cópia, movimento recursivo, recusa de sobrescrita e reinício");
    falha=true;assert(!arquivos_gravar("/copia","x",1));conferir("/copia",grande,6143);falha=false;arquivos_iniciar();conferir("/copia",grande,6143);
    puts("OK rollback em caso de falha de gravação");
}
static void teste_corrupcao(void){
    vazio();arquivos_iniciar();assert(arquivos_gravar("/arquivo","um",2));assert(arquivos_gravar("/arquivo","dois",4));
    uint32_t a,b;memcpy(&a,disco+257*512+4,4);memcpy(&b,disco+(257+895)*512+4,4);
    unsigned banco=b>a?257+895:257;disco[(banco+1)*512]^=1;
    arquivos_iniciar();conferir("/arquivo","um",2);
    puts("OK checksum inválido recupera a geração anterior");
}
static void teste3(void){
    vazio();arquivos_iniciar();assert(arquivos_versao()==2);
    assert(arquivos_gravar("/antigo","original",8));assert(!arquivos_migrar3());
    memcpy(preservado3,disco,sizeof preservado3);capacidade=TOTAL;arquivos_iniciar();
    assert(arquivos_versao()==2&&arquivos_pode_brfs3());
    falha=true;assert(!arquivos_migrar3());assert(!memcmp(preservado3,disco,sizeof preservado3));
    falha=false;arquivos_iniciar();assert(arquivos_migrar3());assert(arquivos_versao()==3&&arquivos_limite_bytes()==65535);
    assert(arquivos_gravar("/grande",grande,65535));assert(arquivos_copiar("/grande","/copia"));
    assert(!arquivos_gravar("/excesso",grande,65536));
    assert(!memcmp(preservado3,disco,sizeof preservado3));
    arquivos_iniciar();conferir("/antigo","original",8);conferir("/grande",grande,65535);conferir("/copia",grande,65535);
    assert(arquivos_gravar("/grande","novo",4));uint32_t a,b;memcpy(&a,disco+2048*512+4,4);memcpy(&b,disco+(2048+8320)*512+4,4);
    unsigned banco=b>a?2048+8320:2048;disco[(banco+1)*512]^=1;
    arquivos_iniciar();conferir("/grande",grande,65535);
    disco[2048*512]^=1;disco[(2048+8320)*512]^=1;
    arquivos_iniciar();assert(arquivos_versao()==2&&!arquivos_persistentes());conferir("/antigo","original",8);
    assert(!arquivos_gravar("/antigo","alterado",8));assert(!memcmp(preservado3,disco,sizeof preservado3));
    puts("OK BRFS3: 65535 bytes, migração atômica, rollback e fallback só leitura com prefixo preservado");
}
static void teste_fases(void){
    static const char *esperado[]={"BRFS TX: dados","BRFS TX: flush dados","BRFS TX: publicar cabecalho","BRFS TX: flush cabecalho","BRFS TX: reler cabecalho","BRFS TX: validar dados","BRFS TX: cabecalho divergente","BRFS TX: validar dados"};
    for(unsigned c=0;c<8;c++){
        vazio();arquivos_iniciar();assert(arquivos_gravar("/preservado","antes",5));
        unsigned ativo=1152; /* inicial vazia grava banco0; próximo, banco1 */
        assert(disco[ativo*SETOR]=='B');
        static uint8_t banco_ativo[895*SETOR];memcpy(banco_ativo,disco+ativo*SETOR,sizeof banco_ativo);
        passo=0;fase_tx=NULL;
        if(c<6)falhar_passo=c+1;else corromper_passo=c-1;
        assert(!arquivos_gravar("/novo","depois",6));assert(fase_tx&&!strcmp(fase_tx,esperado[c]));
        assert(!arquivos_persistentes()&&!arquivos_obter("/novo"));conferir("/preservado","antes",5);
        assert(!arquivos_gravar("/protegido","x",1));assert(!memcmp(banco_ativo,disco+ativo*SETOR,sizeof banco_ativo));
        falhar_passo=corromper_passo=0;arquivos_iniciar();conferir("/preservado","antes",5);
        // Depois de gravar cabeçalho, o resultado de publicação é incerto.
        // Neste mock a escrita persistiu mesmo com falha de confirmação.
        if(c<3)assert(!arquivos_obter("/novo"));else conferir("/novo","depois",6);
        assert(arquivos_persistentes()&&arquivos_gravar("/recuperado","ok",2));
    }
    puts("OK BRFS2: oito falhas por fase de transação, RAM revertida, banco ativo intacto, recuperação antes/depois da publicação incerta");
}
int main(void){
    for(unsigned i=0;i<sizeof grande;i++)grande[i]=(char)('a'+i%26);
    grande[17]=0;
    teste_migracao();teste_volume();teste_corrupcao();teste3();teste_fases();
    puts("Todos os testes do BRFS real passaram.");
}
'''
with tempfile.TemporaryDirectory(prefix="teste-brfs-") as tmp:
    p=pathlib.Path(tmp);(p/"teste.c").write_text(fonte)
    programa=p/"teste"
    subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-O2","-I",str(raiz/"nucleo"),str(raiz/"nucleo/arquivos.c"),str(p/"teste.c"),"-o",str(programa)],check=True)
    subprocess.run([str(programa)],check=True,timeout=60)
