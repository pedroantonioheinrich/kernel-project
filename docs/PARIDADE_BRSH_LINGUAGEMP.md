# BRSH, LinguagemP e editor do Furya OS

Pedido de 01/01/2027 às 05:18: integrar a experiência dos projetos originais do Pedro,
sem modificá-los. Referências auditadas somente para leitura:
Shell-Portugues-BR (eb3de1b) e LinguagemP (ea31e0e).

## Shell PT-BR
O shell original é Linux/hosted: usa processos e APIs POSIX, ambiente, PATH,
pipes, redirecionamento, permissões e usuários. O Furya OS é freestanding e
não pode copiar chamadas POSIX diretamente. Portar os comportamentos e a
gramática para a ABI/BRFS próprios, testando cada comando.

- Implementação nativa: terminal gráfico, comandos em português, histórico,
  edição de linha, diretórios/arquivos BRFS, execução BRX/ELF/PE/P, variáveis,
  sequências e condição com status, pipelines de texto síncrono,
  redirecionamentos transacionais e filtros BUSCAR/CONTAR/ORDENAR.
- Scripts cooperativos com argumentos e status, curingas no último componente
  e IMPRIMIR --FORMATO S/D/U/O/X/F/E/G. Limites de 8192 B/128 linhas,
  20 argumentos/512 B na expansão, 4096 B por fluxo de texto.
- Status de processos: AGUARDAR, $!, TRABALHOS, EXECUTAR-APP e retomada
  de sequências LER/AGUARDAR com status real.
- Ambiente de processos: EXPORTAR, snapshot no lançamento, filhos herdam cópia, ABI 76 e ambiente() na VM/ELF P. Nunca importa ambiente do host. Permissões/proprietários exigem evolução real do BRFS e segurança.
- Sem acesso ao sistema de arquivos do Nobara ou execução de comandos do host.

## LinguagemP
O projeto original possui compilador hosted P -> C -> executável usando GCC,
biblioteca padrão, GC, serviços, análise de ownership, efeitos, refinamentos,
blood tests, módulos e verificação de modelos. O Furya tem compilador P -> bytecode
e VM nativa de execução cooperativa. A compatibilidade não é total.

**Confirmado:** cadeia, logico normalizado, constante escalar, três formas de comentário, para crescente inclusivo e estilo C, sempre, operadores compostos escalares e aliases lógicos; cadeias dinâmicas imutáveis com coleta conservadora e funções escalares tipadas (inteiro, logico, cadeia, vazio), chamadas futuras e biblioteca de texto.

Evoluir a VM restante com sintaxe real da especificação original, sem anunciar recursos
inexistentes: cadeia/logico/constante, fluxos (para/sempre/escolha), operações de
texto, funções/tipos, matrizes, módulos, serviços de arquivo/rede/tempo da ABI
do Furya, diagnósticos, testes e limites de segurança. Preservar exemplos
existentes. Para a versão completa do frontend original, integrar uma ferramenta
de compilação hospedada explicitamente separada, gerando ELF para Furya com
runtime freestanding; não prometer que o compilador hosted roda no guest sem
portar libc/compilador C. Registrar funcionalidade real no manual.

## Editor
**Confirmado:** Explorer, três buffers independentes com histórico e alterações protegidas, realce P, busca, desfazer/refazer, Ctrl+S/F/B/Z/Y, barra de estado e execução P.

Evoluir o ambiente de desenvolvimento nativo inspirado no VS Code: painel de
arquivos, abas, estados salvo/alterado, realce sintático, numeração, barra de
status, busca, desfazer/refazer, atalhos, diagnósticos e execução real de P.
Não depender de Electron ou de navegador do host. Manter atalhos antigos
(F5/F6/F7), proteger documento não salvo, e testar em QEMU temporário.

**Frontend original integrado:** cópia auditável em linguagem-p/original, com
runtime ELF32 próprio. Testes reais verificam registros, matrizes, reais x87,
módulos, arquivos, coleta de lixo, refinamentos e efeitos. Tradução no host;
execução do programa no Furya. Blood tests, ownership e modelos já têm cobertura de testes do frontend/ELF e implementações nativas próprias. Não há compilador C completo dentro do guest.

**Blood tests:** parser e runtime ELF integrados, provedores por teste, afirmar com mensagem opcional e erro bloqueando inicio; leitura/escrita FS simulada e retorno 1 comprovados. Ownership/model checking foram integrados e comprovados separadamente nos testes próprios.

**Entrada ELF:** ABI 73–75, campo APP> por processo, entrada de cadeia/inteiro/real, erro e cancelamento, foco de outras janelas independente. Testado em QEMU.

**Editor multi-buffer:** Ctrl+Tab, Ctrl+W, fechar aba salva por clique, memória sob demanda, proteção de todas as abas alteradas e sincronização de caminhos.

**Diagnósticos e sugestões:** Ctrl+J compila sem executar/salvar, painel PROBLEMAS com localização do primeiro erro da VM; Ctrl+Espaço completa palavras e identificadores locais, sem serviços externos.

**Rede P ELF:** requisitar() usa socket e validador HTTP do Furya Web, REDE=1 laboratório, REDE=2 público opt-in, corpo de texto/HTML até 32 KiB, GET e mock de blood tests preservado. HTTPS real verificado no host e QEMU.

**Ownership local:** mover e emprestar em inicializadores escalares, proteção de origem/alias, devolução por identidade lexical, diagnósticos OWN001–OWN006. Sem promessa de segurança geral dos ponteiros legados.

**Model checking finito:** gramática modelo/estado/inicio/transicao/quando/invariante/verificar, BFS até 64 estados e 256 transições; contraexemplo mínimo bloqueia compilação. Relatório real no ELF. Não é verificação geral de programas arbitrários.

**Entrada VM nativa:** ler(variavel) para cadeia, inteiro e lógico escalar; console compartilhado com ELF, espera cooperativa, validação, cancelamento, foco e exclusividade comprovados.

**Matrizes VM:** vetores e matrizes 2D de inteiro, cadeia e lógico, índices independentes, GC de elementos e ler(indexado). Limite do quadro de 64 células.

**Registros VM:** até oito tipos declarados com campos escalares tipados, instâncias locais independentes, acesso estático por ponto, GC/ler/atribuições em campos. Registros aninhados e matrizes agora suportados; passagem e retorno por valor também suportados, sem ponteiros crus.


