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

## Marco 18: heap genuíno da glibc e rollback ampliado (01/01/2027)

O runtime Linux AMD64 passou a receber capacidade brk por processo, mantendo o perfil legado de oito páginas (32 KiB). O perfil do aplicativo Linux genuíno reserva até 256 páginas (1 MiB) entre o fim do main ELF e o ld.so, sem sobreposição com imagens, pilha, mmap ou outras reservas. O kernel valida limites, alinhamento, PTEs livres e aritmética antes de publicar o contexto. Quadros são alocados por demanda, zerados, RW/NX, e revertidos caso não haja RAM suficiente.

O teste de pressão usa a reserva inteira de 256 páginas, verifica o último quadro zero, PTE RW/NX e propriedade, recusa brk além do limite e abaixo da base. Depois mantém dois quadros com sentinelas e força falta real de RAM (40 livres para expansão a 64 páginas); brk atual, PTEs e conteúdos anteriores permanecem, quadros parciais são devolvidos. A limpeza verifica todos os slots até a capacidade máxima e recupera a contagem inicial.

O mesmo ELF PIE vinculado à glibc genuína no Nobara e no Furya agora executa malloc/calloc/realloc/free, crescimento sbrk, reaproveitamento, calloc grande com mmap/munmap, conteúdo preservado, inicialização zero e overflow com errno ENOMEM real. Usa mallopt para provar brk e mmap distintos; não executa CRT próprio. Guest registra 33 syscalls reais, três mprotect RELRO, exit0, vetor0, PTEs RW/NX para o heap ativo e 4096 quadros recuperados. Continua recusando sem entropia real; PE32+ do Marco 17 e VFS do Marco 16 passam. Builds novos padrão 98, loader 101, glibc+módulo 113 confirmações OK, exit0. A capacidade virtual permanece limitada; threads, futex, sinais, isolamento multiprocesso completo e armazenamento persistente ainda não estão prontos. Próximo: organização de armazenamento persistente e leitura BRFS isolada, depois imports Win64 próprios. Nenhuma alteração no x86-32 ou disco pessoal.

## Marco 19: volume BRFS3 persistente, leitura ATA e VFS nativa (01/01/2027)

Perfil opt-in `BRFS_LOCAL=1`, separado do módulo libc porque ambos usam a região supervisor 32–40 MiB. A camada ATA PIO AMD64 usa somente IDENTIFY e READ SECTORS, com polling limitado, exige dispositivo primário mestre de 32768 setores (16 MiB) e assinatura reconhecida BRFS. A RAM mestre é validada no mapa Multiboot e o payload escolhido fica protegido supervisor RO/NX antes de ring 3. Não emite WRITE ou FLUSH. Volumes BRFS1/2, tamanho divergente, assinatura inválida, dois bancos inválidos ou RAM insuficiente não são montados.

O montador freestanding C recebe leitor de setores e valida os dois bancos BRFS3 (marca, geração modular, quantidade, limites, FNV-1a do payload, caminhos canônicos sem escape/backslash/dois-pontos/controles, tipos, duplicatas, pais existentes e diretórios). Seleciona geração íntegra mais recente, ordena caminhos sem mudar offsets de arquivo, relê e confirma cabeçalho/hash antes de publicar plano transacional. Se o banco novo está corrompido, o anterior íntegro é usado. Nenhum byte do disco é alterado.

A VFS expõe a montagem em /volumes/brfs somente quando validada, preservando nomes canônicos e árvore de pastas do volume. Inodes 31–95 privados da montagem; registros getdents64 suportam nomes de até 63 bytes. O ELF guest abriu a pasta e arquivo real /volumes/brfs/usuarios/sessao/documentos/relatorio-de-testes-do-kernel.txt, conferiu stat, listagem, pread/read, lseek, EROFS na abertura para escrita, mmap privado com cauda zero, alteração na cópia sem alteração do volume. Tentativa direta de acessar 32 MiB em ring 3 gera #PF 5; quatro PDEs supervisor RO/NX e 4096 quadros recuperados.

**Prova de persistência entre arquiteturas:** o Furya estável x86-32 inicializou uma imagem temporária, migrou a BRFS3, criou pastas em português e escreveu o arquivo de teste. Após desligamento ACPI e sincronização, o x64 montou exatamente o mesmo arquivo de imagem, leu por VFS os bytes confirmados pelo exportador host e deixou SHA256 integral inalterado. Nenhum dado pessoal envolvido.

**Testes:** host UBSan de parser/namespace, 106 confirmações padrão, 109 ld.so e 121 glibc/módulo (Marco 18 ainda funciona), 111 no perfil opt-in BRFS, oito na ponte real x86-32 → x64, todos exit0. QEMU com disco temporário snapshot-on: geração nova, fallback da anterior, dois bancos corruptos, RAM 36 MiB e tamanho incompatível testados. Reproduzir: `make -C experimentos/x86_64 BRFS_LOCAL=1 testar`; ponte adicional `make -C experimentos/x86_64 BRFS_LOCAL=1 testar-brfs64-ponte` com build/kernel.iso da edição estável. A montagem ainda é **somente leitura**, sem criação/gravação/política POSIX, sem migrar o volume do usuário. Próximo: imports Win64 próprios; depois evoluir camada VFS com gravação transacional em disco de teste ou integrar libc e volume em regiões separadas.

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

## Marco 20: imports Win64 próprios e proteção da IAT (01/01/2027)

O parser PE32+ passa a reconhecer um descritor de importação com terminador, uma ILT/IAT limitada com terminadores e exatamente dois imports nomeados de KERNEL32.dll (comparação do nome da DLL sem distinção de caixa): GetCurrentProcessId e ExitProcess. Rejeita ordinais, nomes desconhecidos, duplicatas, tabelas sobrepostas, offsets fora do arquivo ou desalinhados, diretórios não suportados, IAT pré-resolvida e colisões com a página do módulo próprio. Só publica plano e relocação após a validação completa. A IAT reside em páginas RO/NX; endereços são preenchidos pelo supervisor antes de ring 3. A página de funções próprias fica RX em 0x4a0000. Não carrega nenhuma DLL externa.

A prova PE32+ produzida por NASM win64 e GNU ld i386pep chama GetCurrentProcessId duas vezes e ExitProcess(37), verifica PID e preservação de RBX/RDI; três syscalls reais por intermédio do módulo. A variante negativa tenta gravar a IAT, causa #PF 14 erro 7 no endereço esperado e preserva a tabela. As PTEs e valores importados/realocados são conferidos antes da recuperação; 4096 quadros devolvidos em ambos os casos. O perfil sem imports do Marco 17 mantém sua prova.

Testes host UBSan com 22 mutações e colisão de módulo, além das regressões antigas. Builds novos: 134 confirmações padrão, 137 loader, 149 glibc/módulo, 139 BRFS, todos exit0. Não é implementação geral de Win32, PEB/TEB, TLS, DLL ou suporte a aplicativos arbitrários. Referências: [GetCurrentProcessId](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getcurrentprocessid), [ExitProcess](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-exitprocess). Próximo: unificar o perfil Linux com VFS persistente protegida, depois ampliar APIs próprias.

## Marco 21: glibc genuína e BRFS3 montado na mesma sessão (01/01/2027)

Perfil combinado opt-in `GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1`: módulo libc supervisor 32–40 MiB, BRFS supervisor 40–48 MiB, ambos fora do pool de quadros de 16–32 MiB; validadores independentes no mmap Multiboot, sem alocação sobre região reservada. BRFS sozinho mantém a reserva de 32–40 MiB. A seleção do perfil tem diretórios de build separados. A prova de acesso proibido ao módulo (32 MiB, passo 17) é independente da prova de acesso proibido ao BRFS (40 MiB no combinado, passo 20), cada uma gera #PF real e devolve 4096 quadros. Falta de RAM para BRFS (44 MiB no combinado) recusa somente a montagem, preservando a execução glibc.

O mesmo ELF real do alocador usa agora as APIs públicas da glibc open/openat/fstat/pread/read/lseek/close e opendir/readdir/closedir para encontrar o arquivo persistente em /volumes/brfs/usuarios/sessao/documentos. Confere inode, tipo, bytes, posição independente de pread, EOF e EROFS em tentativa de abertura para escrita. O_NONBLOCK é aceito como dica inerte somente para os objetos regulares ou diretórios do namespace read-only (opendir genuíno solicitou essa flag; inicialmente obteve EINVAL). O teste host recebe --host, sem abrir o namespace de arquivos do Nobara. Na imagem combinada, o alocador, o loader, as provas Linux, as duas APIs Win64 e a proteção da IAT continuam ativos.

Prova com disco descartável escrito pelo Furya 32 bits e sincronizado no desligamento: glibc x64 lê o mesmo arquivo e lista seu diretório, com SHA256 integral do disco preservado. Banco íntegro recente, fallback anterior, os dois bancos corruptos, RAM insuficiente e capacidade incompatível testados. Não cria nem grava arquivo BRFS no x64; nenhum volume pessoal tocado. Testar com `make -C experimentos/x86_64 GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 testar` e alvo `testar-brfs64-ponte` com os mesmos parâmetros. Os binários locais da glibc não são versionados ou redistribuídos.

Regressões: 135 confirmações padrão, 138 loader, 150 glibc, 140 BRFS, 152 combinado e oito ponte combinada, todos exit0. Novo teste host UBSan confirma exclusão mútua das reservas e recusa de intervalos insuficientes ou reservados sem modificar o alocador. Nenhum aviso de compilação.

## Marco 22: saída de console Win64 via APIs próprias (01/01/2027)

Preserva a prova de dois imports do Marco 20 e adiciona um segundo EXE PE32+ AMD64 genuíno, ligado pelo GNU ld i386pep, que importa quatro nomes de KERNEL32.dll: GetCurrentProcessId, ExitProcess, GetStdHandle e WriteFile. O planejador aceita somente um descritor com o conjunto exato de dois ou quatro nomes, ILT/IAT de 24 ou 40 bytes conforme contagem, terminadores e regiões disjuntas, sem ordinal, duplicata ou API desconhecida; mantém publicação transacional e IAT RO/NX. O módulo RX próprio fornece handles opacos de stdout/stderr (0x100/0x104), ausência de stdin, recusa identificador desconhecido e converte a ABI MS x64 de WriteFile em syscall privada do perfil 23. O dispatcher confere handle, DWORD comprimento até 4096, operação síncrona sem OVERLAPPED, PTEs de toda a fonte e LPDWORD de saída, recusa sobreposição; nenhum acesso externo ao kernel/serial de laboratório. A syscall privada não fica disponível para os demais perfis.

A prova real chama as quatro APIs, emite uma linha por stdout e stderr e confere quantidade escrita, preservação RSI/RDI, escrita de tamanho zero, handle desconhecido, ponteiro supervisor, limite excedido, overlapped não suportado, ponteiro de resultado RO/nulo e sobreposição. Nenhuma linha proibida foi emitida. ExitProcess(42), 12 syscalls reais, IAT/endereços e PTEs conferidos, 4096 quadros recuperados. A prova anterior de #PF na escrita da IAT permanece. Não há GetLastError, DLL externa, stdin, redirecionamento, arquivos Win32, I/O assíncrono nem compatibilidade geral.

