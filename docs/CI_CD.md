# CI/CD do Furya OS

O GitHub Actions valida o código em um ambiente efêmero Fedora 44, próximo ao Nobara usado no desenvolvimento. Não usa dados/disco.img, discos físicos, KVM, SSH ou segredos. As VMs de teste executam com QEMU TCG e discos descartáveis.

## Quando executa

- Push e pull request: suíte rápida x86-32 (build, executáveis, BRFS3, desktop, identidade visual/temas, FD/IPC, mouse, parsers, P Assembly diferencial i386/AMD64 e integração) e dois perfis x64 (padrão e completo PREEMPT+ATA, incluindo processos com CR3 distintos e execução externa controlada por marcador em BRFS e RTL8139 DHCP/ARP/ICMP e UDP TFTP de ring3 e TCP/HTTP virtual com PCAP em QEMU restrito, socketpair Linux e VirtualProtect Win64).
- Actions → Furya OS · CI → Run workflow: opção completa executa a suíte x86-32 integral e os dez perfis x64. Os perfis ATA também verificam o disco de teste e leitura pela edição x86-32.
- Uma execução nova do mesmo evento/ref cancela a anterior, sem cancelar a suíte manual por causa de um push.

## Resultado

Cada job falha quando um teste ou build retorna código não zero. A edição x86-32 passa o arquivo ISO testado e SHA256 como artefato do job bem-sucedido; logs ficam disponíveis por sete dias. Não há deploy externo ou release automática. O laboratório x64 publica somente logs: suas ISOs com cópia da glibc/cat locais não são distribuídas.

## Reproduzir localmente

```sh
bash ferramentas/ci_furya.sh x86-32 rapida
bash ferramentas/ci_furya.sh x86-32 completa
bash ferramentas/ci_furya.sh x86-64 padrao
bash ferramentas/ci_furya.sh x86-64 preempt-ata
```

Os testes x86-32 são executados em série, pois compartilham arquivos de diagnóstico. O workflow usa permissões de leitura do repositório e ações de checkout/upload fixadas pelo SHA. O `make executar` e os alvos de disco real não fazem parte do CI.

TCP64_LOCAL=1 no perfil preempt-ata valida conexão glibc CPL3 com fixture HTTP restrita, SO_ERROR, poll/epoll, EFAULT, FIN/SHUT_WR e captura PCAP de duas sessões. Não acessa sites públicos. Os exemplos P de retorno agregado e referências locais são verificados com testar-manual e testar-p-nativo.

O perfil preempt-ata usa TCP64_RETRY_LOCAL=1 para descarte inicial de SYN antes de DMA, retransmissão real, multiplexação TCP/UDP e limpeza do pool supervisor op12. Perfil normal sem injeção continua testável; make testar-manual incorpora globais e refinamentos.

## Regressões dos marcos 88–98

O alvo x86-32 testar-p-nativo inclui validação BRX1/BRX2, escrita negada na segunda página, modelos Assembly byte a byte host/i386, guest P sem dependência de compilador host, Unicode, tempo, arquivo privado, IPC, argumentos/ambiente e JSON. O perfil x64 preempt-ata ativa DNS64_LOCAL=1 e confirma DNS/TCP sintético em PCAP, metadados de sockets e 19 imports Win64; rede sempre restrict=on, disco físico não acessado.

## Regressões dos marcos 99–103

A prova guest P mantém edição/recompilação e preservação do BRX pelo teclado QEMU; fontes adicionais fixas entram por FAT com imagem snapshot, para evitar minutos de digitação sem reduzir a cobertura. Acrescenta JSON consulta/Unicode/GC, gráfico com verificação de pixels e eventos, console com dados fictícios/retry/Esc, syscall1 limites, GET virtual exclusivo e módulos BRFS confinados. O disco de prova BRFS3 da consulta JSON é descartável, jamais o disco do usuário. Provas isoladas de tempo/arquivos também usam FAT snapshot, preservando a espera de10.01s e os casos transacionais.

## Regressões dos marcos 104–106

Perfil glibc x64 confirma statx/getcwd/uname/getrlimit/prlimit; caso sem glibc também inicializa. P nativo acrescenta Blood test puro, snapshot de globals e arena, asserção/erros controlados e bloqueio de início, verificação transitiva de efeitos e relato de modelo. Provedores/efeitos externos são recusados no recorte nativo, F7 permanece.

## Regressões dos marcos 107–110

