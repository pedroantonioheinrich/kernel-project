#include "midia_fat.h"
#include "fat.h"
#include "brsh.h"
#include "brx.h"
#include "executavel.h"
#include "arquivos.h"
#include "aplicativos.h"
static uint8_t dados[ARQ_BYTES];
static const char *erro="";
const char *midia_fat_erro(void){return erro;}
static bool falhar(const char *e){erro=e;brsh_linha(e);return false;}
static bool montar(void){erro="";return fat_montar()?true:falhar(fat_erro());}
static bool abrir(const char *p,entrada_fat *e){if(!montar())return false;return fat_abrir(p,e)?true:falhar(fat_erro());}
static bool ler(const entrada_fat *e,unsigned limite){
    if(limite>=sizeof dados)limite=sizeof dados-1;
    if(!fat_ler(e,dados,limite))return falhar(fat_erro());
    dados[e->tamanho]=0;return true;
}
void midia_fat_status(void){
    if(!montar())return;
    brsh_escrever(fat_tipo()==32?"FAT32 | somente leitura | ":"FAT16 | somente leitura | ");brsh_numero(fat_setores()/2);brsh_escrever(" KiB");
    brsh_linha(fat_inicio()?" | partição MBR":"");
}
static bool exibir(const entrada_fat *e,void *contexto){
    unsigned *n=contexto;
    if(*n>=128)return false;
    (*n)++;brsh_escrever(e->pasta?"[PASTA] ":"[ARQ]   ");brsh_escrever(e->nome);
    if(!e->pasta){brsh_escrever("  ");brsh_numero(e->tamanho);brsh_escrever(" B");}
    brsh_linha("");return true;
}
void midia_fat_listar(const char *p){
    entrada_fat e;if(!abrir(*p?p:"/",&e))return;
    unsigned n=0;
    if(!fat_listar(&e,exibir,&n))falhar(fat_erro());
    else if(n>=128)brsh_linha("FAT: listagem limitada a 128 entradas.");
    else if(!n)brsh_linha("FAT: pasta vazia.");
}
bool midia_fat_texto(const char *p,char *saida,unsigned capacidade){
    if(!saida||!capacidade)return falhar("FAT: prévia indisponível.");
    entrada_fat e;unsigned limite=capacidade-1;if(limite>4096)limite=4096;
    if(!abrir(p,&e)||!ler(&e,limite))return false;
    for(unsigned i=0;i<e.tamanho;i++)if(dados[i]<32&&dados[i]!='\n'&&dados[i]!='\r'&&dados[i]!='\t')
        return falhar("FAT: conteúdo binário; use FATCOPIAR.");
    if(saida!=(char*)dados)memcpy(saida,dados,e.tamanho+1);
    return true;
}
void midia_fat_ver(const char *p){if(midia_fat_texto(p,(char*)dados,4097))brsh_linha((char*)dados);}
bool midia_fat_copiar(const char *origem,const char *destino){
    if(arquivos_obter(destino)||!strcmp(destino,"/"))return falhar("FAT: destino já existe.");
    if(arquivos_subarvore(BRX_PASTA,destino)||arquivos_subarvore(BRX_DADOS,destino)||
       arquivos_subarvore(ELF_DADOS,destino)||arquivos_subarvore(PE_DADOS,destino)||app_extensao(destino))
        return falhar("FAT: destino reservado; use FATAPP para instalar executáveis.");
    if(!editor_pode_mover(0,destino))return falhar("Guarde o documento atual antes de importar.");
    entrada_fat e;if(!abrir(origem,&e)||!ler(&e,arquivos_limite_bytes()))return false;
    if(!arquivos_gravar(destino,(const char*)dados,e.tamanho))return falhar(arquivos_erro());
    editor_atualizar_mudanca(0,destino);
    brsh_escrever("FAT: copiado para ");brsh_linha(destino);return true;
}
bool midia_fat_instalar(const char *origem,const char *nome){
    unsigned tipo=executavel_tipo(origem);
    if(!tipo&&!brx_extensao(origem))return falhar("FAT: use arquivo BRX, ELF ou EXE.");
    entrada_fat e;if(!abrir(origem,&e)||!ler(&e,arquivos_limite_bytes()))return false;
    if(!brx_instalar_externo(nome,dados,e.tamanho,tipo))return falhar(brx_erro());
    return true;
}
