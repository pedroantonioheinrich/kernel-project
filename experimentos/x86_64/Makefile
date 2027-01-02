# Prova separada: não modifica a ISO, kernel ou disco principal.
GLIBC_LOCAL ?= 0
MODULO_LIBC ?= 0
BRFS_LOCAL ?= 0
BRFS_TX_TEST ?= 0
PREEMPT_LOCAL ?= 0
CAT_LOCAL ?= 0
PTHREAD_LOCAL ?= 0
PROC_PREEMPT_LOCAL ?= 0
EXEC_BRFS_LOCAL ?= 0
RTL64_LOCAL ?= 0
NET64_LOCAL ?= 0
TCP64_LOCAL ?= 0
DNS64_LOCAL ?= 0
TCP64_RETRY_LOCAL ?= 0
ifeq ($(DNS64_LOCAL),1)
ifneq ($(TCP64_LOCAL),1)
$(error DNS64_LOCAL exige TCP64_LOCAL=1)
endif
endif
ifeq ($(TCP64_RETRY_LOCAL),1)
ifneq ($(TCP64_LOCAL),1)
$(error TCP64_RETRY_LOCAL exige TCP64_LOCAL=1)
endif
endif
ifeq ($(TCP64_LOCAL),1)
ifneq ($(NET64_LOCAL),1)
$(error TCP64_LOCAL exige NET64_LOCAL=1)
endif
PASTA ?= ../../build/experimento-x64-tcp-$(DNS64_LOCAL)$(TCP64_RETRY_LOCAL)-$(BRFS_LOCAL)$(BRFS_TX_TEST)$(PREEMPT_LOCAL)$(CAT_LOCAL)$(PTHREAD_LOCAL)$(PROC_PREEMPT_LOCAL)$(EXEC_BRFS_LOCAL)
TCP64_DEFINE := -DTCP64_LOCAL64=1
TCP64_CFLAGS := -DTCP64_TEST=1
TCP64_COM_LIBC := -DTCP64_COM_LIBC=1
TCP64_TEST_ARGS := --tcp-fixture
ifeq ($(DNS64_LOCAL),1)
TCP64_CFLAGS += -DDNS64_TEST=1
TCP64_DEFINE += -DDNS64_LOCAL64=1
TCP64_COM_LIBC += -DDNS64_COM_LIBC=1
TCP64_TEST_ARGS += --dns-tcp
endif
ifeq ($(TCP64_RETRY_LOCAL),1)
TCP64_CFLAGS += -DTCP64_RETRY_PROOF=1
TCP64_DEFINE += -DTCP64_RETRY_LOCAL64=1
TCP64_TEST_ARGS += --tcp-retry
endif
endif
ifeq ($(NET64_LOCAL),1)
ifneq ($(RTL64_LOCAL)$(GLIBC_LOCAL)$(MODULO_LIBC),111)
$(error NET64_LOCAL exige RTL64_LOCAL=1 GLIBC_LOCAL=1 MODULO_LIBC=1)
endif
PASTA ?= ../../build/experimento-x64-net-$(BRFS_LOCAL)$(BRFS_TX_TEST)$(PREEMPT_LOCAL)$(CAT_LOCAL)$(PTHREAD_LOCAL)$(PROC_PREEMPT_LOCAL)$(EXEC_BRFS_LOCAL)
NET64_DEFINE := -DNET64_LOCAL64=1
NET64_COM_LIBC := -DNET64_COM_LIBC=1
NET64_TEST_ARGS := --udp-socket
endif
ifeq ($(RTL64_LOCAL),1)
PASTA ?= ../../build/experimento-x64-rtl-$(GLIBC_LOCAL)$(MODULO_LIBC)$(BRFS_LOCAL)$(BRFS_TX_TEST)$(PREEMPT_LOCAL)$(CAT_LOCAL)$(PTHREAD_LOCAL)$(PROC_PREEMPT_LOCAL)$(EXEC_BRFS_LOCAL)
RTL64_DEP := $(PASTA)/rtl_prova64.bin
RTL64_DEFINE := -DRTL64_LOCAL64=1 -D'ARQUIVO_RTL64="$(PASTA)/rtl_prova64.bin"'
endif
ifeq ($(EXEC_BRFS_LOCAL),1)
ifneq ($(BRFS_LOCAL),1)
$(error EXEC_BRFS_LOCAL exige BRFS_LOCAL=1)
endif
PASTA ?= ../../build/experimento-x64-exec-brfs-$(GLIBC_LOCAL)$(MODULO_LIBC)$(BRFS_TX_TEST)$(PREEMPT_LOCAL)$(CAT_LOCAL)$(PTHREAD_LOCAL)$(PROC_PREEMPT_LOCAL)
EXEC_BRFS_DEFINE := -DEXEC_BRFS64=1
EXEC_BRFS_ARGS := --exec-brfs
EXEC_BRFS_DEP := $(PASTA)/externo_elf64.elf $(PASTA)/externo_pe64.exe
endif
ifeq ($(PROC_PREEMPT_LOCAL),1)
PASTA ?= ../../build/experimento-x64-proc-preempt-$(GLIBC_LOCAL)$(MODULO_LIBC)$(BRFS_LOCAL)$(BRFS_TX_TEST)$(PREEMPT_LOCAL)$(CAT_LOCAL)$(PTHREAD_LOCAL)
PROC_PREEMPT_DEFINE := -DPROC_PREEMPT64=1
PROC_PREEMPT_ARGS := --proc-preempt
endif
ifeq ($(BRFS_TX_TEST),1)
ifneq ($(GLIBC_LOCAL)$(MODULO_LIBC)$(BRFS_LOCAL),111)
$(error BRFS_TX_TEST exige GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1)
endif
ifeq ($(PREEMPT_LOCAL),1)
PASTA ?= ../../build/experimento-x64-preempt-ata
else
PASTA ?= ../../build/experimento-x64-brfs-ata-tx
endif
ATA_TX_DEP := $(PASTA)/brfs-tx64.bin
ATA_TX_DEFINE := -DBRFS_TX64=1 -D'ARQUIVO_BRFS_TX64="$(PASTA)/brfs-tx64.bin"'
endif
ifeq ($(PREEMPT_LOCAL),1)
ifneq ($(PTHREAD_LOCAL),1)
$(error PREEMPT_LOCAL exige PTHREAD_LOCAL=1)
endif
PASTA ?= ../../build/experimento-x64-preempt-local
PREEMPT_DEP := $(PASTA)/aplicativo_preempt64.elf
PREEMPT_DEFINE := -DPREEMPT_LOCAL64=1 -D'ARQUIVO_PREEMPT64="$(PASTA)/aplicativo_preempt64.elf"'
PREEMPT_TEST_ARGS := --preempt
endif
ifeq ($(PTHREAD_LOCAL),1)
ifneq ($(GLIBC_LOCAL)$(MODULO_LIBC)$(BRFS_LOCAL),111)
$(error PTHREAD_LOCAL exige GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1)
endif
PASTA ?= ../../build/experimento-x64-pthread-local
PTHREAD_DEP := $(PASTA)/aplicativo_pthread64.elf
PTHREAD_DEFINE := -D'ARQUIVO_PTHREAD64="$(PASTA)/aplicativo_pthread64.elf"'
PTHREAD_TEST_ARGS := --pthread
endif
ifeq ($(CAT_LOCAL),1)
ifneq ($(GLIBC_LOCAL)$(MODULO_LIBC)$(BRFS_LOCAL),111)
$(error CAT_LOCAL exige GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1)
endif
PASTA ?= ../../build/experimento-x64-cat-local
CAT_BIN ?= /usr/bin/cat
CAT_DEP := $(PASTA)/cat-local.elf
CAT_DEFINE := -D'ARQUIVO_CAT64="$(PASTA)/cat-local.elf"'
CAT_TEST_ARGS := --cat
endif
ifeq ($(BRFS_LOCAL),1)
ifeq ($(GLIBC_LOCAL),1)
ifneq ($(MODULO_LIBC),1)
$(error BRFS_LOCAL com GLIBC_LOCAL exige MODULO_LIBC=1)
endif
PASTA ?= ../../build/experimento-x64-brfs-glibc
BRFS_COM_LIBC := -DBRFS_COM_LIBC
BRFS_TEST_ARGS := --com-libc
else
PASTA ?= ../../build/experimento-x64-brfs-local
endif
BRFS_DEP := $(PASTA)/brfs64.bin $(PASTA)/aplicativo_vm_brfs_pf64.elf
BRFS_DEFINE := -DBRFS_LOCAL64=1 -D'ARQUIVO_BRFS64="$(PASTA)/brfs64.bin"' -D'ARQUIVO_BRFS_PF64="$(PASTA)/aplicativo_vm_brfs_pf64.elf"'
BRFS_APP_DEFINE := -DBRFS_PROVA $(BRFS_COM_LIBC)
BRFS_TEST := python3 testar_brfs64_vm.py "$(PASTA)/furya64.iso" $(BRFS_TEST_ARGS)
endif
ifeq ($(GLIBC_LOCAL),1)
ifeq ($(MODULO_LIBC),1)
PASTA ?= ../../build/experimento-x64-glibc-modulo
else
PASTA ?= ../../build/experimento-x64-glibc-local
endif
LD_SO_LOCAL ?= /usr/lib64/ld-linux-x86-64.so.2
GLIBC_DEP := $(PASTA)/ld-linux-local.so
GLIBC_DEFINE := -D'ARQUIVO_GLIBC64="$(PASTA)/ld-linux-local.so"'
GLIBC_TEST_ARGS := "$(PASTA)/ld-linux-local.so" "$(LD_SO_LOCAL)"
ifeq ($(MODULO_LIBC),1)
LIBC_LOCAL ?= /usr/lib64/libc.so.6
MODULO_DEP := $(PASTA)/libc.so.6
MODULO_DEFINE := -DMODULO_LIBC64=1 -D'ARQUIVO_APP_GLIBC64="$(PASTA)/aplicativo_glibc64.elf"' -D'ARQUIVO_MODULO_PF64="$(PASTA)/aplicativo_vm_modulo_pf64.elf"'
MODULO_PF_DEP := $(PASTA)/aplicativo_vm_modulo_pf64.elf $(PASTA)/aplicativo_glibc64.elf
GLIBC_TEST_ARGS += "$(PASTA)/libc.so.6"
endif
else
PASTA ?= ../../build/experimento-x64
ifeq ($(MODULO_LIBC),1)
$(error MODULO_LIBC exige GLIBC_LOCAL=1)
endif
endif
GERAR_ISO ?= ../../ferramentas/gerar_iso.sh
.PHONY: all testar testar-carregador testar-quadros testar-tempo testar-plano testar-reloc
all: $(PASTA)/furya64.iso
$(PASTA):
	mkdir -p "$(PASTA)"
