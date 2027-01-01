# Prova separada: não modifica a ISO, kernel ou disco principal.
PASTA ?= ../../build/experimento-x64
GERAR_ISO ?= ../../ferramentas/gerar_iso.sh
.PHONY: all testar
all: $(PASTA)/furya64.iso
$(PASTA):
	mkdir -p "$(PASTA)"
$(PASTA)/inicio.o: inicio.asm | $(PASTA)
	nasm -f elf32 $< -o $@
$(PASTA)/furya64.bin: $(PASTA)/inicio.o ligacao.ld
	ld -m elf_i386 -T ligacao.ld -o $@ $<
	grub2-file --is-x86-multiboot $@
$(PASTA)/furya64.iso: $(PASTA)/furya64.bin
	sh "$(GERAR_ISO)" "$<" "$@"
testar: $(PASTA)/furya64.iso
	python3 testar.py "$(PASTA)/furya64.iso"
