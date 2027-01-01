# Caminho para Chromium e Chrome no Furya OS

Objetivo de longo prazo: executar um navegador moderno nativamente, com isolamento de processos e segurança. Chromium é o projeto de código aberto; Chrome é um produto distribuído pelo Google. Portar Chromium não garante compatibilidade com o instalador/binário Chrome para Linux. O primeiro alvo será um Chromium próprio (começando por content_shell); compatibilidade binária com Linux é uma etapa distinta.

## Estado atual (01/01/2027)

| Requisito | Furya atual |
|---|---|
| Arquitetura | Kernel C/Assembly x86 de 32 bits, Multiboot, ELF32 |
| Memória | Espaços privados, ring 3, heap nativo inicial 64 KiB, imagem ~1 MiB, região grande 2 MiB; até quatro nativos, memória física limitada a 256 MiB; não há NX no modo atual sem PAE |
| Executáveis | ELF32 estático ET_EXEC (PT_LOAD), PE32 experimental; sem ELF64 ou carregador dinâmico |
| ABI | INT 0x80 própria, chamadas 1–89; não equivale à ABI Linux |
| Rede | DHCP, DNS A/CNAME, TCP/HTTP direto e HTTPS pelo gateway com validação TLS no host; sem TLS nativo |
| Interface | Framebuffer, HD/Full HD, teclado, mouse, janelas; sem backend Ozone |
| Navegador | Leitor HTML/texto/imagens, abas, busca, favoritos; sem motor JavaScript/CSS completo |

## Marco 0: prova isolada do modo longo x86-64

`make -C experimentos/x86_64 testar`

A ISO experimental independente entra em modo protegido de 32 bits pelo GRUB, verifica PAE e long mode, monta PML4/PDPT/PD com identidade supervisor do primeiro GiB e páginas de 2 MiB, ativa PAE, EFER.LME e paginação, carrega GDT e salta para código de 64 bits. Confirma EFER.LMA, CR0.PG, CR4.PAE e uma operação de registradores acima de 4 GiB (não é um teste de memória acima de 4 GiB).

Além do Assembly, uma carga C freestanding é compilada para ELF64 (AMD64), ligada sem libc e embutida como código plano na ISO de prova. Após alinhar a pilha, o boot passa dois valores de 64 bits em RDI/RSI pela ABI System V AMD64 e verifica o retorno em RAX; a função usa sua própria pilha e confirma ponteiros de 64 bits em compilação. Isso não é ainda um carregador ELF64 de aplicativos.

Testes QEMU TCG: qemu64 deve confirmar modo longo, registradores e função C; qemu32 deve recusar e parar com segurança. Sem disco, sem rede e sem afetar a ISO padrão. A prova não implementa ainda um kernel x64 completo ou drivers para uso geral.

## Marco 1: interrupções e isolamento inicial (01/01/2027)

A mesma ISO independente instala 256 entradas da IDT, confirma INT3 e UD2 com retorno, remapeia o PIC e recebe cinco IRQs reais do PIT (~100 Hz). Ativa NX e CR0.WP, instala TSS com pilha ring 0 e I/O negado e executa código em ring 3. Três páginas virtuais de 4 KiB separam código RX, pilha RW/NX e dados RW/NX. A prova confirma INT 80h própria (inclusive ENOSYS), três faltas #PF controladas por U/S, R/W e NX, e #GP por I/O direto negado. Uma falha não prevista para com segurança; o teste deliberado não é mecanismo de tratamento de faltas de aplicações gerais.

**Testes:** qemu64 conclui todas as verificações, qemu32 recusa modo longo e qemu64,-nx recusa execução sem NX. Não há ainda processos simultâneos, memória dinâmica, drivers gerais ou ABI Linux.

## Marco 2: espaços separados e primeiro aplicativo ELF64 (01/01/2027)

Dois espaços virtuais têm raízes PML4 distintas e páginas físicas de dados/pilha separadas, com a mesma VA e código RX compartilhado. A troca explícita de CR3 A-B-A comprova preservação de valores por espaço e repetição dos testes ring 3. Ainda não há escalonador nem múltiplos núcleos.

Um carregador C freestanding valida ELF64 little-endian ET_EXEC/AMD64 com dois PT_LOAD (RX em 0x400000, RW/NX em 0x402000), limites, permissões e entrada. Rejeita PT_INTERP/PT_DYNAMIC e formatos fora do perfil. Só após validação completa copia os segmentos e zera a BSS. Um aplicativo C compilado e ligado como ELF64 real é carregado do arquivo embutido na ISO, executa no ring 3 e retorna pela ABI Furya. Não é ainda um carregador ELF64 geral, nem executa Chrome.

**Testes:** 24 confirmações do parser no host com UBSan por trap, incluindo 10 truncamentos e 1000 mutações determinísticas; 3 perfis QEMU aprovados (qemu64, qemu32, qemu64,-nx).

## Marco 3: primeiras chamadas Linux AMD64 (01/01/2027)

O mesmo ELF64 estático freestanding roda diretamente no Linux Nobara e no Furya de laboratório com a instrução SYSCALL (não INT 80h Furya). EFER.SCE, STAR, LSTAR e FMASK configurados; a entrada muda para pilha kernel antes de acessar dados, valida endereços/flags de retorno e usa IRETQ. Chamadas reconhecidas: write, getpid, exit/exit_group, mmap, mprotect, munmap, brk e arch_prctl (FS). Erros EBADF, EFAULT e ENOSYS são comprovados na própria aplicação.