Blood nativo usa FAT descartável e QEMU sem NIC. Prova FS/rede/tempo/aleatório, GC e reset, recorte UTF-8/fronteira/ausência, espera sem dormir, data extrema e falhas, args/IPC/GUI negados. Verifica efeito não suportado transitivo e arquivo fictício nunca gravado. x64 op13, mapa tipo1 completo, pool VFS/PIE limpo ao final; provas em perfis padrão e máximo e ATA descartável.

## Regressões dos marcos 111–116

Glibc consulta resolução/time/gettimeofday/CPU/afinidade e buffers inválidos; PE prova SYSTEM_INFO e NativeSystemInfo, IAT RO e LastError. Lexer/testes front em duas ABIs, 700 mil casos por ABI (300 mil fontes, 100 mil textos, 100 mil números, 100 mil tabelas, 100 mil emissões), cdecl i386 freestanding sem libc; manual e casos QEMU mantêm exemplos e diagnósticos.

## Regressões dos marcos 117–119

Glibc reais ppoll/epoll_pwait2, tempos finitos e validação; driver RTL8139 fila pura 64 casos, CI rápida x86-32 testar-rtl-fila; teste de rede isolada 35 confirmações zero erros e PCAP. HD 1024x768 verifica reserva dinâmica 3145728 bytes, desktop padrão preservado.

## Regressões dos marcos 120–124

Oráculo VFS para cwd e aliases/BRFS, glibc chdir/fchdir/arquivos relativos, Win64 handle/TID via PE próprio, UDP cache, truncamento e prontidão virtual. Backend P inclui 100 mil anexações/relocações diferenciais por ABI; total800 mil. Pool supervisor sete páginas, verificação de região tipo1 e zeragem final.

## Regressões dos marcos 125/126

ALU BRX real: nove erros controlados em dois programas Blood e operações normais; compara modelos host/i386. Host topologia PCI 65.536 combinações, teste opcional testar-rede-ponte por pci-bridge virtual e NIC RTL8139 secundária. Teste de topologia no CI rápido e testar-drivers.

Validação integrada: 467 linhas OK na suíte rápida i386 e 259 no perfil AMD64 preempt-ata (249 +10 ATA), todas exit0; manual280/28 exemplos, imagens padrão/HD e checksum. O build incremental AMD64 não repete as três gerações de fixture PT_INTERP em cache.

## Regressões dos marcos 127–134

Host DNS UBSan 200 mil entradas, RTL RX 16.384 intervalos +65.536 status, ponte PCI com stress HTTP e contagem de voltas. Lexer/backend P dual ABI 1,1 milhão casos incluindo registros de relocalização, operadores e cadeias associativas; exemplos VM e BRX. AMD64 glibc faccessat2/AT_EMPTY_PATH, relógios, mincore/madvise com PROT_NONE e descarte anônimo transacional; 3 RELRO reais antes de uname, 2 mprotect da prova, perfil máximo e ATA/ponte separados.

Validação integrada 127–134: 468 linhas OK i386 e 262 AMD64 (252 +10 ATA), exit0, manual288/28 exemplos e imagens padrão/HD.

## Regressões dos marcos 135–138

ioctl FIONREAD/FIONBIO em arquivo/pipe/socket e rede virtual; 24 imports PE32+ incluindo WriteConsoleW com UTF-16/UTF-8, falhas antes de emissão. Pool13 páginas e 24KiB metadados mmap zero antes da limpeza. DHCP T1 com host100 mil prazos, teste ponte stress/renovar e PCAP. Ajuda BRSH 125 comandos (SD/FHD), incluída no perfil rápido; validar manual292 e 28 exemplos.

## Regressões dos marcos 140–145

statfs real com quota/FD desvinculado e snapshot BRFS RO; mremap grow/shrink/move com ENOMEM sob pressão, grupo uniforme e guardas de clone3. P1,4 milhão de casos/ABI (curto-circuito, laços, saídas transacionais). Host PS/2 100 mil pacotes 3/4 bytes e prefixos; teste rápido inclui PS/2. QEMU mouse/desktop/IDE/configuração e rede restrita, manual297/28 exemplos.

Validação integrada 135–145 (marco146): 478 linhas OK na suíte rápida i386 com fontes de cópia isolada idênticas por manifesto SHA-256 de 716 arquivos; ISO principal reconstruída, 19 provas host/PS2/scroll, 42 rede e 8 ajuda aprovadas diretamente. AMD64 máximo integrado na árvore principal 265 + 10 ATA = 275 linhas OK (incremental); cópia isolada 268 + 10 ATA = 278, todas exit0. Manual297/28 exemplos e ISO padrão/HD.

