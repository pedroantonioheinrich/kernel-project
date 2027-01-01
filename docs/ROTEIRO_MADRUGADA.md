# Furya OS — evolução de 01/01/2027

Janela autorizada: 04:36–12:36 (Brasília). Evolução por etapas verificáveis.

## Entregas prioritárias
- [x] Navegador nativo de laboratório: navegação real HTTP, texto/HTML, links, histórico, 404 e redirecionamento.
- [x] Leitura web pública opt-in (HTTP/HTTPS pelo gateway do host, DNS IPv4 e TLS verificados no host).
- [x] Logo original do Furya OS e identidade visual coerente, futurista, minimalista, com legibilidade e hierarquia.
- [x] Introdução de inicialização sem bloqueio permanente, com diagnóstico e atalho para começar.
- [x] Melhorias de estabilidade e usabilidade em etapas verificadas; limites de protótipo permanecem.
- [x] Pontos de restauração enviados ao branch master do repositório do projeto.

## Base preservada
Antes desta rodada: desktop, BRFS/FAT, IPC, FPU, gerenciamento de quadros físicos, processos filhos, ELF32/PE32, rede experimental restrita e manual de 49 capítulos. Testes relevantes de integração aprovados. Nenhuma alteração em disco pessoal; testes sempre com imagens temporárias.

## Critérios e limites
O navegador deve efetuar solicitações e exibir respostas reais, sem fingir compatibilidade total com navegadores modernos. HTTPS/TLS, JavaScript e acesso externo só serão anunciados se realmente implementados e verificados. A rede padrão permanece desativada; laboratório com REDE=1 permanece isolado. Nunca transmita credenciais por HTTP. Se houver opção de tráfego externo, será explícita e documentada.

Cada etapa deve registrar as funcionalidades, comandos de teste, limitações e resultado. A pasta build e os discos virtuais permanecem fora do Git.


## Etapa 1 — Furya Web de laboratório
- Ponto de restauração anterior publicado em GitHub master: b4c04eb06fa79062dba252042acf026668fb5ce7 (árvore verificada idêntica).
- Implementação: módulos web.c e navegador.c; F11, menu e terminal. Servidor virtual fornece páginas reais com HTML e links; scripts/estilos não executados.
- Teste dedicado: make testar-navegador aprovado, incluindo HTTP 200, 404, redirecionamento, mouse, teclado, histórico e rede desativada. Capturas build/diagnostico/62-web-inicio.png, 63-web-guia.png, 64-web-404.png.
- Uso: make executar REDE=1; F11. Ainda não é navegador de internet: servidor local isolado, sem TLS/JS/CSS completo. Próxima etapa de navegação: suporte a destino HTTP externo explicitamente opt-in, DNS e limites seguros.
- Regressão de rede, navegador, desktop e jogo: aprovada. Manual de 50 capítulos.

## Etapa 2 — identidade gráfica e boot
- Furya Web publicado em f0c2dd0945188bc783799db4cb7933e0776be5c7.
- Logotipo vetorial original, tema compartilhado, introdução ligada às etapas reais de inicialização e transição automática/Enter.
- Testes aprovados: make -j3 testar-marca testar-navegador testar-desktop testar-grafico testar-explorador-fat.
- Capturas reais: build/diagnostico/65-furya-introducao.png a 71-furya-manual.png. Manual de 51 capítulos.
- Próxima prioridade: acesso web público opt-in, com gateway HTTPS validado no host, mantendo QEMU isolado, sem acesso à rede privada e sem fingir TLS nativo. REDE=0 e REDE=1 preservados.

## Etapa 3 — conexão real à web pública
- Identidade gráfica e introdução publicadas em 8c99169bf520ca7d22d9bf70c493974bf20f19a5 (árvore idêntica).
- REDE=2 habilita gateway público via guestfwd isolado, sem portas de escuta, apenas GET e texto/HTML. Verificação TLS e DNS no host, IP público fixado, bloqueio de endereços privados, redirecionamentos validados. Não é TLS/DNS nativo. REDE=0/1 preservados.
- Furya Web aceita endereços públicos, links relativos, histórico e endereço final verificado; transporte ampliado a 32 KiB, documento a 384 linhas, composição por palavras, UTF-8 e entidades em links.
- Testes aprovados: testar-navegador, testar-rede, testar-tcp, testar-marca e testar-internet (real, HTTPS example.com e www.iana.org/domains/reserved, HTTP 200; destino privado HTTP 403). Segurança do gateway tem testes unitários sem tráfego externo.
- Capturas reais: 72-web-https-publica.png, 73-web-destino-bloqueado.png, 74-web-iana.png em build/diagnostico. Manual 52 capítulos.
- Próximas prioridades: favoritos persistentes (salvar somente por ação explícita, sem histórico privado enviado ao Git), melhorar navegação e gerenciamento de arquivos, suporte a imagens locais e recursos de sistema. Continuar com etapas pequenas e testes temporários, preservando compatibilidade e isolamento.

## Etapa 4 — favoritos do navegador
- Navegação HTTPS pública publicada em dd592e46a1726a364daed95d09612ecb7457bb35.
- F7 abre painel de favoritos; A salva uma página carregada, Enter/clique abre, Delete remove; 12 endereços. Persistência no BRFS, somente mediante ação explícita, sem histórico gravado automaticamente. Protege arquivos incompatíveis ou alterados desde a abertura.
- Testes aprovados: testar-favoritos (três boots, disco descartável, persistência e remoção) e testar-navegador. Manual 53 capítulos. Capturas 75-web-favoritos.png e 76-web-favoritos-vazios.png.
- Próximas prioridades: evoluir a usabilidade do desktop e explorador, visualizador de imagens locais (BMP/PPM), processos e SDK conforme estabilidade. Executar teste geral antes do encerramento.

## Etapa 5 — visualizador de imagens locais
- Favoritos publicados em bfc9733ae4afca3b4dd023f9475c13cbcf0d5fa0.
- Explorador abre BMP 24/32-bit sem compressão e PPM P6 até 320x240, formato validado antes de exibir; suporte a FAT16/32 e BRFS, escala proporcional, sem gravação automática, ícone IMG.
- Testes testar-imagens e testar-explorador-fat aprovados (pixels reais, importação explícita, arquivos inválidos, FAT preservado). Capturas 77-imagem-bmp.png, 78-imagem-ppm.png, 79-imagem-brfs.png. Manual 54 capítulos.
- Próxima prioridade: ações de gerenciamento de arquivos no explorador gráfico, com proteção de diretórios do sistema, do editor e confirmação de exclusão.

## Etapa 6 — gerenciador gráfico BRFS
- Visualizador de imagens publicado em 8bf5651f81f94f577150986054a529e70bce63d1.
- Explorador F7/Ações: criar pasta/texto, copiar, recortar/colar, renomear, exclusão com confirmação. Proteção de arquivos existentes, volumes externos, pastas de sistema, editor, diretório atual do terminal e seleção alterada. Prancheta em RAM.
- Testes testar-gerencia, testar-desktop e testar-explorador-fat aprovados; reinicialização persistente, conflitos e confirmação antiga bloqueada. Capturas 80-explorador-acoes.png e 81-explorador-confirmacao.png. Manual 55 capítulos.
- Próxima prioridade: API de descritores de arquivos binários para aplicativos nativos, leitura/escrita em blocos, seek, commit explícito e isolamento da pasta de dados já existente.

## Etapa 7 — descritores de arquivo para aplicativos nativos
- Gerenciador gráfico publicado em fcbf7723531ac5280af5aceabe097edc1bb8ff9d.
- ABI 64–70 (faixa Win32 32–56 preservada): 3 descritores por processo, dados binários, blocos de 256 bytes, snapshot de leitura, busca, tamanho, escrita em lote com comparação exata do original, fechamento explícito e aborto automático no encerramento. SDK elf_arquivos.elf.
- Teste inicial ELF detectou colisão numérica com Win32; corrigida para 64–70 e teste dedicado aprovado (4096 bytes binários, conflitos, dois boots, quadros recuperados). Testes de filhos e RAM aprovados. Limite do kernel de 32 MiB verificado em link. Manual 56 capítulos.
- Próxima prioridade: argumentos de linha de comando para processos BRX/ELF/PE, APIs SDK, testes de passagem segura e compatibilidade.

## Etapa 8 — argumentos para processos
- API de descritores publicada em f9dfe6f812204ac6937c485327d26afd58121640.
- EXECUTAR aceita argumentos ASCII até 127 bytes, ABI 71/72 para recuperá-los e criar filhos com argumentos, GetCommandLineA atualizado; ABI antiga preservada. SDK ELF e PE de demonstração.
- testar-argumentos, testar-filhos e testar-reloc aprovados, todos os quadros recuperados. Manual 57 capítulos.
- Pedido adicional do Pedro às 05:18: priorizar shell PT-BR completo inspirado no Shell-Portugues-BR, integração/evolução da LinguagemP e editor de código inspirado no VS Code. Projetos originais apenas para leitura, todas as alterações neste repositório. Auditar paridade e desenvolver recursos reais e testáveis.

## Etapa 9 — shell PT-BR, início da paridade
- Argumentos publicados em a0e64a498ef43ecb801ddf1c13384164b837c779.
- BRSH inspirado no projeto original: comandos longos, PWD/OLDPWD, criação, cópia recursiva BRFS, movimentos, leituras/sobrescritas/anexos explícitos, variáveis, entrada LER, imprimir opções, aspas, expansão, ; && ||, 500 linhas de histórico, atalhos Ctrl, recolher terminal. Manual 58 capítulos.
- testar-shell-pt aprovado (lexer e QEMU); testar-argumentos/testar-gerencia aprovados. Original Shell-Portugues-BR e LinguagemP não alterados. Mapa de paridade em docs/PARIDADE_BRSH_LINGUAGEMP.md.
- Ainda faltam pipelines, redirecionamentos, curingas, formatação avançada, scripts, herança de ambiente e revisão do status legado. Continuar em etapas. Próxima prioridade imediata: sintaxe original da LinguagemP (cadeia, lógico, constante, para/sempre e operadores), depois IDE gráfica.