Testes: seis novas confirmações do parser UBSan (incluindo rejeições de quatro imports duplicados, truncados e sem terminador). 143 padrão, 146 loader, 158 glibc, 148 BRFS, 163 combinado, todos exit0, sem avisos. Referências: [GetStdHandle](https://learn.microsoft.com/en-us/windows/console/getstdhandle), [WriteFile](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-writefile). Próximo: executar um binário Linux utilitário genuíno, não criado para o laboratório, com as proteções existentes.

## Marco 23: primeiro utilitário Linux real sem recompilar (01/01/2027)

Perfil opt-in `CAT_LOCAL=1 GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1` usa uma cópia byte a byte de /usr/bin/cat local (GNU coreutils 9.10, 40.696 bytes no Nobara; só libc.so.6 como NEEDED). A cópia é comparada e tem SHA256 registrado no build. O ELF original (não um programa escrito para o laboratório) entra no Furya em ring 3 pelo ld.so e glibc genuínos; recebe argc/argv/envp/auxv da nova pilha, com argv[1] no espaço reservado de 80 bytes. Quando BRFS está montado, lê /volumes/brfs/usuarios/sessao/documentos/relatorio-de-testes-do-kernel.txt; sem montagem, lê /usuarios/sessao/documentos/furya-fixture.txt. O cat original no host lê o fixture de referência. A prova captura a saída real produzida pelo binário no guest, verifica bytes e exit0, nenhum #PF, RELRO e 4096 quadros devolvidos. Não versiona o binário cat nem bibliotecas glibc; é uma prova local, não distribuição.

A primeira execução falhou com EBADF de fstat(stdout): o kernel tratava stdin/stdout/stderr como operações especiais sem ciclo de vida de descritor. Agora são três descritores virtuais por processo, com inodes distintos e modos de dispositivo de caracteres, stdin EOF, stdout/stderr serial; fstat, close, read, write, writev, lseek ESPIPE e F_GETFD/F_GETFL respeitam estado aberto/fechado. Nenhum acesso a dispositivo físico. fadvise64 valida FD regular, offset/length não negativos e dica POSIX; no ramfs/BRFS a dica é inerte. Fcntl para outros descritores continua ENOSYS; não há duplicação/realocação de fd0–2, redirecionamento ou entrada interativa. Teste freestanding explicitamente confere ponteiro supervisor negado, modos/inodes/flags, dicas válidas e inválidas, EOF, close duplicado e operações após fechamento. O processo seguinte recebe seus próprios descritores iniciais.

Testes novos: 145/148/160/150/165 confirmações nos perfis padrão/loader/glibc/BRFS/combinado, 164 no perfil cat (inclui banco íntegro recente, fallback anterior, corrupção, RAM44 e capacidade inválida), todos exit0. Nenhum aviso de compilação. Reproduzir com `make -C experimentos/x86_64 GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 CAT_LOCAL=1 testar`. Próximo: fundação de threads reais e sincronização, ainda sem suporte genérico de Linux/Chromium.

A ponte real x86-32 → x64 também foi executada com CAT_LOCAL=1: oito confirmações, saída do cat original conferida no trecho entre a entrada ring 3 e exit0, SHA256 do volume íntegro após a leitura.

## Marco 24: duas threads Linux reais em ring 3 com escalonamento cooperativo (01/01/2027)

A ABI AMD64 passa a executar clone(56) e sched_yield(24) em um perfil de laboratório isolado com duas threads no mesmo CR3. O subconjunto exige exatamente CLONE_VM|CLONE_FS|CLONE_FILES|CLONE_SIGHAND|CLONE_THREAD|CLONE_SETTLS, sem ptid/ctid de clone; set_tid_address é suportado individualmente por thread. Antes da publicação do contexto filho valida pilha de 8 KiB já mapeada RW na imagem, alinhamento, limites, disjunção da pilha principal e ponteiro TLS de usuário. Rejeita flags não suportadas, ponteiros supervisor, pilha inválida e terceiro clone (EAGAIN). Fora do perfil, clone continua ENOSYS.

O escalonador guarda/restaura os 13 registradores do frame SYSCALL, RSP, RBP, RAX de retorno, limites da pilha, FS, clear_child_tid e estado FPU/SSE via FXSAVE64/FXRSTOR64 em regiões supervisor alinhadas. Filho retorna 0 e pai recebe TID virtual distinto; getpid é comum, gettid e set_tid_address distinguem threads. sched_yield troca quando há outra thread runnable; exit(60) do filho finaliza apenas essa thread, zera seu clear_child_tid válido e restaura a principal. Sem escalonamento preemptivo, sem criação arbitrária de processos, fork, pthread completo, sinais, stack mmap dinâmica ou futex ainda. O perfil de falha termina com diagnóstico, não tenta continuar contexto inválido.

Prova ELF64 real freestanding: quatro trocas P→F→P→F→P, PID comum/TIDs diferentes, pilha independente com sentinela, RBP/XMM15 e TLS FS preservados individualmente, memória compartilhada de fase, arquivo aberto pelo filho e lido alternadamente pelo pai e filho sobre o mesmo descritor e a mesma posição, fechamento visível ao pai, clear_child_tid filho zerado sem zerar o do pai antes de exit. Verifica clone flags/stack/TLS inválidos e excesso de threads. O kernel confere estado final, nenhuma falta, exit0 e 4096 quadros devolvidos. A edição estável x86-32 não mudou. Próximo: espera e despertar futex reais no mesmo escalonador, depois pilhas dinâmicas e pthread genuíno.

Regressões em seis perfis novos: 147 padrão, 150 loader, 162 glibc, 152 BRFS, 167 combinado e 169 cat local, todos exit0, sem avisos de compilação. A prova de threads executa com e sem RDRAND, e os demais perfis ainda respeitam requisitos de CPU/RAM.

## Marco 25: futex real entre threads cooperativas (01/01/2027)

No perfil de duas threads, syscall Linux AMD64 futex(202) agora trata WAIT/WAKE e PRIVATE_FLAG. A palavra deve ser alinhada, RW e estar na imagem estática do mesmo processo (não há futex interprocessos, temporizado, PI, robust list ou bitset). A comparação de valor e a inclusão na espera acontecem no kernel sem preempção, antes da troca de contexto. WAIT divergente retorna EAGAIN; quando bloqueado, o contexto realmente não executa até WAKE. WAKE de endereço/chave incorretos ou val=0 retorna 0, despertar bem-sucedido retorna 1. Identificadores privado/compartilhado são separados neste perfil. sched_yield não troca para thread bloqueada. Se não houver outra thread runnable para acordar, retorna EDEADLK explícito: limitação do laboratório, não semântica completa de espera indefinida do Linux. Timeout e operações não implementadas retornam ENOSYS.

A finalização da filha zera seu clear_child_tid e acorda a espera compartilhada do pai naquele endereço, sem que o pai precise consultar repetidamente. A prova ELF freestanding faz seis trocas reais, duas esperas, uma WAKE explícita, uma WAKE automática no exit e confirma os estados finais; verifica mismatch, endereço inválido/desalinhado, val negativo, operação/timeout não suportado, chave errada, ausência de waiter, ausência de outro executor e yield com par bloqueado. TLS, pilha, RBP, SSE e arquivos compartilhados do Marco 24 permanecem. 4096 quadros recuperados.

Retestes em seis perfis novos: 147 padrão, 150 loader, 162 glibc, 152 BRFS, 167 combinado, 169 cat; todos exit0. Fora da prova futex continua ENOSYS, sem pthread genuíno ainda. Referências: [FUTEX_WAKE](https://man7.org/linux/man-pages/man2/FUTEX_WAKE.2const.html), [set_tid_address](https://man7.org/linux/man-pages/man2/set_tid_address.2.html). Próximo: clone3, pilhas mmap dinâmicas e proteção de regiões em uso para aproximar o pthread real.

## Marco 26: clone3 real e pilha dinâmica protegida (01/01/2027)

Perfil 25 independente mantém as provas clone/futex estáticas e adiciona syscall Linux clone3(435), versão de 88 bytes da estrutura clone_args, combinação restrita CLONE_VM|CLONE_FS|CLONE_FILES|CLONE_SIGHAND|CLONE_THREAD|CLONE_SYSVSEM|CLONE_SETTLS|CLONE_PARENT_SETTID|CLONE_CHILD_CLEARTID, sem PIDFD, sinais, set_tid ou cgroup. Valida a estrutura inteira no usuário antes de ler campos; stack de 8 KiB alinhada e RW em mmap, guard anterior de 4 KiB reservado e PTE não presente, ponteiros TID/TLS validados na imagem ou stack. O contexto filho recebe RSP no topo e TLS próprio, parent_tid recebe o TID e child_tid é limpo/desperta no exit. Nada é publicado antes de validação integral.

Enquanto a filha existe, a região inteira guard+stack não pode ser substituída com MAP_FIXED, desmapeada com munmap ou ter proteção alterada por mprotect (EBUSY); a verificação considera arredondamento de página e não modifica argumentos. Após exit/clear_child_tid e join via FUTEX_WAIT, o pai recupera seu contexto e pode desmapear a região completa. Prova ELF64 real cria três páginas PROT_NONE, libera duas RW, rejeita estrutura tamanho inválido, ponteiro supervisor, parent_tid inválido sem modificar a sentinela e guard RW. Com clone3 bem-sucedido verifica TID compartilhado, pilha no topo, TLS/RBP/SSE privados, guard inacessível e quatro tentativas de alteração recusadas; duas trocas cooperativas, WAIT real e WAKE automático, exit0 e 4096 quadros livres. Não há clone3 genérico, pilhas arbitrárias, sinais, robuslists ou pthread genuíno. Referência: [clone3](https://man7.org/linux/man-pages/man2/clone.2.html). Próximo: tamanho variável, operações de memória/sinais mínimas com semântica explícita e prova pthread genuína opt-in.

Regressões em seis perfis: 149 padrão, 152 loader, 164 glibc, 154 BRFS, 169 combinado e 171 cat local, todos exit0, sem avisos de compilação nos builds finais.

## Marco 27: pthread_create e pthread_join genuínos da glibc (01/01/2027)

O perfil opt-in `PTHREAD_LOCAL=1 GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1` compila um ELF Linux PIE com -pthread e a glibc local genuína. O programa pede stack de 64 KiB e guard de 4 KiB, usa pthread_create e pthread_join reais, verifica PID comum, TID filho distinto, variável _Thread_local inicial 17 e filho 29 enquanto a do pai fica 41, memória compartilhada e retorno 123. A mesma prova também executa no Nobara. No Furya, o loader original executa a biblioteca real: 44 syscalls observadas, incluindo clone3, futex, exit da thread e exit_group do processo. O filho termina e clear_child_tid desperta o pthread_join; o kernel verifica exit0, ausência de falta, RELRO e recuperação de 4096 quadros. A prova não substitui pthread por implementação própria.

Alterações motivadas por diagnóstico real glibc: MAP_STACK é uma dica inerte para mmap anônimo; aceita estruturas clone3 linux de 64/80/88 bytes, ignora pidfd sem CLONE_PIDFD (a glibc preenche esse campo), valida stack até 512 KiB com pelo menos 8 KiB RW além da guarda. A stack fornecida pode começar depois da guarda ou incluí-la, como a glibc local faz. Cada mmap bem-sucedido recebe um identificador de alocação por página, publicado após alocar todos os quadros; munmap limpa os identificadores, rollback FIXED preserva quadro, dados, PTE e grupo originais. A guarda deve iniciar o grupo, e o kernel protege toda a faixa desse grupo, inclusive TCB/TLS e TID, sem bloquear mmap adjacente independente; após exit a faixa pode ser liberada. Futex aceita palavras no grupo protegido, e WAIT_BITSET com máscara integral e sem prazo é espera real; clear_child_tid desperta a chave compartilhada. O índice de rastreamento de syscall pertence ao contexto de cada thread, para que o retorno do pai não sobrescreva o registro de exit do filho. Teste de clone3 confere mprotect/munmap do grupo vizinho permitido enquanto stack viva segue protegida.

Limites explícitos: escalonamento cooperativo de duas threads e um filho por processo nesta prova, sem preempção, criação genérica de processos, entrega de sinais ou cancelamento pthread, robust list ou rseq; chamadas rt_sigaction, rt_sigprocmask, madvise, set_robust_list e rseq observadas permanecem ENOSYS, toleradas pelo programa simples. Não declarar suporte geral a pthread ou Chromium. Próximo: reuso sequencial de threads com TIDs não reutilizados no mesmo processo, máscaras de sinais e sincronização mais ampla; depois mais concorrência/preempção. Nenhum binário proprietário, arquivo pessoal ou biblioteca local redistribuído.

Regressões finais: 149 padrão, 152 loader, 164 glibc, 154 BRFS, 169 combinado, 171 cat, 170 pthread e 172 no perfil completo cat+pthread+BRFS, todos exit0 e sem avisos. Reproduzir perfil completo com `make -C experimentos/x86_64 GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 CAT_LOCAL=1 PTHREAD_LOCAL=1 testar`.

Ponte persistente do perfil completo: oito confirmações, cat original leu o arquivo gravado pelo Furya 32 bits e pthread também executou/juntou; imagem descartável com SHA256 inalterado.

## Marco 28: reuso sequencial de threads genuínas (01/01/2027)

O perfil pthread opt-in amplia a prova para três chamadas reais de pthread_create e pthread_join no mesmo processo. O slot da filha pode ser reutilizado apenas após exit, sem outra thread ativa ou futex pendente; cada clone bem-sucedido recebe novo TID sequencial no processo (limite de 64 criações deste laboratório, no máximo duas threads simultâneas). O kernel limpa o frame, FS, pilha registrada, FPU salvo e área protegida da filha ao encerramento, acumula o status e mantém contadores de criação/exit, espera/despertar e troca. O pai preserva seu contexto. A glibc pode reutilizar sua própria stack cache; o identificador mmap continua válido enquanto a região existe. A prova confere três TIDs distintos, três retornos diferentes, TLS reinicializado em cada filha, memória compartilhada e TLS do pai preservado, três waits e despertares por clear_child_tid e seis trocas reais. Não há preempção, sinais/cancelamento ou pthread completo. Próximo: alternar com leitura de arquivos Win64 pela VFS, preservando segurança e a edição estável.

O ELF genuíno registra 66 syscalls reais, exatamente três clone3, três futex e três exit de filhas, seguidos da saída de grupo. O perfil completo cat+pthread+BRFS já passou com 172 confirmações, incluindo as três criações.

Regressões completas em oito perfis: 149 padrão, 152 loader, 164 glibc, 154 BRFS, 169 combinado, 171 cat, 170 pthread, 172 tudo; todos exit0 e sem avisos.

## Marco 29: programa Win64 lê o volume nativo do Furya (01/01/2027)

Terceiro perfil PE32+ AMD64 real, com oito imports nomeados de KERNEL32.dll, ligados por NASM/GNU ld: GetCurrentProcessId, ExitProcess, GetStdHandle, WriteFile, CreateFileA, ReadFile, CloseHandle e SetFilePointerEx. Mantém os perfis de dois/quatro imports anteriores e a prova de #PF da IAT. A tabela de 72 bytes, nomes/terminadores, disjunção, lista exata de APIs e destino de cada thunk são validados antes de publicação. IAT RO/NX e módulo próprio RX; não há DLL externa.

A nova visão Win64 C:\ permite acessar os mesmos arquivos da VFS nativa (não uma cópia do armazenamento). CreateFileA aceita somente GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, atributos normal/zero, segurança/template nulos, arquivo regular e caminho ASCII absoluto C:\ com barras invertidas. Normaliza para a árvore nativa depois de verificar cada byte em PTE de usuário, rejeita controle, caracteres especiais, barras repetidas, componentes terminados em espaço/ponto e caminhos relativos/de escape. O namespace continua sensível a maiúsculas/minúsculas, sem dispositivos DOS, Unicode ou semântica geral Win32. Aloca o mesmo descritor interno da VFS, devolvendo handle opaco; ReadFile valida todo buffer, comprimento até 4096, contagem RW e não sobreposta, operação síncrona sem OVERLAPPED e devolve BOOL/contagem. SetFilePointerEx usa lseek interno com deslocamento signed64 e origem início/atual/fim, valida saída opcional antes de mudar posição; CloseHandle libera somente handle regular válido. As quatro syscalls privadas não operam fora desse perfil; Linux recebe ENOSYS.

A prova Win64 abre o arquivo ramfs ou o documento persistente BRFS3 escrito pelo Furya x86-32, verifica prefixo e bytes exatos, posição, seek negativo sem alterar posição, ponteiro de saída inválido sem alteração, rewind, EOF, fechamento duplicado, handle fechado, recusa de acesso de gravação, CREATE_ALWAYS (não trunca), compartilhamento não implementado, travessia, arquivo ausente e ponteiro supervisor; ReadFile recusa tamanho excessivo, buffer inválido, contagem RO/nula/sobreposta e OVERLAPPED, WriteFile recusa handle de arquivo. Finaliza com status43, 28/29 syscalls conforme montagem, IAT e PTEs conferidas, 4096 quadros recuperados. A prova do perfil completo confirma banco atual/anterior de BRFS e fallback ramfs quando não montado. Sem gravação x64 ou acesso ao host. Referências: [CreateFileA](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilea), [ReadFile](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-readfile), [SetFilePointerEx](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-setfilepointerex). Próximo: transações BRFS3 testadas com escrita injetada em disco exclusivamente sintético, antes de permitir qualquer escrita ATA.

Regressões finais em oito perfis: 157 padrão, 160 loader, 172 glibc, 162 BRFS, 177 combinado, 179 cat, 178 pthread e 180 completo, todos exit0. Seis novas confirmações do parser sobre oito imports; os negativos dos perfis de dois/quatro imports permanecem.

Ponte real do perfil completo: oito confirmações, mesmo documento gravado no Furya x86-32 lido tanto pelo cat original quanto pelo PE64 via C:\volumes\brfs; pthread também executado; SHA256 integral do volume descartável preservado.

## Marco 30: motor de transações BRFS3 recuperáveis (01/01/2027)

Motor C freestanding separado, compilado exclusivamente com BRFS64_TX (binário sem relocações, entrada brfs64_transacao). O perfil ATA padrão permanece rigorosamente read-only. As operações PUT (criar ou substituir arquivo), MKDIR, DELETE (arquivo ou pasta vazia) e RENAME (inclui subárvore, sem ciclos) operam sobre banco alternativo, com geração/banco esperados, limites do BRFS3, paths canônicos UTF-8 válidos, pais/tipos/duplicatas, tamanho até 65.535 bytes, até 64 objetos e buffers de trabalho disjuntos. O montador original valida o payload novo integralmente antes de qualquer operação de escrita; rejeita colisões, caminhos de escape, destino longo, pasta não vazia, falta de pai, UTF-8 inválido, geração alterada e memória sobreposta. A releitura antes da gravação confere geração/hash/tamanho/contagem. Exige escritor exclusivo garantido pelo chamador.

Protocolo de commit: invalida cabeçalho do banco inativo e sincroniza; grava setores do novo payload com cauda zerada e sincroniza; grava cabeçalho definitivo com geração modular/hash/contagem e sincroniza; remonta e compara os bytes publicados. O banco anteriormente ativo nunca é escrito. Resultado só publicado se a releitura integral confirma o commit; erro antes do cabeçalho final é IO, erro na confirmação ou após tentativa de publicar cabeçalho é INCERTO, nunca sucesso falso. Em estado incerto o chamador deve remontar e bloquear novas gravações até verificar. FNV é verificação de integridade, não autenticação criptográfica. Durabilidade depende do callback sync real e acesso exclusivo.

Provas host UBSan com callbacks em bytearrays sintéticos: criação, substituição (incluindo dados binários), pasta, renomeação de árvore com acentos, remoção, arquivo vazio, payload vazio, arquivo de 65.535 bytes, limite de objetos, geração modular e 19 rejeições sem escrita. 33 interrupções simuladas antes/depois e rasgando setor/flush em 11 etapas, todas remontaram exatamente o banco antigo ou o novo, nunca árvore parcial, banco ativo e bytes externos inalterados. Falha de leitura final após cabeçalho válido devolve INCERTO. 49 confirmações. O binário freestanding não tem relocações; pilha estática da função ~5824 bytes e montador interno ~5760 mais leitor, portanto a integração em kernel usará pilha dedicada.

Ponte real: imagem virtual temporária escrita pelo motor isolado, com substituição do documento, criação de pasta e renomeação de arquivo. Furya x86-32 inicia e lê a geração nova e o arquivo renomeado; o x64 com cat, Win64 VFS e pthread também monta e lê a mesma imagem. SHA256 integral permanece após ambas as leituras. Nenhum dado de usuário envolvido. Reproduzir `make -C experimentos/x86_64 testar-brfs64-tx` e alvo `testar-brfs64-tx-ponte` no perfil BRFS. Próximo: escrever ATA PIO somente em imagem descartável explicitamente marcada e validar flush/persistência/falha, sem habilitar escrita na edição normal.

Regressões do leitor e runtime em oito perfis: 157 padrão, 160 loader, 172 glibc, 162 BRFS, 177 combinado, 179 cat, 178 pthread, 180 completo. Todos exit0 e sem avisos.

## Marco 31: commit BRFS3 por ATA PIO real, somente volume de prova marcado (01/01/2027)

Perfil extraordinário de laboratório `BRFS_TX_TEST=1 GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1`, separado das imagens normais. O leitor normal não inclui código ATA de gravação. O perfil de prova só habilita WRITE SECTORS/FLUSH CACHE após identificar geometria de 16 MiB, conferir setor zero com marcador sintético exato e reservados zerados, comparar BRFS3 ativo g8/b1/bytes/hash/quantidade e o cabeçalho anterior g7/b0 da fixture conhecida. O callback de gravação recusa qualquer LBA fora do banco inativo zero; habilitação é desligada imediatamente após a transação. Não cria caminhos ou dados arbitrários, não expõe syscall de escrita de volume ao usuário.

O mapa Multiboot precisa disponibilizar 48–60 MiB de RAM tipo 1, distintos da libc 32–40 e BRFS 40–48; dois buffers de 8319 setores e pilha dedicada na reserva. O motor C freestanding chama o driver ATA PIO real (polling limitado, BSY/DRQ/ERR/DF validados), WRITE SECTORS 1 setor e FLUSH CACHE, confirma o commit por releitura. Após a prova, scratchs passam a supervisor RO/NX, e BRFS publicado permanece RO/NX. Sem RAM suficiente, marker não correspondente ou fixture errada, a montagem normal permanece read-only. Não há gravação ATA nos demais perfis.

O teste cria arquivo de imagem novo em diretório temporário, sem aceitar caminho de disco externo. Seis casos reais QEMU: (1) commit g8→g9, documento atualizado e bytes duráveis após parar VM; (2) falha injetada após invalidar cabeçalho inativo, antes do payload, remonta g8; (3) falha na publicação após payload/flush, resultado INCERTO e remonta g8 com cabeçalho inativo inválido; (4) marcador ausente; (5) conteúdo/hash diferente apesar do marcador; (6) RAM52 MiB, todos os três últimos deixam a imagem byte a byte igual. Os casos de escrita preservam exatamente banco ativo e todo o exterior do banco inativo. A mesma imagem commitada por x64 é lida no Furya x86-32 sobre snapshot sem alterá-la; no Furya x64, cat/glibc/Win64 também leem o documento montado e pthread executa.

Reproduzir com `make -C experimentos/x86_64 GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 BRFS_TX_TEST=1 CAT_LOCAL=1 PTHREAD_LOCAL=1 testar-brfs64-ata-tx`. O teste nunca usa dados/disco.img, dispositivos físicos ou configurações do host. Não utilizar o modo de prova para gravação de documentos reais. Próximo: modelar permissões e operações VFS de escrita em ambiente controlado, e evoluir o escalonador para múltiplas threads runnable.

Regressões finais em nove perfis: 158 padrão, 161 loader, 173 glibc, 163 BRFS, 178 combinado, 180 cat, 179 pthread, 181 completo e 181 ATA de prova em discos não marcados. Todos exit0. A repetição hardware soma 10 confirmações incluindo leitura x86-32, sem avisos.

## Marco 32: três filhas pthread simultâneas e barreira real (01/01/2027)

O escalonador cooperativo x64 tem quatro slots (uma principal, três filhas); as provas raw anteriores mantêm limite de uma filha. Round-robin seleciona somente slots ativos e não bloqueados, TIDs e contextos independentes, tabela de espera por slot. Cada clone publica somente um slot livre após validação; mais de três filhas ativas retorna EAGAIN antes de publicar. Áreas mmap com guarda/TLS vivas são protegidas individualmente, e novo clone não pode sobrepor região de outra thread. Exit zera o contexto e metadados, acorda um waiter compartilhado de clear_child_tid e restaura o próximo runnable. Futex WAKE desperta até val esperas compatíveis por endereço/chave, não apenas a outra thread; no limite sem executor, não inventa wake bem-sucedido.

A prova ELF PIE genuína da glibc conserva os três joins sucessivos e acrescenta três pthread_create antes de qualquer join, com TLS próprio, PID comum, seis TIDs distintos e pthread_barrier_init/wait/destroy originais. Duas filhas realmente bloqueiam na barreira, a terceira desperta as duas; exatamente uma retorna PTHREAD_BARRIER_SERIAL_THREAD, as três conferem TLS e todos retornam ao pai. A tentativa de uma quarta filha concorrente recebe EAGAIN sem criar contexto parcial. 110 syscalls observadas, sete clone3 (seis aceitos e um EAGAIN), sete futex, seis exits de filhas e exit_group, 12 trocas cooperativas, seis waits, dois wakes explícitos e quatro clear_child_tid wakes. O kernel também confere todos os slots filhos livres, TIDs/guardas/esperas zerados e bytes de contextos filhos apagados, recuperando 4096 quadros. No host, o argumento --host executa a barreira sem testar o limite artificial do Furya. Sem preempção, sinais, cancelamento, robust list ou pthread completo. Próximo: relógio/sincronização temporizada e preempção controlada, depois apoio a processos independentes.

Regressões finais em nove perfis: 158 padrão, 161 loader, 173 glibc, 163 BRFS, 178 combinado, 180 cat, 179 pthread, 181 completo e 181 ATA de prova. Todos exit0; dez confirmações hardware ATA e leitura x86-32 também preservadas.

## Marco 33: futex temporizado e pthread_cond_timedwait genuíno (01/01/2027)

O escalonador cooperativo adiciona prazo por slot, baseado no PIT de 100 Hz. FUTEX_WAIT aceita timespec relativo e FUTEX_WAIT_BITSET com máscara integral aceita prazo absoluto CLOCK_MONOTONIC ou CLOCK_REALTIME (RTC validado); horizonte de até 10 s neste laboratório. Valida a estrutura de usuário integralmente, segundos/nanossegundos, aritmética, endian/argumentos, ponteiro de futex alinhado RW em imagem estática, pilha principal ou grupo de stack protegido. Palavra diferente retorna EAGAIN; prazo já vencido retorna ETIMEDOUT, espera real expirada retoma contexto com ETIMEDOUT. WAKE e clear_child_tid só despertam espera ainda válida (cancelam o deadline); escalonador consulta prazos a cada ponto cooperativo. Se não há thread runnable mas existe prazo, o kernel aguarda PIT com STI/HLT/CLI, sem loop ocupado ou retorno falso; restaurar a mesma thread não conta como troca. Sem preempção, timeout não executa uma thread enquanto outra fica eternamente em user mode sem syscall, sem PI/robust list, sinais ou cancelamento.

Prova freestanding usa timeout relativo válido de um segundo que recebe wake antes do prazo, zero relativo retorna ETIMEDOUT, nanossegundos inválidos e ponteiro supervisor são rejeitados, espera sem executor nem prazo continua EDEADLK. Uma espera relativa de 30 ms sem executor expira pelo PIT e é medida via clock_gettime monotônico. A prova glibc genuína conserva seis filhas/barreira/reuso, depois faz pthread_cond_timedwait real com CLOCK_REALTIME e CLOCK_MONOTONIC, solicitando 40 ms cada, confirma ETIMEDOUT, mutex reacquirido e intervalo monotônico ≥40 ms. 120 syscalls (sete clone3, onze futex, seis clock_gettime), oito bloqueios, dois timeouts reais da glibc, doze trocas, dois wakes de barreira, quatro clear_child_tid wakes, exit0 e 4096 quadros. Próximo: sleep cooperativo e clock_nanosleep real, depois preempção controlada.

Regressões finais em nove perfis: 158 padrão, 161 loader, 173 glibc, 163 BRFS, 178 combinado, 180 cat, 179 pthread, 181 completo e 181 ATA de prova; todos exit0.

Dez confirmações da prova hardware ATA e leitura x86-32 continuam aprovadas após as alterações de temporização.

## Marco 34: nanosleep e clock_nanosleep cooperativos (01/01/2027)

O escalonador reutiliza deadlines PIT de 10 ms para sono relativo e absoluto CLOCK_MONOTONIC/CLOCK_REALTIME, limitado a 10 s de horizonte. Valida timespec e, em sono relativo, o buffer opcional rem; o modo absoluto ignora rem. Um slot de sono não é um futex e expira com sucesso, sem permitir WAKE antecipado por endereço. Se outro slot está pronto, o kernel o executa; caso contrário aguarda PIT sem espera ocupada. Sem sinais, EINTR ou cancelamento de sleep neste laboratório; a edição cooperativa segue sem preempção.

A prova glibc original mantém os testes anteriores e cria duas filhas adicionais: nanosleep de pelo menos 60 ms enquanto a segunda progride e termina, joins com retornos corretos, clock_nanosleep monotônico absoluto de pelo menos 30 ms e EINVAL para nanosegundos fora do intervalo. 144 syscalls observadas, nove clone3 (oito aceitos e um EAGAIN), oito exits de filhas, três clock_nanosleep, 16 trocas, nove waits de futex, dois timeouts, cinco wakes clear_child_tid e dois sleeps/términos. Os slots são limpos e 4096 quadros recuperados.

Regressões finais: 158 padrão, 161 loader, 173 glibc, 163 BRFS, 178 combinado, 180 cat, 179 pthread, 181 completo e 181 ATA de prova, todos exit0. Dez confirmações hardware ATA e ponte x86-32 permanecem aprovadas.

## Marco 35: preempção real pelo PIT, perfil opt-in (01/01/2027)

`PREEMPT_LOCAL=1` exige PTHREAD_LOCAL e a configuração glibc/BRFS. Conserva integralmente o teste cooperativo anterior e executa um segundo ELF PIE genuíno vinculado à glibc. Somente durante essa segunda prova o IRQ0 (PIT 100 Hz) pode selecionar outro slot runnable de CPL3 a cada dois ticks. Não troca contexto em ring0; o EOI do PIC ocorre antes do escalonamento, com IF desabilitado. Ausência de outro runnable retorna ao frame original. O contexto IRQ contém todos os GPR (incluindo RCX/R11 originais, diferentes do retorno SYSCALL), RIP/RFLAGS/RSP, FS/TLS, FXSAVE64 e limites da stack/clear_child_tid. Contextos de IRQ retomam por IRETQ com o quadro de hardware reconstruído na pilha supervisor; contextos SYSCALL continuam pelo retorno validado habitual. A troca pode também expirar deadlines de slots bloqueados, e os contextos filhos são apagados no exit. Sem seleção de processo diferente, SMP, preempção do kernel, XSAVE/AVX ou sinais reais.

Prova: principal e duas filhas criadas e juntadas com pthread genuíno necessitam que outras tarefas progridam em laços CPU-bound de flags atômicas. Não há syscalls, yield ou sleep nos laços. Cada tarefa mantém padrões diferentes em todos os GPR exceto RSP (validado pela pilha/retorno), XMM0 e XMM15, flags DF e TLS C. O kernel confirma que os três slots realmente sofreram troca IRQ, pelo menos três preempções (quatro na execução observada), dois exits de filhas, exit0 e todos os 4096 quadros recuperados. Não se confunde com compatibilidade geral de aplicativos Linux ou Chromium. Reproduzir com `make -C experimentos/x86_64 GLIBC_LOCAL=1 MODULO_LIBC=1 BRFS_LOCAL=1 PTHREAD_LOCAL=1 CAT_LOCAL=1 PREEMPT_LOCAL=1 testar`.

Regressões: 158 padrão, 161 loader, 173 glibc, 163 BRFS, 178 combinado, 180 cat, 179 pthread, 181 completo e 181 ATA de prova; 182 no perfil combinado PREEMPT+ATA. O perfil PREEMPT sem ATA também passou (QEMU sem disco e cinco cenários de montagem BRFS). Dez confirmações hardware ATA com preempção e ponte x86-32 preservadas, todas exit0.

## Marco 36: rt_sigprocmask e pthread_sigmask reais (01/01/2027)

Syscall Linux AMD64 14 aceita sigsetsize=8, SIG_BLOCK, SIG_UNBLOCK e SIG_SETMASK. Mantém uma máscara de 64 bits por slot supervisor; SIGKILL/SIGSTOP são removidos, clone/clone3 herdam a máscara da thread criadora, exit apaga a máscara e novo contexto/limpeza da VM reinicializa todas. Valida integralmente os buffers de 8 bytes antes de modificar o estado, captura set antes de copiar oldset (inclusive ponteiros iguais), aceita consulta sem set e rejeita operação/tamanho/ponteiro inválidos. Não implementa ainda rt_sigaction, sinais pendentes ou entrega, nem promete cancelamento.

A prova glibc usa pthread_sigmask real para bloquear SIGUSR1 na principal; três filhas verificam herança, passam a bloquear SIGUSR2 e a liberar SIGUSR1 sem alterar a principal, inclusive no reuso dos slots. Syscall direta confere mudanças, sinais imbloqueáveis, sobreposição, EINVAL por operação/tamanho, EFAULT por buffers e estado preservado após erro. 171 syscalls observadas, 62 rt_sigprocmask. Prova PREEMPT mantém máscaras SIGUSR1/SIGUSR2/SIGTERM distintas através das interrupções reais; anteriores 8 filhas, 16 trocas cooperativas, 2 timeouts, 2 sleeps e 4096 quadros permanecem. Próximo: registro de handlers e entrega controlada de sinais simples.

Regressões: 158 padrão, 161 loader, 173 glibc, 163 BRFS, 178 combinado, 180 cat, 179 pthread, 181 completo, 181 ATA de prova e 182 PREEMPT+ATA. Os dez casos hardware ATA/leitura x86-32 também aprovados.

## Marco 37: handler clássico glibc e retorno protegido (01/01/2027)

Implementações limitadas das syscalls rt_sigaction(13), rt_sigreturn(15), kill(62), rt_sigpending(127) e tgkill(234). Ações simples com handler de um argumento e restorer de usuário executável, flags SA_RESTORER/SA_RESTART aceitas (não há reinício de syscall interrompida neste marco), máscara de ação e SIG_IGN. Envio ao próprio TID e kill do próprio processo sem outras threads, sig=0 como consulta; outro TID vivo não recebe sinal (ENOSYS) e desconhecido retorna ESRCH. Ações default não entregues, SA_SIGINFO, altstack, sinais aninhados, sinais em realtime enfileirados e interrupção assíncrona não implementados. Pendências são bits coalescidos, ficam bloqueadas pela máscara e entregues no retorno de uma syscall compatível; SIG_IGN descarta pendências. Alterar para default com pendência retorna EBUSY neste subconjunto.

Ao entregar, verifica handler/restorer RX de usuário e região de stack RW, preserva red zone de 128 bytes, salva GPR, RBP, RSP, RIP/RFLAGS de retorno SYSCALL, FS, FPU/SSE e máscara em snapshot supervisor por slot. Handler recebe o número do sinal, DF=0 e restorer verdadeiro da glibc. No retorno via restorer, valida slot ativo e RSP esperado; rt_sigreturn sem contexto é EINVAL. Restaura somente o snapshot privado, não aceita frame arbitrário de usuário nem oferece ucontext_t editável; portanto não é a ABI Linux completa de rt_sigframe. Limpa contexto e estado na saída e entre VMs. Caso stack/handler pendente não seja mais válido, recusa a entrega com EFAULT neste laboratório em vez de acessar memória inválida.

Prova glibc: sigaction e consulta, raise imediato, tgkill raw com GPR/SSE/DF/red zone e handler que altera XMM15, dois raises bloqueados coalescidos em um handler ao desbloquear, sigpending, máscara do handler, SIG_IGN sem execução, SIGKILL inválido, ponteiros de ação/saída inválidos, SA_SIGINFO recusado, TID/sinal inválidos e rt_sigreturn sem contexto recusado. Três entregas reais, 213 syscalls observadas, 8 tgkill, 4 rt_sigreturn (uma rejeitada), 69 rt_sigprocmask, 10 rt_sigaction. Provas anteriores de pthread, preempção e 4096 quadros preservadas.

Regressões finais em dez perfis: 158 padrão, 161 loader, 173 glibc, 163 BRFS, 178 combinado, 180 cat, 179 pthread, 181 completo, 181 ATA de prova e 182 PREEMPT+ATA; dez confirmações hardware ATA e ponte x86-32 aprovadas.

## Marco 38: VFS temporária gravável, isolada em RAM (01/01/2027)

A árvore canônica portuguesa /temporarios ganha alias Linux oculto /tmp; ambos resolvem os mesmos objetos e inode. Oito arquivos por processo de até 4096 bytes (32 KiB de capacidade total), IDs 96–103 fora dos IDs BRFS3 32–95, dados e metadados em RAM supervisor privada da VM, diretório 0700 e arquivos 0600. Nomes de até 63 bytes UTF-8 válidos, sem controles, barra/backslash, colon, pontos especiais ou escape da raiz. A resolução do pai usa a própria VFS; somente o diretório temporário admite criação/truncamento/escrita, sistemas e BRFS permanecem read-only. Sem diretórios novos, links, unlink/rename, ftruncate, pwrite ou writev de arquivos neste marco. Reset integral no início/fim de cada VM e descritores fechados, nunca acessa ATA ou volume físico para temporários.

ABI Linux open/openat com O_CREAT/O_EXCL/O_TRUNC/O_APPEND, acesso O_RDONLY/O_WRONLY/O_RDWR, flags de descritor e consulta fcntl GETFD/GETFL (CLOEXEC armazenado, ainda sem exec). Permissões fixas do processo privado; modo de criação não altera 0600. Verifica descritor livre ANTES de mutar criação/truncamento. read/pread respeitam modo e posição, write valida buffer usuário e capacidade; espaço após seek é zerado, append atômico no kernel uniprocessador, escrita parcial no limite e ENOSPC sem espaço. lseek/fstat/newfstatat/access/listagem getdents64 e mmap privado usam o mesmo objeto. Mapeamento privado de arquivo é cópia, não persiste mudanças; O_WRONLY não permite leitura/pread/mmap. C do namespace usa estado supervisor explícito e os testes UBSan cobrem alias, nomes, capacidade, truncamento e escapes.

A glibc genuína cria /tmp/rascunho.txt e abre pelo caminho nativo, confirma inode e permissões, escreve/seek/espaço zero/append, pread sem mudança de posição, mmap privado sem alteração do original, EFAULT sem alterar posição, EBADF de modo, EEXIST, escrita parcial de 4095 até 4096, ENOSPC, truncamento, listagem, acesso, oito descritores cheios sem criar arquivo, oito objetos cheios e EROFS fora de /temporarios. O processo seguinte verifica que o arquivo desapareceu. 116 syscalls observadas na prova sem BRFS montado, exit0 e 4096 quadros recuperados; a prova pthread anterior e preempção mantidas.

A matriz PREEMPT+ATA revelou o limite físico de 2 MiB da primeira página supervisor. O estado temporário foi movido para reserva independente 2 MiB–2 MiB+36 KiB (nove quadros de RAM tipo 1), validada pelo mapa Multiboot antes de qualquer uso. A inicialização somente ocorre depois de copiar/verificar a libc do boot, caso a fonte tenha ocupado a região. A PDE de 2–4 MiB permanece supervisor, RW/NX, compartilhada pelas tabelas do laboratório; usuário inicia em 4 MiB, pool físico permanece em 16–32 MiB. Mantido o ASSERT do linker e a capacidade de 4096 quadros disponíveis. Provas UBSan recusam reserva insuficiente/declarada ocupada; perfil completo voltou a compilar e executar sem reduzir os limites de arquivos.

Regressões finais após a reserva: 160 padrão, 163 loader, 175 glibc, 165 BRFS, 180 combinado, 182 cat, 181 pthread, 183 completo, 183 ATA de prova e 184 PREEMPT+ATA. Dez confirmações hardware ATA e leitura x86-32 aprovadas; nenhuma escrita persistente geral.

## Marco 39: unlink/rename/truncate com inodes abertos (01/01/2027)

Os temporários agora têm estado ligado (nome visível) ou desvinculado, contador de referências por FD e limpeza integral após o último close. unlink/unlinkat remove o nome, não o inode aberto; fstat nesse FD devolve nlink=0, read/write/pread/ftruncate e cópia mmap continuam possíveis. Slots desvinculados ocupam capacidade enquanto referenciados, e o reuso só ocorre após zerar dados/metadados. rename/renameat/renameat2 suportam caminhos canônicos/aliases e relativos a dirfd, flags 0 e RENAME_NOREPLACE; capturam ambos os caminhos em supervisor e validam origem/destino antes de mutar, substituem o nome atomicamente em ring0 e preservam os FDs antigos do destino. Não há exchange/whiteout, links, diretórios novos ou rename entre volumes; demais caminhos são read-only.

truncate/ftruncate aceitam comprimento 0–4096, mantêm posição dos FDs, zeram cauda removida e expansão, recusam tamanho negativo/EFBIG e descritor sem escrita. Não criam arquivo ausente. A edição de laboratório segue com oito objetos; inode desvinculado aberto conta na quota. Reuso só após último close confirma não expor bytes antigos. A prova glibc só testa arquivos quando iniciada pelo Furya (nome do ELF e uname ENOSYS deste laboratório), evitando executar com caminhos reais do host sem querer.

UBSan testa rename sem mutação em NOREPLACE/fora da árvore, substituição, inode aberto desvinculado, renomeado e novo nome reutilizado, truncamento e limites. No Furya, glibc prova substituição com dois descritores vivos e inodes distintos, alvo antigo ainda legível/truncável, origem renomeada com bytes intactos, ENOSPC enquanto inode sem nome permanece aberto, reuso vazio ao fechar, unlink com escrita e leitura pelo FD, truncate/ftruncate sem mudança de posição, expansão zerada, EINVAL/EFBIG/EBADF e `renameat` e `unlinkat` relativos. Ponteiro inválido no segundo caminho preserva origem. 173 syscalls observadas sem BRFS montado, exit0, 4096 quadros; regressões dos outros recursos preservadas na prova combinada.

Regressões finais: 161 padrão, 164 loader, 176 glibc, 166 BRFS, 181 combinado, 183 cat, 182 pthread, 184 completo, 184 ATA de prova e 185 PREEMPT+ATA; dez confirmações hardware ATA e ponte x86-32 aprovadas. A guarda de execução host foi verificada (argv0 idêntico, mas uname do host disponível: exit100 antes de acessar arquivos).

## Marco 40: pwrite64, readv e writev de arquivos (01/01/2027)

pwrite64(18) reutiliza o motor de escrita temporária sob execução atômica CPL0, restaura posição original mesmo em falha e recusa offset negativo. Em O_APPEND segue a semântica Linux de escrever no fim apesar do offset passado, sem atualizar a posição do descritor. readv(19) de arquivos regulares e writev(20) de temporários aceitam até 16 iovecs/4096 bytes totais, validam integralmente a tabela e todos os buffers (RW em readv, R em writev) antes da cópia; cache supervisor evita releitura da tabela que possa ser sobrescrita por um buffer de saída. Metadados do cache são zerados entre VMs. readv distribui até EOF, writev até capacidade, atualizam posição apenas pelos bytes efetivamente transferidos; O_APPEND atômico no kernel sem preempção em CPL0. O console writev anterior permanece, readv stdin mantém EOF; ainda sem vetores de pipes, preadv/pwritev ou descritores duplicados.

A glibc prova writev/pwrite/seek/pread/readv com vetores distintos, readv que sobrescreve o segundo iovec enquanto ainda usa sua cópia supervisor, segundo buffer inválido com EFAULT sem modificar arquivo/posição ou primeiro buffer, pwrite negativo EINVAL, append posicional sem mudar offset, escrita parcial de um byte no fim da quota, vetor vazio, readv do arquivo fixture read-only e EBADF ao escrevê-lo, limite de vetores. 211 syscalls observadas sem montagem BRFS, três pwrite64, cinco readv e seis writev (incluindo negativas), exit0; os demais testes mantidos.

Regressões finais: 161 padrão, 164 loader, 176 glibc, 166 BRFS, 181 combinado, 183 cat, 182 pthread, 184 completo, 184 ATA de prova e 185 PREEMPT+ATA. Dez confirmações hardware ATA e leitura x86-32 também aprovadas.

## Marco 41: descritores, descrições abertas e duplicação (01/01/2027)

Tabela dos oito FDs gerenciados 3–10 agora mapeia oito descrições abertas supervisor, referências separadas, posição/objeto/flags de status compartilhados por aliases; CLOEXEC reside no FD, não na descrição. fd_validar retorna descrição; novos opens buscam slot FD e descrição livre, close retira somente alias e libera descrição/posição/referência de inode ou endpoint de pipe no último close. Arquivo temporário desvinculado continua acessível enquanto houver qualquer alias da descrição; reuso após zerar. Pipes mantêm leitor/escritor vivos até último alias e EOF/HUP são coerentes. Descritores console 0–2 ainda têm representação separada sem dup, sem exec/fork de processos neste marco.

dup(32), dup2(33), dup3(292), fcntl F_DUPFD e F_DUPFD_CLOEXEC, GETFD/SETFD, GETFL/SETFL (APPEND/NONBLOCK, pipes permanecem não bloqueantes). Duplicações validam origem e limite antes de mutar destino; dup2 mesma identidade retorna o FD, dup3 mesma identidade/flags inválidas EINVAL, EMFILE preserva posição, origem inválida não fecha destino. fcntl F_DUPFD procura menor FD gerenciado disponível e retorna CLOEXEC conforme operação. A descrição é compartilhada também em lseek/read/write/pwrite/readv/writev, stat, mmap, Win64 read-only, poll e pipes; os demais perfis mantêm as validações antigas. O kernel verifica refs/mapa/CLOEXEC e descrições zerados após liberar VM.

Prova glibc: dup e aliases alternam leitura/offset comum, F_SETFD independente, APPEND via F_SETFL observado por todos, dup2 sobre outro FD, dup3 CLOEXEC, F_DUPFD e F_DUPFD_CLOEXEC, tabela cheia/EMFILE, origem/flags inválidas e identidade, unlink com FDs duplicados vivos, reuso vazio após fechar todos, pipe2 NONBLOCK+CLOEXEC e duplicação de ambos endpoints, dados após fechar originais, EOF só após fechar último writer. 290 syscalls observadas sem BRFS, oito dup, três dup2, três dup3 e 28 fcntl, exit0. Para manter trace completo, foram reservadas e validadas mais duas páginas supervisor adjacentes aos temporários (intervalo total 2 MiB–2 MiB+44 KiB, 11 páginas RAM tipo 1), trace de 384 entradas em 0x209000, RW/NX, limpo entre VMs. ASSERT kernel abaixo de 2 MiB e pool 4096 quadros preservados.

Regressões finais: 161 padrão, 164 loader, 176 glibc, 166 BRFS, 181 combinado, 183 cat, 182 pthread, 184 completo, 184 ATA de prova e 185 PREEMPT+ATA; dez confirmações hardware ATA e ponte x86-32 aprovadas.

## Marco 42: preempção de processos com espaços de endereçamento separados (01/01/2027)

`PROC_PREEMPT_LOCAL=1` acrescenta uma prova independente da glibc. Dois processos CPL3 executam código RX compartilhado, enquanto suas pilhas, dados e bases FS/TLS têm páginas físicas distintas na mesma faixa virtual. Cada IRQ0 de quantum (dois ticks PIT) salva o quadro IRETQ completo, 15 GPR, FS e FXSAVE64. O escalonador verifica o CR3 atual antes de salvar, seleciona o outro contexto e recarrega seu CR3, FS e FPU. O kernel não é preemptado. Como a pilha de entrada e tabela de contextos ficam em supervisor, o usuário não pode alterar os quadros.

Ambos os programas executam laços sem syscall/yield, com contadores em páginas privadas e padrões diferentes em registradores, pilha, TLS, SSE e DF. A saída só é liberada depois de pelo menos duas interrupções com progresso real por processo, exige que ambos retornem zero e confirma valores privados intactos. O teste verifica ausência da prova no perfil padrão; os perfis QEMU com e sem RDRAND e o perfil combinado exercitam a nova prova. Ao encerrar, restaura CR3 original, FS zero, FPU limpo e mascara IRQ0. Não é fork/exec genérico: dois contextos fixos, sem PID/wait de processo, IPC entre processos, isolamento de falhas ou escalonamento SMP. A prova de threads glibc e a edição padrão permanecem separadas.

Reproduzir: `make -C experimentos/x86_64 PROC_PREEMPT_LOCAL=1 testar`. A suíte completa do CI (`preempt-ata`) habilita ambas as provas de preempção.

Validação final: 160 confirmações no perfil isolado, 187 no combinado com as duas preempções e 10 na prova ATA/ponte. Os dez perfis sem PROC_PREEMPT_LOCAL conservaram 161/164/176/166/181/183/182/184/184/185 confirmações. O binário combinado mantém kernel_fim64 abaixo de 2 MiB.

## Marco 43: encerramento isolado em exceções CPL3 (01/01/2027)

No laboratório de dois processos, as entradas de #PF, #GP e #UD normalizam vetor, RIP, erro e CR2 (somente #PF) em supervisor. A exceção elimina o contexto de armazenamento de GPR/TLS/SSE do processo atual, registra sua saída e restaura o CR3 do outro processo em vez de retornar ao RIP inválido. Exceções em CPL0 seguem o diagnóstico/parada anterior. Os contextos ainda são slots fixos de prova, sem PID/wait/exec geral, e não abrangem todos os vetores x86.

Cinco testes reais alternam o slot que tenta ler memória de supervisor, executar OUT, executar UD2, escrever em código RX ou executar dados NX. Cada caso exige vetor, código de erro, endereço e RIP exatos; o segundo processo deve progredir depois da falha e terminar com exit0, preservando dados privados e TLS. Os dois processos já tinham sofrido preempção e avançado por pelo menos dois quanta antes da exceção. A prova normal com dois exits zero continua independente. QEMU com/sem RDRAND, perfil combinado com glibc/threads e dez provas ATA verificam as cinco falhas. Sem alteração da ISO estável.

Validação final: perfil isolado 165 confirmações; combinado 189; dez ATA/ponte. Dez regressões sem PROC_PREEMPT_LOCAL reusando builds anteriores: 158/161/173/163/178/180/179/181/181/182 confirmações, sem falhas. O ASSERT de kernel abaixo de 2 MiB continua ativo.

## Marco 44: memória supervisor e imports Win64 flexíveis (01/01/2027)

A tabela de 4096 quadros reservados usada nas provas de pressão/rollback passou da BSS do kernel para 0x20b000–0x213000 (32 KiB). O mapa Multiboot deve conter RAM tipo 1 para todo o intervalo 0x200000–0x213000 (19 páginas), sem sobreposição reservada. A tabela é zerada somente depois de copiar o módulo de boot e marcar PDE supervisor RW/NX; pool de 4096 quadros continua separado. O ASSERT de kernel abaixo de 2 MiB permanece. O perfil máximo terminou em 0x1f78c0, recuperando espaço para evoluir o núcleo. Um sexto cenário de exceção real confirma PF ao ler scratch no CPL3 e retomada do sobrevivente com exit0.

O interpretador PE32+ aceita 1–9 imports distintos suportados de KERNEL32.dll, por nome e em qualquer ordem/subconjunto (não apenas conjuntos fixos de 2, 4, 8). Validação de terminadores, IAT/ILT disjuntas, estado não vinculado, RO/NX da IAT, shim RX, limites e publicação transacional permanece. Testes de host incluem subconjuntos não prefixados de 1, 3 e 5 e ordem inversa de nove, duplicatas, import desconhecido, ordinal, regiões sobrepostas, tamanho excedido e terminadores incorretos. Ainda exige um descritor de DLL e não carrega DLLs externas.

Nona API Win64, GetFileSizeEx: lê o tamanho através de handle opaco regular validado e grava LARGE_INTEGER em buffer RW válido, sem mudar a posição do arquivo. A prova PE real consulta antes/depois da leitura, compara tamanho ao conteúdo RAMFS/BRFS, rejeita handle inválido/fechado, ponteiro nulo e IAT RO, sem alterar resultado prévio em falha. Código de saída 43, 34/35 syscalls, IAT RO/NX, todos 4096 quadros recuperados. Nenhuma escrita persistente ou acesso ao host.

Validação final: 168 confirmações isolado, 192 combinado, 10 ATA/ponte. Dez regressões padrão/loader/glibc/BRFS/combinado/cat/pthread/tudo/ATA/PREEMPT+ATA: 164/167/179/169/184/186/185/187/187/188. Todos exit0.

## Marco 45: eventfd2 Linux, semáforo e poll (01/01/2027)

eventfd2(290) cria descritor anônimo não bloqueante, aceita EFD_NONBLOCK (obrigatório neste recorte), EFD_CLOEXEC e EFD_SEMAPHORE. Contador unsigned 64 bits por descrição aberta, não por número de FD, com limite UINT64_MAX-1. read aceita buffer de ao menos 8 bytes e retorna exatamente oito, zerando contador ou decrementando um no modo semáforo; write exige exatamente oito bytes, rejeita UINT64_MAX e sinaliza EAGAIN no overflow/saturação. EFAULT validado antes de copiar/mutar, zero escreve sem aumentar. F_GETFL/F_GETFD, dup, último close, fstat anônimo modo 0600 e lseek ESPIPE. poll retorna POLLIN se contador >0 e POLLOUT se não saturado. Nenhum bloqueio em CPL0; versão bloqueante retorna ENOSYS. Ainda não há epoll, eventfd por readv/writev ou espera bloqueante.

Programa ELF genuíno glibc usa eventfd/eventfd_read/eventfd_write e prova contadores independentes, semáforo, aliases compartilhados, flags, poll atualizando estado, tamanho e overflow, ponteiro supervisor recusado sem perda, leitura maior que oito, lseek/flags bloqueantes recusados, oito descritores simultâneos, EMFILE, reuso limpo. Deixa dois aliases de contador não zero abertos para validar limpeza automática no exit. Toda a tabela e modo semáforo devem zerar no final. Operação inteiramente em RAM supervisor e sem acesso a host/disco.

Validação final: 350 syscalls glibc (RAMFS), perfil máximo 192 confirmações e dez ATA/ponte; dez regressões 164/167/179/169/184/186/185/187/187/188, todos exit0.

## Marco 46: epoll Linux com prontidão por nível (01/01/2027)

epoll_create1(291), epoll_ctl(233) ADD/MOD/DEL e epoll_wait(232) com timeout zero e 1–8 eventos por chamada. Cada descrição epoll tem até oito registros supervisor, indexados pelo par número de FD/descrição aberta; aliases epoll compartilham registros e cursor circular. A espera copia struct epoll_event packed (12 bytes) somente após validar toda saída; eventos IN/OUT e ERR/HUP incondicionais sobre pipes/eventfd refletem estado real, com rotação ao limitar maxevents. Fechar o último alias do alvo remove suas inscrições em todos os epolls; fechar último alias epoll limpa registros e cursor. Um FD reutilizado com outra descrição não herda inscrição antiga. Arquivo regular retorna EPERM; nesting, ET, ONESHOT, timeout positivo/bloqueante, epoll_pwait e sockets estão fora do recorte.

Prova ELF glibc real: criação CLOEXEC, registro, alteração e remoção com dados de 64 bits, EEXIST/ENOENT/EPERM/EINVAL/ENOSYS/EFAULT, dois alvos prontos e cursor justo com maxevents=1, pipe HUP e ERR, evento após read/write, MOD inválido preserva estado, registro original permanece vivo após close com alias, duas inscrições da mesma descrição por FDs distintos, reuso do número FD com descrição nova, eliminação no último close, tabela/cursor zerados. Trace passa de 384 a 512 syscalls usando as mesmas duas páginas supervisor 0x209000–0x20b000, sem ampliar reserva ou invadir scratch.

Validação final: 415 syscalls glibc no perfil máximo sem montagem; 192 confirmações completas, 10 ATA/ponte, dez regressões 164/167/179/169/184/186/185/187/187/188, todos exit0.

## Marco 47: VirtualAlloc e VirtualFree Win64 (01/01/2027)

Até 11 imports suportados por nome de KERNEL32.dll em qualquer subconjunto/ordem; VirtualAlloc e VirtualFree via shim RX próprio e syscalls privadas do perfil PE26. O alocador usa oito slots de 64 KiB alinhados no espaço mmap do processo, com páginas de 4 KiB zero-inicializadas e grupo original rastreado em supervisor. VirtualAlloc aceita endereço NULL, tamanho 1–65536, MEM_RESERVE|MEM_COMMIT e PAGE_READONLY/PAGE_READWRITE (RWX/execução recusadas). MAP_FIXED_NOREPLACE impede sobreposição e rollback original do kernel protege falta de RAM. VirtualFree exige endereço base exato, tamanho 0, MEM_RELEASE, e confere grupo original de todas as páginas antes de liberar. Não contempla reserva sem commit, MEM_DECOMMIT, endereço escolhido pelo usuário, VirtualProtect, GetLastError ou DLLs externas.

Prova PE real: duas páginas RW zeradas/escritas, slot RO separado e ReadFile não pode escrever nele, flags/tamanho/bases inválidos recusados, liberação exata, double-free recusado, reuso com bytes zerados, oito slots simultâneos e nona reserva recusada, retorno dos sete RW e RO restante recolhido no ExitProcess. Após recolher a VM, o kernel verifica 4096 quadros livres e IAT RO/NX, limpando a tabela de alocação. Prova host de imports flexíveis 1–11, negativos e IAT transacional. Sem escrita em discos reais.

Validação final: PE 61/62 syscalls conforme RAMFS/BRFS, primeiro perfil isolado 168 confirmações, perfil máximo 192, dez ATA/ponte. Dez regressões 164/167/179/169/184/186/185/187/187/188, todos exit0. Kernel máximo em 0x1f9d10, ASSERT abaixo de 2 MiB.

## Marco 48: timerfd Linux no relógio monotônico (01/01/2027)

timerfd_create(283), timerfd_settime(286) e timerfd_gettime(287) em CLOCK_MONOTONIC real do PIT, com TFD_NONBLOCK obrigatório e CLOEXEC opcional. Por descrição aberta, prazo, período e contagem pendente privativos em supervisor. Resolução de 10 ms, arredondamento conservador, limite de sete dias, prazo relativo ou TFD_TIMER_ABSTIME. Atualização preguiçosa calcula expirações acumuladas por divisão sem laço, inclusive timer periódico, e satura contador no overflow. read >=8 devolve exatamente 8 e limpa pendência; sem vencimento EAGAIN. Poll/epoll prontos com POLLIN; fstat anônimo, dup, último close, F_GETFL e flags não bloqueantes. Não há CLOCK_REALTIME, CANCEL_ON_SET nem leitura bloqueante nesta etapa.

A prova glibc arma one-shot e observa epoll/poll antes/depois do prazo real, confirma uma expiração, EFAULT preserva pendência, programa periódico acumula pelo menos quatro, gettime e intervalos, disarm, ABS monotônico, old_value/new_value sobrepostos, ponteiros inválidos sem alterar timer, aliases e limpeza de inscrições no último close. Todos os buffers são validados antes de publicação. Sem acesso a relógio/dispositivos do host além do RTC e PIT emulados.

Validação final: 456 syscalls glibc, perfil máximo 192 confirmações, dez ATA/ponte e dez regressões 164/167/179/169/184/186/185/187/187/188, todos exit0.

## Marco 49: espera finita real em poll/epoll Linux (01/01/2027)

poll(7) e epoll_wait(232) agora aceitam timeout 0 (consulta imediata) ou 1–10000 ms quando o runtime está em modo de processo sem threads adicionais. Prazos usam PIT de 100 Hz, arredondamento conservador e HLT entre IRQs, em vez de laço CPU-bound. A cada tick, reavaliam prontidão de pipe/eventfd/timerfd e retornam cedo se houver evento, ou zero após prazo. O kernel não preempta em CPL0; espera com threads ativas ou indefinida retorna ENOSYS para não congelar pares. epoll_pwait(281) aceita somente máscara NULL; máscara temporária não implementada. Saída validada integralmente antes de dormir, sem alterar páginas enquanto a VM não executa.

Prova glibc genuína mede CLOCK_MONOTONIC: timeout de 30 ms sem evento não retorna cedo; timerfd de 70 ms acorda poll, epoll_wait e epoll_pwait antes de timeout longo de 1500 ms; dados de evento e contador de expiração exatos. Máscara não nula recusada. Todos recursos e quadros devolvidos. Sem suporte geral a bloqueio com múltiplas threads ou sinais remotos.

Validação final: 482 syscalls glibc, perfil máximo 192 confirmações, dez ATA/ponte; dez regressões 164/167/179/169/184/186/185/187/187/188, todos exit0. Manual embutido atualizado e compilado na ISO; exemplos P do manual passaram.

## Marco 52: executáveis externos reais a partir de BRFS3 (01/01/2027)

O perfil de laboratório `EXEC_BRFS_LOCAL=1 BRFS_LOCAL=1` busca arquivos pelo resolvedor VFS no volume BRFS3 somente leitura, e usa seus bytes (endereços físicos supervisor RO/NX) como entrada dos planners ELF/PE. Não embute os dois executáveis na ISO: o teste compila fontes próprios separados e grava os arquivos em imagem descartável. A execução automática permanece restrita à fixture explicitamente marcada por /programas/furya-exec-prova.txt com conteúdo FURYA-EXEC64-FIXTURE-ONLY. Um volume montado com os executáveis, mas marcador incorreto, não executa nada; o modo padrão sem flag também não. O usuário não deve usar essa prova como método de rodar arquivos de um disco pessoal.

ELF64 externo estático (sem PT_INTERP/DYNAMIC) recebe imagem privada RX/RW/NX, dados/BSS e pilha Linux; escreve via syscall e exit0. PE32+ externo usa subconjunto não prefixado de três imports (ExitProcess, WriteFile, GetStdHandle), DIR64, IAT RO/NX e shim RX, ABI Microsoft x64, exit0. Os dois marcadores de saída não aparecem no kernel.bin e surgem só após carregar o volume. ELF truncado e PE truncado são recusados sem criar VM, 4096 quadros permanecem livres. A prova verifica geração atual e fallback antigo do BRFS, RAM insuficiente/corrupção/capacidade incompatível e ausência de execução no caso de marcador incorreto; imagem byte a byte preservada. Ainda não é launcher x64 interativo nem execução geral de binários Linux/Windows. No GitHub Actions perfil preempt-ata inclui este opt-in.

Validação final: perfil completo com arquivos externos 197 confirmações, dez ATA/ponte. Dez regressões em cópia experimental idêntica sem EXEC_BRFS_LOCAL: 167/170/182/172/187/189/188/190/190/191, exit0. Manual F9 atualizado e exemplos verificados.

## Marco 53: PCI e DMA de rede RTL8139 x64 (01/01/2027)

RTL64_LOCAL=1 inclui um driver freestanding ligado ao kernel x64. Enumeração PCI barramento 0/funções presentes, ID 10ec:8139, classe Ethernet e BAR I/O validado; comando PCI E/S e bus mastering verificado. Quatro páginas supervisor (0x213000–0x217000) são reservadas via mapa Multiboot, op 9 do gerenciador de quadros; disjuntas dos módulos, kernel, pool de usuário e scratch. A região RX de 8192 bytes inclui margem até TX no offset 12288; I/O por portas, IMR zero, TX de 60 bytes e RX circular com FCS desconsiderado no comprimento entregue. A prova ARP valida cabeçalho Ethernet/ARP, endereços 10.0.2.15 e gateway 10.0.2.2, MAC unicast e destino; prazo PIT 200 ticks, até 32 quadros. Ao terminar, desabilita RX/TX, reseta e restaura comando PCI; reset falho deixa bus mastering desligado. Sem placa, nenhuma DMA. QEMU com rede user restrict=on, sem tráfego externo ou dados pessoais. Não é pilha IP, DHCP/TCP ou navegador x64.

Na edição estável x86-32 foi reservada margem física RX adicional 16+1514+4 bytes, mantendo anel lógico 8192, e a limpeza dos buffers ocorre só após reset. Reproduzir: make testar-rede; make -C experimentos/x86_64 RTL64_LOCAL=1 testar. CI preempt-ata inclui RTL64_LOCAL=1. As provas permanecem sem disco físico.

Validação final: perfil máximo 200 confirmações, 10 ATA/ponte, dez regressões 165/168/180/170/185/187/186/188/188/189; driver estável 35 confirmações, DHCP, UDP/TFTP, ARP, ICMP, TCP/HTTP e recuperação de link, zero erros do driver. Manual F9 incorporado à ISO e 12 exemplos verificados. Kernel x64 termina em 0x1fcde1 (abaixo de 2 MiB).

## Marco 57: DHCPv4, ARP e ICMP via RTL8139 x64

O driver de prova envia DISCOVER/REQUEST (UDP 68→67) e valida OFFER/ACK 67→68 com comprimento IP/UDP, checksum, fragmentação recusada, xid, MAC, BOOTP, magic cookie, opções delimitadas/sem duplicação, servidor virtual 10.0.2.2, máscara /24 e lease. O parâmetro router pode ser omitido pela rede QEMU restrita; quando fornecido deve corresponder ao gateway fixo da fixture. IP concedido usado no ARP e ping ICMP de 12 bytes, nonce e checksum confirmados. Quatro slots TSD circulares, buffer TX físico único reutilizado após retorno da posse, 32 quadros RX no máximo e prazos por PIT. Captura PCAP temporária valida DORA 1/2/3/5, ARP 1/2 e ICMP 8/0; sem tráfego externo. Driver parado e resetado ao terminar. Não é ainda uma pilha IP residente nem navegação x64. Prova isolada e perfil máximo 201 confirmações + dez ATA.

## Marco 58: socketpair AF_UNIX e multiplexação Linux

Syscall53 aceita STREAM|NONBLOCK, CLOEXEC opcional e protocolo zero. Um par de descrição aberta, duas filas privadas de 4 KiB em 0x217000–0x219000 supervisor RW/NX, op10 valida seis páginas incluindo trace relocado 0x219000–0x21d000 (1024 entradas de números/retornos). Alocação transacional pré-valida saída de 8 bytes e dois FDs, EFAULT/EMFILE sem publicação parcial. read/write cruzam o índice circular, stream parcial, fila vazia EAGAIN ou EOF, peer fechado EPIPE sem SIGPIPE. fstat S_IFSOCK, F_GETFL RDWR/NONBLOCK, F_SETFL não remove NONBLOCK, dup compartilha a descrição; última referência limpa a própria fila, bytes do peer continuam. Poll e epoll por nível, HUP e EOF. Prova glibc real confirma dados, guardas, wrap, aliases, EFAULT, fechamento, reuso e zero final. Nenhum AF_INET/Unix pathname, bind/listen/accept/connect ou direitos enviados. Prova máximo 202 confirmações + dez ATA.

## Marco 59: décima segunda API KERNEL32, VirtualProtect

O planner PE aceita 1–12 imports por nome distintos e relocação de IAT RO/NX para página shim RX. VirtualProtect (shim+576) escolhe proteção PAGE_READONLY=2 ou PAGE_READWRITE=4, nunca executável. Intervalo de bytes arredondado, grupo VirtualAlloc privado único, páginas alocadas e PTEs presentes U/NX coerentes com frames; valida DWORD antigo RW fora das páginas alvo antes de chamar mprotect. Publica proteção antiga da primeira página apenas após sucesso; erros não alteram páginas nem saída. Prova PE real muda segunda página RW→RO→RW, ReadFile RO recusado sem avançar arquivo e dados permanecem; cruzamento de grupo, RWX, ponteiro supervisor e saída sobreposta recusados. 68/69 syscalls PE (RAMFS/BRFS), 12 imports + DIR64, IAT intacta, 4096 quadros devolvidos. Perfil máximo 203 confirmações + dez ATA.

## Marco 60: send/recv/peek/shutdown no socketpair privado

Syscalls 44/45 (sendto/recvfrom) apenas para descrição socket AF_UNIX já ligada: destino/origem NULL, envio MSG_DONTWAIT/NOSIGNAL e recepção MSG_DONTWAIT/PEEK. PEEK mantém início/tamanho da fila, EFAULT não consome bytes. Syscall48 shutdown RD/WR/RDWR mantém fila recebida legível, EOF após drenagem; escrituras fechadas EPIPE sem SIGPIPE. Estado por lado, RDHUP=0x2000 via poll/epoll; EOF, HUP e POLLOUT coerentes com disponibilidade/erro imediato. Glibc real prova ida/volta, peek, shutdown WR, metade reversa ainda operante, shutdown RD com bytes pendentes e negativas. Sem socket IP, SCM_RIGHTS, sendmsg/recvmsg, sinais SIGPIPE ou bloqueio geral. Perfil isolado glibc exit0.

Validação final combinada: 541 chamadas da glibc real, 203 confirmações no perfil x64 máximo, dez ATA/ponte, dez regressões 167/170/182/172/187/189/188/190/190/191, todas exit0. Manual 217 capítulos (14 exemplos verificados), ISO reconstruída. Kernel máximo termina em 0x1ffde1, ASSERT de 2 MiB preservado; antes de crescer novamente, deslocar buffers supervisor explicitamente validados. O driver de rede de prova continua desligado após testes e os sockets UNIX não são sockets IP.

## Marco 62: margem de código com memória supervisor validada

O máximo anterior terminava em 0x1ffde1. Op11 reserva 0x21d000–0x225000 (8 páginas de RAM tipo 1) depois da área socketpair/trace: pipe 4 KiB, snapshot de teste 4 KiB e tabela de 3072 frames do loader amplo 24 KiB. Módulo de boot copiado antes de zerar; PDE supervisor RW/NX preservada, fora do pool e dos endereços de usuário. O fechamento final do pipe limpa a página e o recolhimento da imagem limpa snapshot e todos os slots. Não alteramos ASSERT 2 MiB. Prova máxima scratch 201 confirmações e dez ATA, tamanho reduzido a 0x1f70a2.

## Marco 63: UDP/TFTP real da fixture virtual x64

O driver de prova após DHCP/ARP/ICMP envia RRQ UDP ao gateway 10.0.2.2:69, porta local 49152. Validação do IPv4 sem fragmentação, checksum IP/UDP quando presente, MAC e endereços extremos, UDP comprimento, TFTP opcode DATA e bloco 1, texto fixo da prova. Envia ACK ao porto UDP do servidor, espera devolver posse TX antes de resetar. PCAP sintética confirma DORA, ARP, ICMP, TFTP RRQ/DATA/ACK. QEMU user restrict=on com diretório temporário contendo prova64.txt; sem leitura de arquivos pessoais, transferência externa ou gravação pelo guest. Ainda não há socket UDP de usuário nem driver residente.

Validação final dos marcos 62/63: perfil máximo real 204 confirmações, dez ATA/ponte, dez regressões de reserva 171/174/186/176/191/193/192/194/194/195. Kernel máximo termina em 0x1f70a2; margem de 36.7 KiB até 2 MiB com ASSERT preservado. Captura real QEMU restrita validou DORA/ARP/ICMP e UDP TFTP RRQ/DATA/ACK. Manual 220 capítulos, ISO reconstruída.

## Marco 66: socket AF_INET UDP real de ring3, gateway virtual restrito

NET64_LOCAL=1 (requer RTL64_LOCAL=1 e GLIBC_LOCAL=1 MODULO_LIBC=1) mantém contexto RTL8139 ativo após prova interna, com DMA supervisor e quatro TSD; novo dispatch C freestanding (init, send, recv, close) recebe apenas requisição em buffer supervisor. Driver valida assinatura CPUID TCG antes de PCI; caso sem NIC ou plataforma não autorizada, nenhuma DMA. syscall41 abre um FD AF_INET DGRAM/NONBLOCK, CLOEXEC opcional e protocolo 0/17. Um socket por vez, porta local 49153..49215 rotativa. sendto/recvfrom reais em 44/45, IPv4 10.0.2.2:69 ou porta de resposta aprendida no TFTP, payload máximo 512, checksums, MAC, IP, sem fragmentos, endpoints e tamanhos validados; valida PTE de origem/destino e sockaddr antes de cópia. Sem destino público; EACCES fora da fixture e ENETDOWN sem NIC. Sem bind/connect generalizados, socket TCP ou TLS. Fstat/flags e aliases via tabela FD. Prova glibc real usa socket para segunda transferência TFTP capturada; sem placa falha segura. Ao final, placa resetada e DMA zerado; falha fatal também fecha quando ativo.

## Marco 67: multiplexação de datagrama UDP e isolamento TCG

Cache RX supervisor independente do buffer TX, um datagrama até 512 bytes: poll/epoll consultam prontidão sem perder conteúdo; recvfrom só consome após validar ponteiros, EFAULT preserva cache. POLLOUT baseado na posse real do TSD, POLLERR quando driver falha, POLLIN enquanto há cache. Espera finita PIT existente. Último close apaga cache, porta de origem e estado; porta local rotaciona. Driver RTC/PIT limitado à fixture; encerramento usa espera limitada por iterações antes de reset, sem depender de IRQ quando mascarada. Prova sem placa, com placa QEMU TCG e com assinatura hipervisor escondida (-hypervisor): última não produz nenhum pacote no PCAP. No caso normal, duas sessões RRQ/DATA/ACK (driver interno e aplicação glibc ring3) verificadas por captura, incluindo poll, epoll, EFAULT preservação, destino proibido e saída. CI preempt-ata inclui NET64_LOCAL=1. Não confundir socket de prova com Internet completa ou Chromium.

Validação final: perfil máximo 210 confirmações, 10 ATA/ponte, 543 syscalls glibc na prova padrão sem NIC; duas transferências TFTP observadas com NIC (uma da aplicação AF_INET ring3), poll/epoll reais e EFAULT preservando datagrama. NIC com assinatura TCG escondida gerou PCAP vazio. Dez regressões x64 sem NET 168/171/183/173/188/190/189/191/191/192, todas exit0; kernel máximo termina 0x1f84c2, abaixo de 2 MiB. Manual 224 capítulos e ISO atualizados.

## Marco 69: múltiplos sockets UDP na rede virtual

Quatro slots UDP privados, porta local rotativa sem colisão entre ativos, peer aprendido e buffer de um datagrama separados. Driver entrega qualquer datagrama válido para porta local de laboratório, kernel encamina pelo slot/peer, mesmo quando consulta de poll é em outro FD; cache cheio preserva primeira mensagem. FD alias mantém slot e último close apaga somente estado próprio. Prova glibc real três transferências TFTP, duas simultâneas, consulta o segundo primeiro, valida ambos DATA e ACK separados, PCAP confirma portas 49153/49154/49155. Sem AF_INET público/bind/connect geral.

## Marco 70: relógio de boot, prazo DHCP e limite de sockets

net_ticks64 cresce pelo IRQ0 e não reinicia com runtime Linux. Prazo de lease até 86400s, saturação de soma; checado no serviço de envio/recepção/prontidão e abertura. Em expiração desativa e reseta DMA, ENETDOWN. Injeção explícita da expiração apenas no teste final comprova esse caminho. Sem renovação DHCP automática ainda. Glibc confirma quatro slots, quinto EMFILE, alias impede reuso até último close. QEMU restrito, nenhuma comunicação pública.

## Marco 71: TCP/HTTP virtual nativo do driver

TCP64_LOCAL=1 opt-in requer NET64_LOCAL. ARP do servidor fixture 10.0.2.100, MAC do gateway já validado também aceito em retorno Slirp; handshake SYN/SYN-ACK/ACK em TCP8080, checksum pseudoheader, cabeçalho/segmento/portas/seq/ack validados; envia GET HTTP/1.0, compara resposta completa à fixture e reconstrói sequência; ACK de dados e FIN do servidor, FIN cliente e ACK final. Rejeita RST, inválidos, limita quadros e prazos PIT; sem retransmissão genérica/congestion control/TLS neste recorte. Servidor cmd Python stdio pelo guestfwd QEMU restrict=on, resposta separada em cabeçalho/corpo, sem socket público. PCAP comprova ambos FIN, handshake/GET/resposta. TCP é prova interna, não socket TCP de usuário ainda; driver residente UDP continua operante em seguida. CI preempt-ata opt-in TCP64_LOCAL=1.

Validação integrada: 213 confirmações no perfil máximo x64 com RTL/UDP/TCP, 10 ATA/ponte e dez perfis regressivos 168/171/183/173/188/190/189/191/191/192, todos exit0. Captura confirma TCP fixture e três sessões TFTP ring3. Manual técnico capítulos 226–228, configuração CI atualizada.

## Marco 74: TCP de aplicação glibc x64 restrito à fixture

FD_TCP64 e máquina de estados no driver supervisor permitem socket(AF_INET, SOCK_STREAM|SOCK_NONBLOCK[|SOCK_CLOEXEC], 0/6), connect (42) somente 10.0.2.100:8080, EINPROGRESS e SO_ERROR (55), read/write, send/recv (44/45), MSG_PEEK, poll/epoll e RDHUP. RX 1024 bytes, TX até 512, janela remota, um envio pendente e prazos finitos; checksum/porta/MAC/seq/ack validados, EOF após FIN, shutdown(SHUT_WR) envia FIN e EPIPE ao enviar novamente; último close limpa. FD compartilha estado por dup, EFAULT antes de cópia, fstat S_IFSOCK. Somente uma conexão TCP por vez; exclusão mútua com UDP para não disputar DMA, portas TCP 49216..49231. Ausência de NIC/TCG bloqueia DMA e socket ENETDOWN, PCAP vazio sem assinatura; servidor QEMU restrict=on somente stdio. Captura confirma duas conexões HTTP (driver 49160 e ring3 49216), SYN/SYN-ACK/GET/resposta/FIN. Sem retransmissão geral, conexão pública, DNS, TLS, listen ou Chromium. Validação integrada: 216 confirmações no perfil máximo e kernel fim 0x1fc15a (abaixo 2 MiB), 10 ATA/ponte e dez perfis x64 regressivos 168/171/183/173/188/190/189/191/191/192, todos exit0. Manual231 e CI preempt-ata.

## Marcos 77/78: demultiplexação e retransmissão TCP limitada

TCP e UDP coexistem: driver processa os dois protocolos ao consultar RX, usa fila UDP por slot/porta registrada, 4*520 bytes, preserva primeiro e limpa no close. TCP tem uma conexão; polling cruzado no glibc e PCAP confirmam 4 transferências TFTP de ring3, inclusive uma durante TCP. Retransmissão stop-and-wait conserva segmento e sequência, até3 tentativas com intervalos crescentes 25/50/100 ticks e prazo máximo200 (FIN100), ETIMEDOUT na expiração. TCP64_RETRY_LOCAL=1 injeta descarte do primeiro SYN antes DMA e marcador confirma temporizador enviando o pacote real; PCAP confirma recuperação. Nenhuma perda injetada no perfil normal. Não representa TCP de uso geral, controle de congestionamento completo, DNS público ou TLS. Provas isoladas normal e com perda aprovadas, UDP isolado sem TCP também.

## Marco 80: pool supervisor fora da imagem de kernel

Op12 reserva 0x225000..227000 como RAM tipo1, duas páginas supervisor RW/NX, sem sobreposição. Após copiar módulo e verificar PDE, limpa pool; estado até4000 bytes, req TX/RX 520 cada e cache UDP 2080, NASM/ABI verifica offsets. Final limpa e verifica 8192 bytes, NIC ausente e TCG oculto seguros. Kernel máximo integrado 0x1fb07a, recupera margem em relação a 0x1fcc4a. Perfil máximo integrado 222 confirmações + 10 ATA/ponte; dez perfis regressivos 169/172/184/174/189/191/190/192/192/193, todos exit0. UDP sem TCP aprovado em prova isolada. Manual 234/235/237, CI opt-in de retransmissão.

## Marcos 81/83/84: relógio Win64, renovação DHCP e códigos de erro

GetTickCount64, QPC e QPF usam contador PIT monotônico geral (100 Hz, 10ms/tick, sem resolução inventada); QPC/QPF validam 8 bytes RW. GetLastError/SetLastError têm DWORD privado da execução PE26, zerado na entrada e final, sucessos preservam, falhas de arquivo/memória/relógio/escrita mapeiam códigos Win64 2/4/5/6/8/87/123/487/998 nos caminhos implementados. Não é TLS per-thread ou API Win32 geral. Planner 17 imports distintos, shim RX, IAT RO/NX; PE real 92/93 chamadas, status43 e recuperação de quadros, mutações de import recusadas. DHCP renovação T1 ociosa antes de abrir socket, REQUEST unicast com ciaddr IP concedido, sem opções50/54, ACK mesmo IP/XID/MAC e lease válida, atualização monotônica, erro preserva concessão até expiração; sem rebind/renovação ativa. PCAP confirma REQUEST/ACK real depois DORA, perfil UDP sem TCP passa. Perfil máximo integrado: 228 confirmações +10 ATA/ponte; dez perfis regressivos 173/176/188/178/193/195/194/196/196/197, todos exit0; kernel fim0x1fc07e. Manual238/240/241.

## Marco 93: DNS virtual sobre TCP

DNS64_LOCAL=1 exige TCP64_LOCAL=1, opt-in. Destinos autorizados no driver/kernel: fixture 10.0.2.100 porta8080 e porta53 somente com DNS. O servidor de prova é Python stdio via guestfwd QEMU restrict=on. glibc real ring3 abre nova conexão após HTTP, valida resposta DNS A a consulta demo.furya.test com ID/pergunta e resposta comprimida, FIN. PCAP verifica SYN, consulta, resposta e FIN. Perfil máximo experimental 232 confirmações +10 ATA/ponte; perfil TCP sem DNS 211 confirmações, isolados passaram. Sem resolução geral getaddrinfo, DNS público ou TLS.

## Marcos 96/97: metadados de sockets e tempo Win64

getsockopt SO_TYPE/DOMAIN/PROTOCOL/ERROR com AF_UNIX e IPv4; getname/getpeername, sockaddr truncado, PTEs e len conferidos, TCP state via op20 com porta/IP DHCP reais. UDP tem porta reservada antes do envio, getpeername sem connect ENOTCONN; sem bind público. GetSystemTimeAsFileTime UTC RTC+PIT e Sleep0..2000 ms, 19 imports próprios, LastError preservado nos sucessos/998/1117/87 nas falhas selecionadas. PE real106/107 syscalls, IAT RO/NX, status43 e 4096 quadros. Perfil máximo experimental 235 confirmações +10 ATA, padrão178; DNS/PCAP e rede restrita. Manual251/252.

Validação integrada 93–97: 235 confirmações no perfil máximo +10 ATA/ponte, kernel fim 0x1fe07e abaixo de 2 MiB. Nove perfis regressivos padrão175, loader181, glibc193, BRFS183, combinado198, cat200, pthread199, tudo201, ATA211 incluindo hardware, todos exit0.

## Marcos 104/105: metadados VFS e identificação do sistema

statx syscall332 com metadados comuns a fstat/newfstatat, flags e máscara verificados, cópia256 RW; retorna máscara0x71f, campos não suportados sem flags, inode/modo/tamanho/links reais do VFS privado, temporário aberto após unlink com nlink0. getcwd syscall79 raiz virtual "/", sem chdir. uname63 devolve FuryaOS/x86_64, sem fingir Linux; getrlimit97/prlimit302 consultas STACK, NOFILE11 e CORE0, sem set. glibc prova real com EFAULT/ERANGE/máscara reservada, diferenças explícitas. Perfis experimentais padrão178, máximo236 +10 ATA/ponte aprovados; manual260. Não declara ABI Linux completa.

Validação integrada 104–106: 233 confirmações x64 no perfil máximo +10 ATA/ponte (243 linhas OK em build incremental; três provas PT_INTERP de geração de fixture já estavam em cache). Nove perfis regressivos 175/178/191/180/196/198/197/199/209, todos exit0. Fim da imagem 0x1ff07e, abaixo de 2 MiB; a margem restante exige novos pools supervisor antes de ampliar o kernel.

## Marco 108: realocação de buffers supervisor VFS/PIE

Reserva op13 0x227000–0x22c000, cinco páginas RAM tipo1 sem sobreposição; caminhos VFS (incluindo Win64) e rename separados, PIE mutável 12KiB com limite checado antes de cópia. Limpa após módulo boot/PDE validada e confirma zero de todo pool ao fim. Host rejeita mapa parcial/reservado; QEMU valida PDE RW/NX supervisor, mantém provas ELF/PE, glibc e rede restrita. Kernel máximo 0x1faa06 (antes 0x1ff07e). 236 confirmações x64 e10 ATA em laboratório, padrão181. Manual262. Ainda não suporta Linux ou Windows completos.

Validação integrada 108–110: 236 confirmações x64 +10 ATA/ponte; nove perfis regressivos laboratoriais 181/184/197/186/202/204/203/205/215 (ATA inclui 10 provas), todos exit0. Kernel máximo 0x1faa06.

## Marcos 111/112: tempo/topologia Linux e informação Win64

Linux clock_getres, gettimeofday, time, getcpu e sched_getaffinity: PIT100Hz/RTC UTC, todos ponteiros validados antes de cópia, CPU0 do laboratório, máscara real8 bytes, sem setaffinity. Glibc genuína provou comparações e erros. Win64 GetSystemInfo/GetNativeSystemInfo, 21 imports próprios: 48 bytes validados, página4KiB, gran64KiB do alocador real, faixa virtual, CPU1/máscara1 e CPUID. LastError preservado ou998. Perfil máximo experimentado244 OK +10 ATA; kernel0x1fba06; padrão incremental182. Manual265/266. APIs ainda restritas, não compat geral.

## Marco 117: timeouts timespec em poll/epoll

ppoll271 e epoll_pwait2(441) reutilizam espera de PIT, prazo0..10s, máscara/infinito não suportados. ppoll bruto atualiza restante, epoll preserva timespec. Glibc203 provas, perfil máximo245+10 ATA, kernel0x1fba06. Manual271.

## Marcos 120/122/123/124: cwd, Win64, UDP e margem x64

Diretório de trabalho por ID de VFS privada, chdir/fchdir/getcwd canônico inclusive aliases e BRFS; Win64 GetFileType e GetCurrentThreadId (23 imports próprios), handles reais e LastError. UDP PEEK/TRUNC e endereço truncado, cache/epoll e TFTP real virtual verificam comportamento. Pool supervisor ampliado para plano PT_INTERP e tabela de relocações. Manual274/276/277/278. Escopo restrito QEMU, sem prometer Chromium, rede pública ou compatibilidade total.

Validação dos marcos 120–124 em laboratório: 252 confirmações x64 no máximo, 10 ATA/ponte, fim 0x1fc4d6; modelo PE 23 imports, cwd BRFS e UDP PEEK/TRUNC demonstrados.

Validação integrada 111–126: 249 confirmações no perfil máximo AMD64 incremental +10 ATA/ponte (259 linhas OK), suite exit0; laboratório limpo 252+10 ATA, nove perfis 190/193/209/195/214/216/215/217/227 (este último inclui hardware), todos exit0. Fim máximo 0x1fc4d6.

## Marcos 127/128/131/132: PCI, relógios, acesso VFS e residência

BFS PCI AMD64 até256 barramentos já definidos pelo firmware, porta/TCG e DMA restritos; prova ponte barramento1. CLOCK_MONOTONIC_RAW/COARSE e CLOCK_BOOTTIME via PIT10ms (sem alta resolução ou suspensão). access/faccessat/faccessat2 com permissões coerentes do VFS, AT_EMPTY_PATH no cwd e descritores, flags restritas. mincore informa residência no pool privado (incl PROT_NONE); madvise dicas e DONTNEED apenas anônimo, mapa bitmap atualizado após commit, valida intervalo inteiro, protege thread viva, preserva cópia de arquivo, PTE e quota. Provas glibc209 e máximo255, 10 ATA e 29 ponte isoladas, fim0x1fc556. Manual281/282/285/286. Não representa ABI Linux completa, Chromium nem TLS público.

## Marcos 129/133: DNS e RX estáveis

Consulta DNS sem publicação parcial, TC só após pergunta, conjunto A/CNAME contraditório recusado, TTL mínimo, 200 mil pacotes fuzz/mutados. RX RTL8139: estado/CRC/runt/capacidade, anel8KiB, contagem Voltas RX; host 81.920 casos RX e 64 TX, QEMU ponte 12 HTTP, três voltas, zero erro; regressão rede35. Manual283/287.

Validação integrada 127–134: 252 confirmações AMD64 no perfil máximo incremental e 10 ATA (262 total), exit0; laboratório limpo 255+10 ATA e 29 ponte. Imagem máxima 0x1fc556.

## Marcos 135/137/138: ioctl, console Unicode e margem AMD64

FIONREAD em arquivos, pipes, socketpair, UDP/TCP virtual sem consumo; FIONBIO compartilha flags da descrição, modo bloqueante ainda restrito. WriteConsoleW acrescenta 24º import próprio, converte UTF-16 validado para UTF-8 serial, sem saída parcial por surrogate inválido; PE26 preserva IAT RO/NX e DIR64. Seis páginas supervisor de tabelas mmap no pool13 páginas, zeragem verificada antes da limpeza final. Perfil máximo laboratório263 +10 ATA, 29 ponte; fim0x1f8556, economia24.576 bytes. Manual289/291/292. Não é console Win32 completo, driver real, Chromium nem ioctl geral.

## Marco 136: renovação T1 estável

DHCP i386 REQUEST unicast em T1 (opção58 válida ou metade), mesmo IPv4, ciaddr e MAC/IP do gateway virtual, timeout conserva lease, NAK válido reinicia descoberta. Testes host100 mil prazos, QEMU42 confirmações, PCAP duas renovações sem opções50/54; ajuda125 comandos e 63 elegíveis, 14 em SD/FHD. Manual290.

## Marcos 140/142/143: statfs e mremap reais em VFS/memória

statfs/fstatfs com magic específico e quota RAM temporária 8×4KiB; snapshot BRFS RO, catálogo fixo sem capacidade alocável. Mremap anônimo uniforme grupo completo, cresce/encolhe/move MAYMOVE, reserva antes da publicação, PTE W^X e proteção de thread viva; ENOMEM preserva origem e vizinho em prova de pressão física. Glibc223, máximo268 +10 ATA, 29 ponte, fim0x1f9556. Manual293/295. Não é VFS Linux geral, sem mapa de arquivo mremap, FIXED ou armazenamento de host.

## Marco 145: entrada PS/2 estável

Paridade/timeout descartam bytes, pacote parcial expira e sincroniza; Pause não cria Ctrl fictício, CapsLock não alterna no repeat. ACK auxiliar e RESEND limitado, roda preservada. Host100 mil pacotes, QEMU52 provas mouse/desktop/IDE/configuração. Manual297.

Validação integrada 135–145: laboratório AMD64 na árvore principal 265 confirmações +10 ATA (275), árvore de fontes isolada idêntica 268 +10 ATA (278), ambas exit0. Testes estáveis i386 em árvore equivalente byte a byte: 478; focos rede42/entrada19/ajuda8 na principal. Imagem máxima do laboratório 0x1f9556.

## Marcos 148/149/151: entropia, sincronização VFS e caminhos Unicode PE

getrandom318 retorna prefixo até4096 bytes RDRAND, com EAGAIN/ENOSYS e sem fabricar entropia. fsync/fdatasync/syncfs são síncronos em RAM, não promessa de durabilidade nem flush ATA. CreateFileW Win64 25º import traduz UTF-16 válido para caminho UTF-8 limitado e read-only, com alias sintético real e validação de traversal/ponteiro. Manual299/300/302; não é TLS, Win32, Linux completo nem execução Chromium.

- Marco154: syscall sysinfo99 entrega pool privado de memória, tempo e tarefas vivas reais no laboratório AMD64, com campos não medidos zerados. Prova glibc/pthread real; não equivale a detecção completa de recursos Linux/Chrome.

- Marco156: getresuid/getresgid/getgroups coerentes com auxv e identidade virtual 1000, sem grupos suplementares ou escalada; validação integral dos destinos. Glibc genuína confirma alias e erros. Não cria isolamento de multiusuário completo nem prova execução de Chrome.


Marco161: stat/lstat diretos reutilizam newfstatat e VFS canônico; UID/GID1000 nos objetos privados e descritores, sistema RO0. statx nlink DWORD (não contamina UID) para temporário desvinculado com FD vivo; testes glibc reais incluindo fronteira PROT_NONE e trace5/3. Sem symlinks ou ABI Linux completa. Manual310.


Marco164: Win64 GetFileInformationByHandle (26 imports, 27 relocações totais, shim RX), identidade de arquivo e tamanho do VFS, atributos RO e timestamp desconhecido zerado. Validação RW integral, handle fechado, alias e RAM/BRFS. Manual312; não é Win32 geral.

Marco166: i386 FIN TCP contraditório não confirma envio nem muda janela; sobreposição conflitante do prefixo já lido não publica novo dado; prova wrap32 e retransmissão. Manual314. Mantém recorte HTTP de pedido único, sem TLS implementado internamente.


Marco168: preadv/pwritev no ABI Linux AMD64, reutiliza motor vetorial validado, posição compartilhada preservada mesmo com erro e O_APPEND. Sem preadv2/pwritev2, sem I/O host. Manual315.

Marco169: ATA PIO i386 IDENTIFY obrigatório antes de dados/FLUSH, LBA28 e setor lógico512 apenas; unidade incompatível não recebe comandos de dados. Cache por unidade sem hotplug. Manual316.


Marco172: VirtualQuery Win64 para a arena explícita VirtualAlloc de8 slots64KiB; região COMMIT/FREE, proteção original e atual a partir de grupos/PTEs, buffer íntegro e IAT protegida. Manual318. Não é compatibilidade Win32 geral.

Marco173: driver RTL8139 i386 distingue submissão, TOK local, falha, pendência e interrupção de reset. Prova host + QEMU restrito; TOK não indica entrega remota. Manual319.


Marco176: openat2 Linux AMD64, struct open_how validada integralmente, flags conhecidas, modo privado e resolve NO_MAGICLINKS/NO_SYMLINKS (VFS sem symlinks). 14 syscalls glibc, falha sem criação parcial; não implementa todas as políticas resolve Linux. Manual321.

Marco177: RTL8139 i386, desativa bus mastering antes de programar endereços, confirma reset/readback/MAC antes de permitir DMA e RX/TX. Driver de laboratório QEMU, sem garantia de hardware real. Manual322.

Marco180: preadv2/pwritev2 AMD64 (327/328) restritos a flags0 e arquivo regular, offset -1 avança posição compartilhada; explícito preserva posição. RWF_* recusado, sem I/O real fora do VFS. Manual324. Marco181: Ethernet de origem unicast válida e destino local/broadcast antes dos protocolos, IPv4 TTL/flag reservada verificados. Manual325. Nenhuma mudança na disponibilidade de Chromium/TLS.

Marco184: testes de vetores v2 cobrem transferência parcial, ENOSPC, EOF, zero, FD inválido e contagem limite. Marco185: comprimentos IPv4 validados em plano transacional, filtros de endereço permanecem. Manual327/328; não adiciona compatibilidade de TLS/Chromium nem fragmentação IPv4.

Marcos188/189: reforço de espera PIO AMD64 e teste EIO real; plano UDP IPv4 na edição i386, comprimento/pseudoheader validados antes de DHCP/DNS/TFTP. Manual330–331. Não implica TLS/Chromium, permanência de limites de rede e VFS.

Marcos192/193: pwritev2 RWF_APPEND por chamada para VFS RAM AMD64, preservação de flags da descrição e prova glibc; parser DHCP TLV transacional da edição i386, rejeita truncamentos, duplicatas e overload não implementado. Manual333–334. Não disponibiliza TLS ou Chromium.

Marco200: RWF_NOAPPEND Linux AMD64 e semântica de flags de leitura, DNS LDH por rótulo wire, interpretador ELF64 aceita LOAD vazio validado sem criar página. Manual335–338; inclui scratch PIE ampliado e validado. Compatibilidade incremental; não disponibiliza Chromium/TLS.

Marcos201/202: VFS multiarch Debian, reserva de segmentos mmap privados com guardas além do EOF e validação de mprotect/mincore/MAP_FIXED, libc Debian 2.41 executada no guest AMD64. Manual339–340. O preflight de host e a prova guest verificam aliases e biblioteca real; não amplia suporte a sandbox Chromium, TLS ou backend gráfico.

Marcos204/205: recorte GetFileAttributesW Win64 (28 imports próprios), TCP i386 valida framing e MSS antes de publicar estado e segmenta transmissão/retransmissão. Manual341–342. A edição AMD64 permanece separada e não ganhou TLS/Chromium.

Marco206: reserva supervisor de 12 KiB para planos de carregamento ELF/PE e BRFS, validada antes do uso e limpa ao fim; redução da BSS preserva limite de boot. Manual343. Não expande suporte a Chromium/TLS.

- Marco207: TCP64 anuncia MSS512 nos SYN e respeita MSS remoto válido e janela na quantidade escrita pela ABI Linux. Opções malformadas são rejeitadas antes de alterar estado. Ainda limitado a uma conexão nas fixtures HTTP/DNS restritas; não fornece TLS, rede pública segura ou compatibilidade com Chromium.

- Marco208: reforço independente do leitor i386 Furya Web: status/campos HTTP validados, CRLF limitado, rejeição de duplicatas e trailers ambíguos; resultado publicado apenas após validação, benchmark parser host. Não confundir com sandbox multiprocesso, TLS nativo ou execução de Chromium.

- Marco209: prazo total do gateway de leitura (até 9 s, worker descartável), HTTP 504 sem conteúdo parcial. Isolamento de duração e envelope limitado, não sandbox de renderer, TLS nativo ou compatibilidade Chromium.

- Marco210: GetFileAttributesA Win64, 29 imports próprios, ASCII absoluto no namespace protegido, consulta sem descritor. Mantém GetFileAttributesW Unicode. Implementação limitada à prova do perfil PE26, não é execução geral de apps Windows nem Chromium.

Marco212: GNU cat original também instalado e executado a partir dos bytes BRFS3 no laboratório AMD64, com autorização exata contra a referência do build e glibc já validada. Manifesto e matriz em docs/CATALOGO_PROGRAMAS.md; não equivale a instalador genérico, PT_INTERP arbitrário ou execução do Chromium.