A memória anônima tem reserva limitada de 16 páginas; brk possui oito páginas. Os testes verificam mapeamentos, mudança de proteção, PROT_NONE, limpeza após liberar, zero ao realocar, TLS via FS_BASE e rejeição de buffers não presentes ou somente leitura. Não há permissões W+X, MAP_FIXED, arquivos mapeados ou memória física geral. O entrypoint recebe pilha argc/argv/envp e auxv AT_PHDR, AT_PHENT, AT_PHNUM, AT_PAGESZ e AT_ENTRY reais; os cabeçalhos ELF estão mapeados RX. Não é ainda o ABI Linux completo (sem libc, dynamic loader, threads, sinais, drivers de rede/gráficos x64).

**Teste:** o mesmo arquivo ELF64 passa no host e no QEMU; 24 chamadas são verificadas no guest, além das 24 confirmações do parser e 3 perfis QEMU. O código base 32 bits permanece separado.

## Marco 4: RAM física e alocação real (01/01/2027)

O boot preserva a assinatura e o ponteiro Multiboot; verifica a região de 16 a 32 MiB no mapa de RAM tipo 1 e recusa módulos não previstos, mapa truncado, sobreposição reservada ou RAM insuficiente. O alocador mantém um bitmap de 4096 quadros de 4 KiB, rejeita double-free e endereços fora da reserva. Cada alocação entregue ao kernel é zerada. Ainda é uma reserva fixa de laboratório, limitada à RAM abaixo de 1 GiB; não é um alocador físico de sistema geral.

mmap/brk agora usam quadros reais em vez das reservas estáticas de dados. Proteções são aplicadas nas PTEs e a TLB é invalidada. As alocações são transacionais: se não houver quadros suficientes, desfazem a reserva parcial. A prova ocupa 4095 quadros, solicita dois por mmap e brk, verifica rollback e recupera 4096; o aplicativo Linux também devolve todos os quadros após executar.

**Testes:** parser ELF host 24 confirmações; alocador host UBSan 4 confirmações (4096 alocações únicas, exaustão, reuso, double-free, 6 mapas inválidos); 4 perfis QEMU, incluindo 24 MiB que para com segurança. O mesmo ELF estático Linux permanece aprovado.

## Marco 5: tempo, entropia inicial, arquivos e IPC (01/01/2027)

O PIT entrega ticks ao processo Linux; clock_gettime monotônico e nanosleep usam interrupções reais. O RTC CMOS fornece UTC, com duas amostras estáveis, validação de BCD/binário, 12/24h, ano bissexto e faixa 1970–2099; erro se não disponível. QEMU usa uma data determinística para provar conversão em epoch. **Não é ainda relógio confiável para produção/TLS**, nem sincronização NTP. getrandom usa RDRAND somente quando CPUID informa suporte, com tentativas limitadas e erros explícitos; sem hardware retorna ENOSYS, sem simular dados aleatórios. Necessita política de entropia/CSPRNG antes de TLS.

Uma ramfs de laboratório contém um único arquivo sintético imutável, com oito descritores independentes, openat/read/fstat/lseek/close e buffers verificados. Nenhuma leitura de arquivos do host pelo Furya. Pipe2 não bloqueante (um pipe de 4 KiB, sem escalonador) e poll com timeout zero confirmam transferência, EAGAIN, readiness, EOF, HUP e fechamento. Sinais, IPC multiprocesso real, arquivos gerais e chamadas bloqueantes ainda faltam.

**Teste:** mesmo ELF64 freestanding no host e guest, 55 chamadas Linux verificadas em cada execução positiva. Build limpo sem avisos, 30 confirmações host UBSan (24 ELF, 4 quadros, 2 RTC) e 5 perfis QEMU OK, incluindo RDRAND presente/ausente e rejeição segura de CPU/RAM insuficiente. Todos os quadros e descritores recuperados. A ISO estável não foi alterada.

## Marco 6: ELF64 multipágina e planejamento de PIE (01/01/2027)

Um planejador C independente valida ELF64 ET_EXEC/ET_DYN em janela delimitada, até 16 PT_LOAD e 480 páginas, alinhamento, overflow, intervalos, entrada/cabeçalhos e permissões sem W+X ou segmentos sobrepostos. Identifica PT_INTERP, PT_DYNAMIC, PT_TLS e GNU_RELRO como **metadados**, sem executar loader dinâmico. A saída é transacional em caso de erro; o teste host analisa um PIE real compilado pelo GCC, sem executá-lo no Furya.

O kernel aloca quadro real por página, monta PT de outro espaço CR3, copia segmentos e deixa BSS zerada. Um segundo ELF64 próprio contém 3 PT_LOAD (RX em duas páginas, R em uma, RW em três), mais duas páginas de pilha com lacuna de guarda. Executa código em página adicional e SYSCALL Linux a partir de ambas, lê dados R, verifica BSS com 8 KiB e retorna. Liberadas todas as páginas e a tabela; recuperados 4096 quadros. O perfil multipágina só oferece write/getpid/exit; ainda não integra mmap/brk/auxv dinâmico nem TLS para imagens maiores.

