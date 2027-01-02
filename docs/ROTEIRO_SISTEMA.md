# Furya OS — kernel, compatibilidade e organização do armazenamento

Direção aprovada por Pedro em 01/01/2027: evoluir o kernel primeiro, viabilizar Linux e Windows progressivamente, organizar o sistema de arquivos com uma identidade própria em português. Furya AI fica para depois.

## Critérios de lançamento para uso diário (02/01/2027)

O instalador de distribuição, sua ISO final e a landing page ficam **adiados** até cumprir os critérios abaixo. As ISOs atuais são artefatos de desenvolvimento para QEMU, não uma recomendação de instalação em hardware real.

| Área | Critério verificável |
| --- | --- |
| Núcleo e drivers | Inicialização repetível, proteção de memória/processos, testes de concorrência, encerramento, persistência, recuperação e regressões em perfis documentados. Registrar hardware efetivamente testado. |
| Internet | DNS, TCP, TLS com validação de certificado e horário, navegação real com HTML/CSS/JavaScript, isolamento de conteúdo não confiável e tratamento de falhas. HTTP de laboratório não comprova navegador de uso diário. |
| Compatibilidade | Matriz de aplicativos Linux e Windows realmente executados, versões, arquitetura, dependências, operações aprovadas e limitações; não inferir compatibilidade universal a partir de fixtures. |
| Interface | Desktop responsivo, mouse e teclado fluidos, navegação, configurações persistentes, acessibilidade básica e desligamento previsível; validar fluxos completos com capturas reais. |
| Armazenamento | Separar sistema protegido, aplicativos e dados do usuário, preservar permissões, testar atualização interrompida, recuperação e restauração em volumes descartáveis. |
| Qualidade | Regressões automatizadas aprovadas, cenários de uso prolongado, falhas conhecidas documentadas e revisão de segurança antes de recomendar uso real. |

Depois dessa aceitação, implementar instalador gráfico com identificação inequívoca do disco, confirmação de operações destrutivas, preservação de dados e recuperação/rollback. Empacotar ISO híbrida verificável (SHA-256) e testar a opção UEFI por cópia dos arquivos de inicialização (EFI/BOOT/BOOTX64.EFI e dependências) e imagem para mídia FAT32/partição EFI, sem ferramenta especial de gravação quando o firmware permitir. Validar tamanho máximo de arquivo FAT32, Secure Boot e firmware/BIOS legado; documentar quando mídia especialmente preparada for indispensável. Copiar apenas uma ISO não garante boot. Exercitar instalação, atualização e recuperação em QEMU com discos descartáveis; jamais gravar disco físico sem autorização específica. Só então preparar landing page com identidade Furya, imagens do sistema executando, requisitos reais, documentação, download verificável e limitações; domínio e publicação dependem de decisão posterior do Pedro. Nenhum serviço pago adicional.

## Hierarquia nativa proposta

Nomes internos previsíveis, minúsculos, sem espaços ou acentos; o explorador exibe rótulos em português.

| Raiz | Responsabilidade |
| --- | --- |
| /sistema | Núcleo, bibliotecas, drivers, serviços e recursos do sistema; protegido, atualização controlada. |
| /programas | Aplicativos instalados, manifestos e recursos, separados dos arquivos que produzem. |
| /usuarios | Uma pasta por conta, com documentos, imagens, projetos, downloads, dados e preferências privados. |
| /dados | Dados de serviços compartilhados e armazenamento de aplicações do sistema, com proprietário explícito. |
| /config | Configuração global, validada e com padrão seguro. Preferências pessoais ficam em /usuarios. |
| /temporarios | Dados descartáveis por sessão ou prazo, limpeza controlada. Nunca documentos pessoais. |
| /volumes | Pontos de montagem identificáveis para mídia, rede e discos virtuais, sem misturar com o sistema. |
| /compat | Visões isoladas Linux e Windows, quando requeridas. Não duplicar arquivos ou expor o host. |

O explorador deve apresentar primeiro documentos, programas e volumes, não uma lista de diretórios técnicos. Dentro de cada conta, categorias personalizáveis e busca por nome, tipo, data e origem; favoritos, histórico local e lixeira só depois de regras de propriedade e recuperação bem definidas.

## Implementação inicial (Marco 16)

No laboratório x64 a árvore acima já é navegável por openat/getdents64/stat, com objetos reais do ramfs: biblioteca em /sistema/bibliotecas, documento de prova em /usuarios/sessao/documentos e outros diretórios vazios, aliases de inode para /lib64, /usr/lib64 e caminhos legados. A listagem da raiz nativa não mostra aliases. O namespace é integralmente somente leitura, rejeita escape acima da raiz, travessia de arquivo como diretório e escrita. Não representa contas reais ou montagens persistentes, nem modifica o volume do usuário. O caminho /compat/windows está preparado como diretório virtual vazio, não indica compatibilidade Win64.

## Windows x64: prova inicial (Marco 17)

O parser PE32+ AMD64 e DIR64 do laboratório já mapeia e executa um EXE próprio em ring 3, com BSS, chamada Microsoft x64 de cinco argumentos, shadow space, PTEs R/RX/RW e limpeza de 4096 quadros. Saída pela syscall de teste Linux; sem imports Win32 efetivos, PEB/TEB, DLL ou programas comerciais. A visão /compat/windows ainda está reservada. Próximo: módulos próprios e IAT/ILT validados, API de saída e identidade do processo, depois integração VFS, nunca DLL proprietária distribuída.

## Compatibilidade e migração

