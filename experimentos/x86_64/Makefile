# Prova separada: não modifica a ISO, kernel ou disco principal.
PASTA ?= ../../build/experimento-x64
GERAR_ISO ?= ../../ferramentas/gerar_iso.sh
.PHONY: all testar
all: $(PASTA)/furya64.iso
$(PASTA):
	mkdir -p "$(PASTA)"
$(PASTA)/carga64.o: carga64.c | $(PASTA)
	gcc -m64 -ffreestanding -fpie -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -mno-red-zone -mgeneral-regs-only -O2 -Wall -Wextra -Werror -c $< -o $@
$(PASTA)/carga64.elf: $(PASTA)/carga64.o carga64.ld
	ld -m elf_x86_64 -T carga64.ld -o $@ $<
$(PASTA)/carga64.bin: $(PASTA)/carga64.elf
	objcopy -O binary $< $@
$(PASTA)/inicio.o: inicio.asm interrupcoes.inc usuario.inc $(PASTA)/carga64.bin | $(PASTA)
	nasm -f elf32 -D'ARQUIVO_CARGA64="$(PASTA)/carga64.bin"' $< -o $@
$(PASTA)/furya64.bin: $(PASTA)/inicio.o ligacao.ld
	ld -m elf_i386 -T ligacao.ld -o $@ $<
	grub2-file --is-x86-multiboot $@
$(PASTA)/furya64.iso: $(PASTA)/furya64.bin
	sh "$(GERAR_ISO)" "$<" "$@"
testar: $(PASTA)/furya64.iso
	python3 testar.py "$(PASTA)/furya64.iso"