**Teste:** dois ELF64 iguais em host e guest; 34 confirmações host UBSan (24 ELF, 4 quadros, 2 RTC, 4 plano) e 5 perfis QEMU OK em construção limpa; segundo ELF executou 6 chamadas Linux, primeiro 55. Próxima prioridade: unificar runtime com a janela multipágina, carregador dinâmico, espaço virtual extensível, escalonamento e threads.

## Marco 7: VM Linux multipágina unificada e ciclo de vida do processo (01/01/2027)

A ABI Linux do laboratório agora funciona nos dois perfis ELF64. O contexto ativo fornece a tabela, a janela de usuário, as reservas de mmap/brk e a pilha. O heap do segundo executável começa após o topo real de seus segmentos; as reservas são verificadas antes de publicar o contexto. mmap, mprotect, munmap, brk, FS_BASE, RTC/PIT, arquivos, pipe e poll usam a mesma implementação, e o bootstrap argc/argv/envp/auxv usa PHDR/PHNUM/PHENT/ENTRY do plano ELF. Cada execução multipágina possui PML4, PDPT, PD e PT próprias, alocadas em quadros físicos exclusivos e liberadas depois de restaurar o CR3 do kernel. A PDE do primeiro processo permanece inalterada.

A prova executa duas versões do aplicativo: 55 chamadas Linux no ELF de uma página e 60 no ELF multipágina com BSS e código adicional. Reexecuta o segundo com argumentos sintéticos para deixar mmap, brk, FS_BASE, arquivo e pipe abertos; o kernel libera todos ao sair. Três outras execuções geram #PF por leitura supervisor, #GP por I/O em ring 3 e #UD; somente o processo multipágina termina, sua memória e descritores são recolhidos e o laboratório continua. As exceções de kernel continuam fatais, e ainda não há entrega de sinais POSIX nem escalonador. São processos sequenciais, não threads simultâneas.

**Teste:** build novo, 34 confirmações host UBSan, dois ELF estáticos no host, reexecução com recursos abertos e 5 perfis QEMU aprovados; todos os 4096 quadros livres após cada saída/falta. Ainda não executa glibc/PT_INTERP/Chromium. Próximo: relocação ELF64 PIE controlada e criação de carregador dinâmico, ampliar endereçamento e escalonamento.

## Marco 8: PIE ELF64 relocável e RELRO (01/01/2027)

O planejador exporta o intervalo real de PT_DYNAMIC. Um segundo planejador C valida integralmente a tabela dinâmica e as entradas DT_RELA/R_X86_64_RELATIVE sem modificar o arquivo ou o espaço de destino. Rejeita PT_INTERP, DT_NEEDED, TLS estático, relocação simbólica, text relocation, duplicatas, destinos RX/faltantes/desalinhados, overflow, addends fora da imagem e RELRO incompatível. Somente após o plano completo o kernel grava os ponteiros nos quadros físicos e torna as páginas RELRO somente leitura/NX antes da entrada de usuário. Perfil deliberadamente limitado, sem resolução/importação de símbolos, glibc ou dependências.

A biblioteca própria ET_DYN passa no dlopen Linux; no Furya a mesma biblioteca roda a partir da entrada ELF em base 0x440000, e uma versão ligada como executável PIE sem intérprete roda em 0x480000. Ambas verificam dois ponteiros relocados, dados RW, getpid/arch_prctl/write/exit e a rejeição de escrita via syscall em RELRO. Uma terceira versão em 0x4c0000 tenta uma escrita direta em RELRO: a CPU gera #PF, somente o processo termina e o kernel recupera os 4096 quadros. Quatro mutações executadas pelo planejador freestanding dentro do guest são rejeitadas sem publicar saída parcial: DT_NEEDED, GLOB_DAT, destino RX e duplicata.

**Teste:** build novo sem avisos, 54 confirmações host UBSan (incluindo dlopen próprio e planos de três imagens ET_DYN), cinco perfis QEMU aprovados. Não confundir relocações relativas sem imports com suporte a um interpretador de processo ou ao carregador dinâmico glibc.

## Marco 9: PT_INTERP e biblioteca compartilhada real (01/01/2027)

O kernel mapeia separadamente os PT_LOAD do aplicativo dinâmico e do interpretador freestanding próprio. Verifica o caminho PT_INTERP do fixture, rejeita intérprete com dependências/relocações próprias neste perfil, preserva permissões sem W+X e inicia o entrypoint do interpretador em ring 3 com AT_BASE, AT_ENTRY e PHDR/PHNUM/PHENT autênticos. O interpretador usa openat/fstat/read/close para ler libfurya-demo.so da ramfs (no Nobara, o mesmo arquivo de teste local), cria uma imagem com mmap anônimo RW/NX, valida PT_LOAD, DT_NEEDED/SONAME, SysV hash, tabela de strings/símbolos e planeja RELATIVE, GLOB_DAT e JUMP_SLOT para aplicativo+biblioteca. Não escreve até a validação integral; mprotect torna código RX e RELRO R/NX, então recupera a pilha original e salta para AT_ENTRY. O aplicativo confirma valor importado e função PLT de uma biblioteca distinta, além de bloquear escrita em RELRO.