- O BRFS estável atualmente usa /apps, /dados-apps, /dados-elf, /dados-win, /dados-p e configurações /furya-*.txt. **Não mover nem apagar dados existentes.** Primeiro criar uma resolução VFS de aliases, com testes sobre discos temporários e revisão de caminhos reservados. A organização está implementada inicialmente como VFS read-only no laboratório x64 (Marco 16); o BRFS e explorador estáveis ainda não foram migrados.
- A hierarquia Linux virtual (por exemplo /lib64, /usr/lib64, /etc, /proc, /tmp e /home) deve existir como visão de compatibilidade, não como segunda cópia do armazenamento. A unidade C: e DLLs em Windows devem igualmente ser resolvidas em uma visão por processo.
- Montagens e aliases precisam prevenir .. fora do escopo, travessia por links, alteração de diretórios protegidos e vazamento entre contas/processos. Definir semântica de nomes, maiúsculas/minúsculas e permissões por VFS; não copiar regras de um sistema para outro de forma implícita.
- Migração futura: inventário/manifesto, verificação de capacidade, cópias e hashes em volume temporário, operação transacional recuperável, manter aliases compatíveis e só alterar o volume do usuário com autorização explícita. Não modificar dados/disco.img no desenvolvimento.

## Primeiro volume persistente no kernel x64 (Marco 19)

BRFS3 já é lido por ATA PIO, validado banco a banco e montado em /volumes/brfs no perfil opt-in, com nomes de até 63 bytes, diretórios, inodes e descritores Linux somente leitura. Após escrever e sincronizar uma imagem temporária pelo Furya x86-32, o x64 leu o mesmo volume, pela organização /volumes/brfs/usuarios/sessao/documentos, comprovando hash do disco inalterado. Leitura de banco anterior quando o novo falha, proteção supervisor RO/NX e #PF de usuário testados. Não houve alteração no disco pessoal, nem migração automática, nem suporte de gravação no x64. Próximo: imports Win64 e, em seguida, transações BRFS/VFS em volume temporário antes de qualquer migração de dados reais.

## Usabilidade do sistema estável (01/01/2027)

Cursor independente do quadro composto no x86-32, restauração parcial do framebuffer, regiões de realce registradas e coleta atômica de bordas PS/2. Ver [medição e testes do mouse](FLUIDEZ_MOUSE.md). O BRSH já tem catálogo único de 125 comandos internos em 12 categorias, com índice, filtro por grupo, sintaxe, aliases e colunas compatíveis com janela de 420 px. Marco 18 já comprova malloc/calloc/realloc/free com glibc genuína e expansão brk de até 1 MiB, incluindo rollback real e proteção RW/NX. Próximos: VFS com armazenamento persistente testado em volume temporário e compatibilidade Win64 incremental.

## Ordem de engenharia

1. **Kernel x64 e Linux:** ELF real com glibc já foi comprovado no Marco 15. Expandir memória/heap, processos/threads, TLS, futex, sinais, descritores e VFS; testes com executáveis genuínos, falhas e limpeza de recursos. Depois rede/TLS e gráficos com isolamento.
2. **VFS e sistema de arquivos:** interface única para ramfs, BRFS e montagens; namespaces por processo, permissões, paths canônicos, aliases e testes de persistência/recuperação. A partir dela aplicar a hierarquia nativa no explorador e terminal mantendo o legado.
3. **Windows:** Furya estável tem PE32 educacional com realocações HIGHLOW e 25 APIs Win32 próprias, sem DLLs externas. Preservar essa implementação. No laboratório x64, implementar parser PE32+ validado, mapeamento e relocação DIR64, ABI Microsoft x64, tabela de imports e módulos próprios, TLS/heap/arquivos por VFS e chamadas observadas de programas de referência. Testar via toolchain disponível e QEMU com isolamento; não distribuir DLLs proprietárias nem prometer execução de programas Windows arbitrários.
4. **Navegador:** content_shell headless com HTML/CSS/JS offline, depois backend gráfico/Ozone, HTTPS nativo, processos e sandbox ativo; somente então chamar Chromium nativo de funcional.
5. **Assistente nativo Furya AI:** depois do núcleo e segurança, avaliar login oficial com ChatGPT para projetos open-source ou API, sem chaves expostas no guest. Não é prioridade atual.

Cada etapa exige provas de execução, regressões, limites claros e checkpoint no GitHub. Não confundir compatibilidade de um fixture com suporte completo a um sistema operacional.

## Windows x64: primeira resolução real de imports (Marco 20)

PE32+ ligado por GNU ld com import de KERNEL32.dll: GetCurrentProcessId e ExitProcess. O kernel resolve somente esses nomes para funções próprias RX, valida integralmente ILT/IAT e grava endereços no carregamento, deixando a IAT RO/NX. O aplicativo chama as duas APIs pela ABI Microsoft x64, verifica identidade e preservação de registradores, finaliza com código 37. A prova negativa tenta escrever na IAT e recebe #PF real, sem modificar o conteúdo; 4096 quadros devolvidos em ambos os casos. Não há DLL Windows instalada, exceções Win32, PEB/TEB ou execução genérica. Próximo: integrar RAM de módulo libc e volume BRFS, então ampliar operações de arquivo/compatibilidade de forma testada.

## Linux e armazenamento na mesma sessão (Marco 21)

O perfil combinado preserva a libc em 32–40 MiB e monta BRFS3 em 40–48 MiB, com reservas e testes de isolamento independentes. Um ELF ligado à glibc genuína já abre, consulta, lê e lista diretórios persistentes pela VFS nativa /volumes/brfs, incluindo dados escritos pela edição de 32 bits em disco virtual descartável. A ausência de volume ou RAM para montagem não impede o runtime Linux. O volume continua somente leitura; não há migração de dados reais. Próxima etapa: aprofundar a compatibilidade Linux com ABI de sincronização/threads ou VFS transacional, e ampliar APIs Win64 próprias sem pôr em risco a edição estável.