ifeq ($(CAT_LOCAL),1)
$(PASTA)/cat-local.elf: $(CAT_BIN) | $(PASTA)
	cp "$<" "$@"
	chmod u+x "$@"
	cmp "$<" "$@"
	sha256sum "$<" "$@"
endif
$(PASTA)/carga64.o: carga64.c | $(PASTA)
	gcc -m64 -ffreestanding -fpie -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -mno-red-zone -mgeneral-regs-only -O2 -Wall -Wextra -Werror -c $< -o $@
$(PASTA)/carga64.elf: $(PASTA)/carga64.o carga64.ld
	ld -m elf_x86_64 -T carga64.ld -o $@ $<
$(PASTA)/carga64.bin: $(PASTA)/carga64.elf
	objcopy -O binary $< $@
CFLAGS64 = -m64 -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -mno-red-zone -mgeneral-regs-only -fno-builtin -fno-tree-loop-distribute-patterns -O2 -Wall -Wextra -Werror
$(PASTA)/carregador64.o: carregador64.c | $(PASTA)
	gcc $(CFLAGS64) -fpie -c $< -o $@
$(PASTA)/carregador64.elf: $(PASTA)/carregador64.o carregador64.ld
	ld -m elf_x86_64 -T carregador64.ld -o $@ $<