## Etapa 10 — evolução da LinguagemP nativa
- BRSH PT-BR publicado em 9ce5de9ace1ce101c69b9498155e2c15ac44da3c.
- Compilador/VM ampliados: cadeia, logico, constante, comentários, para intervalo e estilo C, sempre, operações compostas, e/ou/nao e retorno. EXEMPLO fluxo demonstra; editor realça novas palavras.
- testar-p-fluxo aprovado no host e QEMU (P FLUXO: 20, constantes inválidas, compilador ativo após erro). Manual 59 capítulos, capturas 85-p-fluxo-editor.png e 86-p-fluxo-terminal.png.
- Próximo: editor inspirado no VS Code (painel de arquivos, abas, busca, desfazer/refazer), depois continuar shell e P conforme mapa de paridade.

## Etapa 11 — Furya Code, editor inspirado no VS Code
- LinguagemP ampliada publicada em 6d5bec1f014b615dc651bcd1ee0a5f49192da440.
- Novo layout: Explorer, abas de arquivos recentes, linha ativa, indicador de alteração, realce P, status, Ctrl+S/F/B/Z/Y e F12. Busca com destaque, desfazer/refazer até 128 edições, F7 executa P.
- testar-ide, testar-p-fluxo e testar-desktop aprovados. Capturas 87-furya-code-busca.png, 88-furya-code-sem-painel.png, 89-furya-code-abas.png. Manual 60 capítulos.
- Próximas rodadas: aprofundar paridade, com pipelines/redirecionamento de texto no BRSH, scripts, glob, extensão P (cadeias dinâmicas, reais, funções tipadas/matrizes/módulos/serviços) e Furya Code multi-buffer, diagnósticos e autocomplete. Avaliar portabilidade do frontend original e runtime ELF freestanding; preservar limites honestos.

## Etapa 12 — pipelines e redirecionamentos BRSH
- Furya Code publicado em b52fa9c7436afab190cc015b73bf3465b50fca46.
- BRSH: | entre comandos síncronos, < > >> 2> 2>> 2>&1, filtros BUSCAR/CONTAR/ORDENAR, entrada LER, saída e erros separados. Captura de 4096 bytes por fluxo, destinos protegidos, gravação transacional BRFS após sucesso e sem saída parcial em overflow. Sem pipes de processos assíncronos.
- testar-shell-fluxos, testar-shell-pt e testar-p-fluxo aprovados no host/QEMU. Manual 61 capítulos, captura 90-brsh-fluxos.png.
- Próximo: cadeia dinâmica, funções tipadas e biblioteca de texto no compilador/VM P; depois continuar paridade BRSH/IDE e avaliar toolchain original.

## Etapa 13 — cadeias dinâmicas e funções tipadas P
- Fluxos do BRSH publicados em 52305bd48b983d99b1b1b296b2944f8eb14b7dc3.
- P: cadeias dinâmicas imutáveis, 64 slots privados de 511 bytes com coleta conservadora; +, juntar, tamanho_texto, iguais, inteiro_para_cadeia e valor_absoluto. Pré-análise de assinaturas, funções inteiro/logico/cadeia/vazio, chamadas futuras, parâmetros tipados, recursão preservada.
- testar-p-cadeias, testar-p-fluxo e testar-manual aprovados; 200 concatenações reais e GC, P CADEIAS: Ola Pedro | Valor: 199. Manual 62 capítulos, capturas 91-p-cadeias-ide.png, 92-p-cadeias-terminal.png. Atualizado teste do manual para exemplos acrescentados.
- Próxima prioridade: números reais e matriz/registro no P nativo, ou integração explícita do frontend hosted original com runtime ELF freestanding; evoluir o IDE para multi-buffer/diagnósticos.

## Etapa 14 — frontend original LinguagemP e runtime ELF32
- Cópia do frontend original ea31e0e, sem alteração no repositório fonte. Tradução P → C e compilação ELF32 freestanding no host; somente o Furya executa o programa. Runtime privado com GC, reais x87, console, biblioteca e arquivos.
- make testar-p-elf aprovado em QEMU: registros, matriz, real, módulos, efeitos FS, 300 concatenações com GC, arquivo persistido, erro de refinamento, erro de efeito e módulo fora da área autorizada rejeitados; 8672/8672 quadros livres. Manual capítulo 63.
- Entrada interativa, rede real, blood tests, ownership e modelos ainda pendentes. Próximas etapas: parser de testes e provedores, entrada nativa, editor e shell.


## Etapa 15 — Blood tests da LinguagemP
- Frontend ELF publicado em c491d5bd5ac48dbf343b72721f2eb0bbc84307f9.
- Gramática blood test, prover fs/rede/relogio/aleatorio e afirmar(condição, mensagem), validação semântica dos provedores, máximo 64 testes. Testes antes de inicio e falhas impedem inicio. Provedores são limpos; sem acesso externo real nos serviços simulados.
- testar-p-elf aprovado: 2 testes passaram, 1 falha intencional com retorno 1, main não executado, arquivo de teste não criado, erro BLD001 fora de teste, quadros 8672/8672. Manual 64 capítulos.
- Próxima prioridade: entrada de console real na ABI e biblioteca P; depois shell e IDE.


## Etapa 16 — entrada real no terminal e biblioteca P
- Blood tests publicados em 74e0192d5f7d04219798650cb7918720f17554e7.
- ABI 73–75: uma sessão exclusiva por slot, sem reter endereço do processo. Campo APP>, edição, Enter/Esc/Ctrl+C, foco restrito ao terminal, descarte no fim do processo. Entrada sem log serial ou histórico.
- Runtime P lê cadeia 255 bytes, inteiro e real (ponto/vírgula), repete números inválidos, cancela com código 130. Compilador recusa tipos incompatíveis, ponteiros, constantes/refinamentos diretos; ler() numérico. Testes de entrada e P ELF aprovados em QEMU, 8672/8672 quadros livres.
- Próximos: multi-buffer real e diagnósticos no Furya Code, scripts/curingas no BRSH, demais recursos P.


## Etapa 17 — Furya Code com três buffers reais
- Entrada P publicada em b39a50951494ebd2c8ecfef487bb80049af4ffe1.
- Três documentos independentes, 64 KiB por buffer alocado sob demanda, 128 edições por aba. Ctrl+Tab, Ctrl+W e x nas abas salvas. Alterações protegidas, cursor e desfazer preservados, caminhos atualizados nas operações BRFS.
- testar-ide, testar-gerencia, testar-desktop verificam edição, abas alteradas, escrita, proteção contra exclusão e navegação. Manual capítulo 66.
- Próximo: BRSH scripts e glob, diagnósticos/autocomplete do IDE, refinamentos do frontend P e navegação web.


## Etapa 18 — scripts, curingas e formatação BRSH
- Furya Code multi-buffer publicado em df22ecd91f03a8b177b1a9cd3dc3f6c797e0741c.
- Regressão completa make -j3 testar desse checkpoint: saída 0, 721 confirmações OK; todos os testes de integração aprovados (66 capítulos).
- RODAR-SCRIPT/FONTE: snapshot de texto, pré-validação, argumentos e status, comentário, LER e cancelamento; uma linha por rodada, sem script aninhado. Curingas * e ? no último componente de caminhos, ordenados, aspas protegidas, sem redirecionamento ou remoção em lote implícita.
- IMPRIMIR --FORMATO: S/D/U/O/X/F/E/G, largura, precisão, sinais e bases, cálculo decimal por dígitos. Saída limitada e erros sem gravação parcial. testar-shell-scripts, testar-shell-pt e testar-shell-fluxos aprovados em QEMU. Manual capítulo 67, captura 97.
- Próximo: diagnóstico de compilação e autocomplete no Furya Code, recursos restantes de P (ownership limitado e VM).


## Etapa 19 — Furya Code com diagnóstico e autocomplete
- BRSH scripts/curingas/formatação publicado em 96195cc5cba6bc7c102bed026893f57c9ceb2110.
- Compilador VM fornece diagnóstico estruturado com linha, coluna, offset e mensagem. Ctrl+J verifica sem salvar/executar, painel PROBLEMAS e indicador de linha; F7 mantém fluxo original e guarda o diagnóstico.
- Ctrl+Espaço abre sugestões locais junto ao cursor, setas/Enter/Tab, palavras da VM e identificadores do documento. Cada aba preserva o resultado da verificação, edição invalida diagnóstico antigo.
- testar-ide-diagnosticos, testar-ide e testar-p-fluxo aprovados, capturas 98–100. Manual capítulo 68.
- Próximos: rede de leitura do runtime P no gateway existente, ownership local, recursos restantes da VM.


## Etapa 20 — LinguagemP com leitura HTTP/HTTPS
- Furya Code diagnóstico/autocomplete publicado em a46506158bb6d012258ef39aeccd337da95d06a7.
- Socket ABI permite pedido 512 bytes e leitura 256, validados. Runtime ELF reutiliza o validador do Furya Web; requisitar() obtém cadeia de texto/HTML, GET, limite 32 KiB, redirecionamento local, erro explícito e bloqueio de esquemas/destinos privados via gateway. Blood tests continuam simulados.
- testar-p-rede-publica aprovado: laboratório, resposta longa, redirecionamento, 404, 403 no modo isolado, URL inválida, modo offline e HTTPS público real example.com em REDE=2. Quadros 8672/8672. testar-p-elf e testar-navegador também aprovados. Capturas 101–102, manual capítulo 69.
- Próximo: ownership local conservador, recursos de linguagem ainda pendentes.


## Etapa 21 — ownership local da LinguagemP
- Rede P publicada em f7a3940f9c86b18e86e50b63b325645419bb1be6.
- Na cópia incorporada ao Furya: inicializadores mover/emprestar para escalares locais, alias de leitura, origem protegida enquanto emprestada, transferência no mesmo escopo, endereço protegido antes/depois, devolução de empréstimos por identidade (não por nome).
- testar-p-ownership aprovado no host/QEMU: leitura, sombra, fim de bloco, transferência, 11 diagnósticos negativos OWN001–OWN006 e 8672/8672 quadros. testar-p-elf e testar-p-entrada aprovados na rodada inicial. Original LinguagemP HEAD ea31e0e/status inalterados. Manual capítulo 70.
- Próximo: verificação de modelos finitos por BFS com contraexemplos; manter honestas as limitações de ponteiros, VM e compilação nativa.


