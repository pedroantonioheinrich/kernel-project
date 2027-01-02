#ifndef PAGINACAO_H
#define PAGINACAO_H
#include "comum.h"
#include "multiboot.h"
#define PAGINA 4096u
#define USUARIO_CODIGO 0x40000000u
#define USUARIO_DADOS  0x40001000u
#define USUARIO_GUARDA 0x40002000u
#define USUARIO_PILHA  0x40003000u
#define USUARIO_TOPO   0x40004000u
#define NATIVOS_MAX 4
#define USUARIO_HEAP USUARIO_TOPO
#define USUARIO_HEAP_PAGINAS 16u
#define USUARIO_HEAP_FIM (USUARIO_HEAP+USUARIO_HEAP_PAGINAS*PAGINA)
#define USUARIO_IMAGEM 0x40020000u
#define USUARIO_IMAGEM_PAGINAS 257u
#define USUARIO_IMAGEM_FIM (USUARIO_IMAGEM+USUARIO_IMAGEM_PAGINAS*PAGINA)
#define USUARIO_HEAP_GRANDE 0x40130000u
#define USUARIO_GRANDE_PAGINAS 512u
#define USUARIO_GRANDE_FIM (USUARIO_HEAP_GRANDE+USUARIO_GRANDE_PAGINAS*PAGINA)
void *paginacao_reservar_video(const informacao_multiboot *mb,uint32_t bytes);
bool paginacao_iniciar(const informacao_multiboot *mb);
bool paginacao_processo(unsigned slot,const void *codigo,size_t tamanho);
uint32_t paginacao_diretorio(unsigned slot);
bool paginacao_leitura_usuario(uint32_t endereco,uint32_t quantidade);
bool paginacao_escrita_usuario(uint32_t endereco,uint32_t quantidade);
void paginacao_encerrar(unsigned slot);
bool paginacao_carregar_imagem(unsigned slot,const uint8_t *dados,const uint8_t *permissoes);
bool paginacao_carregar_codigo(unsigned slot,const uint8_t *dados,size_t tamanho);
int32_t paginacao_liberar_bloco(unsigned slot,uint32_t endereco);
int32_t paginacao_alocar(unsigned slot,uint32_t paginas);
int32_t paginacao_liberar(unsigned slot,uint32_t endereco,uint32_t paginas);
int32_t paginacao_alocar_grande(unsigned slot,uint32_t paginas);
int32_t paginacao_liberar_grande(unsigned slot,uint32_t endereco,uint32_t paginas);
uint32_t paginacao_quadros_total(void);
uint32_t paginacao_quadros_livres(void);
bool paginacao_mmio(uint32_t endereco);
void gdt_usuario_iniciar(void);
#endif
