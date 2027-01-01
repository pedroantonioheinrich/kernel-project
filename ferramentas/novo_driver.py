#!/usr/bin/env python3
"""Cria um modelo de driver C local, sem sobrescrever arquivos."""
import pathlib,re,sys
MODELO='''#include "driver.h"
#include "brsh.h"

/* Driver experimental: localize o dispositivo PCI com pci_buscar().
 * Consulte a especificação do dispositivo antes de habilitar E/S ou MMIO.
 * Por padrão este modelo fica indisponível, até implementar a inicialização.
 */
static bool iniciar(void){
    return false;
}
static void atualizar(void){
    // Trabalho curto e não bloqueante; chamado pelo núcleo.
}
static void diagnostico(void){
    brsh_linha("@NOME@: diagnóstico do driver.");
}
REGISTRAR_DRIVER(@NOME@,"@NOME@",iniciar,atualizar,diagnostico);
'''
def criar(nome,pasta):
    if not re.fullmatch(r"[a-z][a-z0-9_]{0,30}",nome):
        raise ValueError("Nome: letras minúsculas, números e sublinhado; comece por letra.")
    caminho=pasta/(nome+".c")
    with caminho.open("x",encoding="utf-8") as f:
        f.write(MODELO.replace("@NOME@",nome))
    return caminho
if __name__=="__main__":
    if len(sys.argv)!=2:sys.exit("Uso: make novo-driver NOME=meu_driver")
    try:print("Driver criado:",criar(sys.argv[1],pathlib.Path(__file__).resolve().parent.parent/"drivers"))
    except (ValueError,FileExistsError) as e:sys.exit(str(e))