## Etapa 22 — verificação de modelos finitos da LinguagemP
- Ownership local publicado em 0fbf783c544a09b9494ebb56753d0910bd802b39.
- Frontend incorporado aceita modelo/estado/inicio/transicao/quando/invariante/verificar. BFS verifica todos os estados alcançáveis do grafo explícito e gera contraexemplo mínimo; condições lógicas, guardas e limite de 64 estados/256 transições. O compilador recusa modelo inválido; ELF imprime resultado verificado na compilação.
- testar-p-modelos aprovado: 2/3 estados seguros, 2/64 no limite, contraexemplo trancada -> liberada -> erro em dois saltos, MODV001/MODV002, certificado no QEMU e 8672/8672 quadros. testar-p-ownership e testar-p-elf aprovados novamente. Manual capítulo 71, captura 104.
- Próximo: recursos da VM e toolchain dentro do Furya, ambiente exportado e espera de processos no BRSH.


## Etapa 23 — BRSH espera de trabalhos e status real
- Modelos P publicados em e605f00d4cd94bc3d7665000e4ec3ecc8461c34e.
- EXECUTAR/NATIVO e EXECUTAR-APP registram $! (P:pid/N:pid); AGUARDAR espera sem bloquear kernel e retoma condições com retorno real, TRABALHOS lista processos. LER/AGUARDAR guardam continuação de sequência e scripts. Entrada APP> permanece utilizável, Esc/Ctrl+C cancela apenas a espera.
- testar-shell-trabalhos, testar-shell-scripts e testar-argumentos aprovados: P retorna 7, sucesso/falha nativos, sequência, entrada, script, foco e processo continua ativo após cancelar espera. Manual capítulo 72, captura 105.
- Próximo: variáveis EXPORTAR herdadas por processos e biblioteca P; entrada/recursos adicionais da VM nativa, integração toolchain.


## Etapa 24 — ambiente isolado de processos e LinguagemP
- Espera BRSH publicada em 06343b3a1e8884e34a40050635d68c72a8a0e918. Regressão completa desse checkpoint: make -j3 testar saiu 0, 832 confirmações OK, 72 capítulos.
- EXPORTAR cria snapshot apenas de variáveis explícitas e HOME/PWD/OLDPWD virtuais. Filhos nativos herdam do pai; processo novo recebe valores atualizados. ABI 76 valida nome, comprimento, buffer e permissões; nada do ambiente do host.
- ambiente() na VM P e ELF, F7 recebe snapshot. testar-ambiente, testar-p-cadeias e testar-argumentos aprovados. 8672/8672 quadros livres; pai preservado, filho herda, não exportadas invisíveis, novo processo com novo valor; manual capítulo 73, captura 106.
- Próximo: ler() na VM nativa com console cooperativo, matrizes e módulos.


## Etapa 25 — entrada interativa dentro da VM P
- Ambiente privado publicado em 5cbe07c296424719fcaf27466ebd31cbb687e682.
- Console de entrada compartilhado e isolado por tipo de processo e identidade. VM P lê cadeia, inteiro e lógico diretamente no Furya Code/terminal, sem GCC. Espera não consome passos, validação e cancelamento com status 130, exclusão entre programas e janelas independentes.
- testar-p-vm-entrada, testar-p-entrada e testar-p-fluxo aprovados em QEMU; manual teve dependência host corrigida e todos os exemplos passaram. VM comprovou inteiro mínimo, lógico, tentativa inválida, dois programas, espera/cancelamento. Manual capítulo 74, captura 107.
- Próximo: matrizes bidimensionais e vetores de cadeia da VM, depois registros e módulos.


## Etapa 26 — matrizes e vetores tipados da VM P
- Entrada VM publicada em d444260433fdbf73937c9d2b5a45cd9277a8fd6a.
- Matriz 2D e vetor de inteiro, cadeia e lógico, limites por linha/coluna, normalização de lógico, coleta de lixo de cadeias em células, ler de elemento indexado. EXEMPLO matrizes.
- testar-p-matrizes, testar-p-cadeias e testar-p-fluxo aprovados no host/QEMU. P MATRIZ: Furya OS | soma=42 | ativo=1; leitura 42 e índice inválido rejeitado antes da entrada. Manual capítulo 75, capturas 108–109.
- Próximo: registros escalares na VM e módulos BRFS.


## Etapa 27 — registros escalares da VM P
- Matrizes VM publicadas em 4562c1dd88e7ae284f9ff5a8c08d4db9a7fa12e3.
- Declarações registro antes de funções, até oito tipos/16 campos de inteiro, lógico e cadeia, instâncias locais independentes, offset e tipo resolvidos na compilação, campos inicializados, leitura e operadores de campo. Sem ponteiros ou registros aninhados na VM.
- testar-p-registros, testar-p-matrizes e testar-p-cadeias aprovados. P REGISTRO: Pedro | idade=38 | ativo=1 | outra=Furya, entrada de campo, erro de campo inexistente, GC e escopo. Manual capítulo 76, capturas 110–111.
- Próximo: usar módulos BRFS no compilador nativo; reais e serviços adicionais.


## Etapa 28 — módulos BRFS e diagnóstico de unidade P
- Registros VM publicados em a58283c6c645d3365307ff59c4022cc604c028e2.
- Compilador nativo resolve diretivas usar em arquivos BRFS, ordena dependências, deduplica e bloqueia ciclos, ausências, caminhos absolutos e ..; funções e registros de outras fontes, limite de oito fontes/64 KiB. Furya Code Ctrl+J/F7 usa os módulos salvos e mantém fonte principal alterado em memória.
- testar-p-modulos, testar-p-registros e testar-manual aprovados. QEMU confirmou valor 42 pelo terminal e editor, erro de módulo com nome/linha/coluna e falha de divisão dentro da biblioteca. Manual capítulo 77, captura 112.
- Próximo: serviços privados de arquivos da VM, biblioteca de tipos e reais, ergonomia do editor e evolução do navegador.


## Etapa 29 — serviços de arquivo na VM LinguagemP
- Módulos publicados em 7f513ea6d05e0b3cc935edf2f89d66fde657c204. Regressão completa deste checkpoint: make -j3 testar saiu 0, 922 confirmações OK (não testes independentes).
- ler_arquivo, escrever_arquivo e arquivo_existe usam área /dados-p por fonte principal; bibliotecas compartilham identidade do principal. Texto de até 511 bytes, caminhos/nome limitados e sem travessias/executáveis/fontes. Gravação BRFS confirmada, erros explícitos.
- Proposta isolada passou testar-p-arquivos e testar-manual, inclusive persistência após reiniciar, isolamento, módulo, recusa e sobrescrita. Manual capítulo 78, captura 113.
- Próximo: reais decimais na VM, já em validação separada.


## Etapa 30 — reais decimais e matemática na VM P
- Arquivos P publicados em 95816e5174a3a613a112604f2c2d1b33178b8688. Testes do checkout integrado testar-p-arquivos e testar-manual passaram.
- Tipo real de quatro casas (decimal fixo no kernel sem FPU), promoção de inteiros, operações, funções, campos/matrizes, entrada e raiz/potencia/arredondar/real_para_cadeia. Limites e precisão documentados; ELF usa reais x87.
- Proposta isolada passou testar-p-reais (10 mil pares de referência, VM e QEMU), testar-manual e testar-p-cadeias, sem advertências. EXEMPLO reais, manual capítulo 79, capturas 114–115.
- Próximo: navegador com abas e ergonomia Furya Code.


## Etapa 31 — navegador com abas independentes
- Reais P publicados em f0110aed7405ddcc0b98491d38db892d99908282. Testes do checkout testar-p-reais, testar-manual e testar-p-cadeias aprovados.
- Furya Web: três documentos/históricos independentes, faixa de abas, atalhos Ctrl+T/Tab/W/L/R, domínio digitado vira HTTPS. Transferência ativa pode terminar em segundo plano, nova navegação interrompe anterior; um transporte TCP, sem alterar isolamento do gateway.
- Cópia isolada passou testar-navegador, testar-favoritos e testar_web_abas.py, capturas 116–117. Manual capítulo 80. Testes adicionais de clique e HTTPS no checkout principal.
- Próximo: localizar texto na página, experiência do editor.


## Etapa 32 — imagens reais no Furya Web
- Abas publicadas em 569ce0b311c764eb835587777ec9d5cac9a897a6. Regressão completa saiu 0, 971 confirmações OK (não testes independentes). HTTPS example.com e IANA reaprovado.
- Parser HTTP aceita PPM/BMP limitados e HTML img como link explícito com alt, sem baixar imagens automaticamente. Decodificação de pixels no kernel, imagem por aba e erros seguros. Gateway público converte formatos raster com Pillow opcional, limite de 1 MiB/4 milhões de pixels e 112×80 no PPM, TLS/DNS/IP continuam validados. Requisitar P rejeita binário.
- Proposta isolada passou testar-navegador, testar-p-rede, parser/gateway e testar_web_imagens.py --internet. Imagem 96x64 local e PNG público https://httpbin.org/image/png recebido e convertido 80x80; captura 119–121. Manual capítulo 81.
- Próximo: busca na página e seleção/clipboard do editor, já aprovados isoladamente.


## Etapa 33 — buscar texto no navegador
- Imagens HTTP/HTTPS publicadas em 1e2ece77008a1e5c60bac0aed4136949a18aa010. Testes integrados testar-web-imagens-publicas, testar-navegador e testar-p-rede aprovados novamente.
- Ctrl+F busca local em texto renderizado, contagem 1/total, destaque de linha/trecho, próxima/anterior circular e estado por aba. Consulta não sai da VM; ignora caixa ASCII e aceita acentos do teclado.
- Cópia isolada confirmou 200 ocorrências no /grande, avanço/retorno, resultado ausente, aba preservada e nenhuma requisição causada pela busca. Manual capítulo 82, capturas 125–126.
- Próximo: seleção, clipboard e undo de blocos no Furya Code.


## Etapa 34 — editor com seleção, clipboard e undo de blocos
- Busca no navegador publicada em 13d3b1c9682ce8a9aa14e24e7e31e75976f7860a. Testes integrados testar-web-busca, testar-navegador e testar-web-imagens aprovados.
- Furya Code com seleção por teclado/arraste, clipboard interno de 8 KiB por aplicação, cut/copy/paste entre abas, substituição em um passo e undo/redo de blocos. Histórico separado de 128 operações/16 KiB por aba, proteção contra alterações excessivas, seleção na barra de estado.
- Proposta isolada passou testar-ide, testar-ide-diagnosticos e testar_ide_selecao.py com teclado e mouse, 512 bytes persistidos e undo/redo. Manual capítulo 83, capturas 122–124.
- Próximo: recuo automático e Ctrl+G; projeto P continua em evolução.