Três variantes do próprio ELF (símbolo ausente, alvo RX, dependência incorreta) são rejeitadas pelo **mesmo interpretador real** no Nobara e no guest. No guest a página RELRO original do main permanece byte a byte intacta após erro, sem relocação parcial; o processo encerra com status previsto, quadros/tabelas/descritores são recuperados e o kernel continua. Não houve execução de binários baixados, bibliotecas do host no Furya ou instalação de pacotes. O caminho absoluto PT_INTERP é produzido no build do fixture; na ISO ele aponta para o intérprete embutido validado, nunca para acesso ao host. A ramfs agora oferece dois arquivos sintéticos próprios (texto e biblioteca).

**Teste:** construção nova sem avisos, 57 confirmações host (UBSan dos parsers e rejeições de ELF dinâmico), cinco perfis QEMU OK, mesmo aplicativo e interpretador nas duas plataformas, três relocações principais/totais quatro contando a biblioteca; 4096 quadros ao final de cada prova. **Portão ABI dinâmica controlada atingido**, mas o interpretador é deliberadamente limitado a uma dependência conhecida sem versões, TLS estático, construtores, lazy binding ou imports gerais. Não é o ld.so da glibc, não executa programas Linux comuns, Chromium ou Chrome. Próximo: ampliar espaço virtual e mmap por regiões/arquivos para permitir teste do loader glibc, depois syscalls de runtime e escalonamento.

## Marco 10: VM de 12 MiB, caminhada PDE/PTE e reserva de 4 MiB (01/01/2027)

A validação de buffers, retorno de syscall, mmap/mprotect/munmap, brk e RELRO passou de uma PT fixa para caminhada da PD ativa, conferindo P/RW/U, ausência de página enorme e PTE da VA correta em cada página. O perfil novo tem seis PTs físicas independentes de 4 KiB, janela de usuário 0x400000–0x1000000 (12 MiB), preservando identidade supervisor da reserva física em 16–32 MiB. O planejador ELF admite imagem de até 10 MiB nessa janela; o runtime tem reserva mmap até 1024 páginas (4 MiB), com busca de quadros livres real, sem o bitmap antigo de 16 páginas como autoridade. Os perfis anteriores mantêm seus limites e regressões.

Um ELF64 próprio com quatro PT_LOAD separados, incluindo segmento R cruzando PDE, código RX em outra PDE e BSS RW/NX superior a 2 MiB, executou em Nobara e Furya. Alocou mais de 2 MiB por mmap, escreveu e leu atravessando PDE, mudou proteção de duas páginas cruzando fronteira, rejeitou escrita via syscall em R e verificou páginas zeradas na realocação. Três variantes no guest provocaram #PF de hardware na guarda de pilha ausente, execução em NX e escrita em R de PDE diferente. Cada processo encerrou e todos os 4096 quadros retornaram. Uma prova de exaustão real deixa 40 quadros e solicita 64 para mmap: rollback integral antes de publicar PTEs, sem vazamento.

O planejador host analisou **somente os cabeçalhos dos ELF genuínos instalados no Nobara**, sem copiar, redistribuir ou executar glibc no Furya: ld-linux-x86-64.so.2 (SHA-256 4e5d39355699e90fa29313d3100e82af4a23290028c58c364d6a249ef6a78e5e, 59 páginas na base 0x600000) e libc.so.6 (SHA-256 a5c5ad9d59d3c69eda93aa8f82930ba06cc4e893a113e66c85ad6e96243d53c8, 505 páginas na base 0x800000, TLS 128 bytes). Ambos os planos coexistem sem sobreposição, totalizando 564 páginas. Ainda **não são executados no Furya**.

**Teste:** build novo sem avisos e regressão final, 58 confirmações host da suíte, 3 verificações locais adicionais de planejamento glibc, cinco perfis QEMU aprovados. Próximo: mmap file-backed, reservas MAP_FIXED_NOREPLACE e substituição controlada de regiões do próprio processo, auxv/AT_RANDOM e syscalls exigidas pelo loader glibc genuíno. A janela ainda é limitada e não é um espaço virtual adequado ao Chromium completo.

## Marco 11: mmap privado de arquivo e substituição transacional (01/01/2027)

O laboratório já mapeia arquivos regulares internos do ramfs por MAP_PRIVATE, com offset alinhado, descritor ativo, permissão W^X e validação do intervalo de páginas. Os bytes são copiados para quadros privados; a cauda da última página além do EOF é zero. A posição de leitura do descritor não muda, e fechar o descritor não invalida a cópia privada. MAP_DENYWRITE é ignorado no perfil somente leitura. MAP_FIXED_NOREPLACE reserva espaço vago ou retorna EEXIST; MAP_FIXED substitui apenas páginas previamente reservadas no pool próprio, inclusive PROT_NONE, nunca a imagem ELF, intérprete, pilha ou kernel. Antes de mudar PTEs, o kernel aloca e preenche todos os novos quadros; depois publica o mapa e devolve os anteriores. Se faltar memória, só libera os quadros novos.

O mesmo ELF de referência no Nobara e no Furya abriu libfurya-demo.so, conferiu todos os bytes e a cauda zerada, mapeou offset 4096, verificou escrita privada sem modificar o outro mapa nem a posição do fd, colisão NOREPLACE, reserva após munmap, substituição anônima zerada, offset desalinhado e FD fechado. No guest, pressão física de 40 quadros permitiu reservar 32 e forçar falha na substituição de 32 (8 disponíveis): PTE e dados originais permaneceram intactos. Outro teste deixou um quadro e tentou copiar duas páginas de arquivo, com rollback integral e FD inalterado, além de rejeição de EOF, RWX e FIXED fora do pool ou sobre vaga. Todos os 4096 quadros retornaram.