$(PASTA)/carregador64.bin: $(PASTA)/carregador64.elf
	objcopy -O binary $< $@
$(PASTA)/aplicativo64.o: aplicativo64.c | $(PASTA)
	gcc $(CFLAGS64) -fno-pie -c $< -o $@
$(PASTA)/aplicativo64.elf: $(PASTA)/aplicativo64.o aplicativo64.ld
	ld -m elf_x86_64 -T aplicativo64.ld -o $@ $<
$(PASTA)/aplicativo_linux64.o: aplicativo_linux64.c | $(PASTA)
	gcc $(CFLAGS64) -Os -fno-pie -c $< -o $@
$(PASTA)/inicio_linux64.o: inicio_linux64.S | $(PASTA)
	gcc -m64 -c $< -o $@
$(PASTA)/aplicativo_linux64.elf: $(PASTA)/aplicativo_linux64.o $(PASTA)/inicio_linux64.o aplicativo_linux64.ld
	ld -m elf_x86_64 -T aplicativo_linux64.ld -o $@ $(PASTA)/inicio_linux64.o $(PASTA)/aplicativo_linux64.o
$(PASTA)/quadros64.o: quadros64.c | $(PASTA)
	gcc $(CFLAGS64) -fpie -c $< -o $@
$(PASTA)/quadros64.elf: $(PASTA)/quadros64.o quadros64.ld
	ld -m elf_x86_64 -T quadros64.ld -o $@ $<
$(PASTA)/quadros64.bin: $(PASTA)/quadros64.elf
	objcopy -O binary $< $@
$(PASTA)/tempo64.o: tempo64.c | $(PASTA)
	gcc $(CFLAGS64) -fpie -c $< -o $@
$(PASTA)/tempo64.elf: $(PASTA)/tempo64.o tempo64.ld
	ld -m elf_x86_64 -T tempo64.ld -o $@ $<
$(PASTA)/tempo64.bin: $(PASTA)/tempo64.elf
	objcopy -O binary $< $@
$(PASTA)/furya-fixture.txt: | $(PASTA)
	printf '%s\n' 'Furya OS: arquivo de teste.' > "$@"
$(PASTA)/elf_plano64.o: elf_plano64.c elf_plano64.h | $(PASTA)
	gcc $(CFLAGS64) -fpie -c $< -o $@
$(PASTA)/elf_plano64.elf: $(PASTA)/elf_plano64.o elf_plano64.ld
	ld -m elf_x86_64 -T elf_plano64.ld -o $@ $<
$(PASTA)/elf_plano64.bin: $(PASTA)/elf_plano64.elf
	objcopy -O binary $< $@
$(PASTA)/elf_reloc64.o: elf_reloc64.c elf_plano64.h | $(PASTA)
	gcc $(CFLAGS64) -fpie -c $< -o $@
$(PASTA)/elf_reloc64.elf: $(PASTA)/elf_reloc64.o elf_reloc64.ld
	ld -m elf_x86_64 -T elf_reloc64.ld -o $@ $<
$(PASTA)/elf_reloc64.bin: $(PASTA)/elf_reloc64.elf
	objcopy -O binary $< $@
$(PASTA)/libfurya_demo.o: libfurya_demo.c | $(PASTA)
	gcc $(CFLAGS64) -fPIC -c $< -o $@
$(PASTA)/libfurya-demo.so: $(PASTA)/libfurya_demo.o
	ld -m elf_x86_64 -shared -Bsymbolic -z relro -z now --hash-style=sysv -soname libfurya-demo.so -o $@ $<
$(PASTA)/interp64.o: interp64.c | $(PASTA)
	gcc $(CFLAGS64) -fPIC -c $< -o $@
$(PASTA)/inicio_interp64.o: inicio_interp64.S | $(PASTA)
	gcc -m64 -c $< -o $@
$(PASTA)/ld-furya64.so: $(PASTA)/interp64.o $(PASTA)/inicio_interp64.o
	ld -m elf_x86_64 -shared -Bsymbolic -z relro -z now --hash-style=sysv -e _start -o $@ $(PASTA)/inicio_interp64.o $(PASTA)/interp64.o
	test -z "$$(readelf -r $@ | grep R_X86_64 || true)"
$(PASTA)/aplicativo_dinamico64.o: aplicativo_dinamico64.c | $(PASTA)
	gcc $(CFLAGS64) -fPIC -c $< -o $@