## Etapa 35 — recuo automático e navegação por linha no editor
- Seleção e clipboard publicados em d9b65b40d56f21b631ad4595ac5a120876f121a4. Testes integrados testar-ide, testar-ide-diagnosticos e testar-ide-selecao passaram.
- Autoindentação P em Enter e chaves, Ctrl+I configurável, Tab/Shift+Tab para linhas/blocos e Ctrl+G para linha real. Undo de bloco preservado, texto simples sem recuo P.
- Proposta isolada passou testar-ide, testar-ide-diagnosticos, testar-p-vm-entrada e testar_ide_recuo.py, código recuado executou 42, bloco/undo, linha 4 e toggle. Manual capítulo 84, capturas 127–128.
- Próximo: compatibilidade adicional da VM LinguagemP (efeitos e serviços de tempo), ergonomia e robustez.


## Etapa 36 — efeitos transitivos e relógio cooperativo na VM P
- Recuo/Ctrl+G publicado em d972c1930dd1eb79db8392c8813502c92c1cb5ee. Regressão integral do checkpoint saiu 0 com 1014 confirmações OK (não testes distintos).
- Efeitos declarados checados por ponto fixo de seis bits através de funções/módulos/recursão. Legados sem anotação mantidos, efeitos inferidos nos chamadores anotados, extensão nenhum e diagnósticos EFX001/002. agora, esperar(0..600000 ms), aleatorio não criptográfico.
- Proposta isolada passou host, testar-manual/testar-p-modulos e QEMU: intervalo real de 3s, terminal responsivo, erro de efeito, aleatorio, captura 129–131. Manual capítulo 85.
- Próximo: HTTP/HTTPS da VM, escolha e refinamentos escalares já aprovados isoladamente.


## Etapa 37 — HTTP/HTTPS cooperativo diretamente na VM P
- Efeitos/tempo publicados em 6aa606e13e12c54cc5fe0f45c14c7ba44b16214d. Testes integrados testar-p-efeitos e testar-manual passaram.
- requisitar() devolve apenas texto completo até 511 bytes; requisitar_trecho() devolve prefixo com indicação parcial. Pendente sem consumir passos, socket compartilhado com posse do PID, prazo 15s e três redirecionamentos locais, PARAR libera. Mesmo gateway seguro, REDE=2 opt-in, efeitos rede.
- Proposta isolada passou testar-manual e testar_p_vm_rede.py --internet: laboratório, limite e 511 B, 403, redirect, concorrência/encerrar, offline e HTTPS público httpbin.org/robots.txt. Capturas 132–133, manual capítulo 86.
- Próximo: escolha nativa e refinamento escalar.


## Etapa 38 — escolha/caso/padrao nativos
- HTTP/HTTPS VM publicado em 18dfdf6c7a67fbaf233f141c03bb946c6b441554. Testes integrados testar-p-vm-rede-publica, testar-p-efeitos e testar-manual passaram.
- Escolha avalia o seletor inteiro uma vez; casos literais (32), padrão final, escopo e saída implícita. Pare respeita construção mais próxima, continue busca laço externo. Diagnóstico de duplicatas e tipos.
- Proposta isolada passou host, testar-p-fluxo/testar-manual e QEMU com EXEMPLO escolha, 42 e erro de caso repetido. Manual capítulo 87, capturas 134–135.
- Próximo: refinamentos escalares com guarda.


## Etapa 39 — refinamentos escalares nativos
- Escolha publicada em 90b54341c6d2b70d109607a7d884cf38f543fe8f. Testes integrados testar-p-escolha, testar-p-fluxo e testar-manual passaram.
- Tipos inteiro{min..max} e real{min..max} de variável local escalar com inicialização; literais conhecidos rejeitados estaticamente e guarda para valores dinâmicos antes de atribuição. Não permite ler direto, composta, incremento ou vetor refinado.
- Proposta isolada passou host/manual/QEMU: exemplo mês 7/nota 8.5, literal 13 recusado, valor de função fora da faixa isoladamente bloqueado. Manual capítulo 88, capturas 136–137.
- Próximo: Blood tests nativos com provedores isolados.


## Etapa 40 — Blood tests nativos com provedores isolados
- Refinamentos publicados em c06a525cbd286c0978dc22ea53952362d9dfeda1. Testes integrados testar-p-refinamento, testar-p-escolha e testar-manual passaram.
- Blood tests do principal compilados para VM e executados antes de inicio. Prover de FS/rede/relógio/aleatório, afirmar com mensagem, provedores limpos, GC, falha de execução isolada e retorno 1 bloqueando inicio. Não lê/grava BRFS, abre socket ou console durante teste; relógio e esperar simulados.
- Proposta isolada passou host, manual e QEMU sem NIC; exemplo de serviços simulados, ocultação de gravação, afirmação falha, leitura real proibida, segundo teste ainda executado e EXEMPLO testes. Manual capítulo 89, capturas 138–139.
- Próximo: ownership escalar e modelos da VM, depois biblioteca e recursos de sistema.


## Etapa 41 — ownership local na VM nativa
- Blood tests publicados em 866a8ab548c96d2cae50090e99c631584cf9c5a2. Regressão integral saiu 0 com 1090 confirmações OK (não testes distintos).
- mover/emprestar escalares, empréstimos liberados por identidade lexical, sombra, mutação protegida, fonte movida indisponível e fuga conservadora. juntar como comando altera destino mutável, expressão continua pura.
- Proposta isolada passou 12 recusas host, testar-manual/testar-p-cadeias e QEMU com fonte original de ownership: Furya | sombra | Furya OS e OWN001/002/004/005. EXEMPLO posse, manual capítulo 90, capturas 140–141.
- Próximo: modelos e vetores de registros, já aprovados isoladamente.

## Etapas 42–45 — modelos, vetores de registros, scripts estruturados e substituição
- Verificação de modelos por BFS na VM; executada fonte original, contraexemplo mínimo, diagnósticos e EXEMPLO modelo (91).
- Vetores de registros planos, campos indexados, validação de índices e coleta de cadeias; EXEMPLO regvetor (92).
- BRSH: SE/SENAO/ENQUANTO, TESTAR, CALCULAR, PARE/CONTINUE; orçamento de passos (93).
- Furya Code: Ctrl+H, busca/substituição individual/global literal, desfazer/refazer e persistência (94).
- Quatro propostas isoladas passaram os testes respectivos; integração conjunta terá regressão completa. Capturas 142–148.

## Etapa 46 — argumentos de linha de comando da VM P
- EXECUTAR literal e EXECUTAR-APP expandido, argumento(0) caminho e 1..9 argumentos, quantidade_argumentos(), cópia privada e limite de 95 bytes.
- Proposta isolada QEMU passou execução pelo editor sem argumentos extras, aspas com espaços e vazio, variável expandida, limite e índice inválido. Captura 149, capítulo 95.
- Testes focados integrados das etapas 42–45 saíram 0 (199 confirmações OK), argumentos e compatibilidade P/BRSH/ELF/PE também (87 confirmações OK), incluindo módulos, matrizes, registros, scripts, trabalhos, seleção e diagnósticos.


## Etapas 47–52 — produtividade, BRSH e estruturas P
- Ctrl+P abertura rápida, proteção das três abas modificadas (96); GET textual explícito no Furya Web, codificação e bloqueios de formulário (97).
- BRSH PATH virtual, QUAL e prioridade de comandos internos (98); P registros aninhados e matrizes de registros, validação de eixos (99).
- Ctrl+Shift+P paleta de 15 ações reais do Furya Code (100); Tab completa comandos/caminhos simples do BRSH (101).
- Propostas isoladas passaram testes hospedados/QEMU, incluindo abas/busca do navegador, vetores/matrizes/registros/módulos P, abertura rápida e PATH. Capturas 150–159.
- Regressão integral do checkpoint f4fe0c1 terminou às 08:10 BRT, exit 0 e 1179 confirmações OK. Nova regressão do conjunto 47–52 iniciada após esse resultado.


## Etapas 53–57 — cópia, depuração, exportação, temas e apelidos
- Cópia por valor de registros P, subcampos e elementos (102); depurador cooperativo de VM com Ctrl+D e DEP-* (103).
- Exportação explícita Ctrl+S, texto/PPM a /downloads com prova de bytes no BRFS3 (104).
- Temas Furya/Nebula/Âmbar persistentes no BRFS, pixels verificados e reinício (105).
- Apelidos brasileiros efetivos, FILTRAR -I/-V e transferências por tipo (106).
- Propostas isoladas testadas; capturas 160–168.

## Etapa 58 — funções de registro P
- Assinaturas aceitam registros nominais de tipos previamente declarados, cópia de argumentos e retorno, chamadas recursivas, coletor de cadeias e diagnóstico de retorno ausente. EXEMPLO funcoes-registro, capítulo 107; capturas 169–170.
- Publicado checkpoint 47–52 em 41d9651f9f7022604c057b5507777b272958f60e: regressão integral terminou 08:22 BRT, 1246 confirmações OK, exit 0. Etapas 53–57 passaram 137 confirmações focadas integradas; polimento dos temas e funções de registro testados isoladamente (exit 0). Iniciada validação final conjunta.
- Validação final focada das etapas 53–58 concluída 08:24 BRT, exit 0, 124 confirmações OK; funções P, depuração, exportação, temas, aliases, manual, registros, paleta e ambiente verificados em conjunto.


## Etapas 59–63
- Terminal BRSH integrado ao editor, execução/debug no painel (108); histórico local do navegador (109); pesquisa reversa BRSH (110); pares automáticos opcionais P (111); operações de texto UTF-8, conversão, caixa e substituição da VM (112).
- Propostas isoladas com testes reais. Capturas 171–178. Validação isolada combinada: 97 confirmações OK (59–63) e 46 OK (59–64), exit 0. Regressão integral d0b19e5 concluída às 08:37 BRT: 1317 confirmações OK, exit 0.

## Etapa 64 — contratos de função P
- Refinamentos escalares nos parâmetros/retorno, guarda estática/dinâmica, mutações protegidas e retorno obrigatório. Capítulo 113, captura 179.

## Etapa 65 — utilitários de arquivos BRSH
- ARVORE, ESPACO e BUSCAR-ARQUIVO, caminhos BRFS, leitura apenas, árvore ordenada, contagem lógica sem falsos prefixos, busca por nome e integração com pipes. Capítulo 114, captura 180. Teste isolado 19 confirmações OK, exit 0.