**Módulos VM:** usar "biblioteca.lp" resolve fontes BRFS dentro da árvore do principal; deduplicação, ciclos/ausência/caminhos indevidos rejeitados, até oito fontes/64 KiB, registros e funções compartilhados, diagnóstico de arquivo/linha/coluna. Ctrl+J e F7 no Furya Code compilam os arquivos reais diretamente.


**Arquivos VM:** ler_arquivo, escrever_arquivo e arquivo_existe em área BRFS por caminho canônico do programa principal, inclusive chamadas por módulos. Nomes simples, até 511 bytes de texto, proteção contra travessia e executáveis/fontes, persistência ao reiniciar. Sem arquivo do host; terminal administrativo ainda pode acessar o BRFS.


**Reais VM:** tipo real decimal fixo de quatro casas, limite -214748.3648..214748.3647, promoção inteira, aritmética e comparação mistas, ler/campos/matrizes/funções, raiz/potencia/arredondar/real_para_cadeia. Não executa FPU no kernel; o ELF original tem reais x87 de faixa diferente.


**Seleção/clipboard IDE:** Shift+setas/Home/End, Ctrl+A, arraste, Ctrl+C/X/V entre abas, colagem/substituição/Tab/sugestão como operação de undo. 8192 bytes de clipboard interno, 16384 bytes de histórico por aba, descarte apenas de entradas completas e proteção de alterações grandes. Nenhum clipboard do host.


**Ergonomia IDE:** autoindentação P após chaves/Enter, toggle Ctrl+I, Tab/Shift+Tab para recuo de linhas/seleções em uma operação e Ctrl+G para linha real de fonte. Mantém texto comum sem recuo P.


**Efeitos/tempo VM:** funções anotadas com efeitos conferidas por ponto fixo da rede de chamadas, inclusive módulos e chamadas recursivas; funções sem anotação legada são inferidas. efeitos nenhum é extensão VM. agora() usa PIT em ms, esperar() cooperativo sem consumir passos e aleatorio() é pseudoaleatório por processo, não criptográfico.


**Rede VM:** requisitar (texto completo até 511 B) e requisitar_trecho (prefixo com aviso), efeitos rede, transporte cooperativo com posse por PID, 15 s e até três redirecionamentos locais, erro/cancelamento libera o socket. Gateway TLS/DNS público opt-in, sem rede arbitrária. ELF mantém corpo maior.


**Escolha VM:** escolha/caso/padrao com seletor inteiro ou lógico avaliado uma vez, casos literais distintos, padrão final, escopo por ramo, saída implícita e pare; continue busca laço externo.


**Refinamento VM:** intervalo inclusivo literal de inteiro ou real decimal em escalar local e assinatura de função, inicialização obrigatória, checagem de literal e guarda de toda atribuição simples. Mutação composta/ler direto/array de tipo refinado recusados. Parâmetro e retorno refinados têm guarda estática/dinâmica; sem análise geral de contratos.


**Blood tests VM:** até oito testes no principal, prover fs/rede/relogio/aleatorio, afirmar com mensagem opcional, execução antes de inicio, GC dos provedores, nenhum FS/rede/console real durante testes e bloqueio com retorno 1 em falha. Frontend ELF mantém sua implementação separada.


**Ownership VM:** mover/emprestar no inicializador escalar, sombra lexical e origem por identidade, bloqueio pós-move/alias/emprestado, fuga conservadora, juntar mutável em comando. A fonte de ownership do frontend original executou diretamente. Sem ponteiros crus, ownership de agregado ou garantia geral de código.

**Modelos VM:** verificação BFS de grafo finito com guardas, invariantes e contraexemplo mínimo; fonte original modelo.lp executada no guest, sem prova geral de programas.

**Vetores de registros VM:** registros planos ou aninhados em vetor/matriz, campos escalares indexados e limites por eixo; passagem de registros por valor em funções suportada.

**BRSH:** scripts estruturados SE/SENAO, ENQUANTO, PARE/CONTINUE, TESTAR e CALCULAR complementam o shell original; orçamento de passos e validação prévia.

**Editor:** Ctrl+H, substituição individual ou global com desfazer/refazer atômico e persistência BRFS; busca literal.

**Argumentos VM:** EXECUTAR e EXECUTAR-APP suportam programas P; 9 argumentos de até 95 bytes, cópia isolada, quantidade_argumentos() e argumento(i). Extensão nativa sem alteração no frontend original hospedado.


**Editor — abrir e paleta:** Ctrl+P filtra arquivos BRFS; Ctrl+Shift+P oferece 15 comandos reais, com proteção de abas.

**BRSH — PATH e Tab:** PATH inicial /apps exportado, QUAL, chamada por nome com prioridade de built-ins, conclusão de comando/caminho sem execução automática. Sem PATH do host e sem simular permissões POSIX.

**Estruturas VM:** registros aninhados de tipos já declarados e matrizes de registros; armazenamento plano, validação de cada eixo, coleta de cadeia e acesso/ler de campo. Limite de 64 células no quadro; passagem/retorno de registros por valor descritos abaixo.


**Cópia de registro VM:** atribuição/inicialização por valor de tipo nominal igual, elementos e subregistros; validação antes de gravar; cadeia imutável com GC. Argumento e retorno de registro por valor descritos abaixo.

**Depuração P:** pausa real, passo de bytecode/linha, posição/quadro/células brutas e retomar; Ctrl+D/editor e DEPURAR/DEP-* no BRSH, esperas atendidas cooperativamente. Não é depurador de código nativo ELF/PE.

**BRSH — apelidos:** LISTAR-DIRETORIO, CRIAR-DIRETORIO, REMOVER-DIRETORIO, FILTRAR, LISTAR-PROCESSOS, IMPRIMIR-TEXTO; COPIAR-PARA/MOVER-PARA detectam tipo e BUSCAR -I/-V. Sem fingir programas do host.


**Funções de registro VM:** parâmetros e retorno por valor nominal, elementos/subregistros e resultado como argumento, recursão, coleta de cadeias e erro por falta de retorno. Sem passagem de vetor inteiro, referência entre quadros ou acesso a campo de retorno temporário.