## Windows x64: saída de console (Marco 22)

Além de identidade e finalização de processo, um PE64 real usa GetStdHandle e WriteFile para saída serial de laboratório. O kernel valida os buffers e contagem de escrita antes de emitir bytes, recusa handles inválidos, escrita excessiva, ponteiros supervisor/RO/nulos, sobreposição e I/O assíncrono. IAT RO/NX e módulo RX; os oito casos de erro e operação vazia não emitem bytes indevidos. Ainda não há DLL externa, acesso a arquivos Windows, interface gráfica Win32 ou GetLastError. Próximo: compatibilidade Linux com utilitário genuíno, depois operações de arquivos e sincronização.

## Compatibilidade Linux com utilitário externo (Marco 23)

O cat genuíno do Nobara (GNU coreutils 9.10) executa sem recompilar no perfil x64 opt-in, usando ld.so/libc reais. Lê documento do namespace nativo do ramfs ou do volume persistente BRFS3; o mesmo utilitário fornece a saída de referência no host. A VFS ganhou ciclo de vida de descritores padrão, fstat, fcntl limitado e fadvise para arquivos de leitura. Sem redistribuir o executável original nem as bibliotecas. Sem gravação no BRFS e sem modificar dados pessoais. Próximo: fundação de threads concorrentes e sincronização reais.

## Concorrência real inicial do kernel x64 (Marco 24)

Duas threads no mesmo processo com clone Linux AMD64, pilha e TLS FS próprios, gettid distinto, troca cooperativa sched_yield, FPU/SSE e registradores preservados. Compartilham CR3, memória, descritores e posição de arquivo; exit da filha não encerra o pai, clear_child_tid é individual. A prova recupera 4096 quadros e rejeita flags, stack, TLS e excesso de threads. Ainda sem futex, preempção ou pthread real. Próxima etapa: espera/despertar futex cooperativos e pilhas dinâmicas protegidas.

## Sincronização de threads (Marco 25)

WAIT/WAKE futex reais no mesmo processo: a thread bloqueia e cede o executor, WAKE a torna runnable, clear_child_tid no encerramento da filha acorda o pai. Prova seis trocas, dois bloqueios e dois despertares, mantém contextos e 4096 quadros. Sem futex temporizado/multiprocesso ou pthread geral. Próximo: clone3 com pilha dinâmica guardada e recusa de alterações de memória de thread viva.

## Pilhas dinâmicas protegidas (Marco 26)

Clone3 no perfil x64 com estrutura Linux real, stack dinâmica de 8 KiB e guard não presente de 4 KiB, TLS e TIDs validados antes de publicação. A VFS permanece compartilhada; o kernel recusa mmap FIXED, munmap ou mprotect sobre guard/stack vivos, libera após exit e futex join. Prova de duas trocas, clear_child_tid, negativas e recuperação de 4096 quadros. Ainda não é pthread completo. Próximo: runtime pthread genuíno e regras de memória para stacks maiores.

## Primeira prova pthread Linux genuína (Marco 27)

A glibc real já cria e junta uma thread pelo kernel Furya x64, com stack de 64 KiB, TLS C independente, retorno da rotina e memória compartilhada. As alocações mmap são identificadas, permitindo proteger stack/guard/TLS vivos sem bloquear alocações adjacentes. Reuso, robust list, sinais/cancelamento e preempção ainda precisam de implementação. É compatibilidade demonstrada por esse programa específico, não suporte a qualquer programa Linux.

## Reuso de threads (Marco 28)

Três criações e joins genuínos sequenciais no mesmo processo, TIDs diferentes, TLS reinicializado, contexto da filha apagado no exit e região liberada após o join. Máximo de duas simultâneas, 64 criações por perfil de prova. Próximo: leitura Win64 pela VFS protegida e evolução de sinais/preempção.

## Leitura Win64 pela árvore nativa (Marco 29)

A unidade virtual C:\ é uma visão do namespace Furya, não duplica arquivos. PE64 próprio de oito imports abre arquivo regular somente leitura, lê, consulta/muda posição, fecha e confere erros. Ramfs e BRFS3 persistente usam os mesmos descritores internos Linux/Win64; nenhuma escrita, truncamento ou caminho de escape é permitido. Ainda sem Unicode, dispositivos, DLL externa e aplicativos Windows genéricos. Próximo: transações BRFS3 em volume de teste e persistência recuperável.

## Transações recuperáveis do BRFS3 (Marco 30)

Motor de commit alterna bancos validando payload antes da escrita, grava cabeçalho invalidado, dados e cabeçalho definitivo com sincronizações; mantém banco ativo intacto. Cria arquivos/pastas, substitui, remove pasta vazia/arquivo e renomeia subárvores, com paths UTF-8 canônicos. Teste injetado de 33 quedas recupera somente árvores completas. Banco produzido em imagem descartável é legível pelas edições x86-32 e x64. O perfil ATA normal ainda não grava; próximo teste hardware exclusivamente em volume sintético marcado.

## Persistência ATA comprovada em laboratório (Marco 31)

A transação BRFS3 agora tem uma prova de WRITE/FLUSH ATA PIO de verdade no kernel x64, em disco descartável de geometria, marcador e conteúdo exatos, sem escrita geral. Commit confirmado g9 lido pelo Furya x86-32 e pelos runtimes do x64. Interrupções antes do payload e antes da publicação preservam g8; marcador/fixture/RAM insuficiente recusam gravação, imagem íntegra. Próximo: permissões, ciclo de vida de descritores e escrita VFS controlada, mantendo a edição normal somente leitura enquanto não validada.

## Concorrência de quatro slots (Marco 32)

