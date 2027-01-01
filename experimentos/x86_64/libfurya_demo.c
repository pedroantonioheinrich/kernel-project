/* Biblioteca separada do fixture PT_INTERP. Sem dependências. */
typedef __UINT64_TYPE__ u64;
__attribute__((visibility("default"))) volatile u64 furya_demo_valor=0x700;
static volatile u64 interno=7;
static volatile u64 * volatile ponteiro=&interno;
__attribute__((visibility("default"),noinline))
u64 furya_demo_soma(u64 x){return x+*ponteiro+furya_demo_valor;}