**IDE:** terminal BRSH integrado (Ctrl+crase), execução e depuração no painel, e pares automáticos opcionais (Ctrl+Shift+B).

**Histórico:** Ctrl+R busca histórico BRSH, recupera para edição sem executar; Furya Web Ctrl+H navega/limpa a lista independente por aba, apenas em sessão.

**Cadeias VM:** conversões inteira/real, comprimento e trecho UTF-8 por ponto de código, busca/substituição literal e caixa ASCII/latino-1 PT-BR, divisão literal, prefixos, sufixos, repetição, limites e GC. Extensões nativas.

**Contratos VM:** inteiro/real refinado em parâmetro e retorno, guarda antes da chamada e retorno, parâmetro mantém refinamento, falha se não retornar.

**Inspeção BRFS:** ARVORE, ESPACO e BUSCAR-ARQUIVO; hierarquia, bytes lógicos, pesquisa por nome e pipes, sem acesso ao disco do host.

**Depuração VM:** até oito pontos de parada por PID e inspeção tipada de nomes vivos no quadro lexical; sem acesso a memória do host.

**Referências locais VM:** Tipo*/Tipo**, &nome e desreferência total por leitura/atribuição simples. Índices confinados ao quadro, inicialização obrigatória e validação de vida/tipos; sem aritmética ou passagem de referências entre quadros.

**Experiência gráfica:** zoom de texto 100–200% por aba; painel Configurações real; símbolos de fonte P em memória com Ctrl+Shift+O.

**Navegação de seções:** id/name HTML indexados até 32; fragmento local sem novo GET, destino entre páginas e quebra UTF-8 preservada.

**Aliases pessoais:** APELIDO/REMOVER-APELIDO, até 16 atalhos de sessão para comandos catalogados, sem cadeia ou expansão de código.

**Globais escalares VM:** até 32 no total de módulos e fonte principal, privadas por PID, inicialização em ordem, efeito estado, isolamento de blood tests e GC. Vetores/matrizes e registros globais por valor até 64 células, sem referências globais.

**CLI P e data:** P --VERIFICAR/--DEPURAR e execução de fonte nativa; RTC real em DATA, barra superior e data_hora() com mock determinístico.

**Explorador/editor:** Ctrl+F busca no BRFS e revela arquivo; Ctrl+Shift+I formata apenas recuo P em uma operação reversível.

**IPC VM:** comunicação real P↔P e P↔nativos, caixas separadas, texto/hex, sem efeitos reais em blood. **Editor:** definição de função/tipo em módulos BRFS, respeita ambiguidade e abas. **Web offline:** brfs:/ com links, leitura estruturada, entidades e JSON MIME. **P:** parser JSON puro e utilitários de arquivos privados (listar/anexar/renomear/remover).

**Integração da experiência:** clipboard textual compartilhado, Ctrl+/ no editor P, perfis explícitos de aliases e limpeza do histórico BRSH, Ctrl+Enter em links/Ctrl+Shift+C na página Web, scrollback real de 256 linhas. Globais de módulos têm inicialização por dependência e diagnóstico da unidade correta.

**Aprofundamento:** sugestões de módulos, ler/para global, dados privados P em blocos UTF-8, vetores/matrizes/registros globais e funções por valor. Preferências de teclado persistentes, limpar prancheta, cabeçalho BRSH, menu pesquisável e monitor real P/nativos.


**IDE/project tools/GUI residente:** Ctrl+N, busca no projeto (Ctrl+Shift+F), depurador integrado (Ctrl+Shift+D), exportador BRFS somente leitura, P --NOVO/--NOVO-GUI, desenho e eventos com janela privada e jogo da velha escrito em P. Browser interno offline e fonte HTML inerte.

**Paridade ampliada ELF:** mesmos serviços gráficos P, funções textuais UTF-8, argumentos, arquivos privados, JSON (mesmo parser), IPC, RTC e mocks blood. Lexer hospedado trata escapes e impressão C sem formato vulnerável. A VM e o frontend hospedado permanecem formatos e implementações diferentes (limites e semânticas documentados; não é equivalência universal). A roda PS/2 e rolagem independente do cursor evoluem o Furya Code.


**Rede e gráficos (pedido de 10:38):** DNS IPv4 A/CNAME real e HTTP público direto opt-in REDE=3; HTTPS ainda pelo gateway que valida TLS no host, não JavaScript nem TLS nativo. Perfil HD 1024x768, tipografia UI proporcional OFL, roda, barra, redimensionamento e desktop F12. Pesquisa pública e leitura estática de conteúdo principal; P residente e ELF mantêm gateway GET e não confundem HTML reduzido com resposta integral.

**Full HD e navegador:** perfil opcional de 1920x1080, buffer físico reservado, preenchimento raster otimizado, escalas 1–4, PAPEL e preferência BRFS. Web BMP indexado, imagens públicas estáticas convertidas no gateway, sugestões locais, favoritos rápidos, reabertura de aba e painel gráfico de navegação. TLS continua no gateway.

**Ponteiro gráfico P/ELF:** ABI 89, função grafico_ponteiro com geração/posição de gesto privado, sem leitura fora da superfície selecionada e bloqueio em blood. Furya Draw demonstra traços e paleta em VM e ELF, acessível no menu e EXEMPLO desenho.

**Transporte web nativo:** cache DNS A/CNAME na sessão com TTL mínimo, IPv4 público e reset DHCP; TCP passa a remontar segmentos fora de ordem dentro de 32 KiB sem entregar lacunas. O status registra última resposta real, não sondagem automática. Sem TLS/DNSSEC/IPv6 nativos.

**Aplicações P com rede pública:** Furya Dev demonstra consulta explícita GitHub API, JSON e gráficos em VM/ELF; ausência de rede tratada sem dados fictícios. Conversões cadeia_para_inteiro/real têm gramática e limites equivalentes (VM ponto fixo vs ELF double), folga em comparações de reais. BRSH NAVEGADOR com URL, --REDE, --PESQUISAR, --WIKI, --DIRETO. Web fila por aba, interrupção/ocupação de buffer, gzip/deflate somente no gateway, abertura BRFS a partir do explorador.

**Entrada gráfica confiável:** bordas PS/2 com timestamp em fila limitada no kernel, independentes do ritmo de desenho. O ponteiro P/ELF continua restrito à superfície e cliques privados permanecem separados.