O x64 passa a executar três filhas simultaneamente no mesmo processo com round-robin cooperativo, futex wake de múltiplos waiters e barreira pthread genuína; cada stack/guard/TLS protegida separadamente. A quarta filha concorrente é recusada de forma transacional, e os slots finalizados têm seus contextos e identificadores limpos. Ainda sem escalonamento preemptivo ou compatibilidade pthread geral.

## Esperas com prazos reais (Marco 33)

Futex WAIT relativo e WAIT_BITSET absoluto em monotônico/realtime: o kernel mantém deadlines por thread e, sem outra runnable, aguarda os ticks PIT. A glibc executa pthread_cond_timedwait real, mede 40 ms e retorna ETIMEDOUT nos dois relógios. Wake antes do prazo e limpeza do deadline testados. Ainda sem preempção, sinais ou pthread geral; próximo clock_nanosleep cooperativo.

## Sono cooperativo (Marco 34)

A glibc usa clock_nanosleep real e nanosleep relativo; a thread dorme até o prazo sem bloquear outra runnable, ou o kernel aguarda PIT quando não há trabalho disponível. Prova com duas filhas, uma dorme por 60 ms enquanto a outra progride e termina; relógio monotônico absoluto de 30 ms na principal e timespec inválido rejeitado. Ainda sem interrupção por sinais, preempção ou suporte pthread universal.

## Preempção de usuário pelo PIT (Marco 35)

Perfil x64 de laboratório opcional alterna tarefas em execução pelo IRQ0, com fatia aproximada de 20 ms. Salva o quadro real de interrupção, todos os registradores gerais, flags, FS/TLS, FPU/SSE, limites da pilha e clear_child_tid; nunca preempta o kernel. Prova glibc com duas filhas e principal CPU-bound que dependem de progresso mútuo, sem yield/sleep e com padrões distintos de registradores, flags DF e SSE. O perfil normal continua cooperativo. Próximo: máscaras de sinais reais e entrega segura, processos/IPC e VFS gravável controlada.

## Máscaras Linux por thread (Marco 36)

rt_sigprocmask mantém 64 bits de máscara por slot, com BLOCK/UNBLOCK/SETMASK, herança no clone, SIGKILL/SIGSTOP nunca bloqueáveis, validação integral de buffers e limpeza no exit. A glibc executa pthread_sigmask real, três criações verificam herança e mudanças isoladas; a prova preemptiva também mantém máscaras distintas. Registro de handlers e entrega de sinais continuam pendentes.

## Primeira entrega de sinal ao usuário (Marco 37)

Ações clássicas do Linux, envio ao próprio TID, pendência coalescida e máscara do handler funcionam no laboratório x64; a glibc executa sigaction/raise/sigpending e retorna pelo restorer genuíno. Contexto salvo em supervisor e restaurado no rt_sigreturn, incluindo GPR, FS, SSE, DF, máscara e red zone preservada. Sem siginfo/ucontext, sinal assíncrono a outra thread, ação padrão fatal, altstack ou cancelamento. Próximo: espaço temporário gravável isolado na VFS e posteriormente entrega inter-thread.

## Temporários privados graváveis (Marco 38)

A árvore nativa mantém /temporarios como diretório canônico (alias Linux oculto /tmp). Cada processo de laboratório x64 pode criar oito arquivos de 4 KiB em RAM supervisor, nomes UTF-8, leitura/escrita/append/truncamento/seek/stat e mapeamento privado. Arquivos do sistema e BRFS continuam read-only; conteúdo temporário desaparece ao liberar a VM. Próximo: unlink/rename e operações de tamanho/IO, sem permitir escrita persistente geral até concluir permissões.

## Ciclo de vida de temporários (Marco 39)

Renomear e excluir nomes preserva o inode enquanto houver FD aberto; substituição mantém FD do destino antigo válido com nlink=0 e libera o slot no último close. Truncamento por caminho/descritor zera a extensão ou dados removidos, sem mudar posição dos FDs. Operações somente em /temporarios, BRFS e sistema continuam read-only. Próximo: I/O posicional/vetorial e descritores duplicados.

## I/O vetorial e posicional (Marco 40)

pwrite64 respeita acesso e preserva posição do descritor; readv em arquivos regulares e writev em temporários usam até 16 vetores/4096 bytes por chamada. Captura tabela supervisor e valida todos os buffers antes de copiar, inclusive quando a leitura sobrescreve a própria tabela de iovec. Preserva posição e dados em erro, append e escrita parcial; BRFS continua somente leitura. Próximo: descritores duplicados e descrição aberta compartilhada, depois processos independentes.

## Descrições abertas compartilhadas (Marco 41)

FDs de laboratório 3–10 mapeiam descrições abertas independentes, que guardam inode/posição/status e referências. dup/dup2/dup3 e fcntl F_DUPFD compartilham posição/status, CLOEXEC é por FD, último close libera inode desvinculado ou endpoint de pipe. Console 0–2 ainda tem representação própria sem duplicação; exec ainda pendente. Próximo: processos independentes e IPC.

## Identidade FANG e CI/CD (01/01/2027)

Edição estável x86-32 com a nova identidade FANG: emblema vetorial original, máscara angular em prata fria, olhos/ponta verde ácido, carvão, diagonais discretas e contraste alto. Boot, desktop, janela, ícones e paleta Furya foram atualizados; Nebula/Âmbar e preferências persistentes preservados, sem mudar coordenadas de controles. Capturas reais Full HD em assets/furya-desktop.png. Tests de marca (pixels), tema, Web FHD e mouse aprovados; cursor independente mediana 4,4 ms no teste QMP FHD. GitHub Actions automatiza suíte rápida e oferece matriz completa manual; asserção antiga de AJUDA atualizada para o catálogo organizado, integração local aprovada.

## Processos com CR3 privados e preempção (Marco 42)