- Validação focada no checkout principal, etapas 59–65, encerrada às 08:38 BRT: 78 confirmações OK, exit 0.

## Etapas 66–73
- 66: pontos de parada por PC/linha/unidade, 32 confirmações focadas isoladas incluindo depurador anterior, captura 181.
- 67: inspeção tipada por nome, escopo e quadro, 35 confirmações isoladas incluindo pontos, captura 182.
- 68: zoom de leitura 100–200% por aba, reflow, pesquisa e clique de link, 27 confirmações isoladas com regressões de pesquisa/consulta, capturas 183–185.
- 69: painel Configurações, temas e teclado reais, 36 confirmações isoladas incluindo desktop/tema, capturas 186–188.
- 70: símbolos do buffer P Ctrl+Shift+O, 23 confirmações isoladas com paleta/terminal, captura 189.
- 71: referências locais seguras Tipo*/Tipo**, vida lexical e tipos, testes host com UBSan trap aprovados, captura 190; QEMU e regressões de variáveis/ownership/refinamento aprovadas, 64 confirmações OK, exit 0. Teste inicial corrigido por foco F1 entre editores (não falha do compilador).

- 72: âncoras HTML id/name, salto local/cross-documento, UTF-8 preservado, teste host UBSan trap e QEMU de navegação aprovados. Capturas 191–192; regressões de zoom/histórico também aprovadas: 26 confirmações OK, exit 0.

- 73: aliases pessoais com catálogo, COMP/QUAL/AJUDA, pipes e comandos legados, captura 193; teste principal isolado 22 confirmações OK, regressões de aliases/completar aprovadas, 47 confirmações OK no conjunto, exit 0.
- Checkpoint a0129cda087eda8205155f81f8a8fb8f35cd01e8 (59–65): regressão integral 1382 confirmações OK, exit 0 às 08:51 BRT. Integração isolada 66–72: 116 confirmações OK, exit 0.

- Validação focada no checkout principal 66–73: 138 confirmações OK, exit 0 às 08:53 BRT.

## Etapas 74–79
- 74: globais escalares privadas por processo, efeito estado e snapshot blood, GC, depuração, host UBSan trap (dois processos) e QEMU aprovados (194–195).
- 75: CLI P verificar/depurar/executar, fonte vazia/binária/ausente recusada. Provas QEMU aprovadas (196).
- 76: RTC CMOS real, DATA e relógio de interface, teste host de BCD/binário/bissexto e QEMU fixado, captura 197. Regressões CLI/RTC/VM/desktop: 94 confirmações OK, exit 0.
- 77: busca gráfica BRFS (198–199); 78: formatação de recuo P (200). Provas isoladas aprovadas, regressões vizinhas aprovadas: 57 confirmações OK conjunto, exit 0.
- 79: data_hora() ligada ao RTC, efeito relógio e mock 1970 determinístico, host UBSan trap aprovado, QEMU real aprovado (201), harness corrigido para dois-pontos.

- Regressão integral checkpoint 0f66363: 1490 confirmações OK, exit 0, concluída 09:07 BRT. Prova isolada integrada 74–79 corrigida: 79 confirmações OK, exit 0.

- Validação focada 74–79 no checkout principal: 79 confirmações OK, exit 0 às 09:09 BRT.

## Etapas 80–85
- 80: IPC nativo P↔P e P↔ELF/BRX/PE (texto/hex, efeito ipc, fila e limpeza), host UBSan trap real, QEMU e regressões 78 OK exit0 (202–203).
- 81: definição P Ctrl+Shift+G em módulos reais; símbolos globais sem contar parâmetros. Isolado e regressões corrigidas 70 OK exit0 junto com leitura/HTTP (204).
- 82: Furya Web offline brfs:/, links/favoritos/histórico/exportação sem GET (205).
- 83: leitura preformatada, tabelas, entidades numéricas Unicode, parser host e QEMU (207–208).
- 84: JSON nativo puro, MIME JSON HTTP/gateway com segurança intacta, host UBSan trap, gateway 7 testes, GET real no laboratório. QEMU conjunto JSON/leitura/offline 28 OK exit0 (206).
- 85: utilitários P FS privados com consistência do editor, exemplo arquivos-util (209), QEMU e regressões de arquivos, blood e efeito aprovadas: 69 confirmações OK, exit 0.

- Regressão integral checkpoint 679cc1e: 1556 confirmações OK, exit 0 às 09:24 BRT. Validação isolada combinada 80–85: 100 confirmações OK, exit 0 às 09:27 BRT. Corrigida dependência de ligação do harness do manual (IPC e JSON).

- Validação focada 80–85 no checkout principal: 100 confirmações OK, exit 0 às 09:28 BRT.

## Etapas 86–91
- 86: clipboard texto de sessão entre IDE, BRSH, Web e Explorador, colagem segura sem execução; teste e regressões 67 OK exit0 (210).
- 87: comentário de linhas P Ctrl+/, operação reversível e paleta; 33 OK exit0 (211).
- 88: perfil de aliases explícito, validação integral, proteção do destino, limpar histórico; 60 OK exit0 (212).
- 89: Ctrl+Enter link em nova aba, Ctrl+Shift+C página textual para IDE; 39 OK exit0 (213–214).
- 90: globais em módulos P, inicialização ordenada e diagnóstico correto; UBSan trap host e 79 OK exit0 em QEMU/regressões (215).
- 91: scrollback BRSH buffer circular de 256 linhas e Ctrl+PgUp/PgDn, 59 confirmações OK exit0, capturas verificadas (216–217).

- Regressão integral checkpoint ce66445: 1625 confirmações OK, exit 0 às 09:44 BRT. Validação isolada combinada 86–91: 97 confirmações OK, exit 0.

- Validação focada 86–91 no checkout principal: 97 confirmações OK, exit 0 às 09:45 BRT.

## Etapas 92–101
- 92: sugestões em módulos transitivos, buffers não salvos e marcador M; 31 OK exit0 (218).
- 93: ler global tipado e para global mutável, host UBSan trap e 67 OK exit0 (219).
- 94: append de 2000 bytes real, recortes seguros UTF-8, tamanho, mocks e efeito; host UBSan trap e 81 OK exit0 (220).
- 95: teclado persistente e limpeza da clipboard por painel/BRSH, três boots; 21 OK no teste principal (221). Harness corrigido para barra ABNT.
- 96: cabeçalho BRSH caminho/status real e terminal integrado, prova visual e regressões 53 OK exit0 (222–224). Harness QMP corrigido para grave_accent.
- 97: vetores/matrizes globais P, ler, limites por eixo, módulos, GC e blood; host UBSan trap, 82 OK exit0 (225).
- 98: registros globais, cópia de/local/global/retorno e parâmetro, aninhamento e limites; host UBSan trap, 81 OK exit0 (226).
- 99: biblioteca textual PT-BR, divisão, aparar, prefixo/sufixo, repetição e validade UTF-8, host UBSan trap e 59 OK exit0 (227).
- 100: menu Iniciar Ctrl+Esc/Super, pesquisa sem acentos, teclado/mouse, contagem real de apps; 51 OK exit0 (228–230).
- 101: monitor real P/nativos com abas e métricas, 52 OK exit0, capturas verificadas e alinhamento de cabeçalho refinado (231–232).

- Regressão integral checkpoint 5a5f97b: 1693 confirmações OK, exit 0 às 10:02 BRT. Validação isolada combinada 92–101: 142 confirmações OK, exit 0.

- Validação focada 92–101 no checkout principal: 142 confirmações OK, exit 0 às 10:04 BRT.


## Etapas 102–113
- 102–103: novo buffer e pesquisa BRFS no IDE, arquivos não salvos, 36 OK exit0 (233–237).
- 104–105: geração segura de projeto e exportação BRFS host somente leitura, 62 OK exit0 (238–239).
- 106: inspeção de elementos P, 86 OK exit0 (240).
- 107: depuração gráfica integrada ao IDE, 49 OK exit0 (241–242).
- 108: superfícies privadas P e biblioteca gráfica, host UBSan e 105 OK exit0 (243–244).
- 109: linhas, círculos e mouse P, 81 OK exit0 (245–246).
- 110: jogo da velha P com clique, vitória de ambos, reinício e capacidade de 2048 instruções, 8 OK exit0 (247–249).
- 111–112: geração de projetos gráficos P, catálogo de exemplos e página inicial Web offline, 136 OK exit0 (250–252).
- 113: fonte HTML por aba, busca, cópia/exportação inerte e retorno à leitura (253–254).

- Regressão integral checkpoint 0a86612: 1798 confirmações OK, exit 0 às 10:25 BRT. Validação isolada combinada 102–113: 136 confirmações OK, exit 0.

- Validação focada 102–113 no checkout principal: 136 confirmações OK, exit 0.


## Etapas 114–123
- 114–115: extensão ABI gráfica nativa e P ELF, 14 OK exit0 (255–257).
- 116: biblioteca UTF-8 P ELF, 11 OK exit0 (258).
- 117: argumentos e nome P ELF, 12 OK exit0 (259).
- 118: arquivos privados, append, recorte, validação e proteção do editor, 12 OK exit0 (260).
- 119: rodinha PS/2 real, navegador, manual e terminal, 12 OK exit0 (261–264).
- 120: JSON compartilhado, correção lexer/gerador de cadeias e impressão literal de formatos, 11 OK exit0 (265).
- 121: efeito IPC e dois processos P ELF reais, blood, fechamento e memória, 13 OK exit0 (266).
- 122: RTC P ELF e relógio simulado, 9 OK exit0 (267).
- 123: rolador do IDE independente do cursor, barra e terminal integrado, 9 OK exit0 (268–271).

- Regressão integral checkpoint 524d517: 1897 confirmações OK, exit 0. Validação isolada combinada 114–123: 213 confirmações OK, exit 0.

- Validação focada 114–123 no checkout principal: 213 confirmações OK, exit 0.