## Migração Assembly nativa: fase numérica (Marco 50, 01/01/2027)

O núcleo numérico da VM P deixou de ser implementado em C: `nucleo/p_numerico.S` é Assembly x86 (GNU as, sintaxe Intel), compilado para i386/cdecl no Furya e AMD64/SysV na prova host. `p_alu_exec` usa ADD/SUB/IMUL/IDIV/SETcc, checa OF e divisão por zero/INT_MIN/-1 antes de dividir; resultado só publicado no sucesso, status da operação separado. `p_alu_comparar_misto` compara inteiros e decimais promovidos em pares de 32 bits (64 bits exatos), sem overflow de 32 bits. IDs de opcode validados por _Static_assert na VM. `p_real_ler/de_inteiro/calcular/texto/raiz/potencia/arredondar` foram integralmente reescritas em Assembly, decimal de 4 casas, multiplicação/divisão por magnitudes com checagem prévia de DIV, sem FPU/SSE, libc ou libgcc no kernel. A fonte C antiga foi retirada de nucleo e movida para ferramentas/p_real_referencia.c somente como oráculo diferencial, jamais vinculada ao kernel.

A VM mantém pilha, tipos e diagnósticos em C nesta fase; parser, compilador de bytecode, serviços e frontend hosted ainda não reescritos. Nenhuma mudança de sintaxe, REPL, editor ou contrato de execução. Teste: make testar-p-numerico testar-p-reais testar-manual; a primeira prova executa nas duas ABIs 400 mil operações inteiras, 450 mil comparações mistas e 25 mil pares de testes reais, entradas, formatação, raiz, potência e arredondamento, inclusive preservação do destino em falha. A prova i386 é freestanding e não requer libc/libgcc. Teste QEMU confirma VM nativa, entrada/erro/recuperação. CI rápido inclui a regressão numérica.

Validação final: suíte x86-32 rápida do CI executada localmente, todos os testes de integração aprovados, incluindo reais, manual, editor, funções, vetores e erros controlados. As provas específicas de fluxo, cadeias, texto, referências, globais, registros e matrizes também passaram. O binário estável não inclui p_real.c. A implementação anterior só é compilada no alvo de comparação, não no kernel.

## Compilação de fonte P em código de máquina dentro do Furya (Marco 51)

O comando BRSH `COMPILAR-P /soma.lp soma` executa o frontend P residente, obtém código intermediário validado e transforma o subconjunto inicial em **instruções x86 i386 reais**, dentro da VM e sem C/GCC no hospedeiro. Pacote BRX1 com checksum e entrada zero em /apps/soma.brx, até 4096 bytes (incluindo código, textos e rotinas). Executar com `EXECUTAR-APP /apps/soma.brx`: o processo roda em CPL3 e usa a ABI nativa int 80h, não a VM de bytecode. `COMPILAR-P /soma.lp soma --SUBSTITUIR` troca pacote existente somente após compilação/validação completas; um erro não publica nada. O fluxo F7/VM e depurador continua disponível, com a paridade que já possuía. Fonte e binário residem no disco virtual BRFS, não em biblioteca host.

Recorte nativo: inicio() único, locais inteiros/logicos/constantes, aritmética inteira e comparações, atribuição, saltos condicionais e laços, exibir números e textos literais, retorne. Sem tipos reais no backend, agregados, funções P, módulos, globais, strings dinâmicas, serviços de IO/rede/grafico ou depuração nativa neste marco. Backend valida cada opcode, índices de locais, destinos e alturas de pilha em grafo de fluxo, limites e relocação; overflow/divisão zero/índice de texto causam diagnóstico e status 1, sem falha do kernel. Modelos de impressão em Assembly copiados para código RX; textos vazios não fazem syscall, textos longos são enviados em blocos de até 256 bytes (limite real da ABI). Validação de capacidade não publica saída parcial.

Prova offline QEMU: editar /soma.lp, salvar (Ctrl+S), compilar no terminal, ler cabeçalho BRX, executar resultado 42, editar e recompilar laço para resultado 21, tentar fonte inválido e real fora do recorte sem sobrescrever o BRX anterior, verificar novamente execução e falhas controladas. `make testar-p-nativo` testa o backend e esse caminho real; o alvo de CI rápido também o executa. O compilador frontend e parte da geração de bytes ainda são C; este marco comprova alvo de código de máquina nativo e compilação no guest, não a reescrita integral da linguagem em Assembly.

Validação final: resultado 42 em BRX de 391 bytes, recompilação do laço com resultado 21 e pacote de 467 bytes (antes da rotina de texto em blocos), fonte inválido e real não suportado preservaram o executável anterior; divisão zero e overflow retornaram 1; cadeia de 274 bytes saiu integralmente por blocos e cadeia vazia não falhou. Regressão CI local x86-32 rápida e revisão final do alvo nativo/manual aprovadas.

## Chamadas nativas e frames privados (Marco 54, 01/01/2027)

O backend P→x86 residente agora aceita até oito funções escalares, até oito parâmetros (um slot de 32 bits cada), retorno inteiro/lógico ou vazio, e chamadas recursivas. Antes da emissão, valida assinaturas e intervalos de entrada crescentes, atribui a cada instrução o domínio função/inicio, simula fluxo e altura de operandos de forma independente, proíbe saltos/fall-through entre domínios e calcula pico de uso. Relocações CALL apontam para a entrada do prólogo, saltos para instruções após prólogo. A raiz salta sobre corpos das funções; cada frame usa EBP com 64 células privadas, zeradas, argumentos copiados da pilha da direita para a esquerda respeitando ordem de declaração. O retorno EAX mantém operandos pendentes do chamador; caller-clean. Contador de profundidade privado e limite da página de pilha conferidos antes de escrever o frame; reserva para helpers e pico estático. Diagnóstico português e exit1 antes de estouro. P_BRX de 4096 bytes inclui código e dados literais; funções com real, agregado, referência ou refinamento ainda não são compiladas nativamente. A VM original F7 e depurador não foram removidos; frontend ainda C.