$(PASTA)/aplicativo_dinamico64.elf: $(PASTA)/aplicativo_dinamico64.o $(PASTA)/inicio_linux64.o $(PASTA)/libfurya-demo.so $(PASTA)/ld-furya64.so
	ld -m elf_x86_64 -pie -z relro -z now --hash-style=sysv --dynamic-linker "$(abspath $(PASTA))/ld-furya64.so" -o $@ $(PASTA)/inicio_linux64.o $(PASTA)/aplicativo_dinamico64.o -L"$(PASTA)" -l:libfurya-demo.so
$(PASTA)/interp-simbolo-falta.elf $(PASTA)/interp-destino-rx.elf $(PASTA)/interp-necessaria-falta.elf &: $(PASTA)/aplicativo_dinamico64.elf testar_interp64.py
	python3 testar_interp64.py "$(PASTA)"
$(PASTA)/aplicativo_pie64.o: aplicativo_pie64.c | $(PASTA)
	gcc $(CFLAGS64) -fPIC -c $< -o $@
$(PASTA)/aplicativo_pie64.so: $(PASTA)/aplicativo_pie64.o
	ld -m elf_x86_64 -shared -Bsymbolic -z relro -z now -e furya_pie_entrada -o $@ $<
$(PASTA)/aplicativo_pie64.elf: $(PASTA)/aplicativo_pie64.o
	ld -m elf_x86_64 -pie --no-dynamic-linker -Bsymbolic -z relro -z now -e furya_pie_entrada -o $@ $<
$(PASTA)/aplicativo_pie_falta64.elf: $(PASTA)/aplicativo_pie64.o
	ld -m elf_x86_64 -pie --no-dynamic-linker -Bsymbolic -z relro -z now -e furya_pie_falta -o $@ $<
$(PASTA)/aplicativo_vm_ampla64.o: aplicativo_vm_ampla64.c | $(PASTA)
	gcc $(CFLAGS64) $(BRFS_APP_DEFINE) -fno-pie -c $< -o $@
$(PASTA)/aplicativo_vm_ampla64.elf: $(PASTA)/aplicativo_vm_ampla64.o aplicativo_vm_ampla64.ld
	ld -m elf_x86_64 -T aplicativo_vm_ampla64.ld -o $@ $<
$(PASTA)/aplicativo_vm_guard64.elf: $(PASTA)/aplicativo_vm_ampla64.o aplicativo_vm_ampla64.ld
	ld -m elf_x86_64 -T aplicativo_vm_ampla64.ld -e furya_vm_guard -o $@ $<
$(PASTA)/aplicativo_vm_nx64.elf: $(PASTA)/aplicativo_vm_ampla64.o aplicativo_vm_ampla64.ld
	ld -m elf_x86_64 -T aplicativo_vm_ampla64.ld -e furya_vm_nx -o $@ $<
$(PASTA)/aplicativo_vm_ro64.elf: $(PASTA)/aplicativo_vm_ampla64.o aplicativo_vm_ampla64.ld
	ld -m elf_x86_64 -T aplicativo_vm_ampla64.ld -e furya_vm_ro -o $@ $<
$(PASTA)/aplicativo_amplo64.o: aplicativo_amplo64.c | $(PASTA)
	gcc $(CFLAGS64) -fno-pie -c $< -o $@
$(PASTA)/aplicativo_linux64-amplo.o: aplicativo_linux64.c | $(PASTA)
	gcc $(CFLAGS64) -fno-pie -DAMPLA_RUNTIME -c $< -o $@
$(PASTA)/aplicativo_amplo64.elf: $(PASTA)/aplicativo_linux64-amplo.o $(PASTA)/aplicativo_amplo64.o $(PASTA)/inicio_linux64.o aplicativo_amplo64.ld
	ld -m elf_x86_64 -T aplicativo_amplo64.ld -o $@ $(PASTA)/inicio_linux64.o $(PASTA)/aplicativo_linux64-amplo.o $(PASTA)/aplicativo_amplo64.o
ifeq ($(GLIBC_LOCAL),1)
$(PASTA)/ld-linux-local.so: $(LD_SO_LOCAL) | $(PASTA)
	objcopy --strip-debug "$<" "$@"
	chmod u+x "$@"
	"$@" --version
	sha256sum "$<" "$@"
endif
ifeq ($(MODULO_LIBC),1)
$(PASTA)/libc.so.6: $(LIBC_LOCAL) | $(PASTA)
	cp "$<" "$@"
	sha256sum "$<" "$@"
endif
$(PASTA)/aplicativo_preempt64.elf: aplicativo_preempt64.c aplicativo_preempt64.S prova_mascara64.h | $(PASTA)
	gcc -m64 -O2 -Wall -Wextra -Werror -fPIE -pie -pthread -Wl,-z,now,-z,relro -Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2 -o "$@" aplicativo_preempt64.c aplicativo_preempt64.S
	timeout 5 "$@"
	readelf -l -d "$@" | grep -E 'interpreter:|NEEDED'
$(PASTA)/aplicativo_pthread64.elf: aplicativo_pthread64.c aplicativo_sinal_regs64.S prova_mascara64.h prova_sinais64.h | $(PASTA)
	gcc -m64 -O2 -Wall -Wextra -Werror -fPIE -pie -pthread -Wl,-z,now,-z,relro -Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2 -o "$@" aplicativo_pthread64.c aplicativo_sinal_regs64.S
	"$@" --host
	readelf -l -d "$@" | grep -E 'interpreter:|NEEDED'
