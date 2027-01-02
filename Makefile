# Furya OS - kernel x86 freestanding, sem biblioteca padrão do host.
CC = gcc
AS = nasm
LD = ld
PASTA = build
REDE ?= 0
RAM ?= 64
ifeq ($(REDE),3)
# Modo explícito de rede direta (DNS/HTTP público); nunca é padrão.
REDE_QEMU = -netdev "user,id=rede,restrict=off,tftp=programas/rede-lab,guestfwd=tcp:10.0.2.100:8080-cmd:python3 ferramentas/servidor_http.py --internet" -device rtl8139,netdev=rede,id=placa
else ifeq ($(REDE),2)
REDE_QEMU = -netdev "user,id=rede,restrict=on,tftp=programas/rede-lab,guestfwd=tcp:10.0.2.100:8080-cmd:python3 ferramentas/servidor_http.py --internet" -device rtl8139,netdev=rede,id=placa
else ifeq ($(REDE),1)
REDE_QEMU = -netdev "user,id=rede,restrict=on,tftp=programas/rede-lab,guestfwd=tcp:10.0.2.100:8080-cmd:python3 ferramentas/servidor_http.py" -device rtl8139,netdev=rede,id=placa
else
REDE_QEMU = -nic none
endif
APP ?=
FAT ?=
CFLAGS = -m32 -std=c11 -ffreestanding -fno-builtin -fno-stack-protector -fno-pie -fno-pic -fno-asynchronous-unwind-tables -fno-unwind-tables -mno-sse -mno-mmx -mpreferred-stack-boundary=2 -mincoming-stack-boundary=2 -O2 -Wall -Wextra -I nucleo -I $(PASTA)
CFLAGS_NUCLEO = $(CFLAGS) -msoft-float
FONTES = $(wildcard nucleo/*.c)
FONTES_NATIVAS = $(wildcard programas/nativos/*.asm)
FONTES_NATIVAS_C = $(wildcard programas/nativos/*.c)
BINARIOS_NATIVOS = $(patsubst programas/nativos/%.asm,$(PASTA)/nativos/%.bin,$(FONTES_NATIVAS)) $(patsubst programas/nativos/%.c,$(PASTA)/nativos/%.bin,$(FONTES_NATIVAS_C))
FONTES_DRIVERS = $(wildcard drivers/*.c)
OBJETOS_DRIVERS = $(patsubst drivers/%.c,$(PASTA)/drivers/%.o,$(FONTES_DRIVERS))
OBJETOS = $(OBJETOS_DRIVERS) $(patsubst nucleo/%.c,$(PASTA)/%.o,$(FONTES)) $(PASTA)/inicio.o $(PASTA)/interrupcoes.o $(PASTA)/exemplo_p.o $(PASTA)/p_numerico.o $(PASTA)/p_modelos_x86.o $(PASTA)/p_modelos_real_x86.o $(PASTA)/p_memoria.o $(PASTA)/p_lexer.o

.PHONY: all construir iso executar run testar testar-manual testar-brfs testar-migracao testar-grafico testar-rede testar-tcp testar-recursos testar-drivers executar-drivers novo-driver sdk aplicativo aplicativo-win novo-app testar-executaveis testar-formatos testar-reloc testar-brfs3 testar-desktop ampliar-disco clean limpar disco apps midia
all: construir
construir: $(PASTA)/kernel.bin
$(PASTA):
	mkdir -p $(PASTA)
$(PASTA)/drivers/%.o: drivers/%.c Makefile | $(PASTA)
	mkdir -p $(PASTA)/drivers
	$(CC) $(CFLAGS_NUCLEO) -MMD -MP -c $< -o $@
$(PASTA)/%.o: nucleo/%.c Makefile | $(PASTA)
	$(CC) $(CFLAGS_NUCLEO) -MMD -MP -c $< -o $@
$(PASTA)/nativos/%.bin: programas/nativos/%.asm | $(PASTA)
	mkdir -p $(PASTA)/nativos
	$(AS) -f bin $< -o $@
$(PASTA)/nativos/%.o: programas/nativos/%.c programas/nativos/abi.h | $(PASTA)
	mkdir -p $(PASTA)/nativos
	$(CC) $(CFLAGS) -c $< -o $@
$(PASTA)/nativos/%.bin: $(PASTA)/nativos/%.o programas/nativos/usuario.ld
	$(LD) -m elf_i386 -T programas/nativos/usuario.ld --oformat binary -o $@ $<
$(PASTA)/nativos_dados.h: $(BINARIOS_NATIVOS) ferramentas/gerar_nativos.py | $(PASTA)
	python3 ferramentas/gerar_nativos.py $@ $(BINARIOS_NATIVOS)
$(PASTA)/nativos.o: nucleo/nativos.c $(PASTA)/nativos_dados.h Makefile | $(PASTA)
	$(CC) $(CFLAGS_NUCLEO) -MMD -MP -c $< -o $@
$(PASTA)/manual_dados.h: docs/MANUAL.md ferramentas/gerar_manual.py | $(PASTA)
	python3 ferramentas/gerar_manual.py $< $@
$(PASTA)/manual.o: nucleo/manual.c $(PASTA)/manual_dados.h Makefile | $(PASTA)
	$(CC) $(CFLAGS_NUCLEO) -MMD -MP -c $< -o $@
$(PASTA)/p_modelos_x86.o: nucleo/p_modelos_x86.S Makefile | $(PASTA)
	$(CC) $(CFLAGS_NUCLEO) -c $< -o $@
$(PASTA)/p_modelos_real_x86.o: nucleo/p_modelos_real_x86.S nucleo/p_numerico.S nucleo/p_alu_op.h Makefile | $(PASTA)
	$(CC) $(CFLAGS_NUCLEO) -c $< -o $@
$(PASTA)/p_numerico.o: nucleo/p_numerico.S nucleo/p_alu_op.h Makefile | $(PASTA)
	$(CC) $(CFLAGS_NUCLEO) -c $< -o $@
$(PASTA)/p_memoria.o: nucleo/p_memoria.S nucleo/p_memoria.h Makefile | $(PASTA)
	$(CC) $(CFLAGS_NUCLEO) -c $< -o $@
$(PASTA)/p_lexer.o: nucleo/p_lexer.S nucleo/p_lexer.h Makefile | $(PASTA)
	$(CC) $(CFLAGS_NUCLEO) -c $< -o $@
$(PASTA)/%.o: nucleo/%.asm | $(PASTA)
	$(AS) -f elf32 $< -o $@
$(PASTA)/exemplo_p.o: programas/p/exemplo_gerado.c Makefile | $(PASTA)
	$(CC) $(CFLAGS_NUCLEO) -I programas/p/compat -Dmain=lp_programa -c $< -o $@
$(PASTA)/kernel.bin: $(OBJETOS) nucleo/ligacao.ld
	$(LD) -m elf_i386 -T nucleo/ligacao.ld -o $@ $(OBJETOS)
	grub2-file --is-x86-multiboot $@
iso: $(PASTA)/kernel.iso
$(PASTA)/kernel.iso: $(PASTA)/kernel.bin ferramentas/gerar_iso.sh
	sh ferramentas/gerar_iso.sh $< $@
# Perfil gráfico HD, sem alterar o ISO padrão usado pelos testes.
.PHONY: iso-hd executar-hd
$(PASTA)/inicio-hd.o: nucleo/inicio.asm | $(PASTA)
	$(AS) -DVIDEO_L=1024 -DVIDEO_A=768 -f elf32 $< -o $@
$(PASTA)/kernel-hd.bin: $(filter-out $(PASTA)/inicio.o,$(OBJETOS)) $(PASTA)/inicio-hd.o nucleo/ligacao.ld
	$(LD) -m elf_i386 -T nucleo/ligacao.ld -o $@ $(filter-out $(PASTA)/inicio.o,$(OBJETOS)) $(PASTA)/inicio-hd.o
	grub2-file --is-x86-multiboot $@
iso-hd: $(PASTA)/kernel-hd.iso
$(PASTA)/kernel-hd.iso: $(PASTA)/kernel-hd.bin ferramentas/gerar_iso.sh
	sh ferramentas/gerar_iso.sh $< $@ 1024x768x32
executar-hd: iso-hd disco
	qemu-system-i386 -name 'Furya OS HD' -drive file=dados/disco.img,format=raw,if=ide,index=0 $(IMPORTACAO) -cdrom $(PASTA)/kernel-hd.iso -boot d -m "$(RAM)M" -accel tcg -vga std $(REDE_QEMU) -display gtk -serial stdio -monitor none

# Full HD opcional: back-buffer reservado em RAM validada no boot.
.PHONY: iso-fhd executar-fhd
$(PASTA)/inicio-fhd.o: nucleo/inicio.asm | $(PASTA)
	$(AS) -DVIDEO_L=1920 -DVIDEO_A=1080 -f elf32 $< -o $@
$(PASTA)/kernel-fhd.bin: $(filter-out $(PASTA)/inicio.o,$(OBJETOS)) $(PASTA)/inicio-fhd.o nucleo/ligacao.ld
	$(LD) -m elf_i386 -T nucleo/ligacao.ld -o $@ $(filter-out $(PASTA)/inicio.o,$(OBJETOS)) $(PASTA)/inicio-fhd.o
	grub2-file --is-x86-multiboot $@
iso-fhd: $(PASTA)/kernel-fhd.iso
$(PASTA)/kernel-fhd.iso: $(PASTA)/kernel-fhd.bin ferramentas/gerar_iso.sh
	sh ferramentas/gerar_iso.sh $< $@ 1920x1080x32
executar-fhd: iso-fhd disco
	qemu-system-i386 -name 'Furya OS Full HD' -drive file=dados/disco.img,format=raw,if=ide,index=0 $(IMPORTACAO) -cdrom $(PASTA)/kernel-fhd.iso -boot d -m "$(RAM)M" -accel tcg -vga std $(REDE_QEMU) -display gtk -serial stdio -monitor none

disco:
	python3 ferramentas/criar_disco.py dados/disco.img
ampliar-disco:
	python3 ferramentas/ampliar_disco.py dados/disco.img
$(PASTA)/apps/diario.o: programas/externos/diario.c programas/nativos/abi.h | $(PASTA)
	mkdir -p $(PASTA)/apps
	$(CC) $(CFLAGS) -c $< -o $@
$(PASTA)/apps/diario.bin: $(PASTA)/apps/diario.o programas/nativos/usuario.ld
	$(LD) -m elf_i386 -T programas/nativos/usuario.ld --oformat binary -o $@ $<
$(PASTA)/apps/%.brx: $(PASTA)/apps/%.bin ferramentas/empacotar_brx.py
	python3 ferramentas/empacotar_brx.py $< $@
apps: $(PASTA)/apps/diario.brx
# Frontend original da Linguagem P, incorporado como ferramenta de build
# do host; saída ELF32 freestanding destinada exclusivamente ao Furya OS.
P_HOST_DIR = linguagem-p/original
P_HOST_SRCS = $(filter-out $(P_HOST_DIR)/src/tradutor_basico.c $(P_HOST_DIR)/src/tradutor_ponteiro.c,$(wildcard $(P_HOST_DIR)/src/*.c))
.PHONY: p-host p-elf
p-host: $(PASTA)/linguagem-p/hosted/lp
$(PASTA)/linguagem-p/hosted/lp: $(P_HOST_SRCS) $(wildcard $(P_HOST_DIR)/include/*.h) Makefile
	mkdir -p $(PASTA)/linguagem-p/hosted
	$(CC) -std=gnu11 -g -Wall -Wextra -I $(P_HOST_DIR)/include $(P_HOST_SRCS) -lm -o $@
FONTE ?= programas/p/avancado/demonstracao.lp
p-elf: p-host
	python3 ferramentas/compilar_p_elf.py "$(FONTE)" "$(if $(NOME),$(NOME),demonstracao)"
# SDK: executáveis independentes, não incorporados ao catálogo BRX.
$(PASTA)/sdk/%.o: sdk/aplicativos/%.c programas/nativos/abi.h sdk/aplicativos/win32.h | $(PASTA)
	mkdir -p $(PASTA)/sdk
	$(CC) $(CFLAGS) -I programas/nativos -I sdk/aplicativos -c $< -o $@
$(PASTA)/sdk/%.elf: $(PASTA)/sdk/%.o sdk/elf.ld
	$(LD) -m elf_i386 -n -s -T sdk/elf.ld -o $@ $<
$(PASTA)/sdk/%.pe-link: $(PASTA)/sdk/%.o sdk/pe.ld
	$(LD) -m elf_i386 -T sdk/pe.ld -o $@ $<
$(PASTA)/sdk/%.exe: $(PASTA)/sdk/%.pe-link ferramentas/gerar_pe.py
	objcopy -O binary --only-section=.text $< $(PASTA)/sdk/$*.text
	objcopy -O binary --only-section=.data $< $(PASTA)/sdk/$*.data
	python3 ferramentas/gerar_pe.py $(PASTA)/sdk/$*.text $(PASTA)/sdk/$*.data $@
$(PASTA)/sdk/%.reloc-link: $(PASTA)/sdk/%.o sdk/pe_reloc.ld
	$(LD) -m elf_i386 --emit-relocs -T sdk/pe_reloc.ld -o $@ $<
$(PASTA)/sdk/%_reloc.exe: $(PASTA)/sdk/%.reloc-link ferramentas/gerar_pe.py
	objcopy -O binary --only-section=.text $< $(PASTA)/sdk/$*_reloc.text
	objcopy -O binary --only-section=.data $< $(PASTA)/sdk/$*_reloc.data
	python3 ferramentas/gerar_pe.py $(PASTA)/sdk/$*_reloc.text $(PASTA)/sdk/$*_reloc.data $@ $<
sdk: $(PASTA)/sdk/elf_ambiente.elf $(PASTA)/sdk/elf_argumentos.elf $(PASTA)/sdk/win_argumentos.exe $(PASTA)/sdk/elf_arquivos.elf $(PASTA)/sdk/elf_lancador.elf $(PASTA)/sdk/win_memgrande.exe $(PASTA)/sdk/elf_fpu.elf $(PASTA)/sdk/win_fpu.exe $(PASTA)/sdk/elf_ipc.elf $(PASTA)/sdk/elf_ola.elf $(PASTA)/sdk/win_ola.exe $(PASTA)/sdk/win_janela.exe $(PASTA)/sdk/win_dinamico_reloc.exe $(PASTA)/sdk/elf_grande.elf $(PASTA)/sdk/win_grande_reloc.exe
aplicativo-win:
	$(MAKE) $(PASTA)/sdk/$(NOME)_reloc.exe
FORMATO ?= elf
novo-app:
	python3 sdk/aplicativos/criar.py "$(NOME)" "$(FORMATO)"
aplicativo:
	$(MAKE) $(PASTA)/sdk/$(NOME).$(FORMATO)
testar-formatos: sdk
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_formatos.c nucleo/executavel.c nucleo/win32.c -o $(PASTA)/teste_formatos
	$(PASTA)/teste_formatos $(PASTA)/sdk/elf_ola.elf $(PASTA)/sdk/win_ola.exe $(PASTA)/sdk/win_dinamico_reloc.exe
testar-reloc: iso sdk testar-formatos
	python3 ferramentas/testar_reloc.py $(PASTA)/kernel.iso
testar-executaveis: iso sdk testar-formatos
	python3 ferramentas/testar_executaveis.py $(PASTA)/kernel.iso

midia: $(APP)
	python3 ferramentas/midia_importacao.py "$(APP)" $(PASTA)/importacao.img
ifneq ($(strip $(APP)),)
IMPORTACAO = -drive file=$(PASTA)/importacao.img,format=raw,if=ide,index=1,snapshot=on
executar: midia
endif
ifneq ($(strip $(FAT)),)
ifneq ($(strip $(APP)),)
$(error APP e FAT utilizam a mesma porta IDE; escolha apenas um)
endif
IMPORTACAO = -drive file="$(FAT)",format=raw,if=ide,index=1,snapshot=on
.PHONY: verificar-fat
verificar-fat:
	test -f "$(FAT)"
executar: verificar-fat
endif
executar: iso disco
	qemu-system-i386 -name 'Furya OS' -drive file=dados/disco.img,format=raw,if=ide,index=0 $(IMPORTACAO) -cdrom $(PASTA)/kernel.iso -boot d -m "$(RAM)M" -accel tcg -vga std $(REDE_QEMU) -display gtk -serial stdio -monitor none
run: executar
novo-driver:
	python3 ferramentas/novo_driver.py "$(NOME)"
executar-drivers: iso
	qemu-system-i386 -name 'Furya OS - Drivers' -cdrom $(PASTA)/kernel.iso -boot d -m "$(RAM)M" -accel tcg -vga std -nic none -device edu -display gtk -serial stdio -monitor none
testar-recursos: iso
	python3 ferramentas/testar_recursos.py $(PASTA)/kernel.iso
testar-rtl-fila: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -Werror $(SANITIZADORES) -I nucleo ferramentas/testar_rtl_fila.c -o $(PASTA)/testar_rtl_fila
	$(PASTA)/testar_rtl_fila

.PHONY: testar-rtl-fila
testar-pci-topologia: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -Werror $(SANITIZADORES) -I nucleo ferramentas/testar_pci_topologia.c -o $(PASTA)/testar_pci_topologia
	$(PASTA)/testar_pci_topologia

testar-dhcp-prazos: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -Werror $(SANITIZADORES) -I nucleo ferramentas/testar_dhcp_prazos.c -o $(PASTA)/testar_dhcp_prazos
	$(PASTA)/testar_dhcp_prazos

.PHONY: testar-dhcp-prazos testar-pci-topologia testar-rede-ponte
testar-rede-ponte: iso testar-pci-topologia testar-dhcp-prazos
	python3 ferramentas/testar_rede.py $(PASTA)/kernel.iso --ponte --stress-rx --renovar

testar-drivers: iso testar-rtl-fila testar-pci-topologia testar-dhcp-prazos testar-ps2 testar-ata-estado testar-ata-falha
	python3 ferramentas/testar_drivers.py $(PASTA)/kernel.iso
testar-teclado-abnt: iso
	python3 ferramentas/testar_teclado_abnt.py $(PASTA)/kernel.iso
.PHONY: testar-teclado-abnt
testar-ata-estado: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -Werror $(SANITIZADORES) -I nucleo ferramentas/testar_ata_estado.c -o $(PASTA)/testar_ata_estado
	$(PASTA)/testar_ata_estado
	$(CC) -std=c11 -Wall -Wextra -Werror $(SANITIZADORES) -DATA_TESTE_HOST -I nucleo ferramentas/testar_ata_driver.c nucleo/disco.c -o $(PASTA)/testar_ata_driver
	$(PASTA)/testar_ata_driver
.PHONY: testar-ata-estado testar-ata-falha
testar-ata-falha: iso
	python3 ferramentas/testar_ata_falha.py $(PASTA)/kernel.iso
testar-ps2: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -Werror $(SANITIZADORES) -I nucleo ferramentas/testar_ps2.c -o $(PASTA)/testar_ps2
	$(PASTA)/testar_ps2
.PHONY: testar-ps2
testar-manual:
	python3 ferramentas/testar_manual.py
testar-brfs3: iso sdk
	python3 ferramentas/testar_brfs3.py $(PASTA)/kernel.iso
testar-brfs:
	python3 ferramentas/testar_brfs.py
testar-migracao: iso apps
	python3 ferramentas/testar_migracao.py $(PASTA)/kernel.iso
testar-desktop: iso
	python3 ferramentas/testar_desktop.py $(PASTA)/kernel.iso
testar-grafico: iso
	python3 ferramentas/testar_grafico.py $(PASTA)/kernel.iso
testar-tcp: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -I nucleo ferramentas/testar_tcp.c nucleo/tcp_http.c -o $(PASTA)/teste_tcp
	$(PASTA)/teste_tcp
.PHONY: fat-exemplo fat32-exemplo testar-fat testar-fat32 testar-explorador-fat
fat-exemplo: sdk
	python3 ferramentas/criar_fat_exemplo.py $(PASTA)/fat-exemplo.img $(PASTA)/sdk
fat32-exemplo: sdk
	python3 ferramentas/criar_fat_exemplo.py $(PASTA)/fat32-exemplo.img $(PASTA)/sdk 32 mbr
testar-explorador-fat: iso sdk
	python3 ferramentas/testar_explorador_fat.py $(PASTA)/kernel.iso
testar-fat32: iso sdk
	python3 ferramentas/testar_fat32.py $(PASTA)/kernel.iso
testar-fat: iso sdk
	python3 ferramentas/testar_fat.py $(PASTA)/kernel.iso
testar-rede: iso
	python3 ferramentas/testar_rede.py $(PASTA)/kernel.iso
.PHONY: testar-ipc
testar-ipc: iso sdk
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_ipc_filas.c nucleo/ipc.c -o $(PASTA)/teste_ipc_filas
	$(PASTA)/teste_ipc_filas
	python3 ferramentas/testar_ipc.py $(PASTA)/kernel.iso
.PHONY: testar-fpu
testar-fpu: iso sdk
	python3 ferramentas/testar_fpu.py $(PASTA)/kernel.iso
.PHONY: testar-ram
testar-ram: iso sdk
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_ram_mapa.c nucleo/ram_mapa.c -o $(PASTA)/teste_ram_mapa
	$(PASTA)/teste_ram_mapa
	python3 ferramentas/testar_ram.py $(PASTA)/kernel.iso
.PHONY: testar-filhos
testar-filhos: iso sdk
	python3 ferramentas/testar_filhos.py $(PASTA)/kernel.iso
.PHONY: testar-navegador testar-web-parser
testar-web-parser: | $(PASTA)
	python3 ferramentas/testar_gateway_web.py
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_web.c nucleo/web.c -o $(PASTA)/teste_web
	$(PASTA)/teste_web
testar-navegador: iso testar-web-parser
	python3 ferramentas/testar_navegador.py $(PASTA)/kernel.iso
.PHONY: testar-web-historico
testar-web-historico: iso
	python3 ferramentas/testar_web_historico.py $(PASTA)/kernel.iso
.PHONY: testar-web-salvar
testar-web-salvar: iso
	python3 ferramentas/testar_web_salvar.py $(PASTA)/kernel.iso
.PHONY: testar-tema
testar-tema: iso
	python3 ferramentas/testar_tema.py $(PASTA)/kernel.iso
.PHONY: testar-web-form
testar-web-form: iso
	python3 ferramentas/testar_web_form.py $(PASTA)/kernel.iso
.PHONY: testar-web-busca
testar-web-busca: iso
	python3 ferramentas/testar_web_busca.py $(PASTA)/kernel.iso
.PHONY: testar-web-imagens testar-web-imagens-publicas
testar-web-imagens: iso
	python3 ferramentas/testar_web_imagens.py $(PASTA)/kernel.iso
testar-web-imagens-publicas: iso
	python3 ferramentas/testar_web_imagens.py $(PASTA)/kernel.iso --internet
.PHONY: testar-web-abas
testar-web-abas: iso
	python3 ferramentas/testar_web_abas.py $(PASTA)/kernel.iso
.PHONY: testar-ide-recuo
testar-ide-recuo: iso
	python3 ferramentas/testar_ide_recuo.py $(PASTA)/kernel.iso
.PHONY: testar-ide-selecao
testar-ide-selecao: iso
	python3 ferramentas/testar_ide_selecao.py $(PASTA)/kernel.iso
.PHONY: testar-ide
testar-ide: iso
	python3 ferramentas/testar_ide_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-efeitos
testar-p-efeitos: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_efeitos.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_efeitos
	$(PASTA)/testar_p_efeitos
	python3 ferramentas/testar_p_efeitos_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-vm-rede testar-p-vm-rede-publica
testar-p-vm-rede: iso
	python3 ferramentas/testar_p_vm_rede.py $(PASTA)/kernel.iso
testar-p-vm-rede-publica: iso
	python3 ferramentas/testar_p_vm_rede.py $(PASTA)/kernel.iso --internet
.PHONY: testar-p-escolha
testar-p-escolha: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_escolha.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_escolha
	$(PASTA)/testar_p_escolha
	python3 ferramentas/testar_p_escolha_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-refinamento
testar-p-refinamento: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_refinamento.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_refinamento
	$(PASTA)/testar_p_refinamento
	python3 ferramentas/testar_p_refinamento_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-blood-vm
testar-p-blood-vm: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_blood_vm_host.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/teste_p_blood_vm
	$(PASTA)/teste_p_blood_vm
	python3 ferramentas/testar_p_blood_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-ownership-vm
testar-p-ownership-vm: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_ownership_vm_host.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/teste_p_ownership_vm
	$(PASTA)/teste_p_ownership_vm
	python3 ferramentas/testar_p_ownership_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-modelos-vm
testar-p-modelos-vm: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_modelos_vm_host.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_modelos_vm_host
	$(PASTA)/testar_p_modelos_vm_host
	python3 ferramentas/testar_p_modelos_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-regvetor
testar-p-regvetor: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_regvetor.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_regvetor
	$(PASTA)/testar_p_regvetor
	python3 ferramentas/testar_p_regvetor_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-estruturas
testar-p-estruturas: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_estruturas.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_estruturas
	$(PASTA)/testar_p_estruturas
	python3 ferramentas/testar_p_estruturas_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-copia-registro
testar-p-copia-registro: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_copia_registro.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_copia_registro
	$(PASTA)/testar_p_copia_registro
	python3 ferramentas/testar_p_copia_registro_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-funcoes-registro
testar-p-funcoes-registro: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_funcoes_registro.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_funcoes_registro
	$(PASTA)/testar_p_funcoes_registro
	python3 ferramentas/testar_p_funcoes_registro_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-depurador
testar-p-depurador: iso
	python3 ferramentas/testar_p_depurador.py $(PASTA)/kernel.iso
.PHONY: testar-p-argumentos-vm
testar-p-argumentos-vm: iso
	python3 ferramentas/testar_p_argumentos_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-ref-assinatura
testar-p-ref-assinatura: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_ref_assinatura.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_ref_assinatura
	$(PASTA)/testar_p_ref_assinatura
	python3 ferramentas/testar_p_ref_assinatura_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-texto
testar-p-texto: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_texto.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_texto
	$(PASTA)/testar_p_texto
	python3 ferramentas/testar_p_texto_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-cadeias
testar-p-cadeias: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_cadeias.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/teste_p_cadeias
	$(PASTA)/teste_p_cadeias
	python3 ferramentas/testar_p_cadeias_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-fluxo
testar-p-fluxo: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_fluxo.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/teste_p_fluxo
	$(PASTA)/teste_p_fluxo
	python3 ferramentas/testar_p_fluxo_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-elf
testar-p-elf: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/demonstracao.lp demonstracao
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/servicos.lp servicos
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/refinamento_erro.lp refinamento
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/blood.lp blood
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/blood_erro.lp blood_erro
	! python3 ferramentas/compilar_p_elf.py programas/p/avancado/blood_fora.lp blood_fora > $(PASTA)/p-blood-fora.log 2>&1
	grep BLD001 $(PASTA)/p-blood-fora.log
	! python3 ferramentas/compilar_p_elf.py programas/p/avancado/efeito_erro.lp efeito_erro > $(PASTA)/p-efeito-erro.log 2>&1
	grep EFX001 $(PASTA)/p-efeito-erro.log
	! python3 ferramentas/compilar_p_elf.py programas/p/avancado/modulo_fora.lp modulo_fora > $(PASTA)/p-modulo-fora.log 2>&1
	grep 'fora da area autorizada' $(PASTA)/p-modulo-fora.log
	python3 ferramentas/testar_p_elf_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-modelos
testar-p-modelos: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/modelo.lp modelo
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/modelo_max.lp modelo_max
	! python3 ferramentas/compilar_p_elf.py programas/p/avancado/modelo_falha.lp modelo_falha > $(PASTA)/p-modelo-falha.log 2>&1
	grep 'contraexemplo minimo: trancada -> liberada -> erro' $(PASTA)/p-modelo-falha.log
	grep MODV001 $(PASTA)/p-modelo-falha.log
	! python3 ferramentas/compilar_p_elf.py programas/p/avancado/modelo_invalido.lp modelo_invalido > $(PASTA)/p-modelo-invalido.log 2>&1
	grep MODV002 $(PASTA)/p-modelo-invalido.log
	! python3 ferramentas/compilar_p_elf.py programas/p/avancado/modelo_desconhecido.lp modelo_desconhecido > $(PASTA)/p-modelo-desconhecido.log 2>&1
	grep MODV002 $(PASTA)/p-modelo-desconhecido.log
	python3 ferramentas/testar_p_modelos.py $(PASTA)/kernel.iso
.PHONY: testar-p-ownership
testar-p-ownership: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/ownership.lp ownership
	@set -e; for caso in uso:OWN001 mutar:OWN002 mover:OWN003 retornar:OWN004 alias:OWN002 endereco:OWN006 escopo:OWN005 escapar:OWN004 endereco_previo:OWN006 indireto:OWN005 destino_endereco:OWN006; do \
	  nome=$${caso%:*}; codigo=$${caso#*:}; \
	  if python3 ferramentas/compilar_p_elf.py programas/p/avancado/ownership_$$nome.lp own_$$nome > $(PASTA)/own-$$nome.log 2>&1; then echo "ERRO: caso $$nome aceito"; exit 1; fi; \
	  grep -m1 "$$codigo" $(PASTA)/own-$$nome.log; \
	done
	python3 ferramentas/testar_p_ownership.py $(PASTA)/kernel.iso
.PHONY: testar-p-rede testar-p-rede-publica
testar-p-rede: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/rede.lp rede
	python3 ferramentas/testar_p_rede.py $(PASTA)/kernel.iso
testar-p-rede-publica: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/rede.lp rede
	python3 ferramentas/testar_p_rede.py $(PASTA)/kernel.iso --internet
.PHONY: testar-p-nativo testar-p-numerico testar-p-reais
testar-p-nativo: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -ffunction-sections -fdata-sections -Wl,--gc-sections -I nucleo ferramentas/testar_brx_formato.c nucleo/brx.c -o $(PASTA)/teste_brx_formato
	$(PASTA)/teste_brx_formato
	python3 ferramentas/testar_brx2_vm.py $(PASTA)/kernel.iso
	$(CC) -c -I nucleo nucleo/p_modelos_real_x86.S -o $(PASTA)/modelo_real_host.o
	$(CC) -m32 -c -I nucleo nucleo/p_modelos_real_x86.S -o $(PASTA)/modelo_real_i386.o
	objcopy -O binary --only-section=.rodata $(PASTA)/modelo_real_host.o $(PASTA)/modelo_real_host.bin
	objcopy -O binary --only-section=.rodata $(PASTA)/modelo_real_i386.o $(PASTA)/modelo_real_i386.bin
	cmp $(PASTA)/modelo_real_host.bin $(PASTA)/modelo_real_i386.bin
	@echo "OK modelo real x86 byte a byte idêntico no host e alvo"
	$(CC) -c nucleo/p_modelos_x86.S -o $(PASTA)/modelo_texto_host.o
	$(CC) -m32 -c nucleo/p_modelos_x86.S -o $(PASTA)/modelo_texto_i386.o
	objcopy -O binary --only-section=.rodata $(PASTA)/modelo_texto_host.o $(PASTA)/modelo_texto_host.bin
	objcopy -O binary --only-section=.rodata $(PASTA)/modelo_texto_i386.o $(PASTA)/modelo_texto_i386.bin
	cmp $(PASTA)/modelo_texto_host.bin $(PASTA)/modelo_texto_i386.bin
	@echo "OK modelo texto x86 byte a byte idêntico no host e alvo"
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_emitir_x86.c nucleo/p_emitir_x86.c nucleo/p_modelos_x86.S nucleo/p_modelos_real_x86.S nucleo/compilador_p.c nucleo/p_lexer.S nucleo/p_numerico.S -o $(PASTA)/teste_p_emitir_x86
	$(PASTA)/teste_p_emitir_x86
	python3 ferramentas/testar_p_nativo_guest.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_unicode.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_tempo.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_arquivos.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_ipc.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_args.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_json.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_grafico.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_console.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_console_limite.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_rede.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_modulos.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_blood.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_p_nativo_alu.py $(PASTA)/kernel.iso
testar-p-numerico: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_numerico_asm.c ferramentas/p_real_referencia.c nucleo/p_numerico.S -o $(PASTA)/teste_p_numerico
	$(PASTA)/teste_p_numerico
	$(CC) -m32 -std=c11 -Wall -Wextra -O2 -ffreestanding -fno-builtin -fno-pie -fno-stack-protector -msoft-float -mpreferred-stack-boundary=2 -I nucleo -DP_TESTE_I386 -nostdlib -no-pie -static -Wl,-e,_start ferramentas/testar_p_numerico_asm.c ferramentas/p_real_referencia.c nucleo/p_numerico.S -o $(PASTA)/teste_p_numerico32
	$(PASTA)/teste_p_numerico32
	@echo "OK diferencial i386 freestanding sem libc"
testar-p-memoria: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_memoria_asm.c nucleo/p_memoria.S -o $(PASTA)/teste_p_memoria
	$(PASTA)/teste_p_memoria
	$(CC) -m32 -std=c11 -Wall -Wextra -O2 -ffreestanding -fno-builtin -fno-pie -fno-stack-protector -msoft-float -mpreferred-stack-boundary=2 -I nucleo -DP_TESTE_I386 -nostdlib -no-pie -static -Wl,-e,_start ferramentas/testar_p_memoria_asm.c nucleo/p_memoria.S -o $(PASTA)/teste_p_memoria32
	$(PASTA)/teste_p_memoria32
	@echo "OK memória P i386 freestanding sem libc"
testar-p-lexer: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_lexer_asm.c nucleo/p_lexer.S -o $(PASTA)/teste_p_lexer
	$(PASTA)/teste_p_lexer
	$(CC) -m32 -std=c11 -Wall -Wextra -O2 -ffreestanding -fno-builtin -fno-pie -fno-stack-protector -msoft-float -mpreferred-stack-boundary=2 -I nucleo -DP_TESTE_I386 -nostdlib -no-pie -static -Wl,-e,_start ferramentas/testar_p_lexer_asm.c nucleo/p_lexer.S -o $(PASTA)/teste_p_lexer32
	$(PASTA)/teste_p_lexer32
	@echo "OK lexer P i386 freestanding sem libc"
.PHONY: testar-p-memoria testar-p-lexer
testar-p-reais: iso testar-p-numerico testar-p-memoria testar-p-lexer
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_real.c nucleo/p_numerico.S -o $(PASTA)/teste_p_real
	$(PASTA)/teste_p_real
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_real_vm.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/teste_p_real_vm
	$(PASTA)/teste_p_real_vm
	python3 ferramentas/testar_p_reais_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-arquivos
testar-p-arquivos: iso
	python3 ferramentas/testar_p_arquivos_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-modulos
testar-p-modulos: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_modulos.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/teste_p_modulos
	$(PASTA)/teste_p_modulos
	python3 ferramentas/testar_p_modulos_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-registros
testar-p-registros: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_registros.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/teste_p_registros
	$(PASTA)/teste_p_registros
	python3 ferramentas/testar_p_registros_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-matrizes
testar-p-matrizes: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_matrizes.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/teste_p_matrizes
	$(PASTA)/teste_p_matrizes
	python3 ferramentas/testar_p_matrizes_vm.py $(PASTA)/kernel.iso
.PHONY: testar-p-vm-entrada
testar-p-vm-entrada: iso
	python3 ferramentas/testar_p_vm_entrada.py $(PASTA)/kernel.iso
.PHONY: testar-p-entrada
testar-p-entrada: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/entrada.lp entrada
	! python3 ferramentas/compilar_p_elf.py programas/p/avancado/entrada_erro.lp entrada_erro > $(PASTA)/p-entrada-erro.log 2>&1
	grep ENT001 $(PASTA)/p-entrada-erro.log
	python3 ferramentas/testar_p_entrada.py $(PASTA)/kernel.iso
.PHONY: testar-shell-fluxos
testar-shell-fluxos: iso
	python3 ferramentas/testar_shell_fluxos.py $(PASTA)/kernel.iso
.PHONY: testar-ambiente
testar-ambiente: iso p-host $(PASTA)/sdk/elf_ambiente.elf
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_ambiente.c -o $(PASTA)/teste_ambiente
	$(PASTA)/teste_ambiente
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/ambiente.lp ambiente
	python3 ferramentas/testar_ambiente.py $(PASTA)/kernel.iso
.PHONY: testar-shell-trabalhos
testar-shell-trabalhos: iso
	python3 ferramentas/testar_shell_trabalhos.py $(PASTA)/kernel.iso
.PHONY: testar-shell-controle
testar-shell-controle: iso
	python3 ferramentas/testar_shell_controle.py $(PASTA)/kernel.iso
.PHONY: testar-shell-scripts
testar-shell-scripts: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_shell_formato.c nucleo/shell_formato.c -o $(PASTA)/teste_shell_formato
	$(PASTA)/teste_shell_formato
	python3 ferramentas/testar_shell_scripts.py $(PASTA)/kernel.iso
.PHONY: testar-ide-troca
testar-ide-troca: iso
	python3 ferramentas/testar_ide_troca.py $(PASTA)/kernel.iso
.PHONY: testar-ide-rapido
testar-ide-rapido: iso
	python3 ferramentas/testar_ide_rapido.py $(PASTA)/kernel.iso
.PHONY: testar-ide-terminal
testar-ide-terminal: iso
	python3 ferramentas/testar_ide_terminal.py $(PASTA)/kernel.iso
.PHONY: testar-ide-pares
testar-ide-pares: iso
	python3 ferramentas/testar_ide_pares.py $(PASTA)/kernel.iso
.PHONY: testar-ide-paleta
testar-ide-paleta: iso
	python3 ferramentas/testar_ide_paleta.py $(PASTA)/kernel.iso
.PHONY: testar-ide-diagnosticos
testar-ide-diagnosticos: iso
	python3 ferramentas/testar_ide_diagnosticos.py $(PASTA)/kernel.iso
.PHONY: testar-shell-path
testar-shell-path: iso
	python3 ferramentas/testar_shell_path.py $(PASTA)/kernel.iso
.PHONY: testar-shell-completar
testar-shell-completar: iso
	python3 ferramentas/testar_shell_completar.py $(PASTA)/kernel.iso
.PHONY: testar-shell-arquivos
testar-shell-arquivos: iso
	python3 ferramentas/testar_shell_arquivos.py $(PASTA)/kernel.iso
.PHONY: testar-shell-busca-hist
testar-shell-busca-hist: iso
	python3 ferramentas/testar_shell_busca_hist.py $(PASTA)/kernel.iso
.PHONY: testar-shell-apelidos
testar-shell-apelidos: iso
	python3 ferramentas/testar_shell_apelidos.py $(PASTA)/kernel.iso
.PHONY: testar-shell-pt
testar-shell-pt: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_shell_pt.c nucleo/shell_pt.c -o $(PASTA)/teste_shell_pt
	$(PASTA)/teste_shell_pt
	python3 ferramentas/testar_shell_pt_vm.py $(PASTA)/kernel.iso
.PHONY: testar-argumentos
testar-argumentos: iso sdk
	python3 ferramentas/testar_argumentos.py $(PASTA)/kernel.iso
.PHONY: testar-fd
testar-fd: iso sdk
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_fd.c nucleo/arquivo_fd.c -o $(PASTA)/teste_fd
	$(PASTA)/teste_fd
	python3 ferramentas/testar_fd_vm.py $(PASTA)/kernel.iso
.PHONY: testar-gerencia
testar-gerencia: iso
	python3 ferramentas/testar_gerencia_gui.py $(PASTA)/kernel.iso
.PHONY: testar-imagens
testar-imagens: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_imagem.c nucleo/imagem.c -o $(PASTA)/teste_imagem
	$(PASTA)/teste_imagem
	python3 ferramentas/testar_imagem_gui.py $(PASTA)/kernel.iso
.PHONY: testar-favoritos
testar-favoritos: iso
	python3 ferramentas/testar_favoritos.py $(PASTA)/kernel.iso
.PHONY: testar-internet
testar-internet: iso
	python3 ferramentas/testar_navegador.py $(PASTA)/kernel.iso --internet
.PHONY: testar-marca
testar-marca: iso
	python3 ferramentas/testar_marca.py $(PASTA)/kernel.iso
testar: iso apps testar-p-nativo testar-rede-painel testar-dns-parser testar-http-direto-parser testar-web-url-longo testar-video-hd testar-janelas-resize testar-p-elf-grafico testar-p-elf-texto testar-p-elf-argumentos testar-p-elf-fs testar-mouse-rolagem testar-p-elf-json testar-p-elf-ipc testar-p-elf-rtc testar-editor-rolagem testar-ide-novo testar-ide-busca-projeto testar-p-projeto testar-brfs-exportar testar-p-dep-elemento testar-ide-debug testar-p-grafico testar-p-grafico-eventos testar-p-jogo-velha testar-p-projeto-gui testar-web-inicio testar-web-fonte testar-ide-modulo-auto testar-p-globais-entrada testar-p-fs-blocos testar-config-privacidade testar-brsh-status testar-p-globais-vetores testar-p-registros-globais testar-p-texto-br testar-menu-pesquisa testar-monitor-vm testar-clipboard testar-ide-comentar testar-brsh-perfil testar-web-copiar testar-p-globais-modulos testar-brsh-rolagem testar-p-elf testar-p-modelos testar-p-ownership testar-p-rede testar-p-entrada testar-p-vm-entrada testar-p-matrizes testar-p-registros testar-p-modulos testar-p-arquivos testar-p-reais testar-p-efeitos testar-p-vm-rede testar-p-escolha testar-p-refinamento testar-p-blood-vm testar-p-ownership-vm testar-p-modelos-vm testar-p-regvetor testar-p-estruturas testar-p-copia-registro testar-p-funcoes-registro testar-p-depurador testar-p-pontos testar-p-variaveis testar-p-referencias testar-p-globais testar-p-data testar-p-ipc testar-p-json testar-p-fs-util testar-p-cli testar-p-argumentos-vm testar-p-ref-assinatura testar-p-texto testar-p-cadeias testar-shell-fluxos testar-shell-scripts testar-shell-trabalhos testar-shell-controle testar-ambiente testar-ide testar-ide-selecao testar-ide-recuo testar-ide-troca testar-ide-rapido testar-ide-terminal testar-ide-pares testar-ide-paleta testar-ide-simbolos testar-ide-formatar testar-ide-definicao testar-ide-diagnosticos testar-p-fluxo testar-shell-path testar-shell-completar testar-shell-apelidos testar-shell-alias testar-shell-busca-hist testar-shell-arquivos testar-shell-pt testar-argumentos testar-fd testar-gerencia testar-explorador-busca testar-imagens testar-favoritos testar-marca testar-navegador testar-web-abas testar-web-imagens testar-web-busca testar-web-form testar-web-historico testar-web-salvar testar-web-zoom testar-web-ancoras testar-web-brfs testar-web-leitura testar-tema testar-configuracoes testar-rtc testar-filhos testar-ram testar-fpu testar-ipc testar-fat testar-fat32 testar-explorador-fat testar-manual testar-brfs testar-migracao testar-grafico testar-rede testar-tcp testar-recursos testar-drivers testar-executaveis testar-reloc testar-brfs3 testar-desktop
	python3 ferramentas/testar.py $(PASTA)/kernel.iso
clean: limpar
limpar:
	rm -rf $(PASTA)
-include $(wildcard $(PASTA)/*.d $(PASTA)/drivers/*.d)

.PHONY: testar-p-pontos
testar-p-pontos: iso
	python3 ferramentas/testar_p_pontos.py $(PASTA)/kernel.iso

.PHONY: testar-p-variaveis
testar-p-variaveis: iso
	python3 ferramentas/testar_p_variaveis.py $(PASTA)/kernel.iso

.PHONY: testar-web-zoom
testar-web-zoom: iso
	python3 ferramentas/testar_web_zoom.py $(PASTA)/kernel.iso

.PHONY: testar-configuracoes
testar-configuracoes: iso
	python3 ferramentas/testar_configuracoes.py $(PASTA)/kernel.iso

.PHONY: testar-ide-simbolos
testar-ide-simbolos: iso
	python3 ferramentas/testar_ide_simbolos.py $(PASTA)/kernel.iso

.PHONY: testar-p-referencias
testar-p-referencias: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_referencias.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_referencias
	$(PASTA)/testar_p_referencias
	python3 ferramentas/testar_p_referencias_vm.py $(PASTA)/kernel.iso

.PHONY: testar-web-ancoras
testar-web-ancoras: iso
	python3 ferramentas/testar_web_ancoras.py $(PASTA)/kernel.iso

.PHONY: testar-shell-alias
testar-shell-alias: iso
	python3 ferramentas/testar_shell_alias.py $(PASTA)/kernel.iso

.PHONY: testar-p-cli
testar-p-cli: iso
	python3 ferramentas/testar_p_cli.py $(PASTA)/kernel.iso

.PHONY: testar-explorador-busca
testar-explorador-busca: iso
	python3 ferramentas/testar_explorador_busca.py $(PASTA)/kernel.iso

.PHONY: testar-ide-formatar
testar-ide-formatar: iso
	python3 ferramentas/testar_ide_formatar.py $(PASTA)/kernel.iso

.PHONY: testar-p-globais
testar-p-globais: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_globais.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_globais
	$(PASTA)/testar_p_globais
	python3 ferramentas/testar_p_globais_vm.py $(PASTA)/kernel.iso

.PHONY: testar-p-data
testar-p-data: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_data.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_data
	$(PASTA)/testar_p_data
	python3 ferramentas/testar_p_data_vm.py $(PASTA)/kernel.iso

.PHONY: testar-rtc
testar-rtc: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_rtc.c nucleo/rtc_formatos.c -o $(PASTA)/testar_rtc
	$(PASTA)/testar_rtc
	python3 ferramentas/testar_rtc_vm.py $(PASTA)/kernel.iso

.PHONY: testar-ide-definicao
testar-ide-definicao: iso
	python3 ferramentas/testar_ide_definicao.py $(PASTA)/kernel.iso

.PHONY: testar-web-brfs
testar-web-brfs: iso
	python3 ferramentas/testar_web_brfs.py $(PASTA)/kernel.iso

.PHONY: testar-web-leitura
testar-web-leitura: iso
	python3 ferramentas/testar_web_leitura.py $(PASTA)/kernel.iso

.PHONY: testar-p-fs-util
testar-p-fs-util: iso
	python3 ferramentas/testar_p_fs_util.py $(PASTA)/kernel.iso

.PHONY: testar-p-ipc
testar-p-ipc: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -DP_IPC_TEST_REAL -I nucleo ferramentas/testar_p_ipc.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c nucleo/ipc.c nucleo/p_ipc.c -o $(PASTA)/testar_p_ipc
	$(PASTA)/testar_p_ipc
	python3 ferramentas/testar_p_ipc_vm.py $(PASTA)/kernel.iso

.PHONY: testar-p-json
testar-p-json: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_json_puro.c nucleo/p_json.c -o $(PASTA)/testar_json_puro
	$(PASTA)/testar_json_puro
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_json.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_json
	$(PASTA)/testar_p_json
	python3 ferramentas/testar_p_json_vm.py $(PASTA)/kernel.iso

.PHONY: testar-clipboard testar-ide-comentar testar-brsh-perfil testar-web-copiar testar-p-globais-modulos testar-brsh-rolagem

testar-clipboard: iso
	python3 ferramentas/testar_clipboard.py $(PASTA)/kernel.iso

testar-ide-comentar: iso
	python3 ferramentas/testar_ide_comentar.py $(PASTA)/kernel.iso

testar-brsh-perfil: iso
	python3 ferramentas/testar_brsh_perfil.py $(PASTA)/kernel.iso

testar-web-copiar: iso
	python3 ferramentas/testar_web_copiar.py $(PASTA)/kernel.iso

testar-p-globais-modulos: iso
	python3 ferramentas/testar_p_globais_modulos.py $(PASTA)/kernel.iso

testar-brsh-rolagem: iso
	python3 ferramentas/testar_brsh_rolagem.py $(PASTA)/kernel.iso

.PHONY: testar-ide-modulo-auto testar-p-globais-entrada testar-p-fs-blocos testar-config-privacidade testar-brsh-status testar-p-globais-vetores testar-p-registros-globais testar-p-texto-br testar-menu-pesquisa testar-monitor-vm

testar-ide-modulo-auto: iso
	python3 ferramentas/testar_ide_modulo_auto.py $(PASTA)/kernel.iso

testar-p-globais-entrada: iso
	python3 ferramentas/testar_p_globais_entrada.py $(PASTA)/kernel.iso

testar-p-fs-blocos: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_fs_blocos.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_fs_blocos
	$(PASTA)/testar_p_fs_blocos
	python3 ferramentas/testar_p_fs_blocos_vm.py $(PASTA)/kernel.iso

testar-config-privacidade: iso
	python3 ferramentas/testar_config_privacidade.py $(PASTA)/kernel.iso

testar-brsh-status: iso
	python3 ferramentas/testar_brsh_status.py $(PASTA)/kernel.iso

testar-p-globais-vetores: iso
	python3 ferramentas/testar_p_globais_vetores.py $(PASTA)/kernel.iso

testar-p-registros-globais: iso
	python3 ferramentas/testar_p_registros_globais.py $(PASTA)/kernel.iso

testar-p-texto-br: iso
	python3 ferramentas/testar_p_texto_br.py $(PASTA)/kernel.iso

testar-menu-pesquisa: iso
	python3 ferramentas/testar_menu_pesquisa.py $(PASTA)/kernel.iso

testar-monitor-vm: iso
	python3 ferramentas/testar_monitor_vm.py $(PASTA)/kernel.iso

.PHONY: testar-ide-novo testar-ide-busca-projeto testar-p-projeto testar-brfs-exportar testar-p-dep-elemento testar-ide-debug testar-p-grafico testar-p-grafico-eventos testar-p-jogo-velha testar-p-projeto-gui testar-web-inicio testar-web-fonte exportar-brfs

testar-ide-novo: iso
	python3 ferramentas/testar_ide_novo.py $(PASTA)/kernel.iso

testar-ide-busca-projeto: iso
	python3 ferramentas/testar_ide_busca_projeto.py $(PASTA)/kernel.iso

testar-p-projeto: iso
	python3 ferramentas/testar_p_projeto.py $(PASTA)/kernel.iso

testar-brfs-exportar:
	python3 ferramentas/testar_brfs_exportar.py

testar-p-dep-elemento: iso
	python3 ferramentas/testar_p_dep_elemento.py $(PASTA)/kernel.iso

testar-ide-debug: iso
	python3 ferramentas/testar_ide_debug.py $(PASTA)/kernel.iso

testar-p-grafico: iso
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_p_grafico.c nucleo/compilador_p.c nucleo/p_lexer.S nucleo/maquina_p.c nucleo/p_memoria.S nucleo/p_json.c nucleo/p_numerico.S nucleo/exemplos_p.c ferramentas/console_p_stub.c ferramentas/p_arquivos_stub.c -o $(PASTA)/testar_p_grafico
	$(PASTA)/testar_p_grafico
	python3 ferramentas/testar_p_grafico_vm.py $(PASTA)/kernel.iso

testar-p-grafico-eventos: iso
	python3 ferramentas/testar_p_grafico_eventos.py $(PASTA)/kernel.iso

testar-p-jogo-velha: iso
	python3 ferramentas/testar_p_jogo_velha.py $(PASTA)/kernel.iso

testar-p-projeto-gui: iso
	python3 ferramentas/testar_p_projeto_gui.py $(PASTA)/kernel.iso

testar-web-inicio: iso
	python3 ferramentas/testar_web_inicio.py $(PASTA)/kernel.iso

testar-web-fonte: iso
	python3 ferramentas/testar_web_fonte.py $(PASTA)/kernel.iso

exportar-brfs:
	python3 ferramentas/brfs_exportar.py --imagem "$(IMAGEM)" --origem "$(ORIGEM)" --destino "$(DESTINO)"

.PHONY: testar-p-elf-grafico testar-p-elf-texto testar-p-elf-argumentos testar-p-elf-fs testar-mouse-rolagem testar-p-elf-json testar-p-elf-ipc testar-p-elf-rtc testar-editor-rolagem

testar-p-elf-grafico: iso p-host $(PASTA)/sdk/elf_grafico.elf
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/grafico.lp grafico
	python3 ferramentas/testar_p_elf_grafico.py $(PASTA)/kernel.iso

testar-p-elf-texto: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/texto.lp texto
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/texto_erro.lp texto_erro
	python3 ferramentas/testar_p_elf_texto.py $(PASTA)/kernel.iso

testar-p-elf-argumentos: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/argumentos.lp argumentos
	python3 ferramentas/testar_p_elf_argumentos.py $(PASTA)/kernel.iso

testar-p-elf-fs: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/arquivos_util.lp arquivos_util
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/arquivos_trecho_erro.lp arquivos_trecho_erro
	python3 ferramentas/testar_p_elf_fs.py $(PASTA)/kernel.iso

testar-mouse-rolagem: iso
	python3 ferramentas/testar_mouse_rolagem.py $(PASTA)/kernel.iso

testar-p-elf-json: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/json.lp json
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/json_erro.lp json_erro
	! python3 ferramentas/compilar_p_elf.py programas/p/avancado/json_escape_erro.lp json_escape_erro > $(PASTA)/p-elf-json-escape.log 2>&1
	python3 ferramentas/testar_p_elf_json.py $(PASTA)/kernel.iso

testar-p-elf-ipc: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/ipc_receptor.lp ipc_receptor
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/ipc_emissor.lp ipc_emissor
	! python3 ferramentas/compilar_p_elf.py programas/p/avancado/ipc_efeito_erro.lp ipc_efeito_erro > $(PASTA)/p-elf-ipc-efeito.log 2>&1
	grep EFX001 $(PASTA)/p-elf-ipc-efeito.log
	python3 ferramentas/testar_p_elf_ipc.py $(PASTA)/kernel.iso

testar-p-elf-rtc: iso p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/relogio.lp relogio
	python3 ferramentas/testar_p_elf_rtc.py $(PASTA)/kernel.iso

testar-editor-rolagem: iso
	python3 ferramentas/testar_editor_rolagem.py $(PASTA)/kernel.iso

.PHONY: internet internet-direta
internet:
	$(MAKE) executar REDE=2
internet-direta:
	$(MAKE) executar REDE=3


.PHONY: testar-dns-parser testar-http-direto-parser testar-web-url-longo testar-video-hd testar-janelas-resize testar-internet-publica
testar-dns-parser: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_dns.c nucleo/dns.c -o $(PASTA)/testar_dns
	$(PASTA)/testar_dns
testar-http-direto-parser: | $(PASTA)
	$(CC) -std=c11 -Wall -Wextra -g $(SANITIZADORES) -I nucleo ferramentas/testar_http_direto.c nucleo/dns.c nucleo/web_direto.c -o $(PASTA)/testar_http_direto
	$(PASTA)/testar_http_direto
testar-web-url-longo: iso
	python3 ferramentas/testar_web_url_longo.py $(PASTA)/kernel.iso
testar-video-hd: iso-hd
	python3 ferramentas/testar_video_hd.py $(PASTA)/kernel-hd.iso
testar-janelas-resize: iso-hd
	python3 ferramentas/testar_janelas_resize.py $(PASTA)/kernel-hd.iso
# Somente opt-in explícito: requer internet, DNS/TLS públicos e usa discos temporários.
testar-internet-publica: iso iso-hd
	python3 ferramentas/testar_dns_vm.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_http_direto_vm.py $(PASTA)/kernel.iso
	python3 ferramentas/testar_web_leitor_publico.py $(PASTA)/kernel-hd.iso
	python3 ferramentas/testar_web_pesquisa_publica.py $(PASTA)/kernel-hd.iso

.PHONY: testar-rede-painel
testar-rede-painel: iso
	python3 ferramentas/testar_rede_painel.py $(PASTA)/kernel.iso

.PHONY: testar-web-paleta testar-web-sugestoes testar-video-fhd testar-web-foto-publica testar-papel internet-fhd internet-fhd-direta
testar-web-paleta: iso-hd
	python3 ferramentas/testar_web_paleta.py $(PASTA)/kernel-hd.iso
testar-web-sugestoes: iso-hd
	python3 ferramentas/testar_web_sugestoes.py $(PASTA)/kernel-hd.iso
testar-video-fhd: iso-fhd
	python3 ferramentas/testar_video_fhd.py $(PASTA)/kernel-fhd.iso
testar-web-foto-publica: iso-hd
	python3 ferramentas/testar_web_foto_publica.py $(PASTA)/kernel-hd.iso
testar-papel: iso-fhd
	python3 ferramentas/testar_papel.py $(PASTA)/kernel-fhd.iso
testar: testar-web-paleta testar-web-sugestoes testar-video-fhd testar-papel
internet-fhd:
	$(MAKE) executar-fhd REDE=2
internet-fhd-direta:
	$(MAKE) executar-fhd REDE=3
.PHONY: testar-web-painel-fhd
testar-web-painel-fhd: iso-fhd
	python3 ferramentas/testar_web_painel_fhd.py $(PASTA)/kernel-fhd.iso
testar: testar-web-painel-fhd

.PHONY: testar-desenho testar-web-status-publico
testar-desenho: iso-fhd p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/desenho.lp desenho
	python3 ferramentas/testar_desenho.py $(PASTA)/kernel-fhd.iso
testar-web-status-publico: iso-fhd
	python3 ferramentas/testar_web_status_publico.py $(PASTA)/kernel-fhd.iso
testar: testar-desenho
.PHONY: testar-dns-cache-publico
testar-dns-cache-publico: iso-fhd
	python3 ferramentas/testar_dns_cache_vm.py $(PASTA)/kernel-fhd.iso
.PHONY: testar-dock-fhd
testar-dock-fhd: iso-fhd
	python3 ferramentas/testar_dock_fhd.py $(PASTA)/kernel-fhd.iso
testar: testar-dock-fhd

.PHONY: testar-web-fila testar-web-progresso testar-web-home-fhd testar-janelas-atalhos testar-p-dev-offline testar-p-dev-publico compilar-p-dev testar-p-conversoes testar-brsh-web testar-brsh-web-publico testar-explorador-web testar-desktop-painel
testar-web-fila: iso-hd
	python3 ferramentas/testar_web_fila.py $(PASTA)/kernel-hd.iso
testar-web-progresso: iso-hd
	python3 ferramentas/testar_web_progresso.py $(PASTA)/kernel-hd.iso
testar-web-home-fhd: iso-fhd
	python3 ferramentas/testar_web_home_fhd.py $(PASTA)/kernel-fhd.iso
testar-janelas-atalhos: iso-fhd
	python3 ferramentas/testar_janelas_atalhos.py $(PASTA)/kernel-fhd.iso
compilar-p-dev: p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/dev.lp dev
testar-p-dev-offline: iso-fhd compilar-p-dev
	python3 ferramentas/testar_p_dev_publico.py $(PASTA)/kernel-fhd.iso
testar-p-dev-publico: iso-fhd compilar-p-dev
	python3 ferramentas/testar_p_dev_publico.py $(PASTA)/kernel-fhd.iso --internet
testar-p-conversoes: iso-hd p-host
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/conversoes.lp conversoes
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/conversao_erro.lp conversao_erro
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/conversao_real_erro.lp conversao_real_erro
	python3 ferramentas/compilar_p_elf.py programas/p/avancado/conversao_real_limite.lp conv_real_limite
	python3 ferramentas/testar_p_conversoes.py $(PASTA)/kernel-hd.iso
testar-brsh-web: iso-hd
	python3 ferramentas/testar_brsh_web.py $(PASTA)/kernel-hd.iso
testar-brsh-web-publico: iso-hd
	python3 ferramentas/testar_brsh_web.py $(PASTA)/kernel-hd.iso --internet
testar-explorador-web: iso-hd
	python3 ferramentas/testar_explorador_web.py $(PASTA)/kernel-hd.iso
testar-desktop-painel: iso-fhd
	python3 ferramentas/testar_desktop_painel.py $(PASTA)/kernel-fhd.iso
testar: testar-web-fila testar-web-progresso testar-web-home-fhd testar-janelas-atalhos testar-p-dev-offline testar-p-conversoes testar-brsh-web testar-explorador-web testar-desktop-painel

.PHONY: testar-desligamento
testar-desligamento: iso iso-fhd
	python3 ferramentas/testar_desligamento.py "$(PASTA)/kernel.iso" "$(PASTA)/kernel-fhd.iso"

.PHONY: testar-mouse-fluidez
testar-mouse-fluidez: iso iso-fhd
	python3 ferramentas/testar_mouse_fluidez.py "$(PASTA)/kernel.iso"
	python3 ferramentas/testar_mouse_fluidez.py "$(PASTA)/kernel-fhd.iso"

.PHONY: testar-shell-ajuda
testar-shell-ajuda: iso iso-fhd
	python3 ferramentas/testar_shell_ajuda.py "$(PASTA)/kernel.iso"
	python3 ferramentas/testar_shell_ajuda.py "$(PASTA)/kernel-fhd.iso"