## Regressões dos marcos 147–151

ABNT2 AltGr/NumLock/teclado numérico com QEMU real; getrandom prefixo4KiB com sentinela e flags; VFS statvfs/fsync/fdatasync/syncfs voláteis, testes RO, alias/unlink e erros; scanner P atribuições, 1,5 milhão casos/ABI e Blood BRX; CreateFileW PE25 valida Unicode, path, IAT RO e recurso. Manual302.

Validação integrada 147–151 (marco152): 489 linhas OK i386 (suíte rápida em cópia isolada, 718 fontes conferidas por SHA-256 na árvore principal), 275 + 10 ATA = 285 AMD64; pontes leitura8/transação7, todas exit0. Manual302 capítulos, 28 exemplos e ISO padrão/HD. CI remoto do marco146: AMD64 verde; i386 falhou ao gravar/verificar BRFS na prova P (bloqueio seguro), reexecução solicitada; não confundir a aprovação local com CI remoto.

## Regressões dos marcos 153–155

DHCP T1 durante socket TCP e invalidação antes de RX/TX; host 100 mil prazos, P BRX28 e ponte42, exit0. AMD64 sysinfo com pool real e contagem pthread, perfil máximo276 +10 ATA exit0. Falha remota CI146: volume BRFS bloqueado durante compilação P; reexecução separada sem mascarar o erro. ATA PIO i386 passa a exigir estado DRQ correto por fase, limita polling por PIT/contagem independente e registra falha serial; teste host 512 combinações/100 mil prazos e regressão FAT/BRFS/P em QEMU. Manual303–305.

QEMU blkdebug EIO real: 3 boots, diagnóstico fase/LBA, bloqueio sem retry, banco ativo byte-idêntico e recuperação com nova gravação. make testar-ata-falha passa e entra na suíte rápida.

Validação consolidada 153–155: 214 linhas OK em BRFS/BRFS3/FAT/P nativo e 330 no restante da CI rápida i386 (544 ao somar, inclui provas extras; ambas exit0); AMD64 preempt-ata 286 linhas OK (inclui10 ATA), exit0. Manifesto de 721 fontes SHA-256 conferido na árvore principal; manual305/28 exemplos, ISO SD/HD. CI146 segunda tentativa: prova P passou, mas CreateFileA do PE32 relocável retornou falha (processo retorno24) após importação e realocação, sem detalhe ATA no driver anterior. As duas falhas remotas são de gravação/criação de arquivo em pontos distintos; a causa raiz ainda não foi confirmada. Candidato integrado155 passa localmente e inclui diagnóstico ATA e prova EIO; CI remoto candidato155 run 53258589047: três jobs aprovados (i386 e ambos os perfis AMD64). Master avançado sem force para 1cf796b, mesma árvore validada; CI do push em acompanhamento.

## Regressões dos marcos 156–158

AMD64 identidade virtual getresuid/getresgid/getgroups, glibc234 exit0, sem consultar host. BRFS host oito pontos de falha com diagnóstico e teste de EIO QEMU; prova host BRFS passa a integrar a CI rápida. VM P entrada/conversão inteira e lógica Assembly i386/AMD64; oráculo1,6 milhão por ABI preserva sentinelas, extremos e gramática. Manual306–308. Validação integrada159: 505 linhas OK i386 e 287 AMD64/ATA em cópia isolada, ambas exit0. Manifesto de 721 fontes SHA-256 conferido na árvore principal antes da atualização deste registro. Árvore principal: 41 linhas OK nos focos BRFS/ATA/lexer/VM entrada/cadeias, exit0. Manual308/28 exemplos e ISO SD/HD. CI master155 run53261493669 e candidato159 run53261792849: três jobs verdes cada. Master159 publicado em e0d13c3, CI do push em acompanhamento.


## Regressões dos marcos160–162