**Teste:** build novo sem avisos, 58 confirmações host da suíte e cinco perfis QEMU OK; execução real do fixture em ambas plataformas. Limites deliberados: somente ramfs regular privado, sem MAP_SHARED, dicas não nulas, paginação sob demanda, SIGBUS para páginas inteiramente além de EOF ou FIXED sobre áreas não reservadas. Ainda não executa glibc genuína. Próximo: auxv autêntico (AT_RANDOM seguro quando CPU oferecer entropia, AT_SECURE, UID/GID, HWCAP, AT_EXECFN), preparação opcional de fixture real do ld.so/libc local sem versionar binários, instrumentação das syscalls ausentes e evolução de reservas conforme a necessidade real.

## Marco 12: pilha auxiliar Linux e FPU/SSE2 em ring 3 (01/01/2027)

O bootstrap ELF foi expandido para 512 bytes alinhados na última página da pilha, com argv/envp, PHDR/PHENT/PHNUM/PAGESZ/ENTRY/BASE e AT_UID/EUID/GID/EGID (identidade virtual não privilegiada 1000, coerente com as quatro syscalls), AT_SECURE=0 (sem setuid), AT_CLKTCK=100, AT_PLATFORM=x86_64, AT_EXECFN (nome do fixture), HWCAP conservador derivado de CPUID e HWCAP2=0. AT_RANDOM aponta para 16 bytes obtidos por duas instruções RDRAND bem-sucedidas, com tentativas limitadas; quando não há entropia, o código omite a entrada e não inventa bytes. Não há vDSO nem suporte rseq anunciado. O mesmo ELF host e guest verificou as entradas, identidade, nome/plataforma, HWCAP do guest e independência dos bytes de getrandom; no perfil sem RDRAND confirmou ausência de AT_RANDOM e ENOSYS. As duas provas Linux normais passaram com 59 e 64 syscalls.

A CPU precisa oferecer FPU, FXSR, SSE e SSE2. O kernel habilita CR0.MP/NE, limpa EM/TS, habilita CR4.OSFXSR/OSXMMEXCPT e inicializa os registradores com FXRSTOR64 de uma imagem supervisor imutável: x87 CW 0x037f, MXCSR 0x1f80, registradores zerados. Cada nova execução ring 3 limpa o estado, sem habilitar AVX/XSAVE. Os três testes A-B-A verificaram ambas as metades de XMM0/XMM15 zeradas ao iniciar, efetuaram soma SSE2 e confirmaram preservação após INT80. Outro ELF (Nobara/Furya) conferiu x87/MXCSR e manteve XMM15 através de SYSCALL nanosleep com IRQ PIT. O kernel continua sem utilizar SIMD em rotinas/handlers; o escalonador futuro precisará salvar/restaurar estado por thread, não apenas zerar em novos processos.

**Teste:** build novo sem avisos, 58 confirmações host e seis perfis QEMU OK: CPU com/sem RDRAND, CPU sem SSE2 (parada antes do ring 3), sem NX, sem modo longo e RAM insuficiente. Recuperação dos 4096 quadros preservada. Próximo: prova opcional com ld-linux-x86-64.so.2 genuíno local, bytes não versionados; apenas iniciar se a entrada AT_RANDOM estiver disponível, medir syscalls que realmente faltam. O binário local tem ~980 KiB com seções não carregáveis; o laboratório tem limite de 2 MiB físicos para kernel, portanto usar cópia local com debug removido (sem modificar original) ou módulo Multiboot protegido para bibliotecas maiores. A glibc ainda não foi executada no Furya.

## Marco 13: primeira execução genuína de ld.so (01/01/2027)

A prova opcional carrega o ELF ET_DYN real do Nobara em 0x600000, com seus PT_LOAD validados, página de guarda e pilha de 64 KiB, sem interpretador intermediário nem relocador Furya. O entrypoint do próprio ld.so entra em ring 3 com argc=2, argv[0]=ld-linux-x86-64.so.2, argv[1]=--version, AT_BASE=0 e auxv da sua imagem. Sem RDRAND ou sem 16 bytes obtidos de verdade, a execução é recusada. A imagem local opcional usa objcopy --strip-debug (original intocado), não é versionada nem redistribuída e cabe no kernel experimental. SHA-256 do original 4e5d39355699e90fa29313d3100e82af4a23290028c58c364d6a249ef6a78e5e, cópia 088e6022dcaf1acd3f792f259cf2f7cc2c6f142f863c40209848b4f27bece2d2, 271 KiB.

O loader genuíno executou brk (12), writev (20) e exit_group (231); inicialmente writev não existia e, embora o exit fosse zero, não havia saída. Implementado writev para stdout/stderr, até 16 iovec e 4096 bytes, com validação de todos os vetores/buffers antes de emitir bytes e retorno do total real. O fixture em ambas plataformas testa vetores, tamanho zero, FD inválido e ponteiro inválido de tabela/buffer. Após isso, o ld.so **imprimiu no Furya a mesma saída completa de --version que no Nobara: GNU libc 2.43**. Terminou com status 0, nenhuma falta e todos os 4096 quadros recuperados. A instrumentação serial registra as syscalls do perfil opcional, sem imprimir dados privados de entropia. Não se trata ainda de um aplicativo carregado dinamicamente pelo ld.so: libc.so.6 e dependências externas não estão em execução.

