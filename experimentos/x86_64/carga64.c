/* Prova de código C compilado para x86-64, independente do kernel principal.
 * Sem libc, chamadas do sistema, estado global ou acesso a disco/rede. */
typedef __UINT64_TYPE__ u64;
typedef __UINTPTR_TYPE__ endereco;
_Static_assert(sizeof(void *) == 8, "A carga precisa de ponteiros de 64 bits");
_Static_assert(sizeof(endereco) == 8, "A carga precisa de uintptr_t de 64 bits");

__attribute__((section(".text.entrada64"), used))
u64 furya64_prova_c(u64 valor, u64 parcela)
{
    volatile u64 pilha[2] = { valor, parcela };
    /* Força uso da pilha e operações de 64 bits geradas pelo compilador. */
    return pilha[0] + pilha[1];
}