Laboratório opt-in executa simultaneamente dois processos CPL3 CPU-bound, alternados pelo PIT, com pilhas, dados, FS/TLS e SSE privados. Exige dois avanços comprovados por processo; testa sem e com RDRAND, inclusive junto a glibc, threads e BRFS/ATA. Núcleo não preemptado, quadro supervisor preservado. Próximo: finalização isolada de processos com exceções de usuário, IDs/estado/IPC e criação de espaços dinâmicos; ainda não é fork/exec geral.

## Isolamento de exceções de aplicações (Marco 43)

PF supervisor, GP por I/O, UD2, escrita RO e execução NX terminam apenas o processo de laboratório que falhou; o outro continua e retorna zero. Vetor, RIP, erro e endereço são validados em supervisor; contexto extinto é zerado. Próximo: ampliar espaço de dados supervisor validado, flexibilizar imports PE e avançar IPC/exec.

## Reserva supervisor e nona API Win64 (Marco 44)

Scratch de testes movido para 32 KiB de RAM tipo 1 validada, supervisor RW/NX, após módulo de boot; mantém limite 2 MiB do kernel e comprova PF real no CPL3. Imports PE aceitam subconjuntos 1–9 por nome; GetFileSizeEx consulta arquivo regular sem alterar cursor e recusa handle/ponteiro inválido. Próximo: eventfd2 e integração poll/epoll Linux, mais APIs Win64 e carregamento genérico.

## Notificação Linux por eventfd2 (Marco 45)

Contadores de 64 bits privados por descrição aberta com NONBLOCK, CLOEXEC e SEMAPHORE; read/write, poll, fstat, dup e último close mantêm estado coerente. Prova glibc real cobre saturação, ponteiros inválidos, EMFILE/reuso e limpeza no exit. Próximo: epoll de prontidão e depois integração com espera/escalonamento.

## Multiplexação epoll Linux (Marco 46)

Epoll de nível com tempo zero para pipes/eventfd, ADD/MOD/DEL, máscara e dados 64 bits, cursor circular, aliases/fechamento e reuso seguro de FD. Prova glibc valida EPOLLIN/OUT/ERR/HUP e negativas. Próximo: VirtualAlloc/VirtualFree Win64 e espera Linux temporizada/IPC progressiva.

## Alocação virtual Win64 (Marco 47)

VirtualAlloc/VirtualFree em oito regiões privadas de até 64 KiB, alinhamento 64 KiB, RW/NX ou RO/NX, release exato e verificação de grupo; prova de reuso, limites, proteção e recolhimento. Onze APIs Win64 no perfil PE próprio. Próximo: VirtualProtect/heap, timerfd/epoll com espera e execução de binários externos conforme ABI.

## Timerfd Linux monotônico (Marco 48)

Timer virtual por descrição aberta, relógio PIT 100 Hz, one-shot/periódico/absoluto, contagem de expirações, poll/epoll e encerramento seguro. Prova glibc valida prazos reais, alias, parâmetros e buffers inválidos. Próximo: poll/epoll com espera temporizada e carregamento de executáveis a partir do volume nativo.

## Espera finita por eventos Linux (Marco 49)

Poll/epoll usam prazo do PIT de 1–10000 ms para uma VM com uma thread, HLT entre interrupções, retornam cedo com timerfd; timeout zero continua imediato. epoll_pwait aceita máscara NULL. Prova glibc de prazo e prontidão; espera multithread/indefinida ainda indisponível. Próximo: migrar Linguagem P nativa para Assembly, e carregamento executável a partir do BRFS.

## Núcleo numérico P em Assembly (Marco 50)

ALU escalar/compostos e comparações mistas executadas por instruções x86, todos sete serviços de decimal fixo em Assembly; implementação C antiga removida do binário e mantida só como referência de teste. 400 mil operações inteiras, 450 mil comparações mistas, 25 mil pares reais em AMD64/i386; prova VM QEMU. Próximo: pilha, endereçamento, salto e despacho de bytecode em Assembly, depois lexer/frontend e serviços; sem remover módulos ainda sem equivalência.

## Compilador nativo P dentro do guest (Marco 51)

COMPILAR-P gera BRX i386 RX a partir de fonte salvo no BRFS sem compilador host; subconjunto de inicio, inteiros/lógicos, controle, texto literal e exibir. Prova editor/salvar/compilar/executar em ring3, recompilar e preservar binário em erro. Verifica pilha/fluxo, IR e limites antes de publicar. Próximo: funções/arrays do backend e migração de mecanismos VM/parser para Assembly; manter F7 e depurador.

## Arquivos ELF64 e PE32+ carregados do volume nativo (Marco 52)

VFS BRFS3 RO entrega executável externo ao loader; o teste opt-in com marcador sintético prova ELF estático, PE com três imports, ausência dos binários no kernel, recusa ELF/PE truncados, isolamento e devolução de quadros. Não executa volume sem marcador. Próximo: enumeração PCI e driver de rede x64, launcher interativo após ampliar ABI.

## Driver RTL8139 x64 e segurança dos buffers DMA (Marco 53)

PCI I/O, quatro páginas DMA supervisor, ARP virtual em QEMU restrito, caminho seguro sem placa e encerramento DMA. Driver estável recebe margem RX e limpeza após reset. Próximo: DHCP/UDP e rede x64 com descritores de usuário, além de funções escalares no compilador P nativo; preservar separação laboratório/desktop.

## Funções P compiladas para código x86 (Marco 54)

CALL/RET i386 reais, argumentos escalares, frame EBP privado e recursão limitada, saída controlada antes de ultrapassar pilha; ver manual 211. O backend valida domínios e alturas, F7 segue preservado. Próximo: migrar núcleo de pilha/endereçamento da VM para Assembly com oráculo de testes e APIs compatíveis; ampliar tipos do backend.