Prova QEMU: sub(40,2)+4 → 42 (ordem e isolamento de locais), fatorial recursivo de 6 → 720, recursão de 100 → mensagem de limite e retorno 1; sistema continua ativo. Host testa domínio cruzado, arg fora da faixa, assinatura/retorno inválido e capacidade sem publicação parcial. make testar-p-nativo.

Validação final: CI rápida x86-32 local exit0, 310 linhas de confirmação, incluindo compilação nativa, P real, BRFS3, ELF/PE, desktop, IPC, rede, mouse e integração. Prova nativa QEMU confirmou 42, 720 e recursão excedente com retorno 1, mantendo sistema ativo; todos os casos anteriores (texto longo/vazio, recompilação, overflow, divisão zero e preservação de pacote) permaneceram válidos. ISO com manual 211 gerada.

## Memória da VM e scanner em Assembly (Marcos 55/56)

nucleo/p_memoria.S implementa sete operações da VM em x86 i386/cdecl e AMD64/SysV. Limites compartilhados com p_interno.h via _Static_assert: pilha 128, células 64, código 2048; push/pop preservam sentinelas, pop não cruza base, salto só intra-intervalo de bytecode, referência de um/dois níveis verifica cada célula, vetor/matriz validam metadados e eixo antes de multiplicar ou somar. 1 sucesso, 0 metadado/limite inválido, -1 índice inválido, nenhum destino alterado em falha. maquina_p.c apenas chama as rotinas e converte status em mensagens anteriores. Oráculo testa 100 mil vetores, matrizes, refs, locais e saltos, guardas e pilha em ambas ABIs.

nucleo/p_lexer.S implementa letra/dígito, skip whitespace e comentários # // /* */, match símbolo/palavra com fronteira, identificador de 23 bytes, decimal lookahead e leitura inteiro com limite de 32 bits. Cursor e diagnósticos preservam contrato C (inclusive posição após dígito de overflow e nome longo), sem ler além de NUL, nomes longos terminados com NUL. O parser chama o scanner e mantém regras de tipos, efeitos, módulos e geração de bytecode; strings UTF-8, tabela de símbolos e despacho VM ainda não migrados. Oráculo 300 mil fontes por ABI, comentários incompletos, 0/INT_MAX/overflow, fronteiras e guardas. O projeto hosted LinguagemP original não foi alterado. Testes: make testar-p-memoria testar-p-lexer testar-manual; make testar-p-nativo testa fonte ao BRX e execução em QEMU. Testes diferenciais i386 são executáveis freestanding sem libc.

Validação final: 316 confirmações na suíte rápida x86-32 local, todos os 14 exemplos do manual e 13 casos/15 diagnósticos adicionais. Provas diferenciais em AMD64 e i386 sem libc, 11 testes host de memória/VM e 15 testes host combinados com scanner, QEMU fluxo/referências/matrizes/reais e compilação BRX com funções/recursão. O sistema permaneceu ativo nos casos negativos. ISO atualizada.

## Reais compilados em código i386 no guest (Marco 61)

O backend aceita locais e funções reais, promoção, operações decimais, comparações mistas, raiz, potencia, arredondar e exibir real. p_modelos_real_x86.S monta a mesma fonte Assembly p_numerico.S com nomes privados e .code32, inclusive quando compilado pelo teste host AMD64. O modelo de 1536 bytes não depende de relocadores externos; make testar-p-nativo compara os bytes do host e alvo. O emissor anexa o bloco somente quando necessário e reloca CALLs internos por offset. Passagem cdecl de 32 bits, resultado na pilha do processo, guarda de 128 bytes para runtime. Real usa escala fixa 10000 como a VM, sem FPU/SSE. Divisão por zero separada, overflow/raiz/potência inválidos retornam 1, sem publicar código parcial. Cadeias dinâmicas, agregados, referências e serviços seguem F7. Provas QEMU confirmaram 2.5, raiz 2.0, potência 8.0, arredondamento -2 e comparação com inteiro; overflow de promoção e divisão zero controlados, circuito recompilar/erro anterior preservado.

Validação final do marco 61: 319 confirmações na suíte rápida x86-32 local; 15 exemplos do manual e prova QEMU completa de inteiros, textos, funções, recursão, reais, promoção, operações matemáticas e erros. O modelo de 1536 bytes é idêntico nos dois objetos montados. F7 e depurador preservados.

## Despacho e quadros de chamada na VM Assembly (Marcos 64/65)

p_vm_basico executa oito opcodes de memória/controle nativamente: VALOR, LER, GUARDAR, ZERAR, SALTO, SALTO_FALSO, SALTO_VERDADE e DESCARTAR. pm_contexto contém ponteiros para locais, pilha, SP, PC e metadados base/total; _Static_assert verifica IDs e offsets para cada ABI. Limites e erros reproduzem a VM, inclusive o pop antes de salto condicional inválido. O switch C antigo desses opcodes foi removido; C mantém diagnóstico e fallback de opcodes não tratados. Oráculo 100 mil estados por ABI compara código de retorno, células, guardas e PC/SP.

p_vm_chamada/p_vm_retorno em Assembly validam entradas, profundidade 12, 64 células, SP/base, PC e argumentos antes de alocar/retornar. Frame 264 bytes, cópia de argumentos em ordem, zero inicial e limpeza do frame inativo, PC/SP restaurados e retorno empilhado. O frontend/tipos e verificação de assinatura permanecem em C. Oráculo 30 mil estados por ABI e testes existentes de funções, recursão, registros, referências, matrizes, efeitos, blood e GC. QEMU fluxo/referências/matrizes e depurador aprovados no protótipo; demais módulos/serviços/gramática continuam em C, sem alegar reescrita integral.

Validação final: 321 confirmações na suíte rápida x86-32 local, exemplos técnicos 15, oráculos Assembly 100 mil estados de despacho e 30 mil quadros por ABI, onze provas host e QEMU fluxo/referências/matrizes/depurador exit0. F7 e ferramentas anteriores permanecem funcionais.

## Agregados locais e parâmetros por valor em código nativo (Marcos 68/72)

O backend nativo passou a validar e emitir LER/GUARDAR_VETOR, LER/GUARDAR_MATRIZ, INDICE_LIMITE. Descritor estático restrito ao frame de 64 células; checagens unsigned antes de endereço SIB EBP+índice negativo, cálculo de matriz só após validação de cada eixo. Erro de índice termina processo com status1. Handles de texto literal permitidos, cadeias dinâmicas ainda no F7.