**Reproduzir:** por padrão, `make -C experimentos/x86_64 testar` continua independente da glibc local. Para o ensaio opcional, `make -C experimentos/x86_64 GLIBC_LOCAL=1 testar` usa diretório de build separado; `LD_SO_LOCAL` permite selecionar o ELF local. Teste offline sem discos: compara saída integral da versão no host (original e cópia) e QEMU, verifica syscalls reais, ausência de faltas e recusa sem RNG. Utilizar um diretório PASTA novo ao mudar de modo de compilação.

**Resultado:** 58 confirmações host e seis perfis QEMU padrão (64 OK); build opcional, 67 confirmações (inclui original/cópia, comparação loader e rejeição sem RDRAND), sem avisos. Revalidados após reconexão do computador. Próximo: ramfs inicial por módulo Multiboot validado para acomodar libc genuína sem misturar com quadro físico, kernel ou VM de usuário; depois executar um ELF mínimo com PT_INTERP real e depender de libc.so.6, evoluindo as syscalls observadas, sem simular sucesso.

## Marco 14: módulo Multiboot protegido e libc real no ramfs (01/01/2027)

O perfil opcional MODULO_LIBC=1 (exige GLIBC_LOCAL=1) inclui no ISO experimental uma cópia local de libc.so.6, sem versionar ou redistribuir o binário. O boot exige exatamente um módulo, valida MBI, tabela de descritor e mapa Multiboot em memória convencional disjunta, limites/alinhamento e RAM tipo 1 da fonte, acima do fim do kernel e abaixo de 16 MiB. Reserva 32–40 MiB somente se toda a faixa for RAM disponível, sem sobreposição com os 4096 quadros do pool 16–32 MiB. A fonte real atravessou 4 MiB: antes de ring 3, o kernel substitui temporariamente PDE2 por identidade supervisor e invalida TLB via CR3, copia e compara todos os bytes, restaura PDE2 e protege a reserva com páginas grandes supervisor RO/NX; os novos espaços CR3 herdam essa proteção. O planejador ELF valida o arquivo antes de publicar a entrada ramfs. A libc tem PT_INTERP legítimo, mas esse metadado não é executado nesta etapa.

O módulo original é a libc genuína do Nobara (2.482.096 bytes, SHA-256 a5c5ad9d59d3c69eda93aa8f82930ba06cc4e893a113e66c85ad6e96243d53c8). A mesma aplicação host/guest abre libc.so.6 (alias /lib64/libc.so.6 e /usr/lib64/libc.so.6 no ramfs), compara read e mmap privado integral, verifica EOF e close, altera a cópia privada e confirma que a biblioteca permanece intacta. Hash FNV-1a 3917570a65e8aeee dos bytes no host, armazenamento supervisor e cópia lida no Furya; não é assinatura criptográfica. Uma aplicação separada tentou leitura direta de 0x2000000 em ring 3: #PF real de proteção (erro 5), processo encerrado e 4096 quadros devolvidos. A leitura por syscall de endereço físico também é recusada.

**Reproduzir:** `make -C experimentos/x86_64 GLIBC_LOCAL=1 MODULO_LIBC=1 testar` (LIBC_LOCAL permite selecionar arquivo local). O modo padrão não exige as bibliotecas; GLIBC_LOCAL sem MODULO_LIBC conserva a prova anterior.

**Teste:** builds novos sem avisos, 65 confirmações no padrão e 75 no opt-in. 14 negativos do validador de módulo em host preservam o alocador; QEMU real recusa arquivo malformado, módulo ausente/duplo e RAM 36 MiB antes de ring 3. Nos dois perfis RDRAND, hash integral e PF são confirmados; ld.so --version continua passando com entropia, e é recusado sem ela. A libc está disponível como arquivo privado, **ainda não foram executadas suas funções em Furya**. Próximo: ELF real com PT_INTERP do Nobara, interpreter genuíno em 0x600000 e libc.so.6 resolvida pelo ramfs, instrumentar syscalls e relocamentos exigidos de verdade.

## Marco 15: primeiro aplicativo Linux com a glibc genuína (01/01/2027)

O ELF de referência é compilado com GCC do Nobara, PIE, PT_INTERP /lib64/ld-linux-x86-64.so.2, DT_NEEDED libc.so.6, ligação dinâmica NOW/RELRO e símbolos importados strlen, getpid e write. O kernel valida ambos os planos, caminho literal do intérprete e ausência de sobreposição; main base 0x440000, ld.so genuíno 0x600000, brk após main e mmap separado, pilha de 64 KiB. Auxv descreve main e AT_BASE real do intérprete, sem pre-proteger seu RELRO antes das próprias relocações. Sem RDRAND/AT_RANDOM real, a prova não executa.

A primeira tentativa produziu erro 38 (syscalls faltantes e extensão zero de AT_FDCWD); a segunda observou MAP_DENYWRITE=0x800. O kernel passou a interpretar argumentos inteiros corretamente, aceitar as duas flags históricas DENYWRITE e EXECUTABLE como dicas inertes, e implementar access, pread64 e newfstatat de objetos privados do ramfs (incluindo AT_EMPTY_PATH para FD regular), gettid e set_tid_address de thread única e consulta prlimit64 RLIMIT_STACK real, sem alteração de limites. Validação de nomes até NUL em no máximo 4096 bytes, de buffers e de tamanhos; pread não altera posição. O ponteiro clear_child_tid é limpo no exit normal quando ainda válido; não há ainda wake/futex ou threads. set_robust_list e rseq permanecem ENOSYS, sem simular implementação.

