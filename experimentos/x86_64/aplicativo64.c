/* Aplicativo ELF64 estático: roda em ring 3 usando ABI própria Furya. */
typedef __UINT64_TYPE__ u64;
__attribute__((section(".data.inicial"))) static volatile u64 inicial = 0x1234;
static volatile u64 zerada;

static inline long chamada(u64 n, u64 arg)
{
    register u64 rax __asm__("rax")=n;
    register u64 rdi __asm__("rdi")=arg;
    __asm__ volatile("int $0x80" : "+a"(rax) : "D"(rdi) : "memory","cc");
    return (long)rax;
}

__attribute__((section(".text.entrada64"), noreturn, used))
void _start(void)
{
    u64 erro=0;
    if (inicial!=0x1234 || zerada!=0) erro=1;
    u64 v=(u64)chamada(1,0x100000000ULL);
    if (v!=0x10000002aULL || chamada(999,0)!=-38) erro=2;
    inicial=v;
    zerada=v+1;
    chamada(2,erro);
    for (;;) __asm__ volatile("ud2");
}