## Etapas 124–132 (prioridade alterada por Pedro às 10:38 BRT: internet e gráficos)
- 124: DNS A/CNAME público real via QEMU, parser host UBSan e 7 OK exit0; imagem272.
- 125: HTTP direto TCP/IP nativo, framing direto e rejeição IPv4 privados; parser host, exemplo HTTP 200 público e HTTPS gateway comprovados 9 OK exit0 (273–274). REDE=3 opt-in, sem TLS nativo.
- 126–127: HD 1024x768, fonte UI aberta OFL, desktop F12 e janela/editor maiores, teste HD 9 OK exit0 (275–279); UI Web e boot refinados, regressões 77 OK exit0.
- 128: leitura automática de HTML grande e modo explícito, fonte rotulada; testes gateway e conteúdo RFC 9110 real, 10 OK exit0 (280–282).
- 129: URLs 255 bytes, segmentação TCP de pedido >512, validação de memória; 83 OK em regressões isoladas mais 6 OK exit0 no pedido longo (283).
- 130: Ctrl+K, pesquisa DuckDuckGo Lite e Wikipédia, codificação e Enter explícito; 6 OK exit0 com HTTP 200 reais (284–286).
- 131: redimensionar janela HD por mouse, edição e gravação preservadas, 7 OK exit0 (287–288).
- 132: extração da região principal em artigos/pesquisa, testes host e pesquisa pública real com resultados visuais confirmados.

- 133: painel local de rede, IPv4/DHCP/DNS e contadores reais; clique no desktop, atualizar sem GET, teste explícito, 10 OK exit0 (290–291).
- Validação combinada isolada 124–132: 220 OK exit0.

- Regressão integral checkpoint 0985981: 2000 confirmações OK, exit 0. Validação combinada 124–133 com regressões offline e internet pública explícita: 200 confirmações OK, exit 0.

- Validação focada 124–133 no checkout principal, inclusive DNS/HTTP direto, HTTPS, leitor e pesquisa públicos reais: 200 confirmações OK, exit 0.

## Etapas 134–138
- 134: BMP indexado 8 bits, exportação byte a byte BRFS3 e conversão JPEG pública via gateway; 9 + 6 OK exit0 (292–294).
- 135: favoritos rápidos, reabrir aba e sugestões locais sem GET; 8 OK exit0 (295–296).
- 136: Full HD 1920x1080, reserva mapeada de 8294400 bytes, escalas até 4, clique e quadros recuperados (297–300).
- 137: Aurora/Grade/Minimal persistentes, interface FHD responsiva, rasterização por linhas otimizada e validação de pixels (301–304).
- 138: painel FHD do navegador com ações reais, prévia de link e ausência de GET involuntário, 7 OK exit0 (305–309).
- Validação integrada isolada 134–137: 250 confirmações OK, exit 0 após otimização e espera pelo canvas realmente renderizado.
- 139: Furya Draw em P VM e ELF32, ABI 89 e ponteiro privado, traço real por arrastar, limpeza, menu e RAM recuperada: 11 OK exit0 (310–313).
- 140: última resposta pública confirmada (código, modo e idade), HTTP direto e HTTPS gateway reais; orçamento gráfico P limitado a 32 instruções por ciclo para reduzir latência, mantendo depuração. 58 OK exit0 incluindo Furya Draw novamente (314–318).
- 141: cache DNS A/CNAME com TTL, limite de oito entradas, reset DHCP e expiração, host UBSan e 13 OK exit0 com HTTP público repetido (uma consulta DNS), HTTPS gateway comprovado (319–324).
- 142: remontagem TCP bounded, host UBSan e validação de leitura de socket sem lacunas, overlap conflitante e FIN antecipado.

- Validação isolada etapa 142 e regressões de rede: 57 confirmações OK, exit 0 (DNS cache, TCP, navegador, pesquisa pública real e diagnóstico offline).
- 143: dock FHD central com ícones e encaixe teclado/mouse, restauração e preview, regressão HD preservada (325–329).
- Regressão integral anterior 68ddd94: 2034 confirmações OK, exit 0 às 11:29 BRT.

- Validação principal 134–143: 328 confirmações OK antes de uma corrida do teste público (título igual entre HTTP direto e HTTPS). Corrigida espera pela nova resposta; os dois testes públicos reexecutados serialmente, 25 OK exit0. Nenhuma regressão funcional observada. Foto JPEG, DNS cache e HTTP/HTTPS públicos reais confirmados.

## Etapas 144–154
- 144: Furya Dev P VM/ELF com JSON real do GitHub API, barras KiB, botão explícito e fallback offline; 13 OK exit0 inicial, revalidado com novos controles (330–331).
- 145: fila FIFO de três abas, sem descartar transferência ativa, cancelamento antes do GET; 32 OK exit0 (332–334).
- 146: Alt+Tab, Alt+F4, duplo clique título, menu viewport/roda; regressões HD e menu (335–336).
- 147: gzip/deflate limitados no gateway, 10 testes host OK; integrada aos testes de pesquisa, JPEG real, Furya Dev VM/ELF. 51 OK exit0 na combinação 144/146/147.
- 148: cartão de progresso com quantidade real, botão X, cancelamento e próxima página preservada (337–338).
- 149: conversão inteira/real P VM/ELF; limites, vírgula brasileira, blood e erro isolado (339).
- 150: BRSH NAVEGADOR URL/--REDE/--DIRETO/--PESQUISAR/--WIKI, testes offline/laboratório e pesquisa real pública (340–341).
- 151: página inicial FHD, busca clicável sem GET prematuro (342–343).
- 152: interpolação bilinear BMP 8 bits, exportação idêntica e JPEG público real; 79 OK exit0 nas etapas 148–152 e regressões.
- 153: abrir HTML e JSON BRFS pelo explorador, tecla e botão, 26 OK exit0 (344–346).
- 154: cartões reais de RAM, arquivos, tempo/armazenamento e abertura Furya Code (347–348).

- 154: validação isolada do painel desktop e regressões de rede/encaixe: 26 confirmações OK, exit 0.
- 155: revisão de qualidade de dados do Furya Dev (inválidos não viram gráficos), cor de paleta fiel, recorte seguro e testes de pesquisa exigindo HTTP 200.
- 156: correção de cliques intermitentes durante rasterização FHD detectados em integração; fila limitada de bordas PS/2 com timestamp, aplicação da posição final antes de soltar e testes de duplo clique/restauração.

- Regressão integral 0848ce8: 2105 confirmações OK, exit0 às 11:56 BRT. Após corrigir a perda de bordas de clique detectada na integração isolada, a validação conjunta de janelas, P Draw/Dev, BRSH Web, fila, UI, explorador, rolagem e imagens registrou 140 confirmações OK, exit0.

- Validação principal 144–156: 269 confirmações OK antes de detectar uma regressão real em HTML grande comprimido. Corrigido gateway: HTML acima do limite descomprimido tenta uma vez a mesma URL com identity, preservando a leitura parcial e bloqueios; 11 testes host OK, RFC público real 10 OK exit0. Reteste de alvos restantes/rede pública: 78 OK exit0, incluindo busca pública, DNS cache, HTTP direto, HTTPS gateway, JPEG e Furya Dev. Todos os componentes passaram; iniciou-se preparação para regressão integral final.

## Encerramento de 01/01/2027
- Código publicado 5c26c36: construção limpa a partir da árvore Git, 24 confirmações OK e exit 0, incluindo boot Full HD, HTTP direto e HTTPS gateway reais.
- Regressão integral final no checkout principal: 2177 confirmações OK, exit 0 às 12:28 BRT; os três testes P agora aguardam explicitamente cada novo prompt APP>, sem alterar o kernel.
- Primeiro marco para Chromium: prova x86-64 independente em QEMU, 2 confirmações OK; modo longo / registradores de 64 bits em qemu64 e rejeição segura em qemu32. Ver docs/COMPATIBILIDADE_CHROMIUM.md. O kernel principal continua x86-32.
- Captura real do desktop Full HD incorporada ao README. Nenhum disco pessoal ou ambiente externo de produção foi alterado.

- Marco Chromium complementar: carga C freestanding compilada como ELF64, sem relocações e sem libc, invocada pela ABI System V AMD64; build limpo separado e 2 testes QEMU OK às 12:29 BRT (qemu64 executa C, qemu32 recusa).