## Scanner e memória da VM P em Assembly (Marcos 55/56)

Sete rotinas de pilha, saltos e endereçamento validadas por oráculo e execução P; scanner ASCII de whitespace/comentários, tokens, identificadores e números migrado para Assembly em duas ABIs. F7, depurador e compilação BRX permanecem. Próximo: migrar emissão/dispatch e gramática por módulos com testes de equivalência e ampliar backend nativo (reais e agregados).

## Conectividade e IPC Linux/Windows x64 (Marcos 57–60)

DHCP DORA/ARP/ICMP real validados na rede virtual restrita, quatro TSD sequenciais e PCAP. Socketpair AF_UNIX privado, buffers supervisor, read/write/send/recv/peek/shutdown, aliases, poll/epoll RDHUP; trace 1024 entradas. Win64 VirtualProtect RO/RW NX com grupo privado, 12 APIs importadas. Próximo: driver residente e socket UDP real, política de portas e descritores de rede, evolução TCP e segurança; ampliar parser/backend P nativo. Não confundir compatibilidade de provas com Chrome/Windows/Linux completos.

## Reais P, margem de kernel e UDP virtual (Marcos 61–63)

Runtime Assembly i386 compartilhado produz reais de quatro casas em BRX nativo, funções, promoção, matemática e erros; memória supervisor realocada e limpa sem relaxar limite do kernel; transferência TFTP de um bloco validada por UDP/PCAP. Próximo: integração de driver residente e UDP socket com restrição virtual, além de mais operações do compilador P/VM em Assembly.

## Despacho e quadros P em Assembly (Marcos 64/65)

Oito opcodes de memória e saltos despachados em Assembly, quadros de chamada/retorno geridos por Assembly, limites e diagnósticos preservados e testados em duas ABIs/QEMU. Próximo: agregados, acesso de campos e despacho restante gradualmente, sem remover funcionalidades antes de paridade.

## Socket UDP IPv4 residente no x64 com poll/epoll (Marcos 66/67)

Driver RTL8139 mantém estado em QEMU TCG opt-in; app glibc ring3 usa socket(AF_INET, DGRAM), sendto, recvfrom e espera poll/epoll para TFTP virtual, buffers validados, destino restrito, sem placa/TCG falha segura. Próximo: múltiplos sockets UDP, bind/connect, roteamento e temporizador de concessão, depois TCP e TLS; preservar isolamento e não abrir rede pública por padrão.

## Agregados P nativos e TCP virtual (Marcos 68–72)

Vetores/matrizes/registros locais, cópia e parâmetro por valor escalar na saída, verificação de limites e erros controlados. UDP múltiplos sockets, cache por porta, lease expirada desliga DMA; TCP HTTP virtual interno com handshake e FIN, sem internet pública. Próximo: socket TCP de ring3 e fluxo de HTTP por aplicação; retorno agregado P e referências com validação.

- Marco 73/75: retorno agregado por valor e referências locais de um/dois níveis em BRX i386 compilados no guest, com checagem de largura, frame, escopo e limites. Manual230/232 e provas host/QEMU.
- Marco 74: conexão TCP real de aplicação glibc em CPL3, exclusivamente fixture 10.0.2.100:8080, poll/epoll, SO_ERROR, FIN/SHUT_WR, captura PCAP. Próximos: multiplexação TCP/UDP, retransmissões e depois DNS/TLS, sem alegar navegador x64 completo.

- Marcos 76/79: globais escalares e agregados privadas no BRX, refinamentos assinados e fallthrough controlado em código x86 nativo. Manual233/236, provas host e guest.
- Marcos 77/78/80: TCP+UDP multiplexados, retransmissão com prazo e perda controlada no laboratório, pool supervisor validado fora da imagem. Manual234/235/237, recuperar margem e manter separação x86-32/x64.

- Marcos 81/83/84: relógio monotônico geral, três APIs de tempo e dois serviços de código de erro Win64 (17 imports próprios), renovação DHCP ociosa e expiração segura. Manual238/240/241; evolução para Win32 completo e renovação ativa ainda pendente.

- Marcos 82/85/86/87: cadeias por handle em código de máquina, modelo Assembly, arena RW privada de 64 slots (i386 sem NX por página) alocada pelo próprio BRX e coleta conservadora, concatenação e conversões texto/inteiro/real. Manual239/242/243; ainda faltam Unicode completo, serviços e frontend em Assembly.

- Marcos 88–92: Unicode seletivo e operações P de texto; tempo e RTC por syscalls; BRX2 multipágina até32 KiB mantendo BRX1; arquivos privados via FD transacional. Manual244–247. Continuar migração do frontend e backend sem suprimir F7 antes da paridade.
- Marcos 93–95: DNS/TCP em fixture virtual, IPC P nativo entre BRX/ELF, argumentos e ambiente privados. Manual248–250. Próximos: metadados de sockets, compatibilidade de APIs, serviços P e revisão de segurança. Não anunciar Chromium, TLS público ou substituição completa da VM P.

- Marcos 96–98: metadados de sockets reais, getpeername/getsockname, tempo UTC e Sleep Win64, parser JSON P nativo de validação/contagem. Manual251–253; próximos JSON extração, IO/console, revisão de kernel e mais APIs, preservando recortes e testes.

- Marcos 99–103: JSON consulta e extração completa, GUI e entrada de console P compiladas em código real, paridade GET via gateway estável, módulos compilados no guest e validação explícita da escrita do console. Manual254–258. Próximos: Blood test/modelos, depuração nativa, conversão progressiva do frontend e reforço de compatibilidade de kernel, drivers e rede x64.