**Resultado real:** o mesmo ELF no Nobara e no Furya imprimiu a mesma mensagem usando strlen/write da libc genuína e retornou 0; nenhuma falta. No guest, o loader abriu libc.so.6 no módulo ramfs, fez cinco mmap, leu cabeçalhos, configurou FS/TLS, aplicou três mprotect RELRO com retorno 0 (libc, main, ld.so) e iniciou o programa. Ambos os RELRO de imagem são conferidos nas PTEs RO/NX antes da recuperação, sem alteração fora do intervalo validado. Foram 26 syscalls, exit_group e 4096 quadros recuperados. Instrumentação opcional registra número/retorno das syscalls e RIP/CR2 em faltas, sem copiar registradores de argumentos não utilizados nem segredos.

**Teste:** builds novos padrão (65 confirmações), ld.so sem módulo (68 confirmações) e módulo/app (78 confirmações), seis a dez perfis QEMU conforme modo, sem avisos. Provas host/guest também verificam erro de ponteiro, nome que cruza página PROT_NONE, pread sem mover FD e stat por caminho/FD. Ausência de módulo/RAM/entropia continua recusada. Esta é a primeira execução de um programa Linux vinculado à libc real, não compatibilidade Linux geral nem Chromium. Próximos: heap maior, malloc/free, TLS/threads, futex, descritores/VFS, sinais/processos, sockets/TLS e isolamento; ver também docs/ROTEIRO_SISTEMA.md para organização nativa do armazenamento e compatibilidade Windows.

## Marco 16: VFS e hierarquia nativa em português (01/01/2027)

O kernel x64 ganhou um resolvedor VFS freestanding usado por openat, access e newfstatat. A raiz real do ramfs lista /sistema, /programas, /usuarios, /dados, /config, /temporarios, /volumes e /compat. /sistema/bibliotecas contém os objetos ELF da prova; /usuarios/sessao/documentos contém o fixture, enquanto os demais diretórios são virtuais e vazios quando não há objetos. /lib64, /usr/lib64, /compat/linux/lib64 e os nomes legados resolvem para os mesmos inodes, sem duplicar bytes nem poluir a listagem nativa. O módulo libc é visível somente quando validado no boot. A resolução física de .. a partir de um alias aponta para o pai canônico, não para um link simbólico POSIX; não há links simbólicos nem usuários múltiplos nesta etapa.

openat oferece arquivos e diretórios somente leitura, flags O_DIRECTORY/CLOEXEC/NOFOLLOW/LARGEFILE e resolução relativa a descritor de diretório; caminho absoluto ignora dirfd. getdents64 produz registros Linux reais alinhados, d_type, inode e cookies crescentes, respeita buffers parciais e permite rewind por lseek(0). Stat de diretório tem modo 0555, arquivos 0444; read/pread de diretório devolvem EISDIR, flags de escrita EROFS e acesso de escrita EACCES. O resolvedor captura caminho limitado a 4095 bytes, componente de no máximo 255, rejeita controles, barras invertidas, dois-pontos, escape acima da raiz, componentes inexistentes, arquivo tratado como diretório e FD/buffer inválidos. Não consulta o host nem altera disco.

**Teste:** host UBSan para os mesmos resolvedor e listagem, 15 negativos; ELF em ring3 lista a raiz com buffer de 64 bytes, verifica cookies, rewind, ordem nativa, aliases de inode idêntico, caminho relativo, arquivo vs diretório, leitura e erros. O aplicativo genuíno glibc do Marco 15 continua executando com suas 26 syscalls. Builds novos sem avisos, 68 confirmações no perfil padrão, 71 ld.so e 81 no perfil glibc+módulo, todos exit0. A VFS é um namespace inicial read-only no laboratório x64: BRFS, explorador e disco pessoal da edição estável continuam intocados. Próximo: avançar PE32+ com um parser/fixture real e, em paralelo sequencial, a memória e VFS persistente, conforme docs/ROTEIRO_SISTEMA.md.

## Marco 17: primeiro PE32+ AMD64 próprio em ring 3 (01/01/2027)

O laboratório x64 passou a construir um executável PE32+ próprio com NASM win64 e GNU ld i386pep, sem Wine, Windows SDK ou DLLs externas. Base preferida 0x140000000; o kernel valida e carrega em 0x440000, em CR3 exclusivo. O planejador freestanding em C verifica DOS/PE, machine AMD64, cabeçalho PE32+, tipo EXE de usuário, SizeOfHeaders/SizeOfImage, alinhamento, limites virtuais e físicos, seções e entrada executável. Cabeçalhos R/NX, código RX, dados RW/NX e BSS zero; rejeita páginas compartilhadas e W+X. O perfil exige páginas de 4 KiB, base de 64 KiB, até 15 seções, imagem antes da reserva mmap e diretório de relocação até 4 KiB. Trata apenas import vazio emitido pelo linker e relocação DIR64/ABSOLUTE padding, exigindo destino RW alinhado presente no arquivo e valor apontando para a imagem. Rejeita DLLs, imports reais, TLS, unwind, IAT, diretórios e tipos não suportados; plano e lista de relocação só são publicados após validação integral.