## Retomada 12:57 BRT — arquitetura x64
- Marco 1: IDT 256 gates, INT3/UD2 recuperáveis, PIC/PIT com cinco IRQs reais, TSS/INT 80h ring 3; páginas 4 KiB RX e RW/NX, três #PF controladas e #GP por I/O negado. QEMU qemu64, qemu32 e qemu64,-nx: 3 OK, exit 0 às 13:00 BRT. ISO principal e disco pessoal intocados.
- Marco 2: raízes CR3 A-B-A, dados/pilhas privados; carregador C de ELF64 ET_EXEC com PT_LOAD RX/RW, BSS zerada, aplicação C real ring 3. 24 confirmações host UBSan (incl. 10 truncamentos e 1000 mutações) + 3 perfis QEMU OK às 13:03 BRT.
- Marco 3: mesmo ELF64 executado no Nobara e no Furya com SYSCALL real Linux AMD64; write/getpid/exit, mmap/mprotect/munmap, brk, arch_prctl FS, argc/argv/envp/auxv e PTEs para validação de buffers. 24 chamadas guest, 24 confirmações host UBSan e 3 QEMU OK às 13:09 BRT.
- Marco 4: mapa Multiboot validado para reserva 16–32 MiB, 4096 quadros físicos reais com bitmap, zero, reuso; mmap/brk dinâmicos e rollback sob exaustão real. 24+4 confirmações host UBSan, ELF Linux host e 4 QEMU OK às 13:13 BRT; CPU/RAM sem requisitos recusadas com segurança.
- Marco 5: RTC UTC validado, PIT monotônico/nanosleep, getrandom RDRAND ou ENOSYS, ramfs somente leitura com descritores independentes e pipe2/poll não bloqueantes. Mesmo ELF host e guest (55 syscalls), 30 confirmações host UBSan + 5 perfis QEMU aprovados em build limpo sem avisos às 13:18 BRT.
- Marco 6: planejador ELF64 estático/PIE, identificação de PT_INTERP/PT_DYNAMIC sem executar loader dinâmico, segundo ELF real de 3 PT_LOAD e seis páginas RX/R/RW, BSS 8 KiB e duas páginas de pilha; syscall de segunda página, 4096 quadros recuperados. Dois ELF host/guest, 34 confirmações UBSan e 5 perfis QEMU OK em build limpo às 13:22 BRT.
- Marco 7: runtime Linux unificado na VM ativa multipágina, auxv do plano ELF, heap após segmentos, CR3 e quatro tabelas exclusivas. Primeiro ELF 55 chamadas, segundo 60; saída com mmap/brk/TLS/FD/pipe abertos e #PF/#GP/#UD de ring3 recolhem todos os recursos, retomam o kernel e devolvem 4096 quadros. 34 confirmações host UBSan, 5 perfis QEMU OK em construção nova às 13:30 BRT.
- Marco 8: módulo ET_DYN e PIE executável sem intérprete em bases 0x440000/0x480000, R_X86_64_RELATIVE e RELRO; variante 0x4c0000 produz #PF real por escrita, recupera 4096 quadros. Quatro rejeições no guest sem plano parcial, 54 confirmações host UBSan, cinco perfis QEMU OK e build novo sem avisos às 13:38 BRT. Roteiro inclui portões de ABI dinâmica, motor headless offline e navegação nativa com sandbox.
- Marco 9: mesmo ELF PT_INTERP no Nobara e Furya, interpretador freestanding ring3 carrega libfurya-demo.so separada por open/read/mmap, resolve RELATIVE/GLOB_DAT/JUMP_SLOT transacional, aplica RELRO e salta AT_ENTRY com auxv autêntica. Três negativos host/guest preservam RELRO byte a byte e devolvem 4096 quadros; 57 confirmações host e 5 QEMU OK em build novo sem avisos às 13:47 BRT. Portão ABI dinâmica controlada atingido; glibc genuíno ainda não.
- Marco 10: caminhada PDE/PTE e seis PTs físicas exclusivas, janela 12 MiB, ELF RX/R/RW e BSS >2 MiB, mmap >2 MiB/até 4 MiB com mprotect cruzando PDE, exaustão parcial 40/64 rollback e #PF em guarda/NX/RO. 4096 quadros livres; 58 confirmações host + 3 planos locais glibc e 5 QEMU OK às 13:56 BRT. ld-linux/libc compilados no Nobara planejados, não executados no Furya.
- Marco 11: mmap MAP_PRIVATE de arquivo ramfs, offset, cauda zerada, NOREPLACE e FIXED apenas no pool próprio; mesmo ELF verifica bytes privados, independência de FD e mapeamento após close. Exaustão real na substituição preserva PTE e dados originais, na cópia devolve quadros; EOF, RWX, FIXED inválido rejeitados. 58 confirmações host, 5 QEMU, 4096 quadros recuperados às 14:02 BRT. Próximo: auxv e loader glibc genuíno opcional.
- Marco 12: pilha inicial de 512 bytes e auxv Linux ampliado (identidade, HWCAP, EXECFN, PLATFORM, RANDOM real/ausente); quatro syscalls UID/GID, 59/64 chamadas nas provas. FPU/SSE2 habilitadas com FXRSTOR64 limpo e estado XMM preservado em INT80, SYSCALL e IRQ PIT; CPUs sem SSE2 recusadas. 58 confirmações host + seis QEMU OK e 4096 quadros recuperados às 14:07 BRT. Próximo: ld.so genuíno local opcional, sem redistribuir bibliotecas.
- Marco 13: ld-linux genuíno glibc 2.43 executado em ring3 com --version; saída completa igual à do Nobara após writev real; syscalls 12/20/231, exit0, nenhuma falta e 4096 quadros devolvidos. Prova opt-in com cópia local não versionada, recusa sem RDRAND, 67 confirmações opcionais e 64 padrão, revalidados às 14:21 BRT. Próximo: módulo ramfs validado e ELF vinculado à libc genuína.
- Marco 14: módulo Multiboot único opt-in, RAM tipo1, cópia integral fora de kernel/pool/usuário, proteção supervisor RO/NX em 32–40 MiB. libc genuína 2.482.096 bytes em ramfs; hash FNV integral host/guest 3917570a65e8aeee, read/mmap privado, #PF real de ring3 e 4096 quadros devolvidos. RAM 36MiB, módulo ausente/duplicado/malformado recusados; 65 confirmações padrão e 75 opt-in às 14:29 BRT. Próximo: ELF PT_INTERP genuíno vinculado à libc.
- Marco 15: ELF real PIE/PT_INTERP/DT_NEEDED libc executado em ring3 pelo genuíno ld.so; strlen, getpid, write da glibc produzem saída idêntica ao Nobara, exit0, 26 syscalls, 3 RELRO, 4096 quadros recuperados. ABI int, access/pread/newfstatat, gettid/set_tid_address e consulta RLIMIT_STACK, sem robust/rseq falsos. 65 padrão, 68 loader, 78 app/módulo às 14:37 BRT. Pedro pediu foco no kernel, compatibilidade Linux/Windows e sistema de arquivos elegante em português; roteiro separado.
- Marco 16: VFS real read-only no x64, raiz em português, diretórios, inodes/aliases Linux sem duplicação, getdents64 com cookies e openat/stat relativos, validação de escape e permissões. 68/71/81 confirmações em builds padrão/ld.so/app glibc, Linux real preservado às 15:13 BRT. BRFS/desktop estável intocados. Próximo: parser PE32+ e fixture Win64.

- Marco 17: PE32+ AMD64 próprio linker i386pep carregado em 0x440000 (base preferida 0x140000000), DIR64, BSS, ABI MS x64 cinco argumentos e shadow space reais, PTEs R/RX/RW NX e 4096 quadros livres. 25 negativos específicos, seis truncamentos e duas bases inválidas host UBSan; 95/101/108 confirmações nos perfis padrão/ld.so/real glibc, exit0. Saída pela syscall Linux de laboratório, sem API Win32/imports reais. Kernel estável intocado. Próximo: heap real glibc ou VFS persistente; depois IAT e módulo Win64 próprio.

- Usabilidade 16h20 BRT: a seta PS/2 deixa de disparar a composição integral do desktop, overlay direto no framebuffer com restauração parcial, realce por regiões, fila 127 bordas e snapshot atômico, delta nove bits. Mediana QMP captura Full HD 198,9 → 13,4 ms (6 amostras, uma ainda ~202 ms em recomposição); 22/24 movimentos sem nova composição, cursor mediana 3,4 ms sem captura. 172 confirmações na edição corrigida, incluindo 800×600/HD/FHD, clique, arraste, desenho, navegador e desligamento. Ver docs/FLUIDEZ_MOUSE.md. Próximo: AJUDA categorizado no BRSH, depois heap Linux x64.

- AJUDA BRSH 16h38 BRT: catálogo único de 124 comandos internos, ordenados por nome em 12 categorias, índice e filtro, uma linha por comando (colunas até 48 caracteres), sintaxe detalhada quebrada entre palavras e aliases existentes preservados. O conjunto anterior de 62 entradas elegíveis a alias pessoal permanece o mesmo, inclusive exclusões de APELIDO/REMOVER-APELIDO. Limites de permissões/proprietários BRFS explícitos. Manual atualizado. 179 confirmações OK (SD/FHD 8+6, regressões shell/RTC/P 145, perfis de aliases 20); captura QEMU da janela mínima 420px conferida. Mouse revalidado na ISO principal, mediana FHD 13,0 ms e 800x600 5,5 ms, arraste e desenho passam. Pedro pediu retomar áreas críticas: heap Linux x64, VFS persistente em volume temporário, Win64 imports. Não migrar disco pessoal.

- Marco 18: heap Linux x64 por perfil (8 páginas legado, 256 páginas glibc), limites, reserva sem sobreposição, prova no máximo 1 MiB e rollback com 40 quadros livres; dados/PTE anteriores preservados e zero vazamentos. ELF real com libc malloc/calloc/realloc/free, calloc overflow ENOMEM, brk e mmap/munmap, 33 syscalls, 3 RELRO, exit0 e 4096 quadros recuperados. 98/101/113 confirmações OK em builds novos. Próximo: leitura de BRFS persistente em disco virtual temporário, depois integrar namespace VFS e imports Win64.

- Marco 19: BRFS3 real leitura ATA PIO x64 opt-in, bancos validados/ordenados/transacionais e montagem /volumes/brfs por VFS, nomes longos, stat/getdents/pread/read/mmap privado, EROFS, PDEs supervisor RO/NX e #PF/4096 quadros. Furya 32 bits escreveu e sincronizou disco temporário, x64 leu o mesmo volume com SHA256 intacto. 106/109/121 padrão/ld/glibc, 111 BRFS opt-in e oito ponte, todos exit0. Nenhum dado pessoal, nenhuma gravação x64. Próximos: imports Win64 e VFS persistente transacional.

- Marco 20: PE64 real com ILT/IAT e imports nomeados GetCurrentProcessId/ExitProcess em módulo próprio RX, IAT RO/NX, retorno 37, #PF de escrita na IAT com conteúdo preservado, 4096 quadros recuperados. 134/137/149/139 confirmações padrão/loader/glibc/BRFS, todas exit0. Sem DLL externa ou suporte Win64 geral. Próximo: integrar libc genuína e montagem persistente em regiões supervisor separadas.