$(PASTA)/aplicativo_glibc64.elf: aplicativo_glibc64.c prova_temporarios64.h prova_temporarios_ops64.h prova_vetores64.h prova_dup64.h prova_eventfd64.h prova_epoll64.h prova_timerfd64.h prova_espera64.h prova_socketpair64.h prova_udp64.h | $(PASTA)
	gcc -m64 -O2 -Wall -Wextra -Werror $(BRFS_COM_LIBC) $(NET64_COM_LIBC) $(TCP64_COM_LIBC) -fPIE -pie -fno-builtin -Wl,-z,now,-z,relro -Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2 -o "$@" "$<"
	"$@" --host
	readelf -l -d "$@" | grep -E 'interpreter:|NEEDED'
$(PASTA)/aplicativo_vm_modulo_pf64.elf: $(PASTA)/aplicativo_vm_ampla64.o aplicativo_vm_ampla64.ld
	ld -m elf_x86_64 -T aplicativo_vm_ampla64.ld -e furya_vm_modulo_pf -o $@ $<
$(PASTA)/aplicativo_vm_brfs_pf64.elf: $(PASTA)/aplicativo_vm_ampla64.o aplicativo_vm_ampla64.ld
	ld -m elf_x86_64 -T aplicativo_vm_ampla64.ld -e furya_vm_brfs_pf -o $@ $<
$(PASTA)/brfs-tx64.o: brfs64.c brfs64.h | $(PASTA)
	gcc $(CFLAGS64) -DBRFS64_TX -fpie -c $< -o $@
$(PASTA)/brfs-tx64.elf: $(PASTA)/brfs-tx64.o brfs_tx64.ld
	ld -m elf_x86_64 -T brfs_tx64.ld -o $@ $<
$(PASTA)/brfs-tx64.bin: $(PASTA)/brfs-tx64.elf
	objcopy -O binary $< $@
$(PASTA)/brfs-tx-host.so: brfs64.c brfs64.h | $(PASTA)
	gcc -shared -fPIC -O2 -Wall -Wextra -Werror -DBRFS64_TX -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
.PHONY: testar-brfs64-tx
testar-brfs64-tx: $(PASTA)/brfs-tx-host.so $(PASTA)/brfs-tx64.bin
	python3 testar_brfs64_tx.py "$(PASTA)/brfs-tx-host.so"
$(PASTA)/brfs64.o: brfs64.c brfs64.h | $(PASTA)
	gcc $(CFLAGS64) -fpie -c $< -o $@
$(PASTA)/brfs64.elf: $(PASTA)/brfs64.o brfs64.ld
	ld -m elf_x86_64 -T brfs64.ld -o $@ $<
$(PASTA)/brfs64.bin: $(PASTA)/brfs64.elf
	objcopy -O binary $< $@
$(PASTA)/brfs64-host.so: brfs64.c brfs64.h | $(PASTA)
	gcc -shared -fPIC -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
.PHONY: testar-brfs64
testar-brfs64: $(PASTA)/brfs64-host.so
	python3 testar_brfs64.py "$<"
$(PASTA)/vfs64.o: vfs64.c vfs64.h vfs_temporarios64.h vfs_temporarios_ops64.h brfs64.h | $(PASTA)
	gcc $(CFLAGS64) -fpie -c $< -o $@
$(PASTA)/vfs64.elf: $(PASTA)/vfs64.o vfs64.ld
	ld -m elf_x86_64 -T vfs64.ld -o $@ $<
$(PASTA)/vfs64.bin: $(PASTA)/vfs64.elf
	objcopy -O binary $< $@
$(PASTA)/vfs64-host.so: vfs64.c vfs64.h vfs_temporarios64.h vfs_temporarios_ops64.h brfs64.h | $(PASTA)
	gcc -shared -fPIC -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
.PHONY: testar-vfs64
testar-vfs64: $(PASTA)/vfs64-host.so
	python3 testar_vfs64.py "$<"
	python3 testar_vfs_ops64.py "$<"
$(PASTA)/pe_plano64.o: pe_plano64.c elf_plano64.h | $(PASTA)
	gcc $(CFLAGS64) -fpie -c $< -o $@
$(PASTA)/pe_plano64.elf: $(PASTA)/pe_plano64.o pe_plano64.ld
	ld -m elf_x86_64 -T pe_plano64.ld -o $@ $<
$(PASTA)/pe_plano64.bin: $(PASTA)/pe_plano64.elf
	objcopy -O binary $< $@
$(PASTA)/aplicativo_clone3_64.o: aplicativo_clone3_64.asm | $(PASTA)
	nasm -f elf64 $< -o $@
$(PASTA)/aplicativo_clone3_64.elf: $(PASTA)/aplicativo_clone3_64.o aplicativo_thread64.ld
	ld -m elf_x86_64 -T aplicativo_thread64.ld -o $@ $<
$(PASTA)/aplicativo_thread64.o: aplicativo_thread64.asm | $(PASTA)
	nasm -f elf64 $< -o $@
$(PASTA)/aplicativo_thread64.elf: $(PASTA)/aplicativo_thread64.o aplicativo_thread64.ld
	ld -m elf_x86_64 -T aplicativo_thread64.ld -o $@ $<
$(PASTA)/aplicativo_pe64.o: aplicativo_pe64.asm | $(PASTA)
	nasm -f win64 $< -o $@
$(PASTA)/aplicativo_pe64.exe: $(PASTA)/aplicativo_pe64.o
	ld -m i386pep --image-base 0x140000000 --entry demo --subsystem console --enable-reloc-section --no-insert-timestamp -s -o $@ $<