Localiza campos escalares de registro, inclusive aninhados e vetores/matrizes de registros; EMPILHAR_REGISTRO e GUARDAR_REGISTRO validam n e deslocamento, snapshot em operandos evita corrupção em cópia sobreposta; COPIAR_REGISTRO usa mesma estratégia. Funções recebem registro por valor com retorno escalar. O verificador considera células de argumentos (até 64) e pico de cópia, não apenas quantidade de parâmetros. Prólogo copia argumentos em ordem por laço i386 sem mudar DF, caller-clean imm32. Sem retorno agregado, alias, referências, módulos ou tipos refinados neste backend. Provas QEMU: arrays 42 e real2.5, negativos/eixo inválido retorno1; reg 7 42 42 1.25 e cópia em vetor de registro42; descritivos adulterados e quantidade >64 rejeitados pelo host. Manual 225/229.

Validação final: 327 confirmações na suíte rápida x86-32 local, 17 exemplos do manual e execução real no QEMU de vetores, matrizes e registros. Todos os testes de integração passaram e a ISO foi reconstruída.

## Retorno agregado e referência local nativos (Marcos 73/75)

Largura de P_RETORNAR_REGISTRO inferida e verificada por domínio antes da análise de pilha; erro em retorno escalar incompatível, largura inválida ou falta de largura. O callee i386 salva EBP e endereço de retorno em registradores, copia as células com REP MOVSD da pilha de operandos para a região do chamador, substitui argumentos pelo resultado, restaura ESP/EBP, contador de quadros e RET. Sem sobreposição entre origem e destino mesmo no limite de 64 células; ausência de retorno termina status1. QEMU: ret 42 1.25, rec 43 2 (retorno sem argumentos e recursão), caminho sem retorno controlado. P_LER_REF/GUARDAR_REF verificam descritor base e nível1/2, CMP unsigned e JAE em cada índice antes do SIB relativo ao EBP, nenhum acesso fora de 64 células. Frontend retém tipo/escopo/posse; alias de empréstimo, globais e módulos ainda fora do backend. QEMU: refs 42 7 7 2.5, reatribuição e real, descritores inválidos recusados pelo teste host. Manual230/232, make testar-p-nativo e testar-manual.

Validação integrada: 333 confirmações na suíte rápida estável, 19 exemplos técnicos, ISO reconstruída e QEMU real com retorno agregado, referências, recursão e erros controlados.

## Globais e intervalos refinados nativos (Marcos 76/79)

Dados BRX privados RW (i386 sem NX por página): contador offset0, bitmap offset4 e globais compactadas a partir de offset8. 32 símbolos, 64 células por agregado, 1022 células totais. Descritores, tipo, dimensões e capacidade verificados; inicialização em ordem e teste de bitmap, constante não regravada; índices unsigned, região de registro checada antes de cópia. QEMU glob42 7 duas vezes, greg42 1.25, índice inválido status1; host recusa IDs/capacidade/descritores. Refinamentos até32, CMP/JL/JG signed sobre inteiro ou ponto fixo, min<=max; guarda argumento, atribuição e retorno; P_FALHA_RETORNO_REFINADO imprime REF001 e termina status1. Relocalizações especiais 0xffc0.. sem wrap, assert em compilação. QEMU refina7 8.5 42, argumento/retorno fora da faixa e ausência de retorno status1. Frontend/parser ainda C e F7 é preservado para cadeias dinâmicas, módulos, serviços e demais opcodes. Capítulos233/236, make testar-manual/testar-p-nativo.

Validação integrada: 339 confirmações na suíte rápida estável, 21 exemplos técnicos, QEMU real com globais e refinamentos, todos os testes de integração passaram.

## Cadeias e conversões em Assembly nativo (Marcos 82/85/86/87)

Handle literal resolve tabela RX com índice/terminador checados; modelo i386 em p_modelos_x86.S fornece tamanho em bytes, igualdade/diferença e busca por conteúdo. Cadeias por parâmetro/retorno por valor, não ponteiro físico. Para cadeias dinâmicas, entrada BRX syscall13 aloca 8 páginas privadas RW (i386 sem NX por página), 64 slots x512, handle tag 0x40010000|slot. Header dados+4080 (base e bitmap), reduz capacidade de globais para 1018 células quando operações de cadeia presentes. Aloca slot livre, limpa 512 bytes; GC conservador escaneia pilha alinhada ESP..topo e dados0..4080, intersecta ocupação com marcas dos handles. Falsos positivos só retêm; nunca libera raiz encontrada. 150 temporárias com raízes local/global mantidas; 64 slots vivos e >511 bytes falham status1. Concatenação, inteiro_para_cadeia, real_para_cadeia (modelo numérico), cadeia_para_inteiro (CMP sinal/limite) e cadeia_para_real (p_real_ler) em código real. Modelo texto 1165 bytes host/i386 idênticos sem reloc, stack128/192 para os helpers. QEMU txt8 1 1 1 1 0 1, din id -42 ok 9 1 1, gc42 fixo42, conv -12.5 -12.5 -2147483648 e erros. Não é GC preciso, não cobre toda biblioteca Unicode/serviços; frontend C e F7 preservados. Manual239/242/243.

Validação integrada: 349 confirmações na suíte rápida x86-32, 24 exemplos técnicos e ISO reconstruída; GC, conversão e erros reais passaram no QEMU. Para respeitar o limite de entradas BRFS2 do fixture, o teste remove somente executáveis sintéticos já verificados antes dos grupos seguintes.

## Marcos 88–95: backend P nativo com Unicode, BRX2 e serviços