Decoder UTF-8 P em Assembly: 1.114.112 códigos com todos os truncamentos, 327.680 prefixos/limites e 100 mil sequências por ABI; página PROT_NONE no host, QEMU VM texto/cadeias/FS 36 linhas OK, exit0. libc AMD64 stat/lstat, UID/GID e nlink; prova glibc232 linhas OK exit0, após alinhar duas asserções de ABI/trace aos novos campos/proteção. Driver ATA PIO: mesmo código com portas simuladas e seis falhas de leitura (inclusive fim após 256 palavras e DRQ preso), destino preservado. Prova host incluída no alvo testar-ata-estado da CI rápida. Manual309–311. Validação integrada163: 507 linhas OK i386 e 288 AMD64/ATA, ambas exit0; 74 linhas OK ATA/BRFS/BRFS3/FAT focal. Manifesto 722 fontes SHA-256 conferido na principal antes de atualizar este registro; manual311/28 exemplos ISO SD/HD. Focos na árvore principal: 28 linhas OK ATA estado/EIO, lexer, texto VM e FS util, exit0. CI master159 run53263894507 e candidato163 run53264588049: todos três jobs verdes; master163 publicado ab2a71b, CI do push em acompanhamento.


## Regressões dos marcos164–166

Win64 26 imports e 27 relocações totais; prova glibc235 linhas OK exit0, incluindo PE real, IAT protegida, alias e metadados/ponteiro. Busca VM P Assembly100 mil casos adicionais por ABI e 2178 guard page host. TCP i386 host FIN contraditório com ACK novo, sobreposição do prefixo já entregue e wrap. Inclui testar-tcp na CI rápida. Manual312–314. Validação integrada167: 509 linhas OK i386 e 291 AMD64/ATA, exit0; 72 linhas OK rede ponte e P BRX restrita, 36 focos VM, glibc235. Manifesto de 722 fontes SHA-256 conferido na principal antes da atualização CI. Manual314/8675 linhas, 28 exemplos e ISO SD/HD. Focos principal: 24 linhas OK TCP, lexer, texto brasileiro e FS util, exit0. CI master163 run53266862984 e candidato167 run53267181173: três jobs verdes cada; master167 publicado 7e92e3a, CI do push em acompanhamento.


## Regressões dos marcos168–170

preadv/pwritev Linux AMD64: glibc239 linhas OK exit0, offset64, aliases/append e erros transacionais. ATA IDENTIFY LBA28/lógico512 antes de READ/WRITE/FLUSH, driver real com portas simuladas aceita 512e e rejeita 4Kn/ATAPI/sem LBA/capacidade0. Recorte UTF-8 P em Assembly 200 mil consultas por ABI, guard page host. Manual315–317. Validação integrada171: 510 linhas OK i386 e 292 AMD64/ATA, exit0; 74 ATA/BRFS/FAT e 50 VM focais, glibc239. Manifesto de 722 fontes SHA-256 conferido na principal antes da atualização CI; manual317/8753 linhas, 28 exemplos e ISO SD/HD. Focos principal: 45 linhas OK ATA estado/EIO, lexer, FS util e Blood VM, exit0. CI master167 run53269351010 e candidato171 run53269924126: três jobs verdes cada; master171 publicado 6daa018, CI do push em acompanhamento.


## Regressões dos marcos172–174

Win64 VirtualQuery 27 imports/28 relocações, glibc242 linhas OK exit0, regiões derivadas de PTE e grupo. RTL8139 i386 TX OWN/TOK: 4096 combinações host e stress QEMU, preserva contador de submissões. VM P marcas UTF-8: 200 mil consultas/ABI, guard pages de leitura/escrita; manual318–320. Validar suites integradas antes de publicar.


## Regressões dos marcos176–178

openat2 AMD64: 14 chamadas raw, extensão/mode/resolve e página PROT_NONE; glibc240 linhas OK exit0 após preservar salto open legado. RTL8139 i386: DMA desligado até reset, MAC/readback do endereçamento confirmado e habilitação explícita, host e QEMU ponte. Substituição VM P Assembly: 100 mil consultas por ABI, saída em duas passagens/guard pages. Manual321–323. Integração179: 514 i386 +296 AMD64/ATA linhas OK exit0, 74 rede e 36 VM focais, glibc240. 722 fontes SHA-256 conferidas na principal antes da atualização CI. Manual323/8915 linhas e28 exemplos SD/HD. Focos principal: 30 linhas OK RTL fila, lexer, texto brasileiro e FS util, exit0.

Marco183: integração isolada das provas glibc v2, filtro Ethernet e aparar_texto P dual ABI, manual324–326. Integração183: 516 i386 +297 AMD64/ATA linhas OK exit0, 244 glibc, 79 rede e 44 P focais; 722 hashes conferidos na principal. Manual326/8972 linhas, 28 exemplos, ISO SD/HD; 61 linhas OK nos focos principais exit0. CI remoto candidato antes de publicar.