$(PASTA)/aplicativo_pe_import64.o: aplicativo_pe_import64.asm | $(PASTA)
	nasm -f win64 $< -o $@
$(PASTA)/aplicativo_pe_import64.exe: $(PASTA)/aplicativo_pe_import64.o
	ld -m i386pep --image-base 0x140000000 --entry demo --subsystem console --enable-reloc-section --no-insert-timestamp -s -o $@ $<
$(PASTA)/aplicativo_pe_iat_pf64.exe: $(PASTA)/aplicativo_pe_import64.o
	ld -m i386pep --image-base 0x140000000 --entry demo_iat_pf --subsystem console --enable-reloc-section --no-insert-timestamp -s -o $@ $<
$(PASTA)/aplicativo_pe_console64.o: aplicativo_pe_console64.asm | $(PASTA)
	nasm -f win64 $< -o $@
$(PASTA)/aplicativo_pe_console64.exe: $(PASTA)/aplicativo_pe_console64.o
	ld -m i386pep --image-base 0x140000000 --entry demo_console --subsystem console --enable-reloc-section --no-insert-timestamp -s -o $@ $<
$(PASTA)/aplicativo_pe_arquivos64.o: aplicativo_pe_arquivos64.asm | $(PASTA)
	nasm -f win64 $< -o $@
$(PASTA)/aplicativo_pe_arquivos64.exe: $(PASTA)/aplicativo_pe_arquivos64.o
	ld -m i386pep --image-base 0x140000000 --entry demo_arquivos --subsystem console --enable-reloc-section --no-insert-timestamp -s -o $@ $<
$(PASTA)/pe-plano-host.so: pe_plano64.c elf_plano64.h | $(PASTA)
	gcc -shared -fPIC -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
.PHONY: testar-pe64
testar-pe64: $(PASTA)/pe-plano-host.so $(PASTA)/aplicativo_pe64.exe $(PASTA)/aplicativo_pe_import64.exe $(PASTA)/aplicativo_pe_console64.exe $(PASTA)/aplicativo_pe_arquivos64.exe
	python3 testar_pe64.py "$(PASTA)/pe-plano-host.so" "$(PASTA)/aplicativo_pe64.exe"
	python3 testar_pe_import64.py "$(PASTA)/pe-plano-host.so" "$(PASTA)/aplicativo_pe_import64.exe" "$(PASTA)/aplicativo_pe_console64.exe" "$(PASTA)/aplicativo_pe_arquivos64.exe"
$(PASTA)/externo_elf64.o: externo_elf64.asm | $(PASTA)
	nasm -f elf64 $< -o $@
$(PASTA)/externo_elf64.elf: $(PASTA)/externo_elf64.o aplicativo_thread64.ld
	ld -m elf_x86_64 -T aplicativo_thread64.ld -o $@ $<
$(PASTA)/externo_pe64.o: externo_pe64.asm | $(PASTA)
	nasm -f win64 $< -o $@
$(PASTA)/externo_pe64.exe: $(PASTA)/externo_pe64.o
	ld -m i386pep --image-base 0x140000000 --entry demo --subsystem console --enable-reloc-section --no-insert-timestamp -s -o $@ $<
$(PASTA)/tcp64-host: testar_tcp64_host.c rtl_prova64.c | $(PASTA)
	gcc -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
.PHONY: testar-tcp64-host
testar-tcp64-host: $(PASTA)/tcp64-host
	"$(PASTA)/tcp64-host"
$(PASTA)/rtl_prova64.o: rtl_prova64.c | $(PASTA)
	gcc $(CFLAGS64) $(TCP64_CFLAGS) -fpie -c $< -o $@
$(PASTA)/rtl_prova64.elf: $(PASTA)/rtl_prova64.o rtl_prova64.ld
	ld -m elf_x86_64 -T rtl_prova64.ld -o $@ $<
$(PASTA)/rtl_prova64.bin: $(PASTA)/rtl_prova64.elf
	objcopy -O binary $< $@
