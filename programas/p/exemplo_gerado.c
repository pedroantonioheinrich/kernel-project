#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

// Biblioteca padrao da Linguagem P
#include "biblioteca_padrao.h"
#include "lp_gc.h"
#include "servicos.h"

int soma(int a, int b) {
    return a + b;
    
}

int main() {
    int resultado = soma(19, 23);
    printf("Linguagem P executada no kernel: ");
    printf("%d", resultado);
    return 0;
    
}