Marco187: limites adicionais glibc v2, parser IPv4 e caixa P dual ABI; manual327–329. Integração187: 518 i386 +297 AMD64/ATA linhas OK exit0; 244 glibc, 52 rede e 45 P focais, 723 hashes conferidos; manual329/9022 linhas, 28 exemplos SD/HD e 63 focos principais exit0. Master179 apresentou falha isolada ATA na injeção modo2; 12 repetições locais em discos de prova passaram, reexecução CI aprovada antes de publicar183.

Marco191: handshake ATA AMD64, prova de erro físico QEMU blkdebug no banco inativo e recuperação sem retry; plano UDP e repetir_texto P dual ABI. Manual330–332. Integração local 520 confirmações i386, 299 AMD64 preempt-ATA; checkout principal 36 confirmações focais, manual 332 capítulos/9087 linhas, 28 exemplos e ISO SD/HD; CI remoto em validação.

Marco196: RWF_APPEND Linux, reserva trace2048 e DHCP TLV. Manual333–334. Integração AMD64 preempt-ATA local: 301 confirmações, exit0. i386 local: 83 confirmações antes da interrupção exclusivamente para migrar o trabalho. Nuvem Debian: ISO SD e manual334/9130 linhas, 28 exemplos, boot serial SISTEMA pronto, 13 confirmações host. QMP Unix indisponível nessa máquina; a prova host do loader AMD64 retorna18 no fixture de símbolo ausente (diferença de ambiente a investigar). CI Fedora completo antes de promover.

Marco200: protótipo em nuvem. Oráculo Linux host confirma RWF_NOAPPEND/flags de leitura e conflito EINVAL. Prova DNS falhou antes da correção do rótulo wire e passou depois; 11 confirmações focais DNS/HTTP/RTL, boot serial i386. Loader host Debian falhou antes (retorno18) por PT_LOAD vazio, correção verificada com 4 confirmações específicas e execução dinâmica própria no QEMU. Suíte AMD64 Debian não passou integralmente (falha posterior, perfil padrão, e código77 no host glibc); não declarar aprovado antes do CI Fedora. Manual335–337; P não alterada.

Reteste marco200: a falha posterior ao RO em PDE foi identificada na capacidade scratch PIE de12288, menor que 13840 bytes gerados pelo GNU ld Debian. Reserva op15 e 16KiB independente, mapa/zero verificados. AMD64 padrão completo 214 confirmações exit0 na nuvem Debian. Glibc host preflight ainda retorna77 em uma das provas (sem relaxar); boot serial direto após reserva alcança laboratório concluído, porém ld.so ERRO0 e APP GLIBC EXIT127 com libc Debian, RWF_NOAPPEND não exercitado no guest. Exigir glibc Fedora no CI.

Validação de integração 200 na nuvem Debian: manifesto de 725 fontes conferido antes do roteiro de lançamento; 214 confirmações AMD64 padrão (exit0) na árvore de prova, 11 confirmações focais DNS/HTTP/RTL no checkout principal, manual338/9204 linhas e 28 exemplos (sem alteração P), ISO padrão/HD. CI master191 run53289287780 e candidato196 run53290023839: três jobs verdes cada; master196 publicado 267107d. Glibc Debian continua não aprovada (preflight exit77 e convidado exit127); CI Fedora é o gate para o candidato200.

Marco202: master196 run53295608732 e candidato200 run53295744701, três jobs verdes cada; master200 publicado 13d7772. Host Debian 13: prova multiarch falhou no baseline e passou após aliases; preflight e identificação ld.so revistos com igualdade byte a byte da transformação --strip-debug. Reserva mmap além EOF reproduziu EINVAL antes da mudança (trace temporário de argumentos mostrou 2047568 bytes vs 1995216 bytes da libc); depois, 212 confirmações AMD64 padrão e 247 glibc (execução completa, exit0), 8 focos VFS; todos exit0 no checkout em nuvem, logs separados. Manual339–340. O diagnóstico serial de argumentos não integra o código. CI Fedora ainda obrigatório antes de publicar.

