/* Ponte dos testes host: sem BRFS, compila somente a unidade fornecida. */
#include "p_interno.h"
bool p_compilar_arquivo(p_codigo *codigo,const char *caminho,const char *fonte,p_diagnostico *d,bool mostrar){
    p_unidade u={caminho,fonte};return p_compilar_unidades(codigo,&u,1,d,mostrar,false);
}