- Marcos 104–106: statx/getcwd/identidade/limites x64, Blood tests puros e relato de modelos P nativos. Manual259/260. Próximos: provedores simulados P em código real com isolamento, mais APIs de kernel e VFS, testes de drivers e melhoria da separação das edições.

- Marcos 107–110: provedores Blood em BRX sem efeitos reais, FS Unicode por bytes, UTC/IPC/args/gráficos simulados; pool supervisor VFS/PIE libera margem de imagem x64. Manual261–264. Próximos: entrada e saída de teste, frontend/depuração P e APIs de kernel/driver/compatibilidade, continuar validação isolada sem prometer Chrome.

- Marcos 111–116: Linux tempo/CPU/afinidade consultáveis, 21 imports Win64 com informações reais do sistema; scanner de cadeia/número/posição, tabela de símbolos e emissão de bytecode P migrados a Assembly dual ABI. Manual265–270. Próximos: análise de tipos/controle P e depuração, melhorar APIs de arquivos e rede, sem remover VM até paridade e sem prometer execução geral de aplicações.

- Marcos 117–119: ppoll/epoll_pwait2 via PIT, driver RTL8139 com seleção circular de quatro TSD e contenção DMA, back-buffer estático800x600 recupera margem de kernel e HD usa mapa RAM validado. Manual271–273. Próximos: continuar drivers e APIs preservando testes em QEMU e margem das duas edições.

- Marcos 120–124: cwd canônico Linux, publicação/relocalização de máquina P em Assembly, tipo de handle e TID Win64, UDP PEEK/TRUNC e pool supervisor de planos. Manual274–278. Próximos: continuar syscalls de kernel e backend P incremental com paridade, testes em ambas edições.

- Marcos 125/126: modelos ALU inteiros em Assembly real, 15 operações, erros e relocações protegidos; descoberta PCI atrás de pontes firmware com fila/bitmap associados ao driver RTL8139. Manual279/280. Manter estabilidade e evolução incremental de backend/driver.

- Validação integrada 111–126: 467 confirmações i386, 249+10 AMD64/ATA no checkout efetivo, nove perfis adicionais de laboratório, 280 capítulos e 28 exemplos verificados. Próximo: continuar rede, memória e permissões VFS, e migrar o fluxo semântico P de forma incremental. Não confundir Chrome, Linux/Windows completos ou conexão pública AMD64 com provas virtuais.

- Marcos 127–132: PCI AMD64 atrás de ponte, relógios RAW/COARSE/BOOTTIME, DNS A/CNAME transacional, registros de relocalização P em Assembly, faccessat2/cwd vazio e mincore/madvise anônimo; recortes explícitos e testes restritos. Manual281–286.
- Marcos 133/134: validação RX/CRC/capacidade e voltas de anel sob carga, operadores P e fluxo associativo ASM. Manual287/288. Próximos: memória/driver, ampliação de APIs Linux e Win64 e migração semântica do frontend P preservando F7.

- Validação integrada 127–134: 468 confirmações i386 e 252+10 AMD64/ATA, 288 capítulos técnicos e 28 exemplos. A migração P inclui agora controle associativo em Assembly, sem remover a VM F7.

- Marcos 135–138: FIONREAD/FIONBIO, renovação DHCP T1, console PE32+ UTF-16/UTF-8 real, tabelas mmap deslocadas para RAM supervisor validada (24KiB recuperados). Ajuda BRSH revisada. Manual289–292. Próximos: robustez de armazenamento, rede, APIs e migração de parser P; continuar testes separados sem anunciar Chrome ou compatibilidade geral.

- Marcos 140–145: statfs/snapshot e quota VFS, curto-circuito e laços P em Assembly, mremap transacional com rollback/stack viva, entrada PS/2 resiliente. Manual293–297; prioridades seguintes: kernel, rede/armazenamento e ABI Linux/Windows, migração semântica e depurador P com paridade.

- Marco146 (integração 135–145): 478 confirmações i386 na árvore de fontes isolada verificada por 716 hashes SHA-256; 275 AMD64/ATA na principal, 278 no laboratório, focos19/42/8 e ISO padrão/HD. Manual297 capítulos/28 exemplos. Mantém limites do VFS, rede restrita e P incremental; próxima edição reforçará teclado ABNT2 e compatibilidade.

- Marcos 147–151: teclado ABNT2 AltGr e numérico, getrandom AMD64 de até4KiB, sincronização VFS RAM apenas, atribuições P em Assembly, CreateFileW com UTF-16/UTF-8 restrito. Manual298–302, próxima etapa: regressão consolidada; manter semântica de Volumes/BRFS, estabilidade e isolamento.

- Marcos 153–155: DHCP em conexões ativas, sysinfo AMD64 real e robustez/diagnóstico ATA PIO i386. Manual303–305. Priorizar estabilidade e testar recuperação de volumes em falhas sem repetir gravações incertas; CI candidato remoto aprovado nos três jobs; master avançado para 1cf796b.

- Prova do marco155: EIO ATA real por blkdebug QEMU, banco BRFS ativo preservado byte a byte, volume protegido e remontagem recuperada.

- Marcos 156–158: identidade virtual Linux, diagnóstico de fases BRFS/recuperação incerta e entrada/conversão VM em Assembly. Manual306–308. Foco próximo: reforçar recuperação transacional, compatibilidade e migração incremental P sem perda.

- Marco160: decoder UTF-8 de fronteiras VM em Assembly, manual309; testes de truncamento e proteção de página.

- Marcos161/162: stat/lstat AMD64 e propriedade virtual coerente; leitura ATA PIO i386 transacional com buffer privado, recusa nulos e prova do driver com portas simuladas. Manual310/311. Validação integrada163: 507 confirmações i386, 288 AMD64/ATA, manual311; CI remoto após checkpoint testado.


