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