- Unicode seletivo em Assembly: contagem de pontos de código, prefixo/sufixo, substring, caso ASCII/Latin-1, aparar/repetir, substituir/partes. UTF-8 estrito, capacidade da arena e índices verificados. Não há segmentação de grafemas ou todas as regras de caso.
- agora/esperar/aleatorio/data_hora em instruções i386 e syscalls do kernel, PIT/RTC, xorshift32 não criptográfico, espera cooperativa até600s.
- BRX2: até32 KiB de código/rotinas/textos em oito páginas RO em 0x40020000, validação/rollback, BRX1 e SDK preservados. Capacidade de arquivo depende de BRFS. Não alterar discos existentes automaticamente.
- Arquivos privados: syscalls FD e dados BRX, escrita transacional em blocos, leitura snapshot e isolamento por aplicação; VM P namespace distinto. Limite de cadeia511.
- IPC: syscalls20–24, texto/hex, UTF-8 e controles validados, status/origem próprios. Fila8 e payload128; sem acesso à rede. BRX↔ELF conferido.
- Argumentos: parser Assembly da linha de127 bytes, nove itens de95, aspas/escape; nome do BRX por syscall81; ambiente privado exportado por syscall76. Ausência produz vazio.
- QEMU: provas específicas de Unicode/BRX2, PF de escrita em segunda página, tempo10010ms, FS em dois blocos, IPC BRX↔ELF e argumentos/ambiente passaram em cópia experimental. Manter testes do frontend, F7 e depurador. Manual244–250. O frontend e parte do emissor permanecem C; não declarar reescrita integral.

## Marco 98: parser JSON nativo de validação e contagem

JSON validar/tamanho em modelo i386, reutiliza validação UTF-8, gramática de número/escape/surrogate/recipiente e limite de profundidade16, 511 bytes, sem alocação; erros JSON001/JSON003 e retorno falso em json_valido. QEMU casos válidos/inválidos e recuperação de quadros aprovados. Extração de campo/índice e existência permanecem na VM P; frontend C ainda preservado. Manual253.

Validação integrada 88–98: 376 confirmações na suíte rápida estável, 27 exemplos técnicos e ISO reconstruída. Provas BRX2, Unicode, tempo, arquivos, IPC, argumentos e JSON validar/tamanho aprovadas no checkout principal.

## Marcos 99–103: JSON completo, gráficos, entrada, GET e módulos P nativos

Modelo JSON consulta chave decodificada (inclui Unicode surrogate), existência/índice, tipos, duplicata/ausência/NUL, preserva trecho de valores não cadeia; arena/GC, profundidade16 e 511 bytes. Gráfico BRX: RGB, canvas320×200, formas/texto, apresentação, tecla/clique/ponteiro e fechamento pela ABI nativa. Console cooperativo lê cadeia/inteiro/lógico/real em locais/arranjos/globais, reabre em valor inválido, Esc130. Syscall1 limite explícito256 reforça validador de páginas existente. GET P nativo syscalls90–92 compartilha política de navegador, tag BRX distinta VM, 15s, trecho511, cancelamento na saída, sem internet pública em teste. Módulos BRFS até8 fontes resolvidos pelo frontend e unidos no BRX2; unidade de origem verificada, diagnósticos por arquivo, dependências deduplicadas e confinadas. QEMU focal JSON consultas, GC, gráfico pixels/clique/tecla, console entrada/cancelamento, limite de escrita e rede virtual/concorrência/offline passaram; módulos, ciclo e preservação do pacote aprovados. Manual254–258. Ainda permanecem frontend/emissor C, Blood tests/modelos/depurador na VM e incompatibilidades de ABI/namespace; não declarar linguagem inteiramente reescrita.

## Marco 106: Blood tests puros e relatórios de modelos em código real

Verificador estático delimita início/fim/resumo, rejeita saltos atravessando testes e efeitos externos transitivos. Snapshot por syscall27 (1 ou9 páginas privadas) preserva data global e arena, incluindo bitmap, restaura entre testes e zera frame. Falha de runtime controlada restaura ESP/EBP e salta ao fim de teste, segue os demais; afirmar registra diagnóstico e resumo bloqueia inicio status1 se falhas. Modelos verificados no frontend emitem relatório estático. Provedor/IO/FS/rede/relógio/aleatório/gráficos/IPC em testes ainda VM; nenhuma execução real de efeito nesses testes nativos. QEMU foco comprovou snapshot e GC, globals, falhas por assert/divisão/índice, continuação e modelo 2/3. Manual259. Frontend C, F7 e depurador preservados.

Validação integrada 99–106: 454 confirmações na suíte rápida estável, 28 exemplos técnicos e ISO reconstruída; todos os testes de integração passaram, inclusive provedores recusados nos Blood tests puros.

## Marcos 107/109/110: provedores e serviços simulados no Blood nativo

Estado de provedores em cinco DWORD da página privada (4008–4024), limite de globais1000 células. Reset antes/depois de cada teste, GC mantém handles FS/rede; snapshot anterior preservado. O verificador transitivo só aceita serviços explicitamente simulados, desvio por TEST_FIM em cada chamada, código normal conserva syscall real. FS ler/existe/tamanho/trecho UTF-8, lista vazia, escrita sem efeito e mutações -13; HTTP devolve mock; relógio/aleatório e esperar controlados, data época 1970 (ms int32 positivo); argumentos vazios, IPC -13 e origem0, gráficos negados. Entrada e impressão arbitrária continuam recusadas antes de publicar; F7 e frontend C preservados. Provas host -Werror e QEMU TCG sem NIC passaram: quatro provedores, GC120, ausência de gravação, clock real fora do teste, fronteiras UTF-8 e erros independentes, UTC limite, IPC/gráficos/args e resets. Manual261/263/264.

Validação integrada 107–110: 461 confirmações na suíte rápida estável, 28 exemplos técnicos e ISO reconstruída. O erro de fixture de provedor foi substituído pela prova de rejeição de ler() em Blood, preservando o BRX anterior.

## Marcos 113–116: frontend residente progressivamente em Assembly

Scanner de cadeias com escapes históricos/capacidade/cursor erro e posição de fonte bytewise; scanner decimal/sinal (INT_MIN), refinamentos e caso; tabela palavra reservada e buscas de nome de24 bytes em registros (reversa preserva sombreamento); publicação/correção 16-byte p_instrucao com contratos de layout e escrita transacional. Rotinas dual ABI i386/AMD64 em p_lexer.S e chamadas diretas do parser residente. Oráculo 300 mil fontes anteriores +100 mil textos +100 mil numéricos +100 mil tabelas +100 mil emissões, testes host/i386 freestanding; exemplos técnicos mantidos. Frontend recursivo e tipos ainda C, backend gera x86 real; F7/depurador preservados. Manual267–270.

## Marco 121: publicação de código máquina no backend Assembly

