/* Compilação inteiramente no Furya, sem host/posix/GCC.
 * Frontend P residente + backend BRX de código de máquina i386. */
#include "p_nativo.h"
#include "p_emitir_x86.h"
#include "brx.h"
#include "brsh.h"
bool p_nativo_compilar(const char *caminho,const char *fonte,const char *nome,bool substituir){
    static p_codigo codigo;
    static uint8_t imagem[BRX_COD_MAX_P];
    if(!brx_nome(nome)){brsh_linha("P nativo: nome de aplicativo inválido");return false;}
    if(!p_compilar_arquivo(&codigo,caminho,fonte,0,true))return false;
    p_erro_nativo e;unsigned n;
    if(!p_emitir_x86(&codigo,imagem,sizeof imagem,&n,&e)){
        brsh_escrever(e.mensagem);if(e.linha){
            brsh_escrever(" (linha ");brsh_numero(e.linha);brsh_escrever(", coluna ");brsh_numero(e.coluna);
            if(e.unidade<codigo.total_unidades&&codigo.unidades[e.unidade][0]){brsh_escrever(", arquivo ");brsh_escrever(codigo.unidades[e.unidade]);}
            brsh_escrever(")");}
        brsh_linha("");return false;
    }
    if(!brx_publicar_compilado(nome,imagem,n,substituir)){brsh_linha(brx_erro());return false;}
    brsh_escrever("P nativo: código x86 gerado no Furya, ");brsh_numero(n);brsh_linha(" bytes.");
    return true;
}