$(PASTA)/inicio.o: inicio.asm exec_brfs64.inc rtl_prova64.inc $(RTL64_DEP) $(ATA_TX_DEP) ata_brfs_tx64.inc arquivos_win64.inc memoria_win64.inc eventfd_linux.inc epoll_linux.inc timerfd_linux.inc $(PASTA)/aplicativo_pe_arquivos64.exe $(PREEMPT_DEP) $(PTHREAD_DEP) $(PASTA)/aplicativo_clone3_64.elf $(PASTA)/aplicativo_thread64.elf threads_linux.inc sinais_linux.inc sinais_entrega.inc $(CAT_DEP) $(PASTA)/aplicativo_pe_console64.exe $(PASTA)/aplicativo_pe_iat_pf64.exe $(PASTA)/aplicativo_pe_import64.exe $(BRFS_DEP) ata_brfs64.inc $(PASTA)/pe_plano64.bin $(PASTA)/aplicativo_pe64.exe $(PASTA)/vfs64.bin $(GLIBC_DEP) $(MODULO_PF_DEP) interrupcoes.inc usuario.inc processos.inc processos_preempt64.inc elf64.inc linux64.inc memoria_linux.inc runtime_linux.inc vm_linux.inc quadros.inc tempo_linux.inc aleatorio_linux.inc arquivos_linux.inc temporarios_linux.inc temporarios_ops_linux.inc io_vetores64.inc descritores_dup64.inc ipc_linux.inc socketpair_linux.inc udp_linux64.inc tcp_linux64.inc elf_amplo.inc $(PASTA)/carga64.bin $(PASTA)/carregador64.bin $(PASTA)/quadros64.bin $(PASTA)/tempo64.bin $(PASTA)/elf_plano64.bin $(PASTA)/elf_reloc64.bin $(PASTA)/aplicativo_pie64.so $(PASTA)/aplicativo_pie64.elf $(PASTA)/aplicativo_pie_falta64.elf $(PASTA)/aplicativo_amplo64.elf $(PASTA)/aplicativo_vm_ampla64.elf $(PASTA)/aplicativo_vm_guard64.elf $(PASTA)/aplicativo_vm_nx64.elf $(PASTA)/aplicativo_vm_ro64.elf $(PASTA)/furya-fixture.txt $(PASTA)/libfurya-demo.so $(PASTA)/ld-furya64.so $(PASTA)/aplicativo_dinamico64.elf $(PASTA)/interp-simbolo-falta.elf $(PASTA)/interp-destino-rx.elf $(PASTA)/interp-necessaria-falta.elf $(PASTA)/aplicativo64.elf $(PASTA)/aplicativo_linux64.elf | $(PASTA)
	nasm -f elf32 $(ATA_TX_DEFINE) $(PROC_PREEMPT_DEFINE) $(EXEC_BRFS_DEFINE) $(RTL64_DEFINE) $(NET64_DEFINE) $(TCP64_DEFINE) -D'ARQUIVO_PE_ARQUIVOS64="$(PASTA)/aplicativo_pe_arquivos64.exe"' -D'ARQUIVO_CLONE3_64="$(PASTA)/aplicativo_clone3_64.elf"' -D'ARQUIVO_THREAD64="$(PASTA)/aplicativo_thread64.elf"' $(PREEMPT_DEFINE) $(PTHREAD_DEFINE) $(CAT_DEFINE) $(BRFS_DEFINE) -D'ARQUIVO_PE_CONSOLE64="$(PASTA)/aplicativo_pe_console64.exe"' -D'ARQUIVO_PE_IMPORT64="$(PASTA)/aplicativo_pe_import64.exe"' -D'ARQUIVO_PE_IAT_PF64="$(PASTA)/aplicativo_pe_iat_pf64.exe"' -D'ARQUIVO_PE_PLANO64="$(PASTA)/pe_plano64.bin"' -D'ARQUIVO_PE64="$(PASTA)/aplicativo_pe64.exe"' -D'ARQUIVO_VFS64="$(PASTA)/vfs64.bin"' $(GLIBC_DEFINE) $(MODULO_DEFINE) -D'ARQUIVO_CARGA64="$(PASTA)/carga64.bin"' -D'ARQUIVO_RELOC64="$(PASTA)/elf_reloc64.bin"' -D'ARQUIVO_PIE_EXE64="$(PASTA)/aplicativo_pie64.elf"' -D'ARQUIVO_PIE_FALTA64="$(PASTA)/aplicativo_pie_falta64.elf"' -D'ARQUIVO_PIE64="$(PASTA)/aplicativo_pie64.so"' -D'ARQUIVO_PLANO64="$(PASTA)/elf_plano64.bin"' -D'ARQUIVO_GUARD64="$(PASTA)/aplicativo_vm_guard64.elf"' -D'ARQUIVO_NX64="$(PASTA)/aplicativo_vm_nx64.elf"' -D'ARQUIVO_RO64="$(PASTA)/aplicativo_vm_ro64.elf"' -D'ARQUIVO_GRANDE64="$(PASTA)/aplicativo_vm_ampla64.elf"' -D'ARQUIVO_AMPLO64="$(PASTA)/aplicativo_amplo64.elf"' -D'ARQUIVO_LIB64="$(PASTA)/libfurya-demo.so"' -D'ARQUIVO_INTERP64="$(PASTA)/ld-furya64.so"' -D'ARQUIVO_INTERP_SIMFALTA64="$(PASTA)/interp-simbolo-falta.elf"' -D'ARQUIVO_INTERP_RX64="$(PASTA)/interp-destino-rx.elf"' -D'ARQUIVO_INTERP_NEEDED64="$(PASTA)/interp-necessaria-falta.elf"' -D'ARQUIVO_DINAMICO64="$(PASTA)/aplicativo_dinamico64.elf"' -D'CAMINHO_INTERP64="$(abspath $(PASTA))/ld-furya64.so"' -D'ARQUIVO_FIXTURE64="$(PASTA)/furya-fixture.txt"' -D'ARQUIVO_TEMPO64="$(PASTA)/tempo64.bin"' -D'ARQUIVO_QUADROS64="$(PASTA)/quadros64.bin"' -D'ARQUIVO_CARREGADOR64="$(PASTA)/carregador64.bin"' -D'ARQUIVO_LINUX64="$(PASTA)/aplicativo_linux64.elf"' -D'ARQUIVO_APLICATIVO64="$(PASTA)/aplicativo64.elf"' $< -o $@
$(PASTA)/furya64.bin: $(PASTA)/inicio.o ligacao.ld
	ld -m elf_i386 -T ligacao.ld -o $@ $<
	grub2-file --is-x86-multiboot $@
ifeq ($(MODULO_LIBC),1)
$(PASTA)/furya64.iso: $(PASTA)/furya64.bin $(MODULO_DEP) gerar_iso_modulo.sh
	sh gerar_iso_modulo.sh "$<" "$@" "$(MODULO_DEP)"