Anexação de bytes integral com limite32KiB e correção DWORD little-endian validada implementadas em Assembly dual ABI; chamadas diretas do backend para bytes/u32/modelos/relocações. Validador e templates C preservados, falha não publica BRX parcial. Mais100 mil casos diferenciais com sentinelas (800 mil por ABI no conjunto), host -Werror e QEMU módulos/relocações passaram. Manual275.

## Marco 125: modelos de instruções ALU inteiras em Assembly

15 modelos de código real i386 para aritmética, divisão/resto protegidos, neg/abs, bool e comparações. Saltos internos resolvidos pelo assembler, externos rel32 explícitos com validação de limites no backend. Host/i386 objetos de modelos iguais byte a byte, geração host -Werror, QEMU ALU nove erros independentes e recuperação, Blood serviços preservados. Manual279; parser semântico ainda C.

Validação integrada 111–126: 467 confirmações na suíte rápida i386 (saída completa, exit0), 28 exemplos técnicos, 280 capítulos, imagens padrão e HD reconstruídas. Provas de módulos, Blood, Unicode, ALU, bytecode/relocações e comparações diferenciais dual ABI concluídas sem regressão.

## Marcos 130/134: registros de relocalização e fluxo de expressão nativos

Registro6 bytes pos/alvo/flag/reservado no backend com publicação transacional, capacidade4096, extensão de código e alvo16 bits validados em Assembly. Reconhecimento de operadores por família (lexema mais longo, fronteira de palavra), fluxo associativo de termo/soma em Assembly com callbacks semânticos C, comparação e curto-circuito reconhecidos pelo lexer ASM. Mantém tipo, escopo, concatenação, emissão e diagnóstico anteriores. Novo oráculo diferencial 300 mil (100 mil registros, 100 mil operadores, 100 mil cadeias); total1,1 milhão casos por ABI nativo. QEMU VM 59 confirmações e BRX ALU/módulos aprovados. Manual284/288. Ainda não substitui a gramática inteira nem depurador F7.

Validação integrada 127–134: 468 confirmações i386, todos os testes rápidos exit0, incluindo compilação nativa, VM e diagnóstico. 288 capítulos e 28 exemplos verificados.

## Marcos 141/144: controle lógico e pilha de laços em Assembly

Callback preparar de p_parse_binarios chama emissão de salto antes do RHS em E/OU, preserva curto-circuito; pilha de8 laços/ESCOLHA, 64 PARE, busca reversa CONTINUE, fechamento e correção de saídas em lote transacional no código Assembly. Oráculo 300 mil casos adicionais, total1,4 milhão por ABI; VM fluxo/escolha/cadeias27, ALU4, Blood15 e módulos24 em provas isoladas. Semântica C e depurador F7 preservados. Manual294/296.

Validação integrada 135–145: suíte rápida i386 exit0, 478 confirmações, executada na árvore de laboratório cujos 716 arquivos fonte foram verificados SHA-256 iguais à principal; manual297/28 exemplos e ISO padrão/HD reconstruídas.

## Marco 150: atribuições no lexer Assembly

Família5 códigos14..21 para ++ -- += -= *= /= %= =. Cursor transacional e byte/lexema, oráculo100 mil a mais (1,5 milhão por ABI). VM F7 e BRX compartilham scanner, semântica C preservada. Provas de compostos, concatenação e reais; manual301.

## Marco 158: entrada/conversão VM em Assembly

A VM F7 delega leitura de inteiro/lógico e cadeia_para_inteiro a rotinas cdecl/SysV, com magnitude32 verificada, espaços/tab, sinal e caixa ASCII; falha deixa saída int32 intacta e não modifica entrada. Oráculo diferencial adicional100 mil casos (total1,6 milhão/ABI), QEMU entrada e cadeias; preserva semântica do VM e modelos BRX. Manual308.


## Marco 160: fronteiras UTF-8 da VM em Assembly

Decoder p_vm_utf8_passo dual ABI validado por valores escalares, prefixos, truncamentos e guard page; VM texto/cadeias/recortes e Blood preservam política existente. Manual309.


## Marco165: busca de bytes da VM em Assembly

p_vm_buscar_bytes dual ABI, extensão explícita, termo vazio e primeiro offset, checagem de n e m; usa na VM contém, prefixo/sufixo, partes e substituição (511 bytes máx). Oráculo100 mil casos por ABI e 2178 guard page host; não elimina F7/semântica C/BRX. Manual313.


## Marco170: recorte UTF-8 da VM em Assembly

p_vm_utf8_recorte valida toda extensão e resolve faixa completa em bytes, com decoder dual ABI, sem escrita. Wrapper p_fs_texto_trecho mantém limite511 e só publica saída após sucesso; VM e Blood conservados. Oráculo200 mil consultas por ABI e guard page. Manual317.


## Marco174: contagem e fronteiras Unicode da VM em Assembly

p_vm_utf8_marcas dual ABI: primeira passagem valida extensão/capacidade, segunda publica offsets DWORD (final inclusive); marcas nulo apenas conta. Mantém limite511 e diagnósticos da VM. Oráculo200 mil por ABI, guard pages origem/destino; sem eliminar F7/BRX. Manual320.


## Marco178: substituição de texto da VM integralmente em Assembly

p_vm_substituir_bytes dual ABI 8 argumentos; primeira passagem mede e valida capacidade, segunda publica trechos/repõe e NUL. Mesmo limite511 e diagnóstico no wrapper; oráculo100 mil por ABI e guard pages. Mantém F7/BRX. Manual323.

Marco182: aparar_texto da VM delega a p_vm_aparar_bytes Assembly, dual ABI; UTF-8 validado antes, quatro brancos ASCII, comprimento explícito e capacidade transacional. Teste diferencial e guard pages; nativo existente preservado. Manual326.

Marco186: maiusculo/minusculo da VM delegam a p_vm_caixa_bytes Assembly, ASCII e latim-1 restritos, mesmo conjunto de conversões do runtime anterior. Prova por escalar e 100mil cadeias por ABI, UTF-8 validado pela VM. Manual329.

Marco190: repetir_texto delega a p_vm_repetir_bytes Assembly nas duas ABIs, produto sem overflow e capacidade antes da escrita; UTF-8 validado pela VM, preservada semântica e limite511. Manual332.