- Marcos164–166: metadados Win64 de arquivo com IAT protegida, busca de bytes P em Assembly e validação FIN/sobreposição TCP i386 antes de publicar estado. Manual312–314. 509 confirmações i386 e 291 AMD64/ATA na suíte integrada, 72 rede restrita; preservar edições separadas e CI remoto.


- Marcos168–170: preadv/pwritev Linux com posição compartilhada preservada, IDENTIFY ATA obrigatório e recorte UTF-8 P em Assembly. Manual315–317. 510 confirmações i386 e 292 AMD64/ATA integradas; preservar validação CI remoto antes de publicar.


- Marcos172–174: VirtualQuery Win64 em arena controlada, RTL8139 recolhe TX OWN/TOK, fronteiras UTF-8 VM P em Assembly com saída transacional. Manual318–320; 512 confirmações i386 e 295 AMD64/ATA, conservar o CI remoto antes de publicar.


- Marcos176–178: openat2 Linux com validação transacional, confirmação da inicialização DMA RTL8139 i386 e substituição de cadeias P em Assembly. Manual321–323. 514 confirmações i386 e 296 AMD64/ATA, 74 rede; validar CI remoto antes de publicar.

- Marcos180–182: preadv2/pwritev2 Linux com posição corrente compartilhada e flags limitadas; filtro Ethernet/IPv4 anterior a ARP e demais protocolos; aparar_texto P em Assembly transacional e validado. Manual324–326. Integração183 validada localmente: 516 i386 +297 AMD64/ATA confirmações, 79 rede e 44 P focais; preservar CI candidato antes de publicar.

- Marcos184–186: limites adicionais da ABI Linux v2, parser IPv4 com prova exaustiva de invariantes e caixa PT-BR da VM P em Assembly. Manual327–329; integração187 validada localmente: 518 i386 +297 AMD64/ATA confirmações, preservar CI candidato antes de publicar.

- Marcos188–190: handshake e diagnóstico ATA AMD64 com EIO físico QEMU, plano UDP validado e repetir_texto P em Assembly. Manual330–332; integração191: 520 confirmações i386 e 299 AMD64 preempt-ATA; CI remoto em validação.
- Marco196: RWF_APPEND Linux AMD64 com trace ampliado e RAM validada, opções DHCP TLV com plano transacional. Manual333–334; integração AMD64 local aprovada e CI Fedora verde nos três jobs, master196 publicado 267107d. Linguagem P preservada no estado do marco191.
- Marco200: RWF_NOAPPEND por chamada, endurecimento de rótulos DNS e suporte restrito a PT_LOAD vazio no interpretador próprio. Manual335–338, scratch PIE ampliado com mapa validado; AMD64 padrão aprovado na nuvem e CI Fedora pendente.

- Marcos201/202: aliases Linux multiarch Debian na VFS e reserva mmap privada além do EOF com guardas não presentes. Manual339–340. Pela primeira vez o perfil glibc genuíno Debian 13 (2.41) passa no computador de desenvolvimento em nuvem, além da referência Fedora anterior. Manter CI Fedora como gate de publicação; expandir compatibilidade por aplicativos de referência com versões e limites registrados, sem anunciar Chrome ou compatibilidade Linux/Windows universal.

- Marcos204/205: GetFileAttributesW Win64 compartilha parser Unicode e consulta arquivo/diretório na VFS sem abrir handle; 28 imports reais. Receptor TCP i386 valida opções e respeita MSS nos segmentos e retransmissões. Manual341–342; o escopo continua x86-32 e AMD64, sem prometer outras arquiteturas, Chrome ou Win32 completo.

- Marco206: redução de 8496 bytes de BSS pelo pool validado de planos ELF/PE e BRFS, mantendo ASSERT de 2 MiB, NX e proteção de memória. Manual343; teste com volume BRFS descartável e fallback RAMFS comprova a consulta Win64. CI candidato deve passar antes de promover.

- Marco207: validação de opções TCP e negociação MSS também no AMD64, com limite por janela e MSS na escrita Linux e retransmissão; host UBSan e CI PCAP restrito. Manual344. Sem TLS ou navegador geral.

- Marco208: Furya Web rejeita status/campos com controles, metadados duplicados e trailers conflitantes; publica resposta só após validação. Busca de CRLF limitada desde o início, benchmark local isolado e testes UBSan. Manual345. Próximos: prazo absoluto de fetch, redução de memória por aba e isolamento, TLS nativo com biblioteca madura.

- Marco209: gateway de leitura usa worker descartável com orçamento único de até 9 s e watchdogs independentes, 504 em timeout e envelope limitado; testes de subprocess real sem rede e recusa de IP privado. Manual346. Próximo alternar kernel/ABI/drivers e otimização do navegador; TLS ainda no host.

- Marco210: GetFileAttributesA Win64 no recorte ASCII, 29 imports próprios e IAT RO/NX, atributos VFS sem descritor novo; provas host e guest. Manual347. Continuar estabilidade e compatibilidade operacionais antes de qualquer lançamento.

- Marco211: robustez de compilação freestanding no parser PE, sem libc externa. Próxima prioridade: catálogo de programas de referência reais e automatizados, conforme pedido de Pedro, com versão/hash, licença, instalação no volume virtual e execução verificável; separar programas já compatíveis e limitações.

- Marco212: primeiro catálogo com programa real no volume BRFS (GNU cat original). Identidade byte a byte autorizada, origem do carregamento no volume, manifesto de versão/licença/SHA-256, execução glibc ring3 e 4096 quadros recuperados; provas de conteúdo em dois bancos e recusa de adulteração. Manual349 e docs/CATALOGO_PROGRAMAS.md. Próximo ampliar utilitários reais, monitor nativo e firewall; gerenciador de pacotes e ABI geral continuam pendentes.