**Resultado:** PE real entrou em ring 3; conferiu ponteiro absoluto realocado e dado apontado, BSS inicial e escrita, chamou função com ABI Microsoft x64 (RCX/RDX/R8/R9, quinto argumento em pilha, alinhamento e 32 bytes de shadow space), retornou zero usando exclusivamente a syscall Linux de saída do laboratório. O kernel conferiu as PTEs de todas as páginas da imagem e recuperou os 4096 quadros. **Isso ainda não executa APIs Win32**: não há PEB/TEB, DLL, import real, runtime CRT, exceções Windows ou subsistema Windows x64. O executável de teste não foi executado no Windows e não é um aplicativo Windows arbitrário.

**Teste:** 25 mutações específicas de cabeçalho/seção/relocação, seis truncamentos e duas bases inválidas (host UBSan, saídas preservadas), rejeição transacional de truncamento no guest, execução PE nos dois perfis qemu64 com/sem RDRAND e todos os regressivos. 95/101/108 confirmações OK nos retestes padrão/ld.so/glibc+módulo, exit0, glibc real segue com 26 syscalls. Nenhuma alteração no kernel estável, BRFS ou disco pessoal. Reproduzir com `make -C experimentos/x86_64 testar` ou habilitar GLIBC_LOCAL/MODULO_LIBC. Próximo Windows: imports IAT/ILT e módulo Win64 próprio, TEB/PEB mínimo e API de saída, sem expor sistema host. Próximo Linux: heap real e malloc/free com libc, antes de threads/futex. Referência primária: [Microsoft PE Format](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format).

## Ordem de execução e critérios de aceite

1. **Kernel x64 paralelo:** toolchain freestanding, boot, GDT/TSS, IDT, exceções, timer, interrupções e drivers básicos; preservar o kernel 32 bits enquanto se testa a nova arquitetura.
2. **Memória e execução:** endereços físicos de 64 bits, mapa de memória, páginas de 4 KiB, isolamento e NX, espaço virtual por processo, ELF64 estático, syscall ABI e transição ring 3. Testar falhas de acesso e retorno seguro.
3. **Compatibilidade POSIX:** libc e runtime C/C++, threads/TLS, sincronização/futex, relógios, sinais, descritores, arquivos e mmap; carregador ELF dinâmico, relocação e bibliotecas. Rodar programas de referência e testes concorrentes.
4. **Rede e segurança:** múltiplas conexões, sockets, DNS moderno, RNG seguro, relógio confiável, cadeia de certificados e TLS nativo; verificar timeouts, validações e rejeição de certificados inválidos.
5. **Motor offline e portabilidade gráfica:** testar primeiro um build headless Ozone de content_shell no Linux e, somente depois de atender aos pré-requisitos de runtime, reproduzir no Furya x64 offline. Depois implementar backend Ozone próprio (eventos, superfícies, clipboard, compositor e áudio conforme necessário). Renderização por software inicialmente, com testes de desempenho em QEMU.
6. **Chromium:** portar serviços multiprocesso, IPC, filesystem, sandbox e políticas de permissões. Não desabilitar o sandbox para navegar na internet; manter builds reproduzíveis, atualização de segurança e testes de compatibilidade.
7. **Chrome comercial (opcional):** investigar suporte oficial ou ABI Linux x86-64 completa (syscalls, ELF, loader, glibc, sockets, gráficos, sandbox). Não assumir que o binário proprietário ou o instalador .deb/.rpm possa ser redistribuído ou executado.

### Três portões de validação (não confundir resultados)

- **ABI dinâmica:** prova controlada atingida no Marco 9 (mesmo ELF com PT_INTERP e biblioteca compartilhada separada, via interpretador próprio no Nobara e no Furya). Este marco **não** prova compatibilidade glibc; próximo portão é executar um fixture mínimo com loader glibc genuíno e dependências suportadas, sem alterar o sandbox.
- **Motor offline:** quando o runtime permitir, verificar o build upstream escolhido no Linux, então executar fixture HTML/CSS/JS local em QEMU/Furya com headless Ozone (saída PNG prevista na documentação upstream). A mudança de texto por JS e a geometria CSS devem estar visíveis no artefato produzido dentro do guest; conservar imagem e log, sem exigir hash de pixels idêntico entre plataformas. Não desabilitar sandbox para usar rede.
- **Navegação nativa:** backend de janela/input, HTTPS nativo, sandbox e processos isolados, páginas públicas genuínas no Furya. Só esse portão concluído permite afirmar que Chromium funciona como navegador; não demonstra automaticamente que o Chrome comercial pode ser instalado.

### Referências primárias
- [Chromium: Linux build instructions](https://chromium.googlesource.com/chromium/src/+/refs/heads/main/docs/linux/build_instructions.md)
- [Chromium: Ozone platform overview](https://chromium.googlesource.com/chromium/src/+/refs/heads/main/docs/ozone_overview.md)
- [Chromium: Linux sandbox](https://chromium.googlesource.com/chromium/src/+/main/sandbox/linux)

A árvore estável do Furya continua sendo a referência para regressões. Trata-se de um objetivo de engenharia de sistema operacional, não da instalação imediata do Chrome. O suporte à Web atual não equivale a um motor moderno.