- Marco 21: glibc e BRFS3 coexistem (32–40/40–48 MiB; reservas independentes, duas provas #PF supervisor e recuperação de 4096 quadros). ELF glibc real open/openat/fstat/pread/read/lseek/close/opendir/readdir/closedir, inode/tipo, EOF e EROFS; O_NONBLOCK aceito como dica inerte no read-only. Banco atual/anterior, corrupção, RAM44 e capacidade inválida; glibc permanece ativa sem montagem. Ponte x86-32 → x64 glibc leu arquivo real com SHA256 do disco intacto. 135/138/150/140/152 confirmações nos perfis padrão/loader/glibc/BRFS/combinado, oito ponte, todos exit0. Não há gravação x64 nem alteração de dados pessoais. Próximo: ABI de sincronização/threads Linux e ampliação de APIs Win64 próprias.

- Marco 22: PE64 próprio com quatro imports reais de Kernel32, stdout/stderr por GetStdHandle/WriteFile e contagem, preservação RSI/RDI, erros de handle, ponteiro, tamanho, overlapped, contagem RO/nula e sobreposição; zero bytes indevidos. ExitProcess(42), 12 syscalls, IAT RO/NX, módulo RX e 4096 quadros livres. 143/146/158/148/163 confirmações padrão/loader/glibc/BRFS/combinado, exit0. Sem DLL externa ou compatibilidade ampla. Próximo: utilitário Linux real, arquivos e sincronização.

- Marco 23: cat genuíno GNU coreutils 9.10 do Nobara (cópia local byte a byte, não recompilada) no Furya x64 via glibc/ld.so real. Arquivos ramfs/BRFS lidos pelo caminho nativo, bytes e exit0, 4096 quadros recuperados. Nova gestão std fd0–2 por processo, fstat, fcntl F_GETFD/F_GETFL, lseek ESPIPE, fechamento e fadvise de arquivos com negativos. 145/148/160/150/165 perfis anteriores e 164 cat opt-in exit0. Sem redistribuição de cat ou libc, sem gravação no volume. Próximo: threads/clone e sincronização incremental.

- Marco 24: clone e sched_yield reais no perfil 24, duas threads no mesmo CR3, quatro trocas, TLS FS, RBP, XMM15, pilhas e clear_child_tid privados, PID comum/TID distinto, FD/posição compartilhados, saída da filha retoma pai; negativos flags/stack/TLS/excesso, 4096 quadros. Sem preempção, futex ou pthread geral. Próximo futex real e então pilhas dinâmicas.

- Marco 25: futex WAIT/WAKE privado/compartilhado real no escalonador cooperativo, seis trocas, duas esperas, wake explícito e automático clear_child_tid; mismatch/EAGAIN, ponteiros/flags/timeout negativos, yield pula waiter. Sem espera indefinida na ausência de executor (EDEADLK), sem multiprocesso ou bitset. 147/150/162/152/167/169 confirmações em seis perfis, exit0, 4096 quadros recuperados. Próximo clone3 e stack mmap.

- Marco 26: clone3(435) real estrutura de 88 bytes, stack mmap 8 KiB/guard 4 KiB não presente, TLS/TID validados, parent_tid e child_tid real, EBUSY ao alterar mprotect/munmap/MAP_FIXED enquanto viva. Prova de dois contextos, WAIT, wake clear_child_tid, desmapeamento pós-join e 4096 quadros recuperados. Sem pthread genuíno ainda; próximo perfil opt-in com pthread e stack maior.

- Marco 27: pthread_create/pthread_join originais da glibc no kernel x64, stack64 KiB + guard, TLS independente, PID comum/TID filho, retorno123 e dados compartilhados. Clone3 tamanhos64/80/88 e guard incluído, mmap grupos transacionais, MAP_STACK, futex WAIT_BITSET integral e compartilhado, ctid wake, trace por thread; 44 syscalls, exit0, 4096 quadros. Sem sinais/preempção/cancelamento/robust/rseq; uma filha por processo. Próximo reuso de threads e ampliar semânticas reais.

- Marco 28: três pthread_create/join genuínos consecutivos no mesmo processo, TIDs distintos, TLS inicializado novamente, retorno123/124/125, contexto da filha apagado e região de memória desprotegida após exit. 66 syscalls, 3 clone3/3 futex/3 exit, seis trocas, 4096 quadros. Máximo duas simultâneas/64 criações; não é pthread amplo. Próximo: VFS via Win64 read-only.

- Marco 29: PE64 com oito imports, CreateFileA/ReadFile/SetFilePointerEx/CloseHandle sobre VFS read-only, C:\ virtual para árvore nativa, validação de caminho (sem escapes/dispositivos) e buffers/contagens, EOF/seek/close e recusa CREATE_ALWAYS/WriteFile. 28/29 syscalls, exit43, IAT RO/NX e 4096 quadros. Arquivo BRFS real e fallback ramfs, sem alteração do disco. Syscalls privadas negadas em Linux. Próximo: transações BRFS3 com escrita injetada em disco sintético.

- Marco 30: motor BRFS64_TX separado, PUT/MKDIR/DELETE/RENAME, valida árvore/UTF-8/capacidade/geração, cabeçalho inativo invalidado → sync → payload → sync → cabeçalho → sync → releitura byte a byte. 49 confirmações, 33 quedas antes/depois/rasgo, banco ativo intocado, estado INCERTO sem falso sucesso. Ponte real imagem de teste criada pelo motor e lida no x86-32 (arquivo e rename) e x64 cat/Win64/pthread. Próximo: ATA PIO escrita apenas em imagem descartável explicitamente marcada.

- Marco 31: BRFS_TX_TEST isolado, marcador completo/setor0 + fixture g8/b1/hash e g7/b0, callbacks ATA reais WRITE/FLUSH restritos ao banco inativo, scratch supervisor 48–60 MiB e stack dedicada. Commit g9, leitura x86-32 da imagem gravada x64, falha após invalidação e após payload/flush recuperam g8, sem marcador/fixture errada/RAM52 recusam escrita. Seis casos de QEMU, conteúdo ativo e exterior do banco intactos. Não há escrita ATA na edição normal; nenhum disco real envolvido.

- Marco 32: quatro slots cooperativos (pai + três filhas), round-robin, futex wake N, guardas/TLS separados e limpeza integral de contextos. Glibc genuína cria três filhas concorrentes e espera barreira real; três joins sequenciais anteriores permanecem. Seis TIDs, sete clone3 (um EAGAIN), 110 syscalls, 12 trocas e 4096 quadros. Próximo: espera temporizada e preempção real.

- Marco 33: prazo por futex e slot, PIT100Hz, WAIT relativo/WAIT_BITSET integral absoluto monotônico/realtime, timeout real e WAKE antecipado, EDEADLK só sem executor/prazo. Prova raw 30 ms e glibc pthread_cond_timedwait 40 ms nos dois relógios, ETIMEDOUT. 120 syscalls, 12 trocas, oito bloqueios e dois timeouts glibc, 4096 quadros. Próximo sleep cooperativo e preempção.

- Marco 34: nanosleep e clock_nanosleep relativos/absolutos cooperativos, deadlines por slot sem confundir sleep com futex. Prova glibc real com oito filhas, trabalhador progride durante sono de 60 ms, principal dorme até prazo monotônico de 30 ms; timespec inválido EINVAL. 144 syscalls observadas, 16 trocas, nove waits futex, dois timeouts e dois sleeps/despertares, exit0 e 4096 quadros. Próximo: preempção PIT controlada.

- Marco 35: PREEMPT_LOCAL opt-in acrescenta segunda prova pthread genuína ao laboratório; IRQ0 CPL3 a cada 2 ticks, round-robin, frame IRQ distinto de syscall, GPR/RIP/RFLAGS/RSP/FS/FPU completos. Três tarefas CPU-bound sincronizam por atômicos sem yield/sleep; prova verificou GPR, RCX/R11 reais, duas XMM com padrões distintos, DF, TLS, joins e 4096 quadros; todos os três slots tiveram troca IRQ (4 observadas na primeira execução com flags). Protege execução em ring0 e mantém o perfil cooperativo normal. Ainda sem SMP, sinais ou processos independentes.

- Marco 36: rt_sigprocmask AMD64 real, oito bytes, máscaras privadas por slot, herança e limpeza no clone/exit, descarta SIGKILL/SIGSTOP. BLOCK/UNBLOCK/SETMASK, set/old sobrepostos, EINVAL/EFAULT sem mutação; consulta/alteração pthread_sigmask glibc em três filhas e principal, máscaras distintas no teste PIT. 171 syscalls observadas (62 rt_sigprocmask), oito filhas, contadores cooperativos preservados. Ainda sem ações, sinais pendentes, entrega ou cancelamento pthread.

- Marco 37: sigaction clássico, tgkill próprio, kill local sem filhas, sigpending, pendência coalescida, SIG_IGN e rt_sigreturn com snapshot supervisor, três handlers reais glibc e negativa de retorno sem contexto. Handler clobbera XMM15, prova raw mantém GPR/SSE/DF/red zone, máscara temporária, EINVAL/EFAULT/ENOSYS e ação antiga intacta, 213 syscalls, 8 filhas, 4096 quadros. Subconjunto limitado sem siginfo/ucontext/altstack, default fatal ou entrega assíncrona. Próximo VFS temporária gravável.

- Marco 38: /temporarios (alias oculto /tmp), oito arquivos de até 4 KiB em RAM privada, IDs96–103 separados do BRFS, UTF-8, open/openat, O_CREAT/EXCL/TRUNC/APPEND, fd modes, read/pread/write/lseek/fstat/fcntl/access/getdents, mmap privado e quota. Prova glibc 116 syscalls, negativas EROFS/EMFILE/ENOSPC/EFAULT/EBADF, ausência de mutação sem FD, alias canônico e isolamento entre VMs. Nenhuma escrita em volume persistente; próximo unlink/rename e tamanho.

- Marco 39: unlink/unlinkat, rename/renameat/renameat2 NOREPLACE, truncate/ftruncate em RAM. Referências por FD, inode desvinculado com nlink0 vivo até último close, substituição sem alterar FD antigo, reuso zerado, tamanho/posição e negativas de caminhos/limites. Prova glibc 173 syscalls, host UBSan e guarda contra execução acidental dos testes de arquivos no host. Sem escrita persistente nem diretórios novos.

- Marco 40: pwrite64 com offset preservado, readv/writev regulares (16 vetores/4 KiB), cache supervisor de iovecs, validação integral antes da mutação, scatter com tabela sobreposta, append, parcial no limite e erros sem alteração. Glibc prova arquivos temporários e fixture read-only, 211 syscalls, exit0; console writev anterior permanece, sem I/O vetorial de pipes ou preadv/pwritev.

- Marco 41: tabela FD 3–10 separada de descrições abertas, dup/dup2/dup3, F_DUPFD/F_DUPFD_CLOEXEC/F_GETFD/F_SETFD/F_GETFL/F_SETFL, flags e offset compartilhados, CLOEXEC por FD, último close de inode/pipe. Prova glibc 290 syscalls, negativa EMFILE/dup inválido preserva alvo, pipes duplicados EOF correto. Trace 384 entradas realocado na reserva supervisor 2 MiB (11 páginas validadas totais), espaço baixo do kernel preservado. Console dup e exec não implementados.

- Identidade FANG (edição x86-32): novo emblema original de máscara angular e verde ácido, superfícies carvão e trilhas diagonais, boot/desktop/ícones/controles, SVG e captura QEMU FHD na README. Provas logo/tema/Web FHD e cursor sem regressão (14,1 ms com captura, 4,4 ms posição apresentada QMP). CI GitHub Actions em Fedora44 para x86-32 e x64, referência de AJUDA corrigida e integração local aprovada. Sem alteração de configurações ou disco do Nobara.