else
$(PASTA)/furya64.iso: $(PASTA)/furya64.bin
	sh "$(GERAR_ISO)" "$<" "$@"
endif
$(PASTA)/carregador-host.so: carregador64.c | $(PASTA)
	gcc -shared -fPIC -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
testar-carregador: $(PASTA)/carregador-host.so $(PASTA)/aplicativo64.elf
	python3 testar_carregador.py "$(PASTA)/carregador-host.so" "$(PASTA)/aplicativo64.elf"
$(PASTA)/quadros-host.so: quadros64.c | $(PASTA)
	gcc -shared -fPIC -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
testar-quadros: $(PASTA)/quadros-host.so
	python3 testar_quadros.py "$(PASTA)/quadros-host.so"
$(PASTA)/tempo-host.so: tempo64.c | $(PASTA)
	gcc -shared -fPIC -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
testar-tempo: $(PASTA)/tempo-host.so
	python3 testar_tempo.py "$(PASTA)/tempo-host.so"
$(PASTA)/elf-plano-host.so: elf_plano64.c elf_plano64.h | $(PASTA)
	gcc -shared -fPIC -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
$(PASTA)/elf-pie-demo: | $(PASTA)
	printf '%s\n' 'int main(void) { return 0; }' | gcc -x c -fPIE -pie -o "$@" -
testar-plano: $(PASTA)/elf-plano-host.so $(PASTA)/aplicativo_linux64.elf $(PASTA)/elf-pie-demo $(PASTA)/aplicativo_amplo64.elf $(PASTA)/aplicativo_vm_ampla64.elf
	python3 testar_plano.py "$(PASTA)/elf-plano-host.so" "$(PASTA)/aplicativo_linux64.elf" "$(PASTA)/elf-pie-demo" "$(PASTA)/aplicativo_amplo64.elf" "$(PASTA)/aplicativo_vm_ampla64.elf"
$(PASTA)/elf-reloc-host.so: elf_reloc64.c elf_plano64.h | $(PASTA)
	gcc -shared -fPIC -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error $< -o $@
testar-reloc: $(PASTA)/elf-plano-host.so $(PASTA)/elf-reloc-host.so $(PASTA)/aplicativo_pie64.so $(PASTA)/elf-pie-demo $(PASTA)/aplicativo_pie64.elf $(PASTA)/aplicativo_pie_falta64.elf
	python3 testar_reloc64.py "$(PASTA)/elf-plano-host.so" "$(PASTA)/elf-reloc-host.so" "$(PASTA)/aplicativo_pie64.so" "$(PASTA)/elf-pie-demo" "$(PASTA)/aplicativo_pie64.elf" "$(PASTA)/aplicativo_pie_falta64.elf"
testar: $(EXEC_BRFS_DEP) testar-tcp64-host testar-brfs64 testar-pe64 testar-vfs64 testar-carregador testar-quadros testar-tempo testar-plano testar-reloc $(PASTA)/furya64.iso
	cd "$(PASTA)" && ./aplicativo_linux64.elf && ./aplicativo_amplo64.elf && ./aplicativo_amplo64.elf leak && ./aplicativo_dinamico64.elf && ./aplicativo_vm_ampla64.elf
	python3 testar.py "$(PASTA)/furya64.iso" $(GLIBC_TEST_ARGS) $(CAT_TEST_ARGS) $(PTHREAD_TEST_ARGS) $(PREEMPT_TEST_ARGS) $(PROC_PREEMPT_ARGS)
ifeq ($(BRFS_LOCAL),1)
	$(BRFS_TEST) $(CAT_TEST_ARGS) $(PTHREAD_TEST_ARGS) $(PREEMPT_TEST_ARGS) $(PROC_PREEMPT_ARGS) $(EXEC_BRFS_ARGS)
endif
ifeq ($(RTL64_LOCAL),1)
	python3 testar_rtl64.py "$(PASTA)/furya64.iso" $(NET64_TEST_ARGS) $(TCP64_TEST_ARGS)
endif

.PHONY: testar-brfs64-ponte
STABLE_ISO ?= ../../build/kernel.iso
testar-brfs64-ponte: $(PASTA)/furya64.iso
	test "$(BRFS_LOCAL)" = 1
	python3 testar_brfs64_ponte.py "$(STABLE_ISO)" "$(PASTA)/furya64.iso" $(BRFS_TEST_ARGS) $(CAT_TEST_ARGS) $(PTHREAD_TEST_ARGS) $(PREEMPT_TEST_ARGS)

.PHONY: testar-brfs64-tx-ponte
testar-brfs64-tx-ponte: $(PASTA)/furya64.iso $(PASTA)/brfs-tx-host.so
	test "$(BRFS_LOCAL)" = 1
	python3 testar_brfs64_tx_ponte.py "$(STABLE_ISO)" "$(PASTA)/furya64.iso" "$(PASTA)/brfs-tx-host.so" $(BRFS_TEST_ARGS) $(CAT_TEST_ARGS) $(PTHREAD_TEST_ARGS) $(PREEMPT_TEST_ARGS)

.PHONY: testar-brfs64-ata-tx
testar-brfs64-ata-tx: $(PASTA)/furya64.iso
	test "$(BRFS_TX_TEST)" = 1
	python3 testar_brfs64_ata_tx.py "$(PASTA)/furya64.iso" "$(STABLE_ISO)" $(CAT_TEST_ARGS) $(PTHREAD_TEST_ARGS) $(PREEMPT_TEST_ARGS) $(PROC_PREEMPT_ARGS)
