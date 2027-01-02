#!/usr/bin/env bash
# Entrada única para CI e reprodução local. Somente QEMU TCG e imagens de teste.
# Nunca chama executar, disco, ampliar-disco ou testes de internet pública.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
case "${1:-}" in
    x86-32)
        suite="${2:-rapida}"
        case "$suite" in rapida|completa) ;; *) echo "Suite inválida: $suite" >&2; exit 2;; esac
        make -j2 iso sdk apps
        if [[ "$suite" == completa ]]; then
            # As provas QEMU compartilham diagnóstico/serial.txt: executar em série.
            make -j1 testar
        else
            make -j1 testar-manual testar-p-reais testar-p-nativo testar-brfs testar-brfs3 testar-executaveis testar-reloc \
                testar-desktop testar-fd testar-ipc testar-mouse-rolagem testar-marca testar-tema \
                testar-rtl-fila testar-pci-topologia testar-dhcp-prazos testar-ps2 testar-teclado-abnt testar-ata-estado testar-ata-falha testar-tcp testar-rede-painel testar-dns-parser testar-http-direto-parser testar-web-parser
            python3 ferramentas/testar_shell_ajuda.py build/kernel.iso
            python3 ferramentas/testar.py build/kernel.iso
        fi
        (cd build && sha256sum kernel.iso > kernel.iso.sha256)
        ;;
    x86-64)
        perfil="${2:-padrao}"
        case "$perfil" in
            padrao) args=() ;;
            loader) args=(GLIBC_LOCAL=1) ;;
            glibc) args=(GLIBC_LOCAL=1 MODULO_LIBC=1) ;;
            brfs) args=(BRFS_LOCAL=1) ;;
            combinado) args=(GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1) ;;
            cat) args=(GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 CAT_LOCAL=1) ;;
            pthread) args=(GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 PTHREAD_LOCAL=1) ;;
            tudo) args=(GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 CAT_LOCAL=1 PTHREAD_LOCAL=1) ;;
            ata) args=(GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 CAT_LOCAL=1 PTHREAD_LOCAL=1 BRFS_TX_TEST=1) ;;
            preempt-ata) args=(GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 CAT_LOCAL=1 PTHREAD_LOCAL=1 BRFS_TX_TEST=1 PREEMPT_LOCAL=1 PROC_PREEMPT_LOCAL=1 EXEC_BRFS_LOCAL=1 RTL64_LOCAL=1 NET64_LOCAL=1 TCP64_LOCAL=1 DNS64_LOCAL=1 TCP64_RETRY_LOCAL=1) ;;
            *) echo "Perfil inválido: $perfil" >&2; exit 2 ;;
        esac
        pasta="../../build/ci-x64-$perfil"
        make -C experimentos/x86_64 -j1 "${args[@]}" PASTA="$pasta" testar
        if [[ "$perfil" == ata || "$perfil" == preempt-ata ]]; then
            make -j2 iso
            make -C experimentos/x86_64 -j1 "${args[@]}" PASTA="$pasta" testar-brfs64-ata-tx
        fi
        ;;
    *)
        printf '%s\n' 'Uso: bash ferramentas/ci_furya.sh x86-32 [rapida|completa]' \
            '     bash ferramentas/ci_furya.sh x86-64 [padrao|loader|glibc|brfs|combinado|cat|pthread|tudo|ata|preempt-ata]' >&2
        exit 2
        ;;
esac