Candidato202 run53300874935: preempt-ATA parou no preflight porque a cópia Fedora já passa por objcopy --strip-debug, diferindo do original bruto. A correção reproduz exatamente a transformação em referência temporária e exige igualdade binária, preservando a prova do loader genuíno. Não houve falha de guest demonstrada por esse run.

Provas adicionais Debian 13 com binário cat original e pthread genuíno: perfil tudo, somente testar.py serial (sem disco/rede), 72 confirmações exit0; perfil completo preempt-ATA, somente testar.py serial sem disco/rede, 77 confirmações exit0, incluindo preempção PIT e processos. Não equivalem ao CI de disco ATA, QMP e rede, que continua obrigatório. Nenhum programa do host foi distribuído.

Marco203 publicado a7b7cb1: master200 run53300095043 e candidato203 run53301154313, três jobs verdes ambos. Marcos204/205: prova host PE (100 confirmações) rejeitou inicialmente o 28º import; após inclusão do shim e fixture, suite padrão AMD64 215 e glibc Debian 250 confirmações, exit0. TCP i386: oito opções inválidas reproduziram handshake indevido no baseline, após correção provei MSS8 com transmissão e retry 8+8+1. 12 focais host TCP/DNS/HTTP/IPv4/UDP/DHCP/RTL, exit0, TCP UBSan exit0; ISO padrão/HD, boot i386 sem rede confirmado SISTEMA pronto, manual342/9310 linhas e 28 exemplos P. A prova de atributo BRFS montado e rede QEMU depende do CI Fedora; não afirmar aprovada antes dos três jobs.

Candidato205 run53305835513: x64 padrão aprovado, preempt-ATA falhou no ld.bfd do Fedora por ASSERT kernel_fim64 <2 MiB (job165081739978); também reproduzi no Debian BRFS montado a contagem real210 da nova prova Win64 (fallback211). Marco206 desloca os planos sem relaxar contrato de layout/segurança. Após correção de contagem, BRFS padrão e banco anterior, corrupção, RAM insuficiente e capacidade incompatível aprovados em discos temporários com imagem preservada. Na nuvem Debian, suíte padrão218, glibc253 e BRFS223 confirmações; perfil completo compilou, serial79 e BRFS7 (com cat/pthread/preempção e ELF/PE externo, sem rede, imagens descartáveis). Não equivalem a suite de rede/QMP e transações ATA do CI. Manual343; P apenas regressões. A BSS do perfil completo cai de108079 para99583 bytes; kernel_fim64 0x1f762f -> 0x1f54ff. CI Fedora candidato206 obrigatório.

- Marco207: o alvo `testar-tcp64-host` compila o parser e gerador TCP64 reais com UBSan, recusa oito opções malformadas e confirma não publicação de estado, MSS e checksums. Integra o alvo `testar` AMD64. A captura PCAP do perfil preempt-ATA confere MSS512 nos SYN HTTP e DNS (incluindo retransmissão), e TX até512. A nuvem executa provas sem rede; o gate remoto verifica integração de rede virtual e disco.

- Marco208: CI rápido i386 incorpora `testar-web-parser` (11 testes Python de gateway e provas C de HTTP/HTML) e mantém `testar-http-direto-parser`. Casos sintéticos negativos verificam controles, duplicatas, trailers e publicação transacional. `ferramentas/medir_web_parser.c` mede CPU sem rede; não é gate temporal determinístico.

- Marco209: 16 testes Python do gateway incluindo timeout real do worker sem rede, envelope binário limitado, resposta 504 e servidor guestfwd recusando IP privado. Integra o alvo testar-web-parser do CI rápido.

- Marco210: perfil PE32+ arquivos com 29 imports/30 relocações e contagem de chamadas exata, GetFileAttributesA/W em consultas RO. Host 103 confirmações e suítes AMD64 padrão/glibc/BRFS; CI completo valida também preempção, ATA e rede.

- Marco211: corrige referências a memset geradas pelo GCC Fedora na inicialização de tabelas PE29, preenchendo apenas prefixo consumido. Host UBSan e nm -u freestanding; repetir gate Fedora.

## Regressão de catálogo no marco212

O perfil preempt-ata monta o cat GNU original no BRFS3 descartável, gera catalogo-programas.json e prova execução separada da cópia integrada à ISO. Verifica stdout esperado, exit0, RELRO RO/NX e quadros recuperados em duas gerações, recusa de adulteração com marcador válido e ausência de execução sem marcador. O hash do disco permanece inalterado. Os binários e imagens do laboratório não são publicados.
