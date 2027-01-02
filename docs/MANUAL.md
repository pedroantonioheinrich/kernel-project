# Manual do Furya OS

Referência integrada à versão experimental em C, Assembly x86 e LinguagemP. Os capítulos descrevem exatamente o que a versão atual oferece. Recursos futuros são identificados como tais.

## 01 | Primeiros passos
### Bem-vindo ao Furya OS
Furya OS é um sistema operacional educacional próprio de 32 bits. Seu núcleo inicializa diretamente em uma máquina virtual QEMU, sem depender do Linux enquanto está rodando. Não é um simulador feito em HTML.

O Nobara é o ambiente de desenvolvimento: nele ficam o código-fonte, o compilador C, o montador NASM, o GRUB, a imagem ISO e o disco virtual.

### Iniciar no computador
No terminal do Nobara:
~~~sh
cd ~/Documents/C-Projects/kernel-project
make executar
~~~
Feche a janela anterior do QEMU antes de iniciar outra. O sistema inicia no Terminal brsh. Não execute em hardware real; os drivers ainda são experimentais.

### Consultar este manual
F9 abre o manual. MANUAL <termo> no brsh permite buscar diretamente. As setas esquerda e direita mudam de capítulo; cima e baixo rolam o texto. Page Up e Page Down avançam páginas. Home e End vão ao início e fim. Clique no índice ou nos botões. Pressione / para buscar um termo e Enter para a próxima ocorrência. Esc encerra a busca.

F1 volta ao terminal sem perder a posição do manual. O conteúdo é integrado à ISO, não consome a cota de arquivos do seu disco BRFS.

## 02 | Kernel e sistema
### O que é o kernel?
O núcleo é o código que administra a máquina: CPU, memória, interrupções e dispositivos. A interface gráfica, o terminal e os aplicativos usam serviços do núcleo.

O sistema é o conjunto de núcleo, utilitários, aplicações, dados e interface. Um desktop não é o kernel. O brsh é a interface de comandos, não uma camada de hardware.

### Arquitetura atual
~~~text
QEMU / hardware virtual
          |
BIOS -> GRUB -> _start (Assembly)
          |
nucleo_principal (C)
          |
  Paginação | Memória | IRQ | Relógio
  Disco BRFS | Vídeo | Tarefas
  Processos nativos | INT 0x80
          |
  Desktop | brsh | Editor | Máquina P
~~~
O código ativo está em nucleo/. Arquivos antigos da raiz são referências e não participam do build atual. O núcleo executa em anel 0; aplicativos nativos experimentais em anel 3 com diretórios de páginas próprios. Programas P passam por uma máquina virtual no núcleo e não são processos x86 isolados por hardware.

## 03 | Inicialização
### Como o núcleo inicia
1. O QEMU simula um PC x86 e inicia a BIOS.
2. O GRUB encontra a ISO e o kernel.bin (ELF32).
3. O cabeçalho Multiboot 1 declara o protocolo e solicita vídeo de 800 x 600 em 32 bits.
4. Em inicio.asm, _start desabilita interrupções, configura a GDT, os segmentos e uma pilha de 32 KiB.
5. O GRUB passa a assinatura 0x2BADB002 e o endereço da estrutura Multiboot. A rotina nucleo_principal valida ambos.
6. O núcleo inicializa heap e framebuffer, ativa paginação e GDT com TSS para modo usuário, depois interrupções, teclado, mouse, tarefas, arquivos e aplicativos.
7. A rotina principal recebe teclas, avança os programas P e uma fatia nativa, cede às tarefas, desenha a tela e aguarda a próxima interrupção com HLT.

### Arquivos de referência
inicio.asm: ponto de entrada, tabela de segmentos e pilha.
ligacao.ld: seções, endereço inicial de 1 MiB e _start.
multiboot.h: informações entregues pelo GRUB.
principal.c: sequência de inicialização e laço principal.
ferramentas/gerar_iso.sh: monta a imagem de inicialização.

Se a validação do Multiboot ou do modo RGB falhar, o núcleo registra o erro pela porta serial e interrompe a execução.

## 04 | CPU e IRQ
### GDT, IDT e PIC
A GDT define segmentos planos de código e dados de 32 bits em anel 0 e anel 3, e uma TSS de 32 bits para a pilha privilegiada. A IDT é a tabela com 256 entradas que orienta a CPU para as rotinas de interrupção. O PIC recebe IRQs de dispositivos e os remapeia para os vetores 32 a 47.

Os três dispositivos tratados são:
- IRQ 0 / vetor 32: relógio PIT.
- IRQ 1 / vetor 33: teclado PS/2.
- IRQ 12 / vetor 44: mouse PS/2.

A rotina Assembly usa PUSHAD e POPAD para preservar registradores, chama a função C e retorna com IRETD. O código envia EOI ao PIC para liberar novas interrupções. Uma exceção no núcleo continua fatal. Uma exceção originada no anel 3 é encaminhada ao gerenciador de processos: o processo falha, mas o núcleo prossegue. INT 0x80 é a porta de chamadas de sistema com permissão de anel 3.

### Relógio
O PIT gera cerca de 100 pulsos por segundo. relogio_pulsos retorna a contagem e relogio_segundos calcula o tempo de atividade. Não há relógio de data civil. Comando TEMPO e monitor mostram segundos desde o boot.

Arquivos: arquitetura.c/h, interrupcoes.asm. As portas de E/S de 8 bits e o bloqueio temporário de IRQs estão em comum.h.

## 05 | Memória
### RAM não é heap
O monitor exibe a RAM informada pelo carregador Multiboot. Essa quantidade não é o tamanho do heap disponível para alocação.

O heap é uma região reservada de 256 KiB. memoria_alocar(n) procura um bloco livre, alinha o tamanho para 16 bytes e divide o espaço se necessário. memoria_liberar(p) valida o bloco, marca-o livre e une blocos livres vizinhos. Retorna falso ao liberar um ponteiro inválido ou que já está livre.

~~~c
void *dados = memoria_alocar(64);
if (dados) {
    memset(dados, 0, 64);
    memoria_liberar(dados);
}
~~~
Esse exemplo é C do núcleo; não é comando para o brsh nem código P.

MEMORIA mostra RAM e bytes usados/livres do heap. O autoteste no boot verifica alocação, liberação, reaproveitamento e bloqueio de dupla liberação.

Os buffers estáticos (framebuffer intermediário, arquivos e programas) também ocupam RAM, mas não contam como heap. A paginação x86 está ativa: o núcleo e framebuffer são supervisor; cada processo nativo possui páginas de código somente leitura, dados e pilha próprias. O heap ainda é fixo e existe um pool reservado de quadros para processos; ainda não há alocador generalizado de toda RAM ou swap. Veja o capítulo Paginação.

Arquivos: memoria.c/h, comum.c/h.

## 06 | Multitarefa
### Multitarefa do núcleo
tarefas.c mantém até seis tarefas cooperativas. A tarefa principal usa a pilha inicial; as novas recebem pilhas de 8 KiB. trocar_contexto, em Assembly, preserva os registradores exigidos pela convenção C, salva ESP e restaura a pilha de outra tarefa.

Ao chamar ceder(), a tarefa permite que outra avance. O relógio não interrompe uma tarefa para impor escalonamento preemptivo. No momento o núcleo usa três tarefas: interface, monitor e serviço de tempo. TAREFAS mostra o número de rodadas de cada uma.

### Programas P
O compilador converte fonte em instruções da máquina virtual. Cada programa possui suas variáveis, pilha de valores, posição de execução, identificador (PID) e estado próprios. O núcleo avança até quatro instruções de cada programa por rodada. Até quatro programas podem estar executando ao mesmo tempo.

PROGRAMAS lista PID, estado e arquivo. PARAR <pid> encerra um programa ativo. Uma posição de programa finalizado pode ser reaproveitada. Não confunda esses PIDs experimentais com processos do Linux.

### Processos nativos
O gerenciador nativos.c executa binários 32 bits reais em anel 3. O PIT interrompe os aplicativos, salva registradores e retorna ao escalonador do núcleo. A ordem circular permite que até quatro processos avancem sem depender de ceder voluntariamente. As tarefas internas continuam cooperativas, e os programas P continuam na máquina virtual. Veja os capítulos Paginação e Processos e ABI.

Arquivos: tarefas.c/h, programas.c/h, paginacao.c/h, nativos.c/h e interrupcoes.asm.

## 07 | Vídeo e entrada
### Como os gráficos são feitos
O GRUB fornece o framebuffer RGB. Cada pixel de 32 bits representa uma cor; o endereço de memória e a distância entre linhas (pitch) são informados no boot. O núcleo valida dimensões, formato, pitch e limites antes de escrever.

video.c mantém um buffer intermediário. pixel(x,y,cor) desenha um ponto; retangulo preenche uma área; moldura desenha borda. texto_grafico desenha glifos bitmap de 8 x 18 pixels da fonte Noto Sans Mono. RGB(r,g,b) cria uma cor.

~~~c
retangulo(10, 10, 80, 30, RGB(0,120,90));
texto_grafico(16, 15, "Olá", RGB(255,255,255));
~~~
video_apresentar copia o quadro para o framebuffer e adapta a ordem dos canais conforme o formato informado. A renderização é por software, sem aceleração gráfica. O desktop usa essas primitivas para janelas, botões, relógio e cursor.

### Teclado e mouse
entrada.c converte scancodes PS/2 em caracteres, trata Shift/Caps Lock, setas e teclas de função. A fila de entrada desacopla a IRQ do processamento principal. O mouse usa pacotes PS/2 de três bytes para deslocamento relativo e botão esquerdo, com cursor limitado à tela.

TECLADO US seleciona o mapa padrão. TECLADO ABNT2 habilita suporte básico a acentos, AltGr Latin-1 e teclado numérico brasileiro (capítulo 298). Para sintaxe P e símbolos, US é o modo mais previsível. Não há suporte completo a layouts, Unicode ou mouse de vários botões.

## 08 | Área de trabalho
### Janelas e atalhos
F1 Terminal brsh
F2 Editor de texto
F3 Calculadora
F4 Monitor
F8 Explorador de arquivos
F9 Manual do sistema
F10 Aplicativos gráficos nativos

Clique em Iniciar no painel superior para abrir o menu de aplicativos, ou nos botões da barra inferior para trazer os aplicativos à frente. O menu inclui a Cobrinha. Arraste a barra de título para mover janelas; clique no X para fechá-las. Fechar uma janela comum não encerra automaticamente um programa P ativo ou apaga um documento. Fechar a janela de um aplicativo gráfico nativo encerra o processo selecionado.

A janela ativa recebe teclado e seus controles respondem ao mouse. O gerenciador mantém ordem de sobreposição e redesenha quando necessário. O desktop agora permite maximizar e restaurar janelas; o redimensionamento livre por bordas ainda não existe.

### Calculadora
Digite dois inteiros e um operador +, -, * ou /. Pressione Enter ou =. Exemplo: 12+30 produz 42. Divisão é inteira: 7/2 produz 3. C limpa a expressão; Backspace apaga a última tecla. Também há botões clicáveis.

### Monitor de recursos
F4 mostra RAM informada, heap usado e livre, tempo de atividade, tarefas, programas P e processos nativos. A tabela nativa exibe PID, estado, nome, fatias preemptivas e chamadas de sistema. É um indicador do núcleo virtual, não da utilização real do computador Nobara.

## 09 | Terminal brsh
### O que é o brsh nativo
É um interpretador de comandos dentro do kernel, inspirado no Shell-Portugues-BR. Não é o shell Linux original. Não executa Bash nem processos Linux arbitrários. Tem fluxos de texto síncronos, redirecionamentos próprios e executáveis suportados pelo Furya. Não confunda o prompt brsh> com o terminal do Nobara.

Os comandos são insensíveis a maiúsculas/minúsculas. Os nomes de arquivos e variáveis P distinguem maiúsculas de minúsculas. Use Backspace, Delete e setas laterais para editar a linha; cima e baixo para navegar no histórico dos últimos 500 comandos. Enter executa.

### Comandos gerais
AJUDA - catálogo dos comandos, agrupados em 12 categorias.
AJUDA --CATEGORIAS - índice compacto dos grupos.
AJUDA --CATEGORIA PASTAS - lista somente o grupo escolhido.
AJUDA <comando> - sintaxe e descrição; funciona com apelidos.
Use Ctrl+PgUp/PgDn ou a roda do mouse para consultar a saída anterior. As categorias LIMITES deixam claro o que o BRFS ainda não implementa.
SOBRE - identifica o sistema e tecnologias.
LIMPAR - limpa o conteúdo visível do terminal.
IMPRIMIR <texto> - mostra texto. Aspas duplas externas são opcionais.
HISTORICO - lista os comandos da sessão.
MEMORIA - mostra RAM e heap.
TEMPO - mostra segundos desde a inicialização.
TAREFAS - lista tarefas do núcleo e rodadas.
TECLADO [US|ABNT2] - consulta ou muda o mapa.
MANUAL [termo] - abre este manual ou busca um termo.

### Aplicativos e P
EDITOR [arquivo] - abre o editor, opcionalmente com arquivo nomeado.
CALCULADORA - abre a calculadora.
MONITOR - abre o monitor.
ARQUIVOS - abre o explorador.
P - executa o exemplo incorporado pré-compilado.
EXEMPLO <funcoes|vetores|textos> - abre exemplo editável de P.
EXECUTAR <arquivo.lp|.brx> - executa fonte P ou pacote nativo.
PROGRAMAS - lista os programas da máquina virtual.
PARAR <pid> - para um programa P ativo.
NATIVO <nome> - cria um processo x86 em modo usuário a partir do catálogo interno.
INSTALAR <nome> - instala binário do catálogo em /apps.
IMPORTAR - copia um pacote BRX da mídia virtual opcional.
APLICATIVOS - lista programas instalados.
EXECUTAR <arquivo.brx> - carrega aplicativo do disco.
PROCESSOS - apresenta processos nativos, inclusive os que estão dormindo.
JOGAR - inicia a Cobrinha instalada ou a do catálogo.
GRAFICOS - abre a janela dos aplicativos gráficos.
ENCERRAR <pid> - termina um processo nativo pronto.
PROTECAO - apresenta o estado da paginação.

Os comandos de arquivo estão no capítulo BRFS. O terminal é útil para aprender fluxo de comandos, mas seu conjunto de recursos é propositalmente pequeno.

## 10 | Arquivos e BRFS
### O volume virtual
O comando make executar usa dados/disco.img, um arquivo de 1 MiB do Nobara que representa o disco IDE virtual. O sistema não acessa os arquivos reais do host. disco.c usa ATA PIO por polling, lendo e gravando setores de 512 bytes.

arquivos.c implementa BRFS nas versões 1, 2 e 3. A assinatura BRFS1 no setor inicial identifica a imagem dedicada; não é alterada na migração. BRFS1 mantém até 24 entradas e 2047 bytes por arquivo. BRFS2 amplia para 64 entradas e 6143 bytes por arquivo, preserva caminhos de até 63 bytes e mantém os bancos antigos em uma região reservada da mesma imagem. BRFS3 amplia para 65535 bytes por arquivo após migração explícita (capítulo 41). Os pacotes binários BRX usam a mesma tabela; o editor e VER distinguem .brx de texto. A raiz / é implícita e não consome entrada. Nomes não aceitam espaço, barra invertida nem dois-pontos; / separa os componentes.

As gravações usam duas gerações alternadas: primeiro os setores de dados, depois o cabeçalho com assinatura, geração e checksum (FNV-1a). O núcleo relê e valida o banco antes de confirmar a gravação. BRFS2 compacta os registros e guarda só os bytes em uso; o volume tenta montar a geração válida mais recente. Isso não substitui backup. Sem o disco identificado, a sessão usa RAM; se houver falha de gravação ou verificação, o volume é bloqueado até reiniciar.

### Comandos para arquivos
CAMINHO - mostra a pasta atual.
LISTAR [pasta] - lista arquivos e pastas.
PASTA <nome> - cria diretório.
ENTRAR <pasta> - muda de diretório.
EDITOR <arquivo> - abre ou prepara novo arquivo.
VER <arquivo> - exibe o conteúdo no terminal.
APAGAR <nome> - remove arquivo ou pasta vazia; não possui lixeira nem confirmação adicional.
ARQUIVOS - abre o explorador gráfico.
VOLUME - mostra a versão BRFS, entradas usadas, limite e bytes de conteúdo.
MIGRAR - converte explicitamente BRFS1 para BRFS2, sem sobrescrever os bancos antigos.
COPIAR <origem> <destino> - copia arquivo, não sobrescreve.
MOVER <origem> <destino> - move arquivo ou pasta, incluindo descendentes.
RENOMEAR <origem> <destino> - sinônimo de MOVER; caminhos relativos à pasta atual.

~~~text
pasta estudos
entrar estudos
editor anotacao.txt
~~~
Digite o texto, F5 guarda, F1 retorna ao terminal.
~~~text
listar
ver anotacao.txt
entrar ..
listar /
~~~
Um caminho absoluto começa em /; um relativo começa na pasta atual. .. sobe um nível e . é a pasta atual. Cada pasta-pai deve existir antes de criar um arquivo.

### Copiar e organizar
~~~text
copiar /estudos/anotacao.txt /copia.txt
mover /copia.txt /estudos/backup.txt
entrar /
renomear /estudos /documentos
listar /documentos
~~~
A cópia exige um arquivo e um destino inexistente. Mover pastas atualiza todos os caminhos dos descendentes em uma única gravação. O sistema rejeita sobrescritas, caminhos longos e movimentação de uma pasta para dentro dela mesma. Saia da pasta antes de movê-la. Se o documento aberto no editor for movido, seu caminho é atualizado, preservando alterações pendentes. Se o destino colidir com um documento ainda não guardado, a operação é recusada. As raízes /apps e /dados-apps e pacotes BRX não podem ser copiados ou movidos pelo brsh; use INSTALAR ou IMPORTAR para aplicativos.

### Cuidados
BRFS não é ext4, FAT ou NTFS. Não use para trabalho importante. Feche QEMU antes de copiar dados/disco.img para backup. make limpar remove build/, mas preserva dados/. Não exclua a imagem se quiser manter os arquivos.

## 11 | Editor e pastas
### Editor nativo
EDITOR <caminho> carrega um arquivo existente ou prepara um novo documento. F2 traz o último documento para frente. O editor tem numeração de linhas, posição do cursor e destaque de sintaxe em arquivos .lp. As setas e clique posicionam o cursor; Home/End vão ao início/fim da linha, cima/baixo alternam linhas, Backspace remove à esquerda, Delete à direita, Enter insere linha, Tab insere quatro espaços. Não há seleção, área de transferência ou tradução automática de layout.

F5 guarda o conteúdo no arquivo atual. F6 recupera o conteúdo armazenado; se houver alterações não guardadas, solicita guardar primeiro. F7 guarda, compila como P e executa; só use para código P. O sistema protege o documento alterado contra troca silenciosa de arquivo.

O caminho aparece no topo; o rodapé mostra se o texto foi alterado, recuperado, guardado ou ocorreu uma falha. Verifique a mensagem antes de fechar QEMU. O limite do documento depende do volume: 2047 bytes no BRFS1, 6143 bytes no BRFS2 e 65535 bytes no BRFS3. O rodapé avisa quando o limite é atingido. Consulte VOLUME antes de criar documentos maiores.

### Explorador
F8 lista os itens da pasta visual. O caminho aparece no topo; pastas vêm antes de arquivos. Use setas para selecionar e Enter ou Abrir para entrar numa pasta ou abrir um arquivo no editor. Backspace ou Subir retorna à pasta-pai. Clique em uma linha para selecionar; clicar novamente no item selecionado abre-o. O explorador tem navegação independente da pasta atual do terminal.

Use o brsh para criar pastas, nomear documentos ou remover arquivos. O explorador reconhece os aplicativos BRX, ELF e EXE em /apps (marcados como APP); abrir um executável interno inicia o processo nativo, não o editor. Use as abas BRFS e FAT para alternar volume; consulte o capítulo 45. O rodapé mostra a versão do volume, entradas usadas e capacidade, além de informar se há gravação persistente.

## 12 | LinguagemP
### Duas formas de executar
LinguagemP é o projeto de linguagem em português. Neste sistema há um subconjunto integrado e um exemplo do transpiler original.

P: executa o exemplo pré-compilado em C, ligado ao kernel. Não compila um novo arquivo.
EXECUTAR <arquivo>: compila o texto pelo compilador integrado e executa as instruções na VM.
F7 no editor: guarda a fonte e chama o compilador integrado.
EXEMPLO funcoes, EXEMPLO vetores ou EXEMPLO textos: cria um exemplo nomeado na raiz e abre no editor; não sobrescreve sua versão existente. Pressione F7 para experimentar.

O compilador do sistema não é a implementação completa da LinguagemP do Nobara. Consulte os capítulos seguintes para saber o que é implementado aqui. A extensão .lp é uma convenção recomendada: o compilador integrado recebe o conteúdo textual, não exige essa extensão.

### Primeiro programa
No brsh:
~~~text
pasta estudos
entrar estudos
editor ola.lp
~~~
Se a pasta já existir, apenas entre nela. No editor, escreva:
~~~lp
inicio() {
    exibir("Olá, mundo!");
    retorne 0;
}
~~~
Pressione F7. Na saída aparecerá a identificação [P número], a mensagem de compilação, o texto e o retorno 0. O programa foi compilado no próprio kernel; o GCC do Nobara não é invocado.

Para executar novamente:
~~~text
executar /estudos/ola.lp
programas
~~~
F5 guarda o código sem executar. É possível reabrir o arquivo após reiniciar o QEMU.

## 13 | Sintaxe P
### Estrutura e identificadores
Cada programa deve iniciar com inicio() e um bloco { }. Cada declaração, atribuição, exibir e retorne termina com ponto-e-vírgula. Espaços, tabulações e quebras de linha entre tokens são ignorados. Comentários de uma linha começam com //.

Identificadores começam com letra ASCII ou _, e podem continuar com letras, dígitos e _. Máximo de 23 caracteres; diferenciam maiúsculas de minúsculas. Declare uma variável antes de usá-la. A linguagem integrada usa palavras-chave minúsculas.

### Inteiros e atribuição
~~~lp
inicio() {
    inteiro quantidade = 3;
    inteiro preco = 15;
    inteiro total;
    total = quantidade * preco;
    exibir(total);
    retorne 0;
}
~~~
Resultado: 45. Sem inicializador, inteiro recebe 0. A atribuição atualiza variável já declarada. Não redeclare um nome. O subconjunto possui até 32 nomes locais e 64 células de valores por quadro de função, com inteiros de 32 bits com sinal. Um vetor ocupa várias células.

Intervalo: -2147483648 a 2147483647. O literal positivo máximo é 2147483647; para produzir o mínimo, escreva -2147483647 - 1. Valores fora do intervalo, divisão por zero e estouro de operação produzem falha controlada.

### Textos
exibir("texto") mostra um literal. exibir(expressao) mostra um inteiro ou texto. Variáveis de tipo texto guardam referências a literais imutáveis; uma declaração sem inicializador recebe texto vazio. É possível atribuir outro texto ou uma variável texto. Igualdade == e desigualdade != comparam o conteúdo. Não há concatenação, edição de caracteres, entrada de texto ou vários argumentos de exibir. Use chamadas sucessivas. exibir não inclui quebra de linha automaticamente. Escapes suportados: \n para nova linha, \" para aspas e \\ para barra invertida.

~~~lp
inicio() {
    exibir("Resultado: ");
    exibir(19 + 23);
    exibir("\n");
    retorne 0;
}
~~~

## 14 | Expressões P
### Operações aritméticas
+ soma
- subtração e negação
* multiplicação
/ divisão inteira (truncada em direção a zero)
% resto da divisão inteira

Parênteses agrupam expressões. Multiplicação e divisão têm prioridade sobre adição e subtração; a negação prefixada tem prioridade maior. Não há potência, decimais ou incremento ++.

~~~lp
inicio() {
    inteiro a = 2 + 3 * 4;
    inteiro b = (2 + 3) * 4;
    exibir(a);
    exibir("\n");
    exibir(b);
    retorne 0;
}
~~~
Resultado: 14 e 20.

### Comparações
== igual a        != diferente de
< menor que       <= menor ou igual
> maior que       >= maior ou igual

Comparações devolvem 1 (verdadeiro) ou 0 (falso); comparações encadeadas não são aceitas. Os operadores lógicos && (e), || (ou) e ! (negação) também retornam 0 ou 1. && e || usam curto-circuito: se o resultado já estiver determinado, o segundo operando não é executado. verdadeiro equivale a 1 e falso a 0. Precedência: unários, multiplicação/divisão/resto, soma/subtração, comparação, &&, ||.

~~~lp
inicio() {
    inteiro pontos = 42;
    exibir(pontos >= 40);
    retorne 0;
}
~~~
Resultado: 1. A condição de se e enquanto interpreta 0 como falso e qualquer outro inteiro como verdadeiro. Use = para atribuir, == para comparar.

## 15 | Fluxo P
### Condicional se
Executa um bloco somente se a expressão não for zero.
~~~lp
inicio() {
    inteiro idade = 18;
    se (idade >= 18) {
        exibir("Maior de idade");
    }
    retorne 0;
}
~~~
Opcionalmente use senao { } ou senao se (condição) { }. Variáveis declaradas dentro de um bloco só existem até o fim desse bloco. Não declare um nome já visível num bloco externo.

### Repetição enquanto
A condição é avaliada antes de cada repetição.
~~~lp
inicio() {
    inteiro contador = 1;
    inteiro soma = 0;
    enquanto (contador <= 5) {
        soma = soma + contador;
        contador = contador + 1;
    }
    exibir(soma);
    retorne 0;
}
~~~
Resultado: 15, a soma de 1 a 5. Atualize o contador para evitar laços que nunca terminam. pare; encerra o laço enquanto mais interno. continue; volta à condição do laço mais interno. Ainda não há para.

### Encerrar a execução
retorne <expressao>; encerra o programa e registra um inteiro como resultado. Por convenção, 0 indica sucesso. Se não houver retorne explícito, o compilador insere retorno 0 no fim do bloco de entrada ou da função. Em uma função, retorne devolve o valor para quem chamou; em inicio(), encerra o programa. Não encerra o núcleo inteiro.

Exercício: altere o limite do laço para 10. O resultado deve ser 55. Depois teste divisão por zero em outro arquivo e observe que o sistema continua funcionando.

## 16 | Compilador e VM
### Da fonte à execução
compilador_p.c contém o compilador de descida recursiva; maquina_p.c executa as instruções da máquina virtual de pilha; programas.c gerencia a execução simultânea. p_interno.h define as estruturas e limites. O compilador lê tokens, reconhece blocos, expressões e comandos e emite instruções internas. Não produz um ELF nativo, não usa GCC durante a execução e não expõe instruções x86 ao programa.

Exemplo conceitual:
~~~text
Fonte: inteiro x = 19 + 23;
Instruções:
    VALOR 19
    VALOR 23
    SOMAR
    GUARDAR x
~~~
A VM usa a pilha de operandos: coloca os números, retira dois operandos, calcula e empilha o resultado. LER e GUARDAR acessam somente posições de variáveis do próprio programa. SALTO e SALTO_FALSO implementam condições e ciclos. EXIBIR e EXIBIR_TEXTO usam a saída do terminal. RETORNAR registra o valor e encerra.

### Limites de segurança
- Quatro programas ativos simultaneamente.
- 32 nomes locais e 64 células por quadro de chamada, pilha de 128 operandos.
- Oito funções além de inicio(), até oito parâmetros inteiros por função, 12 quadros de chamada incluindo inicio().
- 2048 instruções compiladas e 100 mil passos por programa; até 64 chamadas escritas no código.
- Área de literais de texto de 2048 bytes por programa.
- Profundidade limitada de expressões, blocos e laços.
- Verificação de divisão por zero, estouro de inteiro e limites.

A VM não permite ponteiros, acesso arbitrário ao hardware ou chamadas ao sistema. Cada programa tem estado separado, mas o próprio interpretador executa no núcleo; isso não equivale a isolamento por hardware.

O compilador rejeita sintaxe desconhecida e apresenta linha e coluna. Na VM nativa, funções tipadas, cadeias dinâmicas, lógicos, vetores/matrizes tipados, registros escalares locais, comparações, condições, leitura interativa e ambiente são suportados. Módulos BRFS com funções e registros também funcionam na VM nativa; serviços privados de arquivo estão disponíveis na VM e no ELF; reais decimais de quatro casas funcionam na VM, enquanto a variante ELF compilada pelo frontend original no host usa reais x87. Consulte os capítulos 63–79 para a evolução e os limites precisos.

## 17 | Funções P
### Parâmetros e retorno
Declare funções antes de inicio(). Cada função tem nome, retorno inteiro e até oito parâmetros inteiros. Os parâmetros recebem cópias das expressões passadas. O retorno é uma expressão inteira que pode ser usada em outra expressão.

~~~lp
funcao inteiro fatorial(inteiro n) {
    se (n <= 1) {
        retorne 1;
    }
    retorne n * fatorial(n - 1);
}
inicio() {
    exibir(fatorial(6));
    retorne 0;
}
~~~
Resultado: 720. Uma função pode chamar outras funções declaradas antes ou depois dela (desde que estejam antes de inicio()), inclusive a si própria. A resolução dos nomes ocorre após a compilação. A recursão precisa de caso-base para não atingir o limite de 12 quadros de chamada.

Cada chamada possui variáveis e parâmetros próprios. O compilador libera nomes locais ao sair de um bloco; variáveis de outra função não ficam visíveis. As limitações iniciais evoluíram: retorno de cadeia, referências locais e globais escalares são descritas nos capítulos mais recentes; não há sobrecarga nem parâmetros de referência na VM.

### Como funciona a pilha de chamadas
CHAMAR recebe o número de uma função, salva o endereço de retorno e copia seus argumentos para células locais de um novo quadro. RETORNAR restaura o quadro anterior, seu contador de instruções e devolve o valor para a pilha de operandos. Cada processo tem quadros próprios.

No terminal, EXEMPLO FUNCOES abre o código do fatorial pronto para ser executado com F7. Tente mudar 6 para 5 e o resultado deverá ser 120. O editor destaca palavras-chave e números e mostra a posição do cursor.

## 18 | Vetores e textos
### Vetores de inteiros
inteiro valores[5]; declara cinco células, inicialmente zero, com índices de 0 a 4. Use uma expressão inteira entre colchetes para ler ou gravar. O tamanho da declaração tem que ser um literal positivo; vetores consomem as células dos locais. Não há inicializador com chaves, vetores aninhados, dimensão dinâmica ou passagem de vetor para função. Todo índice é validado antes do acesso.

~~~lp
inicio() {
    inteiro valores[5];
    inteiro i = 0;
    inteiro soma = 0;
    enquanto (i < 5) {
        valores[i] = i + 1;
        soma = soma + valores[i];
        i = i + 1;
    }
    exibir(soma);
    retorne 0;
}
~~~
Resultado: 15. EXEMPLO VETORES abre uma versão pronta. Para praticar, altere o limite do laço para 6 e observe a mensagem de índice fora do vetor. O erro interrompe apenas aquele programa P.

### Texto e condições
~~~lp
inicio() {
    texto mensagem = "Bem-vindo ao P!";
    texto copia = mensagem;
    se (copia == mensagem && verdadeiro) {
        exibir(copia);
    } senao {
        exibir("Texto diferente");
    }
    retorne 0;
}
~~~
EXEMPLO TEXTOS prepara esse programa. Textos referem-se aos literais de código que não podem ser modificados. É possível reatribuir outro literal, comparar igualdade e exibir. As operações aritméticas exigem inteiros. Uma expressão com tipos incompatíveis gera erro de compilação.

## 19 | Código e build
### Navegar no código-fonte
nucleo/inicio.asm e ligacao.ld: boot e organização do binário.
nucleo/principal.c: inicialização e iteração principal.
nucleo/arquitetura.c e interrupcoes.asm: IRQs, relógio, troca de contexto.
nucleo/comum.c/h: primitivas C, serial, portas E/S e formatação.
nucleo/memoria.c: alocador de heap.
nucleo/tarefas.c: escalonador cooperativo.
nucleo/entrada.c: teclado e mouse.
nucleo/video.c e fonte.inc: renderização.
nucleo/area_trabalho.c: janelas e desktop.
nucleo/brsh.c: interpretação de comandos.
nucleo/aplicativos.c: editor, calculadora, monitor e explorador.
nucleo/disco.c e arquivos.c: driver ATA e BRFS.
nucleo/programas.c: gerenciamento dos programas P.
nucleo/compilador_p.c: compilador tipado e resolução de funções.
nucleo/maquina_p.c: execução de bytecode.
nucleo/p_interno.h: estruturas da VM.
nucleo/exemplos_p.c: exemplos prontos para o editor.
nucleo/paginacao.c/h: diretórios, páginas, GDT e TSS.
nucleo/nativos.c/h: processos x86, escalonamento, ABI e falhas.
nucleo/brx.c/h: formato BRX, instalador e mídia BRIM.
nucleo/grafico_nativo.c/h: superfícies, texto, retângulos, fila de teclado.
programas/nativos/cobra.c: jogo nativo independente.
programas/nativos/teste_grafico.asm: validação da nova ABI.
programas/externos/: aplicativos empacotados fora do kernel.
programas/nativos/: fontes Assembly e C de anel 3, ABI e linker de usuário.
nucleo/ponte_p.c: adaptação do exemplo P pré-compilado.
nucleo/manual.c: leitor gráfico; docs/MANUAL.md é a fonte deste conteúdo.
programas/p/: exemplo original e código gerado.
ferramentas/: scripts de ISO, disco, fonte e teste.

### Construir no Nobara
GCC compila C freestanding x86 de 32 bits, NASM gera objetos ELF32 e ld liga o kernel sem a biblioteca padrão do host. O GRUB carrega a ISO.

~~~sh
make construir
make iso
make executar
make testar
~~~
make construir gera build/kernel.bin. make iso gera build/kernel.iso. make executar inicia QEMU com disco persistente. make testar usa um volume temporário, teclado e mouse virtuais e o log serial. Também testa proteção de memória e os exemplos P. make limpar apaga o build, não dados/disco.img. Os dois projetos externos continuam independentes.

## 20 | Diagnóstico
### Problemas comuns
make: alvo executar já está atualizado: confira se está na pasta kernel-project, e não na LinguagemP.

QEMU não abre: feche a instância anterior para liberar a imagem de disco e confira se qemu-system-i386 está disponível. Execute make iso para verificar a compilação.

Frame inválido: inicialize pelo GRUB com make executar. O modo direto qemu -kernel não garante o framebuffer solicitado.

Teclado estranho: pressione F1 e use TECLADO US. Use o mapa ABNT2 básico quando precisar de acentos.

Pasta não existe: confirme CAMINHO e LISTAR, crie a pasta-pai antes do arquivo.
Disco sem gravação: leia a mensagem do editor e confirme que o QEMU usa dados/disco.img. Não tente formatar um dispositivo físico.
Arquivo não encontrado: use LISTAR e confira capitalização e caminho.
Pasta não vazia: APAGAR não remove recursivamente; arquivos importantes não possuem lixeira.
Volume cheio: VOLUME mostra a capacidade. BRFS1 usa 24 entradas; BRFS2 usa 64. Pastas contam como entradas. Arquivo acima do limite: se o volume for BRFS1, use MIGRAR após ler o capítulo BRFS2 e migração.

### Diagnosticar P
Compilação P: Símbolo esperado: verifique ;, (), {}, [] e aspas. O diagnóstico mostra linha e coluna aproximadas da expressão.
Variável não declarada: confira o nome ou declare antes de usar no bloco correto. Função não declarada e quantidade de argumentos inválida: confira a assinatura. Índice fora do vetor: use 0 até tamanho-1. Limite de profundidade de chamadas: revise o caso-base da função recursiva.
Inteiro fora do limite: revise o intervalo e as operações.
Divisão por zero: valide o divisor.
Limite de execução: revise o laço; use PROGRAMAS e PARAR <pid> para encerrar.
Comando desconhecido: não confunda código P com comandos do brsh.

Processo nativo com falha isolada: vetor 14 indica falha de página; vetor 13 indica proteção geral. Consulte PROCESSOS. A falha de um processo em anel 3 não deve impedir os comandos, desktop ou programas P. A porta serial registra o boot e diagnósticos. No Nobara, make testar produz capturas e log em build/diagnostico/. Os testes não alteram seu disco persistente.

## 21 | Paginação
### Endereços virtuais e físicos
Cada processo x86 tem um diretório de páginas. CR3 indica o diretório atual. O processador traduz endereços virtuais em físicos usando tabelas de páginas de 4 KiB. A flag presente indica mapeamento, R/W permite escrita, U/S permite acesso de usuário. CR0.PG habilita paginação e CR0.WP força respeito a páginas somente leitura também em supervisor.

O primeiro espaço de 32 MiB (exceto página zero), os quadros disponíveis de RAM acima desse limite selecionados pelo mapa Multiboot (até 256 MiB) e o framebuffer são compartilhados nos diretórios com permissão supervisor. O kernel está nessa área privada aos processos. O mapeamento dos programas usa endereços virtuais idênticos, mas páginas físicas separadas para cada slot.

~~~text
0x40000000  Código do processo, RO
0x40001000  Dados privados, RW
0x40002000  Página de guarda, ausente
0x40003000  Pilha privada, RW
0x40004000  Topo inicial da pilha
~~~
Cada processo recebe uma página por região presente. A página de guarda identifica acesso fora do limite inferior da pilha. Em x86 não-PAE não há NX; páginas de dados também podem ser executáveis. O carregador aceita os binários integrados e pacotes BRX válidos instalados em /apps. Não carrega ELF, arquivos de texto ou binários crus diretamente.

### Proteção e isolamento
A GDT possui segmentos de código e dados de anel 0 e 3. A TSS define SS0 e ESP0 para o retorno automático à pilha do kernel quando há interrupção de anel 3. O mapa de E/S fica fora do limite da TSS, bloqueando acesso direto a portas pelo usuário.

Se um aplicativo tenta acessar memória supervisor, escrever no código somente leitura ou usar a página de guarda, o processador gera #PF (vetor 14). Se tenta CLI sem privilégio, gera #GP (vetor 13). A rotina do kernel registra o vetor e código e encerra somente o processo.

O núcleo tem mapeamentos fixos e não é protegido contra seu próprio código defeituoso. Ainda não há paginação sob demanda, swap, alocação de quadros fora da reserva, NX ou espaço de endereços completo. Consulte paginacao.c/h.

## 22 | Processos e ABI
### Executar programas nativos
No brsh:
~~~text
nativo ola
nativo calculo
nativo dupla
processos
~~~
OLA exibe mensagem pelo serviço do kernel. CALCULO é um binário independente compilado em C que calcula 19 + 23 e escreve 42. DUPLA inicia duas instâncias do teste de isolamento; ambas armazenam o próprio PID no mesmo endereço virtual e confirmam que ele permanece intacto ao longo das interrupções.

PROCESSOS mostra PID, estado, quantidade de fatias e chamadas. F4 mostra os mesmos processos em uma tabela gráfica. ENCERRAR <pid> encerra processo ativo. PIDs nativos começam em 100 e são diferentes dos PIDs da máquina P.

### Testes de proteção
~~~text
nativo falha
nativo privilegio
nativo ponteiro
nativo guarda
nativo codigo
~~~
FALHA lê endereço de supervisor e recebe #PF (código 5). PRIVILEGIO tenta instrução de anel 0 e recebe #GP. PONTEIRO envia endereço inválido a uma chamada e recebe erro -14 sem falhar. GUARDA escreve em página ausente (#PF código 6). CODIGO tenta gravar código RO (#PF código 7).

São testes educacionais dentro da VM. Após as falhas, use PROCESSOS ou IMPRIMIR sistema ativo; o desktop deve continuar funcionando.

### ABI de chamadas do sistema
INT 0x80 recebe número em EAX, primeiro argumento em EBX e segundo em ECX; retorna inteiro em EAX.

~~~text
0  SAIR       EBX = código de retorno
1  ESCREVER   EBX = endereço, ECX = tamanho
2  CEDER      nenhum argumento
3  PID        nenhum argumento
4  TEMPO      nenhum argumento (pulsos PIT)
5  LER_ARQ    EBX = nome, ECX = buf, EDX = max
6  GRAVAR_ARQ EBX = nome, ECX = buf, EDX = tam
7  GRAF_ABRIR    superfície privada
8  GRAF_RET      posição, dimensão, cor
9  GRAF_MOSTRAR  apresenta quadro completo
10 GRAF_TECLA    lê a próxima tecla da fila
11 GRAF_TEXTO    EBX = pedido de desenho
12 DORMIR        EBX = pulsos, de 1 a 1000
~~~
ESCREVER aceita texto de 1 a 256 bytes sem NUL interno e verifica se o endereço pertence às páginas de usuário válidas. Erros: -14 ponteiro/tamanho inválido, -22 texto com NUL, -38 chamada desconhecida. TEMPO devolve pulsos, não segundos. SAIR não retorna. CEDER termina voluntariamente a fatia.

### Como programar em C
Em programas/nativos/calculo.c, a função _start usa abi.h para sistema_escrever, sistema_ceder e sistema_sair. O GCC compila C freestanding e usuario.ld liga o binário no endereço virtual 0x40000000. Não usa libc e não é ligado ao código executável do kernel. O arquivo tem até 4096 bytes de código; use pilha e dados privados. O processo possui 4 KiB de pilha e 4 KiB de dados.

### Escalonamento
O PIT a 100 Hz interrompe o anel 3. PUSHAD e o quadro IRET registram contexto. O kernel preserva o quadro, restaura CR3 e pilha de supervisor e executa outra rodada. A ordem circular escolhe o próximo processo pronto e entra em anel 3 por IRETD. Até quatro ativos (inclusive aguardando), 3000 fatias de CPU e 1 milhão de chamadas por processo. DORMIR permite que um aplicativo aguarde pulsos do relógio sem consumir fatias enquanto dorme. O estado x87/SSE privado é preservado quando suportado pela CPU (capítulo 47). Ainda não há carregador ELF dinâmico, threads ou bibliotecas de usuário completas. As chamadas 5 e 6 foram acrescentadas para arquivos de cada aplicativo instalado.

## 23 | Aplicativos BRX
### Instalar e carregar
O BRX é o formato executável plano deste sistema. Um programa nativo sem dependência do kernel pode ser empacotado para o disco. A CPU ainda executa em anel 3: o carregador copia o código para a página privada e usa o mesmo escalonamento e ABI.

No terminal:
~~~text
instalar calculo
aplicativos
ver /apps/calculo.brx
executar /apps/calculo.brx
~~~
INSTALAR copia um binário do catálogo integrado para /apps. Diferente de NATIVO CALCULO, EXECUTAR lê os bytes do BRFS. Os aplicativos podem ser abertos pelo explorador F8 e continuam salvos depois de reiniciar QEMU. INSTALAR recusa substituir um pacote existente. Remova explicitamente com APAGAR /apps/nome.brx para reinstalar; os dados do aplicativo permanecem.

### Formato
Cabeçalho de 24 bytes: seis inteiros u32 em little-endian. Assinatura BRX1, versão 1, ABI 1, tamanho do código, deslocamento de entrada e checksum FNV-1a do conteúdo. A entrada deve estar dentro do código e o tamanho deve corresponder ao arquivo. O checksum detecta alterações acidentais, não é assinatura de segurança.

O restante é código x86 de 32 bits plano, ligado em 0x40000000. O BRFS1 admite pacotes de até 2047 bytes (código de até 2023); no BRFS2 o carregador aceita até 4096 bytes de código mais 24 bytes de cabeçalho. Pacotes maiores que uma página de código continuam rejeitados. Código RO, dados e pilha seguem as regras do capítulo Paginação. Arquivos ELF, binários crus ou executáveis com formato/checksum incorreto são rejeitados.

### Importar aplicativo externo
O exemplo diário não está incorporado ao kernel. É um programa C compilado separadamente de programas/externos/diario.c usando abi.h e usuario.ld. No terminal do Nobara, feche a VM anterior:
~~~sh
make apps
make executar APP=build/apps/diario.brx
~~~
O Makefile produz build/importacao.img, uma mídia BRIM separada (1 MiB) conectada como segundo IDE virtual. Ela carrega nome e pacote; é lida pelo kernel, e o QEMU usa snapshot para não alterar seu arquivo original. Não há acesso a disco físico. O disco BRFS permanece dados/disco.img.

No brsh da VM:
~~~text
importar
executar /apps/diario.brx
~~~
A primeira execução mostra "DIARIO externo: execucao 1". Execute novamente: o número será 2. Após fechar e reabrir a VM com make executar (sem APP), o aplicativo e seus dados continuam disponíveis. IMPORTAR não sobrescreve aplicativos. Se o pacote estiver corrompido ou a mídia não existir, não é instalado.

### Criar seu próprio pacote
Compile um programa C freestanding com o cabeçalho programas/nativos/abi.h, ou Assembly usando a mesma ABI. Ligue para 0x40000000 pelo script programas/nativos/usuario.ld, sem bibliotecas do host e sem dados globais graváveis. Use a pilha e a página privada de dados.
~~~sh
python3 ferramentas/empacotar_brx.py \
    programa.bin programa.brx
make executar APP=programa.brx
~~~
O arquivo .bin deve ser binário plano, não ELF. Nome do pacote: até 24 letras minúsculas ASCII, números, _ ou -. Apenas importe códigos que você produziu ou em que confia. O sistema é experimental e ainda não é uma sandbox para software hostil de produção.

## 24 | ABI de arquivos
### Dados persistentes por aplicativo
A ABI admite duas operações para os aplicativos carregados do disco BRX, mediante chamadas INT 0x80. Programas do catálogo NATIVO ainda não têm acesso a esse serviço; instale-os primeiro caso o código use arquivos. O namespace deriva do nome do pacote: /dados-apps/<nome>/.

~~~text
EAX=5 (LER_ARQ)
EBX = ponteiro para o nome terminado em NUL
ECX = destino gravável no usuário
EDX = capacidade, de 1 a 256 bytes
EAX retorna bytes lidos ou erro

EAX=6 (GRAVAR_ARQ)
EBX = ponteiro para o nome terminado em NUL
ECX = origem legível no usuário
EDX = quantidade, de 1 a 256 bytes
EAX retorna bytes escritos ou erro
~~~
Somente nomes simples (até 31 caracteres), sem caminho, barra, .. nem extensão BRX. O kernel monta o caminho dentro do diretório do aplicativo, valida todos os ponteiros e a permissão de escrita do buffer de leitura, e não permite sobrescrever código RO. O diretório é criado quando houver a primeira gravação. Gravação substitui o conteúdo; leitura retorna até a capacidade, sem NUL ao final. O texto escrito não pode conter NUL.

No C, use os adaptadores de abi.h:
~~~c
char buf[32];
int n = sistema_ler_arquivo("nota.txt", buf, 32);
sistema_gravar_arquivo("nota.txt", "abc", 3);
~~~
O exemplo cabe no contexto de uma função C de usuário. Não digite esses comandos no brsh ou no compilador P.

Retornos: -2 inexistente, -5 falha de armazenamento, -13 acesso não permitido, -14 endereço ou tamanho inválido, -22 nome ou formato inválido, -38 chamada desconhecida. Se a leitura for menor que o arquivo, o resultado é parcial; não existe offset ou streaming nesta ABI.

O diretório de dados do diário é /dados-apps/diario; consulte o arquivo:
~~~text
ver /dados-apps/diario/contagem.txt
~~~
O próprio aplicativo testa que "../fora.txt" é recusado e que não pode ler para a página de código. Não há ACL, usuários ou arquivos gerais por descritores; este é um confinamento lógico de nomes dentro do disco virtual, não proteção de arquivos do host. O terminal ainda pode editar/apagar os dados do aplicativo quando o dono quiser.

## 25 | BRFS2 e migração
### O que mudou
O BRFS1 teve suas duas áreas de armazenamento nos setores 1 a 256. A versão 2 usa novos bancos a partir dos setores 257 e 1152, com 895 setores cada. Cada banco tem cabeçalho de 512 bytes e registros compactados: tipo, tamanho, caminho e conteúdo somente na quantidade utilizada. O novo cabeçalho inclui marca BRFS2, geração, quantidade, total de bytes e checksum.

Na versão BRFS2, a imagem virtual original tem 1 MiB. A capacidade lógica de conteúdo é de até 64 vezes 6143 bytes, descontadas as entradas utilizadas por pastas (cerca de 384 KiB no máximo). O restante guarda gerações de recuperação e a região legada. Não confunda o tamanho da imagem com o espaço disponível para documentos. Não há alocação de clusters ou fragmentação clássica neste modelo de snapshots.

### Atualizar um disco existente
Feche a instância antiga do QEMU. No Nobara, se desejar, faça uma cópia independente da imagem dados/disco.img antes da atualização. Inicie a nova versão:
~~~sh
make executar
~~~
Dentro do brsh:
~~~text
volume
migrar
volume
~~~
Se o volume estiver em BRFS1, a migração lê a geração válida e grava uma nova cópia nos setores reservados ao BRFS2. Os setores do BRFS1 (incluindo cabeçalho e ambos os bancos) não são alterados. Após gravação e leitura de verificação, o núcleo passa a usar BRFS2. Se a imagem for nova, ela já é iniciada como BRFS2; MIGRAR informa que não é necessário.

O sistema mantém leitura e gravação em BRFS1 até a migração solicitada. Depois de migrar, use a versão nova: um kernel antigo só conhece os snapshots BRFS1, portanto não enxergaria as mudanças posteriores. Se os dois novos bancos estiverem inválidos, o núcleo não os reformata; quando possível, recupera BRFS1 em modo protegido contra gravação.

### Testes e integridade
ferramentas/testar_brfs.py usa a implementação real em disco simulado: 64 entradas, arquivos máximos, rollback, checksum, cópia/movimento e migração sem alterar a região legada. ferramentas/testar_migracao.py usa uma imagem BRFS1 sintética dentro do QEMU, preserva um aplicativo e dados antigos, migra, importa um BRX de 4 KiB, reinicia e confirma persistência. Ambos são executados por make testar; não abrem o disco pessoal do usuário.

## 26 | Desktop e jogos
### Menu Iniciar
No canto superior esquerdo, clique em Iniciar. O menu mostra atalhos de terminal, editor, calculadora, monitor, explorador, manual, aplicativos gráficos e Cobrinha. Um clique fora do menu o fecha. F10 alterna para a janela dos aplicativos gráficos; a barra inferior mantém os atalhos anteriores.

### Jogo da Cobrinha
Clique em Jogar cobrinha no menu ou use JOGAR no brsh. O jogo inicia aguardando; pressione P ou uma seta para começar. Use as setas ou W/A/S/D para mudar a direção. P pausa ou continua, R reinicia a rodada, Q ou Esc encerra o jogo.

A cobrinha ganha uma unidade de pontuação ao comer a fruta e cresce. Colidir com a parede ou com seu próprio corpo termina a rodada. O jogo tem capacidade de 80 segmentos e termina com vitória ao alcançar esse limite. Evite a direção exatamente oposta à anterior.

O programa roda em modo usuário x86, não é desenhado por um aplicativo C do núcleo: a lógica do jogo e a pontuação estão em programas/nativos/cobra.c. O kernel recebe pedidos gráficos, entrega a entrada e protege a memória.

### Recorde persistente
No terminal:
~~~text
instalar cobra
jogar
~~~
O pacote /apps/cobra.brx será gravado no volume; JOGAR e o menu passam a utilizar a versão instalada. O recorde é armazenado por syscall em /dados-apps/cobra/recorde.txt sempre que uma nova pontuação máxima é alcançada. Ao reiniciar QEMU, o recorde será lido de volta. A versão NATIVO COBRA executada diretamente do catálogo tem apenas recorde da sessão, pois não possui acesso a arquivos.

Se o volume estiver cheio ou sem gravação, a sessão continua jogável e o recorde fica na memória. A instalação não sobrescreve um pacote existente.

### Alternar aplicativos
O aplicativo pode continuar executando enquanto outra janela estiver em foco; pressione P para pausar antes de alternar. A fila de teclado do aplicativo gráfico recebe teclas somente quando sua janela está em foco. F1 volta ao terminal, F10 volta à janela gráfica. O botão Próximo seleciona outra superfície disponível. O X encerra o processo nativo exibido. PROCESSOS e ENCERRAR <pid> continuam funcionando.

## 27 | ABI gráfica
### Superfícies por processo
grafico_nativo.c fornece uma superfície privada de 320 x 200 pixels RGB para cada posição nativa. O processo em anel 3 não tem acesso direto ao framebuffer nem às superfícies de outros processos. O núcleo valida as coordenadas e os ponteiros; todas as operações são aplicadas à superfície do processo que chamou.

Existem dois buffers por superfície: o quadro em construção e o quadro apresentado. O aplicativo desenha no primeiro, depois chama GRAF_MOSTRAR para copiar o resultado ao segundo. O compositor do desktop apresenta a imagem completa ampliada (2x quando há espaço, 1x em tela menor). O programa nunca precisa escrever na memória do dispositivo.

### Chamadas INT 0x80
~~~text
7  GRAF_ABRIR   cria/seleciona superfície
8  GRAF_RET     EBX=XY, ECX=LA, EDX=RGB
9  GRAF_MOSTRAR apresenta o quadro
10 GRAF_TECLA   próxima tecla ou 0
11 GRAF_TEXTO   EBX=ponteiro para pedido
12 DORMIR       EBX=pulsos de 1 a 1000
~~~
XY usa os 16 bits baixos para x e altos para y. LA usa baixos para largura e altos para altura. RGB tem 24 bits no formato 0xRRGGBB. Retângulos que intersectam a borda são recortados; coordenadas iniciais fora da área são rejeitadas. O pedido de texto contém quatro palavras de 32 bits: XY, RGB, ponteiro de texto e número de bytes (1 a 64). O kernel verifica a página do pedido e as páginas da string. A fonte usa glifos de 8 x 18.

A chamada 10 devolve um código de tecla, ou 0 se não houver entrada. Os adaptadores em abi.h definem GRAF_CIMA, GRAF_BAIXO, GRAF_ESQ, GRAF_DIR e GRAF_ESC. As letras retornam seus códigos de caracteres. Ainda não há eventos de botão de mouse para os aplicativos.

DORMIR salva o contexto com estado Dormindo e agenda o despertar pelos pulsos do PIT. A CPU não executa o aplicativo enquanto ele aguarda. Os demais processos e a UI continuam ativos. O escalonamento preemptivo continua aplicado quando o usuário está executando.

### Um desenho em C
No código de um aplicativo nativo que usa abi.h:
~~~c
grafico_abrir();
grafico_retangulo(0, 0, 320, 200, 0x10212D);
grafico_retangulo(20, 30, 80, 40, 0x49D6A4);
grafico_texto_literal(20, 80, 0xFFFFFF, "Oi");
grafico_apresentar();
sistema_dormir(100);
sistema_sair(0);
~~~
O aplicativo precisa ser compilado separadamente (modo usuário, código até 4 KiB), empacotado em BRX ou integrado ao catálogo. O exemplo não é código P. Observe o arquivo cobra.c como referência completa.

### Verificação de proteção
NATIVO TESTE_GRAFICO executa um teste educacional: pedido sem superfície, coordenada inválida, ponteiro de supervisor e texto inválido são rejeitados; um retângulo na borda é recortado. O kernel permanece ativo. Erros: -13 sem superfície, -14 ponteiro inválido, -22 dimensão inválida. O programa exibe o resultado pelo terminal. F1 retorna ao brsh.

## 28 | Limites e estudo
### O que já funciona
Rede virtual opcional Ethernet/ARP/IPv4/ICMP/DHCP/UDP/TFTP/TCP/HTTP, boot próprio via Multiboot, ISR de relógio/teclado/mouse, heap, tarefas cooperativas, desktop, brsh, editor, calculadora, monitor, explorador, BRFS2 com migração compatível, cópia e movimento, compilação P e VM de execução limitada, paginação, processos x86 de anel 3, escalonamento preemptivo de usuário e chamadas de sistema. O manual fica incorporado ao kernel e pode ser consultado offline.

### O que ainda não existe
Carregamento de ELF32 e PE32 estáticos disponível (capítulos 35–40). Alocação de quadros fora do pool reservado, espaço de endereços extensível, carregamento ELF dinâmico e PE com relocação, threads, IPC, descritores e acesso completo a arquivos por chamadas de sistema, DNS, TLS e sockets POSIX completos, drivers de dispositivos reais variados, sistema de arquivos padrão, áudio, segurança multiusuário e compilador P completo. Não é um sistema operacional de uso diário, nem substitui o Nobara.

### Trilha sugerida
1. Leia inicio.asm e acompanhe nucleo_principal.
2. Entenda pixel e retangulo; desenhe uma janela simples em C.
3. Estude o heap e o autoteste em memoria.c.
4. Trace a interrupção do PIT até relogio_pulsos.
5. Execute comandos BRFS e faça pequenos programas P.
6. Estude a emissão de instruções em compilador_p.c, máquina de pilha em maquina_p.c, CHAMAR/RETORNAR e saltos de enquanto.
7. Trace as chamadas INT 0x80 e o escalonador em nativos.c.
8. Trace a importação BRX e as chamadas de arquivo do diário.
9. Leia cobra.c e siga GRAF_RET até o compositor do desktop.
10. Trace um ping do brsh até rede.c e rtl8139.c. Próxima etapa: ampliar sockets, carregadores e eventos de mouse e outras funções da ABI.

A melhor forma de aprender é conseguir explicar cada camada com suas próprias palavras. Preserve testes, documentação e compatibilidade: alterações devem ser validadas no QEMU antes de evoluir o projeto.

## 29 | Rede Ethernet e IPv4
### Como ativar o laboratório
Por padrão, make executar não conecta nenhuma placa de rede. Feche a VM e use no Nobara:

~~~sh
make executar REDE=1
~~~

O QEMU conecta uma RTL8139 emulada à sua rede virtual em modo restrito (restrict=on). Não há TAP, bridge, redirecionamento de portas do host, acesso à rede física ou roteamento de pacotes para a internet. A opção REDE=2 permite apenas leitura de sites públicos no gateway do host (capítulo 52). Não mude as opções de isolamento para este núcleo experimental.

No brsh:

~~~text
rede
ping
rede
~~~

REDE mostra MAC, IPv4, cache ARP, quadros transmitidos e recebidos, erros e respostas ICMP. PING (ou PING 10.0.2.2) investiga apenas o roteador virtual. O endereço local é concedido pelo DHCP do QEMU (normalmente 10.0.2.15/24); o roteador virtual tem 10.0.2.2. Não é um teste de acesso à internet. Outro destino é recusado.

### Driver RTL8139
nucleo/rtl8139.c consulta a configuração PCI por portas 0xCF8/0xCFC nos barramentos configurados, inclusive pontes PCI (capítulo 280), e reconhece o identificador 10EC:8139. Lê a região de portas de I/O (BAR0), habilita acesso às portas e bus mastering e reinicia a placa. As áreas de DMA estão na memória do núcleo, endereçada por identidade; o modo usuário não pode acessá-las.

O hardware emulado transmite por quatro descritores alternados e recebe em um anel de 8192 bytes. O driver avança CAPR ao liberar cada quadro e trata a volta ao começo do anel. Verifica tamanhos antes de copiar e remove os quatro bytes de CRC da recepção. Erros grosseiros e overflow provocam uma reinicialização limitada da placa. O laço do kernel consulta até oito quadros por rodada em vez de usar interrupções de rede.

### O caminho de um ping
1. Ethernet transporta os quadros dentro da rede virtual.
2. ARP solicita o endereço MAC correspondente a 10.0.2.2 por broadcast. O roteador responde com seu MAC.
3. IPv4 encapsula um pedido ICMP Echo (tipo 8). Inteiros de rede usam bytes mais significativos primeiro.
4. O roteador envia ICMP Echo Reply (tipo 0). O kernel valida MAC, endereços IP, comprimentos, checksums, identificador, sequência e conteúdo.
5. O brsh exibe a resposta e o tempo em milissegundos (resolução de 10 ms, pelo PIT). O valor 0 ms significa menos de um pulso virtual, não latência física zero.

As fases ARP e ICMP têm prazos independentes de dois segundos e não bloqueiam o desktop. Quando o link cai, a interface continua utilizável e o ping informa tempo limite. O comando seguinte renova a resolução ARP.

### Teste e próximos passos
make testar-rede usa VMs temporárias sem o disco pessoal; testa inicialização sem placa, três pings, rejeição de endereço externo, perda e recuperação do link, e confirma os quatro tipos de quadro em uma captura PCAP temporária. O código oferece DHCP, UDP e um cliente TFTP limitado (capítulo 30). Ainda não oferece DNS, TLS, sockets POSIX completos, roteamento, IPv6 ou drivers para placas reais.

## 30 | DHCP, UDP e TFTP
### Como usar
Execute no Nobara, com a instância antiga fechada:

~~~sh
make executar REDE=1
~~~

O sistema obtém automaticamente um endereço da rede virtual restrita. Veja as mensagens DISCOVER, OFFER, REQUEST e ACK. No brsh:

~~~text
rede
ping 10.0.2.2
udp
baixar ola.txt
dhcp
~~~

O comando UDP mostra contadores de datagramas enviados, recebidos e inválidos. BAIXAR transfere somente o arquivo público ola.txt do laboratório por TFTP, apresenta o conteúdo na tela e não o grava no disco. DHCP solicita de novo o endereço; DHCP RENOVAR preserva uma concessão válida e solicita renovação unicast (capítulo 290). Durante a aquisição, PING/BAIXAR aguardam a concessão. Se o DHCP não responder após três tentativas, a rede fica sem endereço; digite DHCP para tentar novamente. O ping e TFTP destinam-se exclusivamente ao roteador virtual, não à internet.

### DHCPv4
O cliente usa portas UDP 68 (cliente) e 67 (servidor). Antes de ter IPv4, transmite de 0.0.0.0 para 255.255.255.255 com identificador de transação e MAC. O servidor oferece um endereço; o cliente envia REQUEST com a oferta e o identificador do servidor. Somente um ACK válido permite usar o endereço. O parser confere limites de opções, identificador, MAC, cookie, tipo, servidor, máscara e duração da concessão. Nesta implementação restrita, o servidor deve ser 10.0.2.2, a máscara /24 e a oferta deve pertencer à faixa local. Não é um cliente DHCP universal: não há verificação de conflito, negociação de DNS, rebind T2 nem múltiplos servidores. A renovação unicast T1 é independente das conexões de dados (capítulos 290 e 303, que substitui a restrição ociosa antiga). Ao vencer o prazo, o sistema invalida o endereço e refaz a descoberta; concessões muito longas são reconsultadas em até um dia.

### UDP
O datagrama UDP contém portas de origem e destino, tamanho e checksum. A função udp_enviar em nucleo/rede.c monta cabeçalhos Ethernet, IPv4 e UDP, calcula checksum de um complemento incluindo o pseudo-cabeçalho IPv4 e transmite pelo RTL8139. Na recepção são verificados os tamanhos, checksum IPv4 e checksum UDP quando presente (zero é permitido no IPv4). Fragmentos são descartados. O laço principal atende pacotes sem bloquear a interface ou os outros processos.

### TFTP local
O QEMU fornece um servidor TFTP somente leitura para a pasta programas/rede-lab. Ela contém exclusivamente um arquivo criado para a demonstração, sem dados privados. Não coloque documentos pessoais nessa pasta. Nenhuma porta física é aberta e restrict=on permanece em vigor. O cliente envia RRQ para UDP 69, espera DATA e responde ACK ao identificador de porta do servidor, reconhecendo blocos repetidos e retransmitindo quando necessário. O arquivo termina quando o último bloco tem menos de 512 bytes (inclusive um bloco vazio quando o tamanho é múltiplo de 512). Limite: 2048 bytes, caracteres ASCII imprimíveis e novas linhas. O arquivo é somente exibido na memória; o TFTP não oferece upload nem caminhos arbitrários; o TCP/HTTP local é apresentado no capítulo 31. TFTP é simples e sem criptografia ou autenticação; use exclusivamente este laboratório isolado.

### Testes
make testar-rede confirma os quatro passos DHCP, datagramas UDP reais, transferência de texto TFTP, timeout e recuperação após desconexão, transferência em dois blocos e ping ao roteador. O teste usa arquivo sintético em diretório temporário, não utiliza o disco pessoal nem a rede física.

## 31 | TCP e cliente HTTP
### Experimente o primeiro cliente HTTP
No Nobara, feche a VM antiga e execute:

~~~sh
make executar REDE=1
~~~

Aguarde o DHCP e, no brsh:

~~~text
http
http /longo
http /erro
tcp
~~~

HTTP consulta o endereço virtual fixo 10.0.2.100 na porta 8080. A rota / devolve uma resposta 200; /longo transfere uma resposta em vários segmentos, mostrando só o início do texto; /erro devolve 404. TCP mostra segmentos enviados/recebidos, descartes, retransmissões e respostas HTTP completas. Nenhuma URL externa, porta arbitrária, arquivo privado ou argumento de comando é aceito.

### Da conexão TCP à resposta
nucleo/tcp_http.c implementa uma conexão de laboratório por vez. ARP resolve o MAC do servidor virtual; o encapsulamento Ethernet e IPv4 permanece em rede.c. O checksum TCP inclui pseudo-cabeçalho IPv4 e comprimento do segmento.

1. O cliente envia SYN com número inicial de sequência e anuncia MSS de 536 bytes. O servidor retorna SYN-ACK com seu número inicial e confirmação do SYN.
2. O cliente confirma com ACK e transmite um pedido GET HTTP/1.0, com Connection: close.
3. Cada byte entregue ao aplicativo avança a sequência esperada. ACK confirma o próximo byte esperado; números de sequência são comparados com aritmética modular. Segmentos futuros são descartados e o ACK atual é enviado, para que o servidor possa retransmitir. Duplicatas e sobreposições não duplicam o conteúdo.
4. Um SYN, pedido ou FIN não confirmado é retransmitido após um segundo, no máximo três retransmissões. O limite total da conexão é 15 segundos. Um RST aceitável ou timeout encerra a operação, sem bloquear o desktop.
5. O FIN do servidor é confirmado e o cliente envia seu FIN. Depois do ACK final, a resposta é analisada; o comando não apresenta sucesso apenas por ter estabelecido TCP.

O parser exige linha de status HTTP/1.0 ou HTTP/1.1, cabeçalhos terminados por CRLF, Content-Length único, nenhum Transfer-Encoding e quantidade exata de bytes. Aceita corpo de texto ASCII de até 2048 bytes, cabeçalhos de até 1024 e buffer total de até 32768; mostra até os primeiros 240 bytes. Não suporta HTML renderizado, compressão, chunked, redirecionamentos, TLS, cookies, HTTP persistente ou acesso à internet; a interface limitada de sockets está no capítulo 33. Não é implementação TCP de produção: não tem controle de congestionamento completo, janela dinâmica de envio, reordenação em buffer, conexões concorrentes ou servidor TCP.

### Servidor dentro do laboratório
O QEMU mantém restrict=on e adiciona apenas guestfwd=tcp:10.0.2.100:8080 para executar um script fixo, ferramentas/servidor_http.py. O script recebe o pedido pelo canal da conexão e devolve texto de demonstração; não abre arquivos, não interpreta entrada como comando, não usa a rede física e não escuta portas no computador. Cada conexão tem duração limitada. O endereço .100 é exclusivamente virtual. Nenhum hostfwd, bridge ou TAP é utilizado.

### Testes
make testar-tcp executa a máquina de estados real com segmento sintético: retransmissão de SYN/GET/FIN, checksum inválido, dados fora de ordem, duplicata, HTTP truncado ou com Content-Length duplicado e timeout. make testar-rede verifica no QEMU quatro conexões HTTP reais, captura pacotes SYN/SYN-ACK/FIN, respostas 200 e 404, vários segmentos e retorno da conexão após desligar e religar a placa. Os testes não usam o disco pessoal.

Referências normativas: RFC 9293 (TCP), RFC 9112 (HTTP/1.1) e documentação Network Emulation do QEMU.

## 32 | Memória dinâmica dos processos
### Quadros físicos e páginas virtuais
O núcleo mantém a reserva interna alinhada de 512 quadros de 4096 bytes (2 MiB) e amplia o pool com páginas disponíveis do mapa Multiboot entre 32 e 256 MiB. Consulte o capítulo 48. É um pool de quadros reais, não um heap de bytes. Ele atribui quadros quando um processo é criado e quando solicita páginas adicionais. O código permanece somente leitura, a página de guarda permanece ausente e a pilha e os dados privados continuam mapeados. Todas as páginas são zeradas ao alocar e ao devolver. Não existe swap ou paginação sob demanda.

O intervalo virtual de heap é 0x40004000 a 0x40013FFF, com até 16 páginas por processo. Os endereços virtuais podem ser iguais entre processos, mas cada diretório CR3 usa quadros físicos distintos. O núcleo grava PTEs e invalida a tradução antiga com INVLPG quando a tabela está ativa. A validação de ponteiros de syscall percorre as entradas da tabela do processo atual, verifica presença, permissão de usuário e, para escrita, bit RW. Assim uma cópia que atravessa duas páginas só é aceita se ambas estiverem mapeadas e autorizadas.

### Chamadas de sistema
13 ALLOC_PAGINAS: EBX = quantidade de 1 a 16; retorna endereço virtual positivo ou erro (-12 falta de espaço, -22 pedido inválido).
14 LIBERAR_PAGINAS: EBX = endereço exato retornado e ECX = quantidade original; retorna 0 ou -22. Não permite liberar uma página do meio de uma alocação, endereço desalinhado, código, pilha ou memória de outro processo.

O núcleo libera automaticamente código, dados, pilha e heap após retorno normal, exceção ou ENCERRAR. Programas vizinhos não perdem seus quadros quando um app termina. O pool reservado não esgota a RAM do host; seu tamanho é fixo e o gerenciador ainda não usa toda a memória física fornecida pelo bootloader.

### Experimente

~~~text
paginas
nativo memteste
paginas
nativo memisolado
nativo memisolado
paginas
nativo memfalha
~~~

MEMTESTE confirma zero inicial, escrita atravessando página, recusa de liberação parcial, expansão e devolução automática. MEMISOLADO guarda seu PID na página privada e verifica-o depois de dormir. MEMFALHA escreve em página já liberada: o processador gera page fault de usuário, que não interrompe o núcleo.

Em programas C, use sistema_alocar_paginas(n) e sistema_liberar_paginas(endereco,n), definidos em programas/nativos/abi.h. Não é malloc ainda; o desenvolvedor pode implementar um alocador de bytes sobre essas páginas.

## 33 | Sockets de aplicativos
### Interface de laboratório em anel 3
O núcleo oferece um descritor TCP de propriedade exclusiva a um processo. Os aplicativos não acessam diretamente a placa RTL8139, o buffer do kernel ou as tabelas PCI; utilizam INT 0x80. A única conexão permitida é 10.0.2.100:8080, dentro da rede QEMU restrita. O descritor 1 pertence ao processo que o abriu; outro processo não consegue consultá-lo, usá-lo ou fechá-lo. O limite atual é uma conexão total, com envio de uma mensagem de até 128 bytes, recebimento até 32768 bytes e leitura em blocos de até 256. Não se trata de sockets POSIX completos nem de roteamento direto à internet; em REDE=2, o servidor virtual oferece gateway público (capítulo 52).

~~~text
15 SOCKET_ABRIR     retorna descritor 1, ou erro
16 SOCKET_ESTADO    EBX=descritor, 0 conectando, 1 conectado, 2 encerrado
17 SOCKET_ENVIAR    EBX=descritor, ECX=ponteiro, EDX=bytes
18 SOCKET_LER       EBX=descritor, ECX=buffer, EDX=capacidade
19 SOCKET_FECHAR    EBX=descritor
~~~

As chamadas são não bloqueantes. -11 significa tentar novamente, -9 descritor inválido ou pertencente a outro processo, -14 ponteiro inválido, -16 conexão ocupada, -100 rede indisponível e -5 erro de conexão. LER retorna número de bytes, 0 quando o fluxo acabou e não há mais dados; ENVIAR retorna bytes enviados. Fechar libera o descritor, inclusive quando o usuário encerra o processo. Falhas e saídas normais também liberam o recurso. O aplicativo pode usar DORMIR para aguardar, sem ocupar a CPU.

### Aplicativo de teste
Reinicie com make executar REDE=1, aguarde DHCP, e no brsh digite:

~~~text
nativo socketapp
~~~

O programa C abre o socket, aguarda o handshake, envia GET, recebe a resposta HTTP diretamente em sua página privada e exibe o conteúdo. Ele mantém o descritor alguns segundos para testar isolamento e então sai sem chamar FECHAR; o núcleo recupera o socket e todas as páginas. O programa SOCKETINTRUSO, executado enquanto SOCKETAPP mantém o descritor, confirma que não pode usá-lo. Consulte programas/nativos/socketapp.c e abi.h, além de nucleo/rede.c e tcp_http.c.

## 34 | SDK de drivers
### Ambiente descartável
No Nobara:

~~~sh
make executar-drivers
~~~

A VM usa o dispositivo educacional QEMU EDU, sem rede e sem disco pessoal. O sistema funciona em RAM. Não teste drivers experimentais no computador físico. Em brsh:

~~~text
pci
drivers
driver edu
~~~

PCI enumera funções dos barramentos configurados (capítulo 280) e mostra fabricante, produto e classe, em hexadecimal. DRIVERS mostra os drivers compilados e seu estado. DRIVER EDU solicita ao dispositivo uma operação de fatorial: resultado esperado 120. O driver acessa BAR0 MMIO e verifica a identificação e inversão do registrador antes de iniciar. A computação é acompanhada por consulta de status e timeout, sem travar a interface. O RTL8139 existente também usa o novo serviço PCI e registro.

### Criar um driver em C
No Nobara, dentro do projeto:

~~~sh
make novo-driver NOME=meu_driver
make iso
make executar-drivers
~~~

O gerador cria drivers/meu_driver.c, sem sobrescrever arquivo existente. O modelo compila imediatamente; sua inicialização retorna falso até o desenvolvedor implementar a detecção e configuração do dispositivo. Não use o identificador de outra placa sem ler sua especificação.

Use o cabeçalho nucleo/driver.h, a macro REGISTRAR_DRIVER e as funções de ciclo de vida iniciar, atualizar e diagnostico. O Makefile descobre drivers/*.c; o linker reúne os descritores em uma seção reservada. O gerenciador chama iniciar uma vez na inicialização do kernel, antes dos aplicativos, e atualiza somente os drivers ativos no laço principal. O nome é utilizado pelo comando DRIVER. O arquivo drivers/edu.c demonstra uma implementação real, incluindo pci_buscar, pci_ler32, pci_ativar e driver_mmio_mapear.

O SDK mapeia uma página MMIO de BAR em endereço alto durante a inicialização, exclusivamente para supervisor, com cache desabilitado na PTE e invalidação do TLB. O driver deve conferir BAR, registradores, alinhamento e limites, e usar acessos de 32 bits conforme o dispositivo. Não confunda endereço de porta de I/O com endereço MMIO. Consultas e operações longas devem ter prazo e não bloquear o desktop. Atualmente o SDK utiliza polling; não há registro genérico de IRQ, DMA de dispositivos arbitrários, hotplug, PnP completo, módulos carregáveis ou isolamento entre drivers. Drivers correm no anel 0 e podem derrubar a VM, razão para o ambiente descartável.

### Testes e referência
make testar-recursos executa páginas dinâmicas e sockets em VM temporária, incluindo falha de acesso após liberação, isolamento entre processos e recuperação após ENCERRAR. make testar-drivers valida o gerador, a detecção PCI, BAR0, inversão, cálculo real no EDU e execução após alternar para anel 3. Veja drivers/README.md e a documentação oficial QEMU EDU.

## 35 | Carregador ELF32
### Primeiro programa independente
No Nobara:

~~~sh
make sdk
make executar APP=build/sdk/elf_ola.elf
~~~

No brsh, em um volume BRFS2:

~~~text
importar
aplicativos
ver /apps/elf_ola.elf
executar /apps/elf_ola.elf
paginas
~~~

O arquivo ELF original é instalado no volume, não convertido em BRX. O kernel valida novamente na execução; o explorador identifica como aplicativo e o editor não tenta abri-lo como texto. A mídia externa é temporária, anexada somente para importação. O executável permanece ao reiniciar sem mídia.

### Formato suportado
nucleo/executavel.c interpreta ELF32 little-endian, ET_EXEC, máquina EM_386, versão 1 e até oito program headers. Aceita segmentos PT_LOAD de código e dados da ABI do sistema, com endereço fixo na faixa 0x40020000–0x4011FFFF, alinhamento de página no endereço, tamanho do arquivo menor ou igual ao tamanho de memória, e entrada em código presente. Verifica limites, alinhamento, sobreposições e rejeita segmentos W+X. O espaço não presente no arquivo é zerado (BSS). PT_NULL e GNU_STACK não mapeiam segmentos; os demais tipos são recusados. O sistema não usa as seções para decidir a execução, mas os segmentos.

As páginas são alocadas dinamicamente e mapeadas no CR3 privado, com código somente leitura e dados graváveis. O núcleo não oferece NX nesta arquitetura x86 sem PAE, portanto o bit de execução da imagem é uma validação de carregamento, não uma garantia de DEP. A pilha e o heap do usuário permanecem independentes da imagem. Todos os quadros são recuperados caso a carga falhe ou o processo termine.

A ABI é INT 0x80 própria, não a ABI Linux. Não há dynamic linker, relocação ELF, bibliotecas compartilhadas, TLS, argc/argv Linux ou executáveis ELF64. O SDK gera binários freestanding sem libc ou carregador externo.

## 36 | Carregador PE32
### Executáveis Windows experimentais
No Nobara:

~~~sh
make sdk
make executar APP=build/sdk/win_ola.exe
~~~

No brsh:

~~~text
importar
ver /apps/win_ola.exe
executar /apps/win_ola.exe
ver /dados-win/win_ola/ola.txt
~~~

PE32 é o formato Portable Executable usado por executáveis Windows de 32 bits. O SDK constrói cabeçalhos MZ, PE, COFF, Optional Header, seções e diretório de importação reais. objdump reconhece o resultado como pei-i386 e lista KERNEL32.dll e USER32.dll. A execução foi testada em nosso sistema no QEMU, não no Windows real.

### Limites da compatibilidade
O carregador aceita PE32 x86 de usuário, não DLL nem PE32+, com base fixa 0x40020000 ou tabelas HIGHLOW válidas (capítulo 39), seções alinhadas em 4096 bytes e alinhamento de arquivo de 512 a 4096 bytes. A área de imagem é limitada a 1 MiB; o arquivo instalado pode ter até 65535 bytes em BRFS3 (6143 em BRFS2). Valida cabeçalhos, tamanhos, seções, permissões, entrada e diretórios. Rejeita tipos de relocação não suportados, TLS, CLR, importação por ordinal e diretórios não implementados. A maioria dos EXEs tradicionais depende de funções, bibliotecas e serviços que ainda não existem aqui; não espere executar programas Windows comuns ou instaladores.

Importações são resolvidas por nome de DLL e função, em uma lista fixa. O núcleo registra os endereços na IAT somente depois de validar toda a tabela. Os endereços apontam para trampolins em uma página de usuário somente leitura, com convenção stdcall e INT 0x80. Não se carregam DLLs reais do Windows. As versões e APIs são implementações independentes do nosso kernel.

## 37 | Win32 inicial
### APIs disponíveis
KERNEL32.dll: ExitProcess, GetStdHandle (stdout/stderr), WriteFile, ReadFile, CreateFileA, CloseHandle, GetTickCount, Sleep, GetCurrentProcessId, VirtualAlloc, VirtualFree e GetLastError.

USER32.dll: MessageBoxA (MB_OK e hWnd nulo). Uma janela de diálogo é desenhada na superfície do processo; Enter ou espaço confirma IDOK. O processo aguarda sem bloquear o desktop; fechar a janela interrompe o processo. O texto e título são ASCII e limitados a 63 caracteres. Não há controles Win32 arbitrários, GDI, registro, COM ou DLLs reais.

VirtualAlloc aceita endereço NULL, MEM_RESERVE | MEM_COMMIT e PAGE_READWRITE, limitado a 512 páginas privadas (2 MiB) após a ampliação do capítulo 48. VirtualFree aceita endereço original, tamanho zero e MEM_RELEASE. Sleep usa o relógio do kernel com limite de dez segundos por chamada. GetLastError retorna códigos simples de erro; não implementa todos os detalhes de semântica da API original.

Para arquivo, CreateFileA aceita nome simples, um único descritor por processo, leitura OPEN_EXISTING ou escrita CREATE_ALWAYS. Somente /dados-win/<nome> é acessível por essas APIs. Não aceita caminhos arbitrários, dispositivos, diretórios ou compartilhamento; ReadFile/WriteFile são síncronos de até 256 bytes por operação. O próprio aplicativo deve fechar o descritor; o estado é descartado ao terminar. Dados dos aplicativos ELF ficam em /dados-elf/<nome>, separados dos BRX.

### Teste de janela
No Nobara:

~~~sh
make executar APP=build/sdk/win_janela.exe
~~~

No brsh:

~~~text
importar
executar /apps/win_janela.exe
~~~

Aparecerá uma caixa "Primeira janela Win32". Pressione Enter. O aplicativo recebe IDOK, escreve no terminal e encerra normalmente. Use F1 para voltar ao terminal.

## 38 | SDK de aplicativos C
### Construção e importação
A pasta sdk contém os scripts de ligação e exemplos. make sdk compila elf_ola.elf, win_ola.exe e win_janela.exe em build/sdk, sem incluir os aplicativos no catálogo interno da ISO. GCC, NASM, GNU ld, objcopy e Python já instalados são suficientes. Para um novo projeto:

~~~sh
make novo-app NOME=meu_app FORMATO=elf
make aplicativo NOME=meu_app FORMATO=elf
make executar APP=build/sdk/meu_app.elf
~~~

Ou use FORMATO=exe e o cabeçalho sdk/aplicativos/win32.h para a camada Win32. O código-fonte é criado em sdk/aplicativos/<nome>.c, sem sobrescrever um existente. Edite-o, compile e importe com IMPORTAR. O link ELF usa sdk/elf.ld; para PE, sdk/pe.ld fixa a entrada e páginas e ferramentas/gerar_pe.py monta o executável PE com tabela de importações, seções e preenchimento corretos. Esta versão gera executáveis pequenos de base fixa, sem CRT; arquivos que excedem a capacidade do volume (65535 bytes em BRFS3) são recusados na importação. O SDK de BRX continua funcionando.

### Testes
make testar-formatos roda o carregador real no host sobre entradas válidas e inválidas, todos os truncamentos e milhares de mutações em páginas de guarda. make testar-executaveis valida em QEMU um ELF real, dois PE32 reais, arquivo privado Win32, diálogo modal, recusa de importação desconhecida e entrada inválida, persistência após reboot e devolução de quadros. Nenhum teste abre dados/disco.img. make testar engloba os testes anteriores.

Referências: ELF gABI (program loading), Microsoft PE Format e documentação Win32. Este projeto é uma implementação educacional, sem prometer compatibilidade total com Windows ou Linux.

## 39 | Realocação PE32
### Base tradicional do Windows
Antes, o sistema aceitava somente PE32 ligado em 0x40020000, faixa reservada de imagem em modo usuário. Ele agora também aceita uma imagem com base preferida diferente, alinhada a 64 KiB, desde que possua os registros de realocação necessários. O SDK oferece um executável com base convencional 0x00400000 e seção .reloc. O núcleo não mapeia esse endereço físico nem o confunde com a memória do kernel: move a imagem para 0x40020000 no CR3 privado.

No Nobara:

~~~sh
make sdk
make executar APP=build/sdk/win_dinamico_reloc.exe
~~~

No brsh:

~~~text
importar
executar /apps/win_dinamico_reloc.exe
paginas
~~~

O exemplo imprime a quantidade de referências realocadas, acessa variáveis e strings absolutas, consulta o módulo atual e usa APIs de memória e arquivos. O núcleo utiliza apenas quadros físicos do pool reservado.

### Como funciona
A base de imagem atual é fixa em 0x40020000. Para cada bloco do diretório 5 de PE (.reloc), o carregador valida Page RVA, tamanho, alinhamento e limites. IMAGE_REL_BASED_ABSOLUTE (tipo 0) é preenchimento; IMAGE_REL_BASED_HIGHLOW (tipo 3) ajusta uma referência absoluta de 32 bits. O valor original precisa apontar para uma posição mapeada da imagem preferida; o novo valor é base atual mais o deslocamento original. O carregador aceita até 512 ajustes, impede alvos sobrepostos, fora da imagem, dentro da tabela de relocação ou nas páginas de importação, e valida todo o conjunto antes de aplicar os ajustes. Referências que cruzam o limite de uma página são recusadas nesta implementação.

A IAT é preenchida depois das realocações. O formato fixo anterior continua funcionando sem tabela quando sua base coincide com a do núcleo. Uma imagem de base diferente e com relocação removida é recusada. O método não implementa ASLR, PE64, relocação de DLLs, bibliotecas externas ou execução de programas Windows arbitrários.

### Compilar código C relocável
O SDK usa GNU ld --emit-relocs para preservar R_386_32 no ELF intermediário; ferramentas/gerar_pe.py converte os offsets absolutos em blocos HIGHLOW, sem inventar ajustes. R_386_PC32/PLT32 não mudam com a base. As referências aos símbolos da IAT também são relocadas. O PE resultante é reconhecido como pei-i386 por objdump, com ImageBase 0x00400000 e Base Relocation Directory.

~~~sh
make novo-app NOME=meu_app FORMATO=exe
make aplicativo-win NOME=meu_app
make executar APP=build/sdk/meu_app_reloc.exe
~~~

Aplique IMPORTAR e EXECUTAR como antes. O comando make aplicativo NOME=meu_app FORMATO=exe ainda produz a versão de base fixa.

## 40 | Compatibilidade Win32 ampliada
### Módulos virtuais e resolução dinâmica
O subconjunto passou de 13 para 25 funções. GetModuleHandleA(NULL) retorna a base real da imagem no processo. GetModuleHandleA e LoadLibraryA reconhecem apenas kernel32.dll e user32.dll (também sem a extensão), por nomes simples; retornam identificadores virtuais. Nenhuma DLL é lida do disco ou carregada do Windows. FreeLibrary reconhece esses módulos fixos, sem descarregar ou contar referências. GetProcAddress aceita somente nomes case-sensitive de APIs implementadas nesses módulos e devolve ponteiro para trampolim CPL3. Não aceita ordinais, exportações de outros executáveis nem bibliotecas arbitrárias.

GetModuleFileNameA retorna caminho sintético C:\apps\<nome>.exe para o processo atual; GetCommandLineA retorna essa string e os argumentos opcionais em uma página privada do processo (capítulo 57). SetLastError e GetLastError armazenam o erro no contexto individual.

### Heap e arquivos
GetProcessHeap devolve um identificador virtual. HeapAlloc e HeapFree encaminham para o alocador de páginas, de modo que uma pequena alocação ainda ocupa ao menos 4 KiB; o limite compartilhado com VirtualAlloc é 16 páginas. Os blocos são zerados; a liberação requer o endereço exato retornado. Não é um heap Windows completo.

GetFileSize consulta o tamanho do único arquivo privado aberto. SetFilePointer desloca a posição de leitura a partir do início, posição atual ou fim, limitado ao conteúdo existente. Apenas deslocamentos de 32 bits são suportados; posicionamento de escrita e arquivos esparsos não existem. Os dados permanecem em /dados-win/<nome>. GetLastError informa os erros de parâmetros, handle e arquivo desta versão.

### Testes
make testar-reloc verifica executável convencional, importação recusada quando um tipo de relocação é inválido, resolução dinâmica de GetTickCount, rejeição de DLL e função desconhecidas, identificador do módulo, heap, busca em arquivo, reboot e liberação dos quadros. make testar-formatos acrescenta a terceira imagem aos truncamentos e mutações, testa duplicatas, bloco incorreto, referência inválida e ausência da tabela. Nenhuma VM de teste abre dados/disco.img. O SDK gera arquivos PE32 verdadeiros, mas não foram testados em Windows real.

## 41 | BRFS3 e executáveis maiores
### Capacidade
A terceira versão mantém 64 entradas e eleva o tamanho máximo por arquivo a 65535 bytes (quase 64 KiB). A imagem dedicada ampliada tem 16 MiB; aproximadamente 4 MiB de conteúdo podem ser armazenados, descontando entradas de pastas. O restante é reservado para snapshots alternados e o formato anterior. Ainda não é um sistema de arquivos de clusters com streaming: cada operação compacta a tabela de arquivos em um banco e confirma o snapshot pela soma de verificação.

O código reserva a região dos bancos BRFS3 depois do setor 2048. Cada banco ocupa 8320 setores; o prefixo de 1 MiB contendo BRFS1 e BRFS2 nunca é sobrescrito pela migração ou por gravações BRFS3. A assinatura do disco virtual continua BRFS1 no setor zero; o kernel identifica o formato pelo cabeçalho válido mais recente de sua região. O driver ATA consulta capacidade por IDENTIFY e não tenta usar BRFS3 em uma imagem pequena. Se os dois bancos BRFS3 estiverem inválidos, um BRFS2 válido é montado somente para leitura.

### Ampliação explícita do disco
Feche completamente o QEMU. No Nobara, dentro da pasta do projeto:

~~~sh
make ampliar-disco
make executar
~~~

O primeiro comando cria dados/disco.img.brfs2-backup sem sobrescrever backup incompatível, verifica os bytes e amplia dados/disco.img de 1 MiB para 16 MiB sem modificar seu prefixo. Ele recusa imagens inválidas e tenta obter o bloqueio exclusivo do arquivo. Não o execute com QEMU aberto. O comando não converte o formato; no brsh execute:

~~~text
volume
migrar3
volume
~~~

MIGRAR3 só aceita um BRFS2 válido, gravável, com imagem ampliada e bancos BRFS3 novos vazios. Se a imagem ainda estiver em BRFS1, execute MIGRAR primeiro, depois MIGRAR3. Não utilize kernels antigos para gravar em uma imagem migrada. Se a migração não for solicitada, o BRFS2 e seu limite de 6143 bytes continuam funcionando. A versão antiga permanece preservada, mas não enxerga alterações posteriores. O backup é uma cópia de 1 MiB anterior à ampliação.

### Memória e programas maiores
O kernel usa identidade supervisor dos primeiros 32 MiB (exceto página zero), mais RAM livre validada acima desse limite, framebuffer e MMIO explícito. A reserva de 512 quadros de 4096 bytes (2 MiB) é complementada pelo mapa Multiboot, conforme o capítulo 48. A imagem de executável pode ocupar até 1 MiB de endereços virtuais, mais uma página de trampolins, continuando privada. O heap original de usuário permanece até 16 páginas, com uma arena ampliada separada (capítulo 48); a soma de quadros reais disponíveis limita quantos programas grandes coexistem. Se não houver memória, a carga falha e desfaz as páginas já alocadas. QEMU requer os 64 MiB de RAM configurados no projeto.

O SDK PE agora separa seções de código e dados maiores, posicionando IAT e relocação em regiões próprias do arquivo. Os binários antigos continuam reconhecidos pelo diretório da imagem, sem depender dos offsets do SDK novo. O limite de importação passa a 65535 bytes; executáveis maiores ainda não são aceitos. O formato BRX mantém seu limite anterior de 4 KiB.

### Testes de aplicativos maiores
Depois de MIGRAR3, feche a VM e rode:

~~~sh
make executar APP=build/sdk/elf_grande.elf
~~~

No brsh: IMPORTAR e EXECUTAR /apps/elf_grande.elf. O ELF verifica mais de 24 KiB no arquivo e 128 KiB de BSS. Para PE32, feche a VM e rode:

~~~sh
make executar APP=build/sdk/win_grande_reloc.exe
~~~

No brsh: IMPORTAR e EXECUTAR /apps/win_grande_reloc.exe. O programa PE32 possui mais de 16 KiB de código/dados no arquivo e referências relocadas. Ao sair, PAGINAS deve indicar todos os quadros livres, se nenhum outro processo nativo estiver rodando. make testar-brfs valida os limites e recuperação; make testar-brfs3 testa backup, migração, prefixo preservado e execução/reinício em imagens temporárias.

## 42 | Desktop moderno
### Aparência e navegação
O ambiente gráfico ganhou papel de parede em gradiente, formas geométricas nativas, ícones individuais e um cartão que mostra processos, quadros livres e a versão BRFS. Os atalhos na área de trabalho abrem aplicativos ao clicar; o menu Iniciar ainda oferece os mesmos comandos e atalhos F1–F10. A barra de tarefas destaca o aplicativo em foco e mostra quais janelas estão abertas ou minimizadas. O sistema desenha tudo no framebuffer RGB usando C, sem biblioteca gráfica externa.

### Controles das janelas
Na barra de título, clique no botão menos para minimizar, no quadrado para maximizar/restaurar e no X para fechar. Minimizar não encerra o aplicativo nem seu processo: clique no respectivo botão da barra de tarefas ou atalho de função para restaurá-lo. Maximizar ajusta a janela à região disponível da tela; clicar novamente restaura posição e dimensões anteriores. Arraste pela barra de título quando não estiver maximizada. Fechar uma janela nativa gráfica encerra o processo selecionado como antes.

Para ver o desktop inicial, minimize o terminal. O cartão mostra informações reais do núcleo; o tempo de atividade fica na barra de tarefas. A aparência foi testada na resolução de 800 x 600. O sistema ainda não oferece redimensionamento livre por bordas, transparência de janelas, animações ou múltiplos monitores.

### Verificar
make testar-desktop captura o desktop e o editor maximizado/restaurado, abre aplicativos por ícones e barra de tarefas, testa o menu e confirma que o terminal continua usável. O teste não utiliza disco pessoal.


## 43 | Mídia externa FAT16
### Por que FAT16?
O Furya OS pode ler arquivos de mídia virtual com o formato FAT16, usado por outros sistemas. O disco BRFS interno continua independente e recebe cópias somente quando você solicita. A mídia externa nunca é escrita pelo núcleo.

### Preparar uma imagem de exemplo
No Nobara, com QEMU fechado:
~~~sh
make fat-exemplo
make executar FAT=build/fat-exemplo.img
~~~
O alvo usa mkfs.fat e mtools para gerar uma imagem de 32 MiB com textos, subpasta DOCS e executáveis de demonstração. Não sobrescreve uma imagem existente. Para uma imagem própria, informe seu caminho em FAT. Não combine APP e FAT: ambos usam o disco IDE auxiliar. Não conecte discos físicos.

### Explorar e ler
~~~text
FAT
FATLISTAR /
FATLISTAR /DOCS
FATVER /DOCS/NOTAS.TXT
~~~
Use caminhos absolutos da mídia e nomes curtos 8.3, sem distinção entre maiúsculas e minúsculas. FATVER exibe texto até 4096 bytes.

### Copiar para o volume BRFS
~~~text
FATCOPIAR /OLA.TXT /ola.txt
VER /ola.txt
~~~
A origem é a mídia FAT16, o destino é o BRFS. Não sobrescreve arquivos ou pastas existentes, respeita o limite por arquivo do seu volume e recusa destinos reservados para aplicativos. Arquivo inválido ou incompleto não é importado.

### Instalar aplicativos da mídia
~~~text
FATAPP /OLA.ELF olaelf
EXECUTAR /apps/olaelf.elf
FATAPP /OLA.EXE olawin
EXECUTAR /apps/olawin.exe
~~~
FATAPP aceita BRX, ELF32 ou PE32 com as mesmas validações da mídia BRIM. O executável deve ser compatível com a ABI do Furya OS, os formatos e as APIs implementadas. Nada é executado automaticamente.

### Limites e proteção
Volumes FAT16 sem tabela de partições, de até 256 MiB, setores de 512 bytes. Entradas curtas ASCII A-Z, números, sublinhado, hífen e til. Nomes longos não são interpretados; use o alias curto quando disponível. FATLISTAR mostra até 128 entradas por comando. Cadeias fragmentadas são suportadas; ciclos, grupos inválidos, cadeias truncadas e divergências entre as duas cópias FAT são rejeitados. Além de FAT16, FAT32 e uma partição MBR primária são suportados: consulte o capítulo 44. Não há suporte a FAT12, exFAT, NTFS, GPT, partições estendidas, gravação externa ou dispositivos USB.


## 44 | FAT32 e partições MBR
### Compatibilidade ampliada
A mídia externa aceita tanto FAT16 quanto FAT32. O núcleo detecta o formato pelo layout do volume, valida o tamanho e lê grupos FAT32 acima do limite de 16 bits. O diretório raiz FAT32 também é uma cadeia de grupos, assim como as subpastas.

### Gerar e conectar uma mídia FAT32
No Nobara, com QEMU fechado:
~~~sh
make fat32-exemplo
make executar FAT=build/fat32-exemplo.img
~~~
A imagem de demonstração tem 65 MiB, com uma partição FAT32 de 64 MiB iniciada no setor 2048. O gerador cria arquivos novos, sem sobrescrever imagens existentes.

### Comandos no Furya OS
~~~text
FAT
FATLISTAR /
FATVER /DOCS/NOTAS.TXT
FATCOPIAR /OLA.TXT /fat32.txt
FATAPP /OLA.ELF fat32elf
EXECUTAR /apps/fat32elf.elf
~~~
Os comandos identificam automaticamente FAT16 ou FAT32; o FAT informa também se a mídia foi montada via MBR. Os limites de arquivo do BRFS e dos executáveis continuam iguais.

### Validação do volume
O leitor valida o setor inicial, o tamanho real do disco, o tamanho da partição, as regiões reservadas, tabelas de alocação, grupos e diretórios. Em FAT32, respeita a FAT ativa quando o espelhamento está desabilitado; caso contrário, compara as duas tabelas. O leitor recusa cadeias inválidas, cíclicas ou truncadas, antes de copiar para BRFS. Somente leitura; não grava na mídia auxiliar.

### Limitações
Setores de 512 bytes, volume de até 256 MiB, nomes curtos ASCII 8.3, uma única partição FAT primária reconhecida por MBR ou volume diretamente na imagem. Não há GPT, partições estendidas, seleção de múltiplas partições ou suporte a discos físicos. Um programa ELF ou EXE ainda precisa ser compatível com o carregador e APIs do Furya OS.


## 45 | Explorador de mídias externas
### Alternar o volume
Inicie com uma mídia virtual FAT16 ou FAT32 conectada. No Nobara, com QEMU fechado:
~~~sh
make executar FAT=build/fat32-exemplo.img
~~~
Pressione F8 para abrir Arquivos. Clique em BRFS ou FAT, ou pressione Tab. O caminho aparece abaixo da barra de ações. A navegação de cada volume é independente.

### Navegar e visualizar
Use as setas para selecionar um item, Enter ou Abrir para entrar na pasta, e Backspace ou Subir para retornar. Clique na linha para selecionar, e clique novamente para abrir. Atualizar (F5) relê o diretório externo; não há leitura contínua durante o desenho da tela.

Um texto externo de até 4096 bytes abre uma prévia somente leitura. Use setas, Page Up, Page Down, Home e End para rolar. Esc ou Voltar fecha a prévia. Arquivos binários não são editados ou executados diretamente da mídia. Imagens BMP e PPM compatíveis têm visualização própria (capítulo 54).

### Importar com segurança
Selecione o arquivo externo e clique em Importar (F6). Antes da cópia, o rodapé indica o destino. Arquivo comum vai para a pasta do BRFS que você estava explorando, com nome em minúsculas. Para escolher outro destino, navegue primeiro na aba BRFS e volte à aba FAT.

Executáveis BRX, ELF e EXE são validados e instalados em /apps, com nome em minúsculas. Um til no alias curto do aplicativo é convertido em sublinhado. Nenhum programa externo é executado automaticamente; alterne para BRFS e abra o aplicativo após a instalação.

### Mensagens e limites
O rodapé mostra sucesso, erros, mídia ausente e estado da gravação. Arquivos existentes nunca são sobrescritos durante importação. Limites do volume BRFS, caminhos e formatos de aplicativos continuam ativos. A mídia FAT permanece intocada. O teste make testar-explorador-fat usa QEMU e discos temporários: mouse, teclado, prévia, importação, duplicidade, execução posterior e reinício sem mídia.


## 46 | Comunicação entre processos (IPC)
### Caixas postais privadas
Dois aplicativos nativos podem trocar mensagens sem compartilhar páginas de memória. Cada processo publica um nome ASCII de 1 a 24 caracteres, usando letras minúsculas, números, hífen e sublinhado. O nome é único enquanto o canal está aberto. O núcleo atribui o PID do remetente; um aplicativo não fornece a identidade de origem.

Cada caixa comporta oito mensagens FIFO de 1 a 128 bytes, inclusive dados binários com bytes zero. Somente seu processo pode receber ou fechar a própria caixa. Qualquer processo com canal publicado pode enviar a outro canal aberto; não há autenticação por usuário, ACLs, memória compartilhada ou comunicação de rede.

### Demonstração no terminal
~~~text
NATIVO IPCDUPLA
NATIVO IPCTESTE
IPC
~~~
IPCDUPLA inicia receptor e emissor em anel 3. O emissor envia OI e recebe OK com dois bytes binários; o receptor responde pelo PID autenticado pelo núcleo. IPCTESTE verifica fila cheia, sequência FIFO, ponteiros inválidos, timeout e limpeza. IPC lista nomes, PIDs e ocupação. F4 mostra a quantidade de mensagens pendentes em cada caixa.

### Chamadas da ABI INT 0x80
~~~text
20 PUBLICAR  EBX=nome, ECX=tamanho
21 LOCALIZAR EBX=nome, ECX=tamanho
22 ENVIAR    EBX=PID, ECX=buf, EDX=tam
23 RECEBER   EBX=buf, ECX=cap, EDX=&PID
24 FECHAR    nenhum argumento
25 AGUARDAR  EBX=pulsos (1 a 1000)
~~~
PUBLICAR e FECHAR retornam 0 quando bem-sucedidas. LOCALIZAR retorna PID positivo. ENVIAR e RECEBER retornam o total de bytes. AGUARDAR retorna 0 quando há mensagem, ou -110 no fim do prazo. O processo dorme aguardando o evento, sem reter ponteiros de usuário nem ocupar fatias enquanto dorme.

Erros: -2 canal inexistente; -11 caixa cheia ou vazia; -13 canal próprio não publicado; -14 memória inválida; -16 canal próprio já aberto com outro nome; -17 nome já em uso; -22 argumentos inválidos; -90 buffer menor que a mensagem (a mensagem permanece na fila). RECEBER valida os dois destinos graváveis e recusa sobreposição entre eles.

### Programar em C
~~~c
#include "abi.h"
ipc_publicar("cliente", 7);
int32_t pid = ipc_localizar("receptor", 8);
if (pid > 0) ipc_enviar(pid, "OI", 2);
if (ipc_aguardar(100) == 0) {
    uint8_t buf[128];
    uint32_t remetente;
    ipc_receber(buf, sizeof buf, &remetente);
}
ipc_fechar();
~~~
Trate todos os retornos no seu programa. As mensagens não são terminadas em NUL automaticamente. O SDK inclui elf_ipc.elf (cliente independente), cujo protocolo OI/OK é compatível com o receptor do catálogo.

### Liberação e testes
Ao encerrar, falhar ou sair, o núcleo descarta nome e mensagens pendentes da caixa do processo; reutilizar o slot não recupera mensagens antigas. O PID não é reutilizado durante a sessão. Mensagens já entregues a outras caixas preservam o PID histórico, mesmo que o remetente saia posteriormente. make testar-ipc testa a fila circular no host e verifica, em QEMU, troca em anel 3, espera e timeout, rejeição de ponteiros, unicidade, isolamento, liberação após falha e encerramento, e um cliente ELF externo.


## 47 | FPU, SSE e contexto de CPU
### Ponto flutuante em programas
O Furya OS permite cálculos reais float/double em aplicativos nativos, ELF e PE32 compatíveis. Consulta CPUID para x87, FXSR e SSE; informa também SSE2 quando disponível. Sem esses recursos, mantém o ponto flutuante bloqueado, e aplicações inteiras continuam funcionando. Não há emulação por software de x87, AVX ou XSAVE.

### Contexto separado
Cada processo recebe uma área FXSAVE de 512 bytes alinhada a 16, contendo registradores x87/XMM e controles de arredondamento. O núcleo prepara uma imagem inicial limpa, com x87 vazio, registradores zerados e MXCSR padrão. Restaura antes de entrar em anel 3 e salva quando volta ao núcleo. O kernel e drivers são compilados sem uso implícito de ponto flutuante; o bit TS protege a execução fora do processo. Estado descartado na saída, falha ou encerramento.

A pilha inicial do processo inclui um dword zero de retorno fictício dentro da página gravável. Isso permite prólogos C com realinhamento da pilha sem ler a região de heap ainda não mapeada. Aplicativos devem sair pela ABI, não retornar de _start.

### Testar
~~~text
FPU
NATIVO FLUTUANTE
NATIVO FPUDUPLA
PROCESSOS
~~~
FLUTUANTE calcula 1.5 * 2.25 + 0.625 = 4 e raiz de 4 = 2. FPUDUPLA inicia duas instâncias que mantêm valores diferentes em x87 e XMM e modos de arredondamento distintos, testam SSE2 quando disponível e verificam preservação após CEDER, DORMIR e fatias do PIT. Uma instância nova deve começar sem registros residuais.

### Consultar a ABI
Chamada 26: sistema_fpu_recursos() em abi.h retorna máscara 1=x87, 2=SSE, 4=SSE2, ou 0 se indisponível. O SDK fornece elf_fpu.elf e win_fpu.exe, compatíveis com seu próprio carregador e APIs. O PE de exemplo usa apenas APIs Win32 implementadas.

### Exceções e testes
make testar-fpu executa cálculos reais, verifica contexto privado e limpo após saída e falha, valida preempção, exceções x87 (#MF) isoladas, executáveis ELF/PE e bloqueio #NM em CPU sem FXSR/SSE. No QEMU TCG 10.2.2, a divisão SSE por zero retornou infinito sem entregar #XM; isolação dessa exceção específica não foi validada em hardware/KVM. O vetor 19 tem tratamento de exceção de usuário, e o CR4 habilita sua entrega quando suportada. Não inicialize em hardware físico.


## 48 | RAM física e arena ampliada
### Mapa Multiboot
O núcleo valida os registros de tamanho variável entregues pelo bootloader antes de ativar paginação. Apenas páginas de 4 KiB inteiramente contidas numa região de RAM disponível são adicionadas ao pool, entre os endereços físicos de 32 MiB e 256 MiB. Regiões reservadas têm prioridade, e o framebuffer e a estrutura Multiboot são excluídos. Registros inválidos, mapa ausente ou módulos inesperados mantêm somente a reserva interna de 512 quadros. As páginas físicas são mapeadas como supervisor no núcleo; os processos recebem mapeamentos virtuais privados.

Em QEMU com 64 MiB, foram medidos 8672 quadros gerenciados (aproximadamente 33,9 MiB). Com 128 MiB, 25056 (aproximadamente 97,9 MiB). O restante inclui regiões reservadas, o próprio kernel e memória fora da faixa gerenciada. O teto de endereço físico é 256 MiB; configurar mais RAM em QEMU não aumenta o pool além dele.

### Alterar a RAM da máquina virtual
Feche QEMU e execute no Nobara:
~~~sh
make executar RAM=128
~~~
Isso altera apenas a RAM da VM, não instala memória física no computador. A configuração padrão permanece 64 MiB. PAGINAS informa quadros livres e totais; MEMORIA informa o total gerenciado em KiB e F4 exibe a disponibilidade.

### Arena virtual adicional
A arena anterior de 16 páginas ocupa 0x40004000 a 0x40013FFF. A imagem ELF/PE conserva os endereços fixos e permissões. Uma nova arena em 0x40130000 a 0x4032FFFF oferece até 512 páginas adicionais de 4 KiB (2 MiB) por processo, com espaço ausente separando-a da imagem. Cada alocação contígua em endereços virtuais usa quadros físicos independentes. O núcleo zera cada quadro ao alocar e liberar. A reserva depende da disponibilidade de RAM e do espaço virtual; não há swap.

~~~text
27 ALOCAR_GRANDE  EBX = páginas (1 a 512)
28 LIBERAR_GRANDE EBX = base, ECX = páginas
~~~
Os retornos são endereço virtual positivo ou -12 (sem espaço) e -22 (argumento inválido). Liberação exige base e quantidade exatas e rejeita liberar o meio do bloco. As chamadas 13 e 14 continuam limitadas à arena antiga. Win32 VirtualAlloc e HeapAlloc aceitam até 2 MiB e podem usar a arena adicional. VirtualFree e HeapFree liberam o bloco original.

### Testar isolamento
~~~text
PAGINAS
NATIVO MEMDUPLA
PAGINAS
~~~
Duas instâncias alocam 512 páginas cada, escrevem marcas diferentes, dormem e conferem todos os quadros. A utilização simultânea supera a reserva histórica. Após liberar ou encerrar os processos, todas as páginas são devolvidas. MEMGRANDE_FALHA aloca a arena e tenta acessar um endereço de guarda ausente; o núcleo isola a falha e recupera os quadros.

make testar-ram verifica intervalos reais e sintéticos do mapa, registros truncados e com overflow, concorrência, liberação após falha e encerramento, PE32 VirtualAlloc/HeapAlloc, e contadores em máquinas virtuais com 64, 128, 256 e 320 MiB.


## 49 | Criação de processos filhos
### Aplicativos iniciando outros aplicativos
Um aplicativo nativo pode iniciar um executável BRX, ELF32 ou PE32 já
instalado em /apps. O núcleo valida o caminho e o formato, atribui um PID
e cria memória, pilha, contexto FPU, caixa IPC e recursos independentes.
Não herda automaticamente arquivos, descritores, mensagens ou páginas
privadas. O limite global permanece em quatro processos ativos.

### Chamadas INT 0x80
~~~text
29 CRIAR    EBX=caminho, ECX=tamanho
30 AGUARDAR EBX=PID filho, ECX=pulsos
31 COLHER   EBX=PID filho, ECX=&resultado
~~~
CRIAR retorna PID positivo ou erro. Apenas caminho absoluto de executável
instalado, sem NUL interno; -22 caminho inválido, -2 ausente, -8 formato
inválido, -11 limite de processos ou registros de filhos, -12 falta de
memória, -14 ponteiro inválido.

AGUARDAR retorna 0 quando o filho termina. Com zero pulsos, consulta
sem bloquear (-11 em execução); de 1 a 1000 pulsos, dorme até término ou
-110 timeout. COLHER devolve 0 e remove o registro somente se o filho
terminou e o buffer de 16 bytes é gravável. Retorna -11 se ainda roda,
-14 se o buffer inválido. Ambas recusam PIDs que não pertencem ao pai (-10).

### Resultado preservado
A estrutura sistema_resultado_filho em abi.h contém retorno (int32),
tipo (1 saiu, 2 falhou, 3 encerrado), vetor e código de exceção (uint32).
Cada pai tem até quatro registros pendentes. O registro de término é
armazenado separadamente do slot do filho: continua disponível mesmo
quando o slot é reutilizado. Se o pai morre, seus registros são descartados;
filhos ainda ativos ficam independentes (PPID zero). Não há espera de
processos alheios, fork, argumentos de linha de comando ou CreateProcess.

### Testar no Furya OS
~~~text
INSTALAR CALCULO
INSTALAR FALHA
NATIVO LANCADOR
PROCESSOS
~~~
LANCADOR inicia quatro filhos sucessivos, aguarda e colhe os resultados;
verifica erro de limite, ponteiro inválido, coleta única e exceção isolada.
F4 mostra PPID e IPC. O SDK contém elf_lancador.elf, que inicia dois
executáveis instalados (/apps/ola.elf e /apps/ola.exe).

make testar-filhos verifica filhos BRX/ELF/PE, espera com timeout, preservação
dos resultados, acesso negado a filhos alheios, encerramento externo,
órfãos e devolução dos quadros físicos. Use somente aplicativos confiáveis.


## 50 | Furya Web
### Navegador nativo
O Furya Web é um aplicativo gráfico do Furya OS que utiliza o driver RTL8139, DHCP, ARP, IPv4 e TCP do próprio sistema. Não é uma imagem do navegador do host. Recebe respostas HTTP reais e renderiza um subconjunto estático de HTML e texto, além de imagens HTTP limitadas (capítulo 81).

### Iniciar
Com QEMU fechado, no Nobara:
~~~sh
make executar REDE=1
~~~
Aguarde DHCP e pressione F11 ou use NAVEGADOR. A página inicial é http://10.0.2.100:8080/web, servida pelo servidor virtual de laboratório. A rede padrão fica desativada e REDE=1 usa restrict=on (isolada).

### Controles
F6 abre a barra de endereço; Enter navega. F5 atualiza. Os botões de voltar, avançar e início mantêm histórico de até 16 páginas. Clique nos links ou use Tab e Enter. Setas, Page Up e Page Down rolam o documento; Esc cancela carregamento ou sai da edição do endereço. Backspace volta quando a barra não está em edição.

Explore as páginas /web, /guia, /sobre, /longo, /erro e /redirecionar. A barra aceita rotas locais e endereços HTTP/HTTPS públicos completos; o acesso externo exige REDE=2 (capítulo 52). Respostas 404 são exibidas, e redirecionamentos locais são limitados a quatro e ao mesmo servidor.

### Limites e segurança
HTTP/1.0 e HTTP/1.1 com Content-Length explícito, texto/HTML, até 32 KiB de resposta, 384 linhas de documento, links locais e públicos, títulos, parágrafos e entidades básicas. Scripts e estilos são descartados, não executados. Não há TLS/DNS nativos, CSS completo, JavaScript, cookies ou formulários; imagens limitadas são descritas no capítulo 81. O modo REDE=1 não acessa a internet; em REDE=2, HTTPS é validado pelo gateway do host. Não use credenciais ou informações privadas neste navegador experimental. Apenas uma conexão TCP local por vez. A GUI não bloqueia o escalonador durante a carga.

make testar-navegador verifica parser HTTP/HTML no host, requisições reais, links por mouse e teclado, histórico, erro 404, redirecionamento, bloqueio de host externo em REDE=1, documento maior que 4 KiB e comportamento sem rede em QEMU temporário.

## 51 | Identidade e introdução
### Primeiro contato
Ao ligar, o Furya OS apresenta sua marca original, progresso real das etapas de inicialização e atalhos para o terminal, arquivos e navegador. Pressione Enter para começar imediatamente; a abertura automática ocorre em cerca de 1,2 segundo após o sistema estar pronto. O relógio, a rede e os drivers continuam sendo atendidos durante a espera.

### Identidade visual
A interface combina fundo escuro, superfícies discretas, texto claro e acento verde ácido e carvão, com trilhas diagonais discretas. A marca FANG angular original é desenhada pelo próprio kernel; as versões vetoriais estão em assets/furya-icone.svg e assets/furya-marca.svg. O desktop, aplicativos, terminal, manual e Furya Web compartilham a paleta definida em nucleo/tema.h.

### Verificar
make testar-marca verifica a inicialização e captura a introdução e as principais telas do sistema em uma VM temporária. A introdução não exige interação para que o sistema continue.

## 52 | Navegar em sites públicos
### Habilitar
Feche a VM e execute no Nobara:
~~~sh
make executar REDE=2
~~~
Depois de DHCP, pressione F11. Pressione F6, digite https://example.com/ e Enter. O navegador faz a solicitação via sua pilha TCP para o gateway de leitura que roda no host, não para uma conexão externa direta. A barra indica quando TLS foi verificado no host. Use REDE=1 para laboratório isolado e REDE=0 (padrão) para nenhuma rede.

### Segurança e compatibilidade
O host resolve DNS IPv4, bloqueia toda resposta contendo endereços não públicos e conecta ao IP previamente validado. HTTPS valida o certificado e nome do servidor pela biblioteca TLS do host. Somente GET HTTP/HTTPS em portas padrão, sem credenciais, cookies, formulários, scripts, downloads binários arbitrários ou acesso a endereços privados. Cada redirecionamento é validado novamente, até quatro; HTTPS não pode ser redirecionado para HTTP. O QEMU permanece restrict=on e não abre portas de escuta no host. A resposta normalizada chega ao kernel por conexão virtual isolada, com limite de 28 KiB de conteúdo textual UTF-8 e 384 linhas, ou imagem PPM pequena convertida (capítulo 81). Conteúdo excedente é sinalizado como parcial.

O Furya Web é um navegador experimental de leitura estática. Não é um navegador moderno completo. Sites que dependem de JavaScript ou autenticação podem não funcionar; não use dados privados, senhas ou transações. HTTP público não é criptografado; em HTTPS, a conexão protegida termina no gateway, sem TLS nativo no Furya OS. Não há DNS nativo ou conexão pública direta.

### Testes
make testar-navegador valida parser, isolamento, HTTP e segurança do gateway sem tráfego externo. make testar-internet faz requisições reais HTTPS aos domínios públicos example.com e www.iana.org e verifica que endereços privados são bloqueados. Esse teste é opcional e depende de conectividade pública.

## 53 | Favoritos do Furya Web
Pressione F7 no navegador para abrir os favoritos. Use A ou o botão Salvar página para adicionar a página atualmente carregada com sucesso. Até 12 endereços podem ser guardados. Setas selecionam, Enter ou clique abre, Delete ou Remover exclui o item selecionado. F7 ou Esc fecha o painel. Endereços duplicados não são adicionados.

Os favoritos são gravados somente por ação explícita do usuário no arquivo /web-favoritos.txt, no volume BRFS. O histórico da sessão não é salvo no disco. Não guarde URLs com informações privadas em favoritos. Sem disco persistente, os favoritos duram apenas a sessão. Se o arquivo existente não tiver o formato esperado ou for modificado externamente com o painel aberto, o navegador recusa sobrescrevê-lo.

make testar-favoritos usa um disco virtual descartável em três inicializações para validar gravação, duplicatas, abertura de um favorito depois de reiniciar e remoção persistente.

## 54 | Visualizador de imagens
O Explorador (F8) abre imagens BMP e PPM por Enter ou clique na entrada selecionada. Funciona no volume BRFS e nas mídias externas FAT16/FAT32. A imagem é decodificada pelo núcleo e exibida proporcionalmente à janela, sem modificar o arquivo. Enter, Esc ou Voltar retorna à lista. O botão Importar continua explícito para copiar a imagem externa ao BRFS, se couber no volume.

Formatos: BMP não comprimido de 24 ou 32 bits, com linhas alinhadas e orientação normal ou de cima para baixo; PPM binário P6 com máximo de amostra entre 1 e 255. Dimensões de 1x1 até 320x240 e tamanho máximo de 311296 bytes para leitura. O BRFS tem seu próprio limite de tamanho por arquivo. BMP comprimido, PNG, JPEG, PPM textual e imagens maiores não são aceitos. O visualizador não interpreta comandos ou executa conteúdo.

make testar-imagens verifica decodificação, limites e entradas inválidas no host; em QEMU, valida pixels reais de BMP e PPM, importação explícita, prévia BRFS e integridade do FAT temporário.

## 55 | Gerenciamento gráfico de arquivos
No Explorador (F8), selecione o volume BRFS e abra Ações (F7). O painel apresenta o caminho da pasta e o item selecionado. Os botões e atalhos permitem:
- N: criar pasta; T: criar arquivo de texto vazio.
- C: copiar arquivo para a prancheta; M: recortar arquivo ou pasta. Entre na pasta de destino e abra Ações, P: colar. O recorte só move o item quando a colagem é bem-sucedida.
- R: renomear. Edite o nome, Enter confirma, Esc cancela.
- Delete: solicitar exclusão. S ou Confirmar exclui; N ou Esc cancela. Pastas não vazias são recusadas.

As operações não sobrescrevem nomes existentes. Nomes executáveis e pastas reservadas de aplicativos/dados são protegidos. A pasta atual do terminal não pode ser movida ou removida enquanto estiver em uso; documentos abertos no editor não podem ser excluídos. Renomeações/movimentos válidos atualizam o caminho do editor. Caso a seleção tenha sido modificada desde que o painel foi aberto ou o item colocado na prancheta, a operação é recusada. O FAT externo continua somente leitura; Importar é uma operação separada e explícita.

make testar-gerencia testa o painel com mouse, criação, cópia, recorte, colagem, renomeação, exclusão confirmada/cancelada, recusa de conflitos e reinicialização em disco descartável.

## 56 | Descritores de arquivos binários
### Aplicativos nativos e ABI
Executáveis BRX, ELF32 e PE32 instalados podem abrir até três descritores privados. Os nomes continuam confinados à pasta de dados do aplicativo (dados-apps, dados-elf ou dados-win). Não se aceitam caminhos absolutos, travessia de diretório ou extensões executáveis. A API antiga (5/6) permanece compatível.

As chamadas INT 0x80 64–70 usam registradores EBX/ECX/EDX:
- 64 ABRIR: nome terminado por NUL, modo 1 ler, 2 gravar (truncar na confirmação) ou 3 atualizar (preservar conteúdo e cursor inicialmente no fim).
- 65 LER: descritor, buffer, quantidade de 1 a 256 bytes. Retorna bytes lidos; 0 indica fim. A leitura usa o snapshot consistente da abertura.
- 66 GRAVAR: descritor, buffer, quantidade de 1 a 256 bytes. Aceita bytes zero e dados binários. Escreve na cópia de trabalho sem alterar o volume.
- 67 BUSCAR: descritor, deslocamento assinado, origem 0 início / 1 cursor / 2 fim. Não permite posição fora do arquivo nem criar lacunas.
- 68 TAMANHO: descritor. Retorna o tamanho da cópia/snapshot.
- 69 FECHAR: descritor. Confirma a gravação em uma única operação BRFS; compara o original byte a byte antes de gravar. Em conflito (-116) ou falha de gravação, o descritor permanece aberto e a versão persistida não é sobrescrita.
- 70 ABORTAR: descritor. Descarta alterações não confirmadas. Encerramento normal, exceção ou término externo também descarta descritores abertos.

Os modos 2/3 são para gravação; para ler use modo 1. Limites dependem do volume: 2047 bytes BRFS1, 6143 BRFS2, 65535 BRFS3. Erros incluem -9 descritor inválido/modo incorreto, -14 ponteiro inválido, -22 parâmetro inválido, -24 limite de descritores, -28 limite do arquivo, -116 conflito. IDs não são compartilhados entre processos. Instâncias do mesmo aplicativo compartilham a pasta existente, mas têm descritores próprios. O mecanismo não constitui um sistema POSIX completo.

### SDK e teste
Inclua abi.h e use sistema_arquivo_abrir, sistema_arquivo_ler, sistema_arquivo_gravar, sistema_arquivo_buscar, sistema_arquivo_tamanho, sistema_arquivo_fechar e sistema_arquivo_abortar. O exemplo sdk/aplicativos/elf_arquivos.c valida 4096 bytes binários e conflitos entre duas gravações. make testar-fd verifica isolamento e falhas no host e executa o exemplo ELF em dois boots de QEMU descartável. A região do kernel fica limitada a 32 MiB pelo linker para preservar a área de quadros físicos.

## 57 | Argumentos de linha de comando
No brsh, execute um aplicativo nativo com argumentos opcionais:
~~~sh
EXECUTAR /apps/args.elf --modo teste "texto com espacos"
~~~
O núcleo copia a linha de argumentos ASCII de até 127 bytes para o contexto privado do novo processo. Espaços internos e aspas são preservados; a aplicação interpreta o texto. A LinguagemP ainda não recebe argumentos por esta interface. Não passe informações privadas pela linha de comando.

A chamada 71 (sistema_argumentos em abi.h) consulta ou copia a linha privada: EBX=buffer, ECX=capacidade. Capacidade 0 retorna comprimento sem NUL; capacidade suficiente (até 128) copia C-string terminada em NUL. Erros -34 buffer pequeno, -14 ponteiro inválido, -22 capacidade inválida. A chamada 72 cria filho com argumentos; EBX aponta para quatro uint32_t: endereço do caminho, comprimento do caminho, endereço dos argumentos, comprimento dos argumentos. Ponteiros e limites são validados antes de iniciar o filho; os dados são copiados, não compartilhados. A chamada 29 continua criando filho sem argumentos.

GetCommandLineA no PE32 inclui argumentos após o caminho virtual C:\apps\<nome>.exe; GetModuleFileNameA permanece apenas o caminho. O SDK contém elf_argumentos.elf e win_argumentos.exe. make testar-argumentos testa argumentos do terminal, filhos com texto, limites, ausência, ponteiros inválidos e caminho PE32; testar-filhos e testar-reloc preservam compatibilidade.

## 58 | BRSH em português brasileiro
O terminal do Furya OS incorpora os comandos e estilo do projeto Shell-Portugues-BR de Pedro, adaptados ao BRFS. Os comandos antigos continuam funcionando. AJUDA exibe o catálogo alfabético por categoria; AJUDA --CATEGORIAS lista os grupos; AJUDA --CATEGORIA REDE filtra; AJUDA <COMANDO> mostra sintaxe e descrição, incluindo apelidos.

Navegação: IR-PARA [pasta|-], VOLTAR-DIR, SALTAR-PARA, MOSTRAR-DIR, PRINTAR-DIR. HOME é /, PWD é a pasta atual e OLDPWD a anterior.
Pastas: CRIAR-PASTA, REMOVER-PASTA (vazia), LISTAR-PASTA, COPIAR-PASTA (recursiva, commit atômico BRFS), MOVER-PASTA, RENOMEAR-PASTA.
Arquivos: CRIAR-ARQUIVO, REMOVER-ARQUIVO, COPIAR-ARQUIVO, MOVER-ARQUIVO, RENOMEAR-ARQUIVO, LER-ARQUIVO, SOBRESCREVER-ARQUIVO e ADICIONAR-NO-ARQUIVO. Origem e destino são informados explicitamente; cópia/movimento não sobrescrevem; sobrescrever/adicionar são comandos específicos. Arquivos/pastas do sistema, documento aberto e pasta atual são protegidos nos novos comandos.

Gramática: aspas simples/duplas, escapes, $NOME, ${NOME}, $?, $$, ~, ;, && e || (até oito comandos por linha). Aspas simples impedem expansão. VARIAVEIS NOME="valor"; REMOVER-VARIAVEL NOME; LER NOME lê a próxima linha. EXPORTAR marca variável, mas ainda não a herda nos processos. IMPRIMIR aceita -N, -E (\N, \T, \R, \\), --SEPARADOR, -- e --AJUDA. HISTORICO guarda 500 linhas na sessão. Ctrl+A/E, Ctrl+U/C, Home/End e setas editam a linha. SAIR [código] recolhe o terminal sem desligar o sistema; F1 retorna.

O status $? representa sucesso, falha ou erro de sintaxe dos novos comandos síncronos (0, 1, 2; desconhecido 127; cancelado 130). Executar inicia processos de forma assíncrona; AGUARDAR recebe o status final e permite continuar sequências e scripts (capítulo 72). Pipelines e redirecionamentos de texto síncrono estão descritos no capítulo 61. Scripts, formatação avançada e curingas são descritos no capítulo 67; permissões e proprietários POSIX ainda não estão implementados; consulte docs/PARIDADE_BRSH_LINGUAGEMP.md. O brsh não executa comandos no host.

make testar-shell-pt valida o lexer no host e a gramática, operações de arquivos/pastas, variáveis e atalhos reais em QEMU.

## 59 | LinguagemP: sintaxe e fluxos ampliados
A VM nativa aceita cadeia (alias de texto), logico (normalizado a 0 ou 1), constante inteiro/cadeia/logico com inicialização obrigatória e imutabilidade, comentários #, // e /* */, retorno como alias de retorne, e/E, ou/OU e nao/NAO com curto-circuito, atribuições escalares ++, --, +=, -=, *=, /= e %=.

~~~lp
inicio() {
    constante inteiro limite=5;
    inteiro i; inteiro soma=0;
    para(i de 1 ate limite) { soma += i; }
    para(inteiro j=0; j<4; j++) { soma += j; }
    sempre { soma++; se(soma>=25) { pare; } }
    logico pronto = soma==25 E nao falso;
    se(pronto) { exibir("OK"); }
    retorno 0;
}
~~~
PARA de/ate é crescente e inclusivo; limite avaliado uma vez. PARA estilo C permite variável inteira existente ou declaração inteira local, condição e atualização. Continue passa pela atualização antes de testar a condição; pare encerra o laço. Sempre executa até pare/retorno ou limite da VM. Constantes vetoriais e operações compostas em elementos vetoriais ainda não são suportadas.

Digite EXEMPLO fluxo, pressione F7 no editor e veja P FLUXO: 20. make testar-p-fluxo verifica compilação e bytecode no host e exemplo real no Furya OS. A integração nativa não equivale ainda à LinguagemP original inteira: consulte a matriz de paridade.

## 60 | Furya Code
F2 abre Furya Code, editor nativo inspirado em ambientes de desenvolvimento modernos. O painel Explorer à esquerda mostra pastas e arquivos do BRFS, com navegação por clique. Até três abas independentes podem ser selecionadas por clique ou Ctrl+Tab. Cada aba conserva seu texto, cursor, alterações e histórico de edição.

- Ctrl+S ou F5: guardar. F6: reabrir do disco. F7: compilar/executar P e mostrar a saída no terminal.
- Ctrl+F: buscar texto; digite, Enter localiza a ocorrência seguinte e Esc fecha. O resultado é destacado e o cursor é reposicionado.
- Ctrl+Z: desfazer. Ctrl+Y: refazer. Até 128 edições de caracteres na sessão do documento.
- Ctrl+B ou F12: ocultar/mostrar o Explorer. Clique no nome de uma aba ou entrada para abrir; arquivos executáveis e imagens não são editados como texto pelo Explorer do editor.
- Numeração de linhas, linha ativa, marcador de alteração, realce sintático P, barra de estado e posição do cursor. Maximize a janela para mais espaço.

make testar-ide verifica guardar, desfazer/refazer, busca, abas por mouse e execução P em QEMU com disco descartável. O Furya Code é um editor próprio, não uma instalação do VS Code; pesquisa global, diagnósticos em painel, multi-buffer, autocompletar e outros recursos ainda estão em evolução.

## 61 | Pipelines e redirecionamento do BRSH
O terminal oferece pipes de texto entre comandos síncronos. Use | para passar a saída ao próximo comando; ; && || mantêm sua semântica, com prioridade dos pipes e status da última etapa. A entrada e cada saída têm limite de 4096 bytes. Não há pipes reais entre processos nativos assíncronos nesta versão.

~~~sh
IMPRIMIR -E 'uva\Npera\Nuva' | BUSCAR uva | CONTAR LINHAS
IMPRIMIR ola > /a.txt
IMPRIMIR mundo >> /a.txt
ORDENAR < /a.txt > /b.txt
IMPRIMIR --ERRO aviso 2> /erros.txt
IMPRIMIR --ERRO aviso 2>&1 | CONTAR LINHAS
~~~
< lê arquivo de texto, > grava, >> acrescenta, 2> e 2>> redirecionam erros, 2>&1 junta erros à saída normal. Aspas preservam os operadores como texto. Não se aceitam destinos binários/executáveis ou áreas reservadas, conflitos do editor ou saída excedente. A gravação de cada arquivo BRFS é transacional; a saída normal só é gravada após sucesso do comando, os erros explicitamente redirecionados podem ser gravados em falha. Não há transação global de múltiplos destinos. A mesclagem 2>&1 independe da ordem dos operadores.

CONTAR [LINHAS|BYTES], BUSCAR <texto> (sensível a maiúsculas, status 1 se nenhum resultado) e ORDENAR (até 128 linhas) trabalham sobre a entrada de texto. LER-ARQUIVO sem caminho repassa a entrada; LER NOME lê a primeira linha. IMPRIMIR, LISTAR-PASTA, MOSTRAR-DIR e VARIAVEIS (consulta) também podem participar. Comandos assíncronos são recusados antes de executar o fluxo. make testar-shell-fluxos valida os redirecionamentos, filtros e preservação de arquivos em QEMU temporário.

## 62 | Cadeias dinâmicas e funções tipadas P
A LinguagemP nativa possui cadeias imutáveis em tempo de execução. Use + para
concatenar duas cadeias, juntar(a,b), tamanho_texto(cadeia), iguais(a,b),
inteiro_para_cadeia(inteiro) e valor_absoluto(inteiro). Cada cadeia dinâmica
pode ter até 511 bytes. Cada processo tem 64 espaços privados; ao esgotar,
o coletor marca referências presentes na pilha de valores e quadros de função
ativos e libera cadeias inalcançáveis. Como a marcação é conservadora, inteiros
coincidentes com identificadores podem reter cadeias, mas não liberam uma
cadeia viva. O encerramento limpa todo o espaço do processo. Não é o GC geral
de objetos e ponteiros do compilador hosted original.

Funções podem receber e devolver inteiro, logico ou cadeia/texto, ou declarar
retorno vazio. Assinaturas são analisadas antes dos corpos, permitindo chamadas
futuras e recursivas com aridade e tipos verificados. Função vazia pode terminar
com retorno; ou pelo fim do bloco, e não pode ser usada como valor. Logico é
normalizado a 0/1. Funções devem preceder inicio() nesta VM.

~~~lp
funcao cadeia saudacao(cadeia nome) {
    retorno juntar("Ola ",nome);
}
inicio() {
    cadeia msg=saudacao("Pedro");
    exibir(msg+"!");
    retorno 0;
}
~~~
Digite EXEMPLO cadeias e F7: a VM concatena 200 vezes, coleta cadeias temporárias,
preserva a saudação e exibe P CADEIAS: Ola Pedro | Valor: 199.
make testar-p-cadeias verifica coleta, chamadas futuras, recursão, tipos,
limites e execução real. make testar-manual também valida os exemplos.

## 63 | LinguagemP original e aplicativos ELF32

A LinguagemP tem dois ambientes: execução imediata no Furya Code/VM nativa e a ferramenta de compilação do frontend original no host, que produz aplicativos ELF32 isolados no próprio Furya. A segunda alternativa suporta registros, matrizes, números reais x87, módulos, arquivos privados, coleta de lixo e efeitos de arquivo declarados.

No diretório do projeto:

~~~sh
make p-elf FONTE=programas/p/avancado/demonstracao.lp NOME=demonstracao
make executar APP=build/linguagem-p/demonstracao.elf
~~~

Dentro do Furya com BRFS3, execute IMPORTAR e depois EXECUTAR /apps/demonstracao.elf. O programa P não executa no computador hospedeiro; somente a tradução e a compilação ocorrem nele. Se o seu disco estiver em BRFS2, faça a migração manual com backup descrita neste manual. O teste make testar-p-elf usa discos temporários e não modifica o disco pessoal.

Refinamentos de inteiro são verificados na atribuição; efeitos de arquivo devem ser declarados. A biblioteca hosted oferece entrada interativa e leitura HTTP/HTTPS pelo gateway do Furya (capítulo 69). Blood tests foram integrados; ownership e modelos ainda não têm paridade comprovada. Consulte linguagem-p/README.md.


## 64 | Testes automatizados da LinguagemP

O frontend ELF aceita blood test nome { ... }. Dentro do teste, prover fornece valores para fs, rede, relogio ou aleatorio, e afirmar verifica uma condição lógica ou inteira. Uma mensagem literal é opcional.

~~~text
blood test horario {
    prover relogio = 1234;
    afirmar(agora() == 1234, "relogio controlado");
}
~~~

Compile o exemplo programas/p/avancado/blood.lp com make p-elf FONTE=programas/p/avancado/blood.lp NOME=blood. Os testes executam antes de inicio(). As falhas impedem a execução de inicio() e retornam 1. Sem provedor, os serviços externos de teste retornam texto vazio ou zero. A escrita de arquivo simulada não modifica BRFS. Os provedores são descartados ao final de cada teste.

O comando make testar-p-elf verifica testes aprovados e reprovados, diagnóstico de prover fora do teste, ausência de escrita e recuperação da memória em QEMU.


## 65 | Entrada de aplicativos nativos e da LinguagemP

O terminal tem um campo APP> quando um aplicativo solicita uma linha de entrada. O PID do solicitante aparece na mensagem. Enter envia, Esc ou Ctrl+C cancela, Ctrl+U limpa o campo. A entrada não é adicionada ao histórico do shell nem ao log serial pelo kernel. Outras janelas continuam utilizáveis; suas teclas não são entregues ao aplicativo. Fechar o terminal cancela a solicitação.

Na LinguagemP ELF, ler(variavel) aceita cadeia, inteiro ou real mutável. Cadeias têm até 255 bytes e os valores numéricos são validados. Para refinamentos, leia um temporário e atribua o resultado à variável refinada. O cancelamento termina o programa com retorno 130. O kernel valida os endereços de usuário e descarta a sessão se o processo for encerrado.

ABI 73 abre uma sessão exclusiva, 74 lê o resultado, 75 libera a sessão; não há ponteiros de usuário retidos durante a espera. ABI antiga permanece intacta. make testar-p-entrada executa o exemplo real em QEMU.


## 66 | Abas múltiplas do Furya Code

Até três documentos abertos ao mesmo tempo, com buffers separados de até 64 KiB e histórico de 128 edições por documento. Limite de gravação conforme a versão do BRFS.

- Ctrl+Tab: próxima aba.
- Clique no título: ativa o documento. Um ponto verde indica alterações pendentes, inclusive nas abas inativas.
- Ctrl+W ou x na aba salva: fecha. Uma aba alterada não é descartada; salve primeiro.
- F6: recarrega somente se o documento estiver salvo. F7 executa P da aba atual após salvar.
- Com três abas ocupadas, a abertura de outro arquivo reutiliza uma aba salva. Se todas estiverem alteradas, o editor recusa a abertura.
- Renomear/mover arquivo em uso atualiza o caminho da aba. Para excluir um documento aberto, feche a aba. A memória do buffer é liberada ao fechar.

Teste make testar-ide verifica edição e desfazer em documentos diferentes, alternância, proteção contra perda de alterações, busca, execução de P e gravação BRFS. Não é necessário instalar VS Code ou Electron.


## 67 | Scripts, curingas e formatação BRSH

Crie um arquivo de texto .brsh no Furya Code. O comando RODAR-SCRIPT, também FONTE ou SCRIPT, copia o conteúdo antes de executar (snapshot), valida sintaxe e limites, e executa uma linha por rodada do sistema. São até 8192 bytes, 128 linhas, 159 bytes por linha e nove argumentos. Linhas iniciadas por # e comentários após espaço são ignorados fora de aspas.

~~~text
# exemplo: /mensagem.brsh
IMPRIMIR "Olá $1, argumentos: $#"
VARIAVEIS RESULTADO=ok
IMPRIMIR $RESULTADO
SAIR 0
~~~

~~~sh
RODAR-SCRIPT /mensagem.brsh Pedro
RODAR-SCRIPT --CONTINUAR /mensagem.brsh Pedro
~~~

$0 é o caminho do script, $1 a $9 são argumentos, $# é a quantidade, $? é o status anterior. O script usa as variáveis e pasta atual do BRSH. Por padrão para ao final da linha se o status é diferente de zero; --CONTINUAR ignora essa interrupção. SAIR encerra o script sem ocultar o terminal. LER pode pedir uma linha; Ctrl+C/Esc cancela o script com status 130. Chamadas assíncronas usam AGUARDAR quando se deseja esperar pelo resultado do processo. Scripts aninhados não são permitidos.

Curingas * (zero ou mais caracteres) e ? (um caractere) expandem o último componente de um caminho em comandos PT-BR de arquivos, IMPRIMIR e RODAR-SCRIPT. A ordem é lexicográfica, arquivos ocultos exigem ponto inicial, aspas/escapes protegem curingas, não há expansão de curingas vindos de variáveis. Sem correspondência ou excesso de 20 argumentos/512 bytes gera erro. Redirecionamentos não aceitam curingas. Comandos legados como HTTP recebem a linha original. Remover, mover e copiar continuam exigindo os argumentos especificados; nenhuma remoção em lote implícita.

~~~sh
IMPRIMIR *.txt
IMPRIMIR /notas/?.txt
LER-ARQUIVO /notas/*.txt | CONTAR LINHAS
IMPRIMIR '*.txt'
~~~

IMPRIMIR --FORMATO aceita %S cadeia, %D inteiro com sinal, %U inteiro sem sinal, %O octal, %X hexadecimal, %F decimal fixo, %E notação científica, %G decimal compacto, %% porcentagem. Largura até 511 e precisão até 64, saída total até 511 bytes. Aceita alinhamento à esquerda, zero, sinal, prefixos # e arredondamento decimal por dígitos (meio afastado de zero, sem FPU do kernel), ponto ou vírgula na entrada e ponto decimal na saída. Não combina --FORMATO com -E ou --SEPARADOR. Valores ausentes, inválidos ou excedentes não geram saída parcial.

~~~sh
IMPRIMIR --FORMATO "NOME: %S; IDADE: %D; NOTA: %.2F" ANA 27 9.5
IMPRIMIR --FORMATO "%-8S %+08D %#X %.2E" P 42 255 999.5
~~~

make testar-shell-scripts valida scripts reais, snapshot, argumentos, status, entrada, comentário, falha/cancelamento, expansão e formatação. make testar-shell-pt e make testar-shell-fluxos validam compatibilidade.


## 68 | Diagnósticos e sugestões do Furya Code

Ctrl+J verifica o documento .lp atual com o compilador da VM nativa, sem salvar ou executar. O painel PROBLEMAS apresenta o primeiro diagnóstico real, linha e coluna, destaca a linha e leva o cursor ao erro. Esc fecha o painel. Edições invalidam o diagnóstico anterior; Ctrl+J verifica novamente. Cada aba preserva seu diagnóstico de forma independente.

F7 mantém o fluxo de salvar, compilar e executar no terminal. Quando há falha de compilação, o diagnóstico também fica guardado na aba; F2 retorna ao editor e ao local do erro. Os recursos exclusivos do frontend ELF hosted devem ser compilados com make p-elf; o verificador gráfico atualmente valida a VM nativa.

Ctrl+Espaço abre sugestões de palavras da LinguagemP nativa e identificadores do documento, filtrados pelo prefixo no cursor. Use setas e Enter/Tab para completar a palavra, Esc para fechar. As sugestões não dependem de internet, serviços externos ou execução. Posicione o cursor no fim de um identificador; comentários e literais não são alvo de sugestões. Os caracteres inseridos participam de desfazer/refazer.

make testar-ide-diagnosticos verifica sugestão de variável, compilação de documento ainda não salvo, erro real em linha e coluna, execução e recuperação do compilador. Capturas em build/diagnostico.


## 69 | Requisitar páginas com LinguagemP

O runtime ELF32 oferece requisitar(url) usando o mesmo socket protegido e o mesmo parser/validador de URL e HTTP do Furya Web. A declaração de efeito rede é obrigatória nas funções que requisitam páginas.

~~~text
funcao cadeia consultar(cadeia url) efeitos rede {
    retorne requisitar(url);
}
inicio() {
    cadeia resposta = consultar("/");
    exibir(resposta);
    retorne 0;
}
~~~

Compile programas/p/avancado/rede.lp com make p-elf FONTE=programas/p/avancado/rede.lp NOME=rede e inicie make executar REDE=1 APP=build/linguagem-p/rede.elf. No Furya com BRFS3, IMPORTAR e EXECUTAR /apps/rede.elf. REDE=1 é laboratório isolado. REDE=2 permite HTTP e HTTPS públicos via gateway verificado no host; REDE=0 não tem placa virtual. Não use credenciais ou dados privados. Não há TLS nativo no guest.

A API de socket aceita pedido de 1 a 512 bytes e leitura de 1 a 256 bytes, com validação de endereços e posse. Apenas um socket por vez. A resposta deve ser HTTP de texto/HTML com tamanho explícito, até 32 KiB. O corpo é devolvido como cadeia bruta, sem execução de código. Erros, respostas não 2xx, truncamento e rede indisponível retornam cadeia vazia e diagnóstico. Redirecionamentos locais até três saltos; gateway controla destinos públicos. Blood tests continuam usando provedores simulados, sem rede real.

make testar-p-rede executa laboratório, resposta em segmentos, redirecionamento, 404, bloqueio público em REDE=1 e offline. make testar-p-rede-publica faz adicionalmente GET a example.com via HTTPS em REDE=2.


## 70 | Ownership local da LinguagemP

O frontend ELF incorporado aceita mover e emprestar como inicializadores diretos de variáveis escalares locais. Emprestar é uma leitura protegida por escopo; mover torna a origem inválida após a transferência. O runtime continua usando coleta de lixo.

~~~text
inicio() {
    cadeia origem = "Furya";
    {
        cadeia leitura = emprestar origem;
        exibir(leitura);
    }
    cadeia destino = mover origem;
    juntar(destino, " OS");
    exibir(destino);
}
~~~

OWN001: uso após mover. OWN002: mutação da origem emprestada ou alias. OWN003: mover com empréstimo ativo. OWN004: escape do alias (retorno, cópia direta, passagem a função de usuário). OWN005: operação fora do subconjunto; mover exige origem no mesmo escopo. OWN006: endereço previamente exposto ou tentativa de exposição após a operação.

Este subconjunto não equivale a ownership geral de ponteiros e registros. Ele suporta inteiro, real, lógico e cadeia locais, preserva a análise de escopos e distingue variáveis homônimas; os ponteiros legados ainda exigem evolução de segurança. make testar-p-ownership demonstra transferência e empréstimo em QEMU e rejeita onze casos inválidos.


## 71 | Modelos finitos e verificação de invariantes

O frontend original incorporado permite descrever um sistema como um grafo de estados. Declare os estados primeiro, informe inicio, transicoes e pelo menos uma invariante; verificar aplica a busca em largura (BFS) no compilador.

~~~text
modelo catraca {
    estado trancada;
    estado liberada;
    estado erro;
    inicio trancada;
    transicao trancada -> liberada;
    transicao liberada -> trancada;
    transicao liberada -> erro quando falso;
    invariante estado != erro;
}
verificar catraca;
~~~

A propriedade é avaliada em todos os estados alcançáveis a partir do inicial. As expressões aceitam estado == nome, estado != nome, verdadeiro, falso, nao, e, ou e parênteses. quando é uma guarda avaliada no estado de origem. São até oito modelos, 64 estados e 256 transições por modelo. Sem inicio() de programa, um arquivo que contém modelos verificados também gera ELF.

Se um estado alcançável viola uma invariante, o compilador recusa o executável (MODV001) e mostra o caminho mais curto até o problema, por exemplo trancada -> liberada -> erro. Estruturas incorretas produzem MODV002. A execução ELF mostra o relatório da verificação feita na compilação. Não prova que um programa arbitrário implementa o modelo, nem verifica propriedades de vivacidade ou concorrência.

make testar-p-modelos valida invariantes, guardas, contraexemplo mínimo, limites e relatório no Furya. O exemplo modelo.lp pode ser compilado com make p-elf FONTE=programas/p/avancado/modelo.lp NOME=modelo.


## 72 | Trabalhos, espera de processos e status BRSH

EXECUTAR conserva a linha de argumentos de aplicativos nativos. EXECUTAR-APP usa os argumentos do lexer, com expansão de variáveis, e inicia arquivo P, BRX, ELF ou PE. Ambos atualizam $! com o identificador do último trabalho iniciado: P:pid para a VM P, N:pid para aplicativos nativos. NATIVO também atualiza o último trabalho iniciado. A execução de programas é assíncrona.

~~~sh
NATIVO ola; AGUARDAR $! && IMPRIMIR concluido
EXECUTAR-APP /teste.lp; AGUARDAR $! || IMPRIMIR erro-$?
AGUARDAR N:100
TRABALHOS
~~~

AGUARDAR sem argumento usa o último trabalho do shell. Também aceita PID numérico se não houver ambiguidade entre os dois espaços de PID. A espera é cooperativa: outras janelas, drivers, rede e processos continuam. Se a aplicação solicita entrada, o campo APP> permanece disponível. Ctrl+C ou Esc cancela só a espera com status 130, sem matar o processo (se APP> estiver ativo, o cancelamento de entrada tem prioridade). Use ENCERRAR para processos nativos e PARAR para a VM P quando desejar encerrá-los.

O retorno do processo é refletido em $? (0 a 255; falha externa ou fora dessa faixa = 1; processo parado = 130). O registro do processo precisa ainda existir; slots antigos podem ser reutilizados. Uma sequência com AGUARDAR ou LER suspende o restante da linha e retoma após a espera ou entrada, com &&/|| avaliados sobre o status efetivo. Scripts também respeitam a espera. Não há ainda pipelines de processos assíncronos. A herança de variáveis EXPORTAR está descrita no capítulo 73.

make testar-shell-trabalhos valida retorno P=7, nativo=0, falha nativa, condicionais, LER, scripts, troca de janelas e cancelamento sem matar o processo.


## 73 | Ambiente privado dos processos e LinguagemP

VARIAVEIS define variáveis do BRSH; EXPORTAR marca as variáveis que novos processos devem herdar. EXPORTAR sem argumentos lista somente o ambiente exportado, com HOME, PWD e OLDPWD virtuais. REMOVER-VARIAVEL remove do shell. O ambiente do computador que hospeda o QEMU nunca é importado.

~~~sh
VARIAVEIS MODO=teste
EXPORTAR MODO
EXPORTAR TITULO="Furya OS"
EXECUTAR-APP /apps/app.elf
~~~

Cada EXECUTAR, EXECUTAR-APP ou NATIVO copia seu próprio ambiente no lançamento. Filhos nativos recebem a cópia do pai. Alterações no BRSH depois do lançamento não afetam instâncias anteriores; novos processos recebem o novo valor. O Furya Code (F7) e a VM P também usam a cópia do shell. São 24 variáveis do shell e três caminhos virtuais, nomes até 31 bytes e valores até 95. A cópia é descartada ao encerrar o processo.

ABI 76 (sistema_ambiente): consulta nome, buffer e tamanho. Com capacidade zero retorna comprimento; valor vazio tem comprimento zero, ausente retorna -2, nome/capacidade inválidos -22, buffer pequeno -34, endereço inválido -14. Em PE, a ABI direta está disponível; ainda não há GetEnvironmentVariableA na camada Win32.

Na LinguagemP VM e ELF, ambiente("MODO") devolve uma cadeia com a variável herdada ou cadeia vazia se ausente. Não usa variáveis do Linux hospedeiro.

~~~text
inicio() {
    exibir(ambiente("MODO"));
    retorne 0;
}
~~~

make testar-ambiente comprova variáveis exportadas e ocultas, snapshot do pai, herança pelo filho, novo processo com valor alterado, validação dos ponteiros de usuário, VM/ELF P e F7. Não use segredos reais neste sistema experimental.


## 74 | Entrada na VM nativa da LinguagemP

A LinguagemP compilada diretamente no Furya Code agora aceita ler(variavel) para cadeias, inteiros e lógicos escalares. Não exige GCC, frontend hosted ou ELF externo.

~~~text
inicio() {
    cadeia nome;
    inteiro idade;
    logico ativo;
    exibir("Nome: ");
    ler(nome);
    exibir("Idade: ");
    ler(idade);
    exibir("Ativo: ");
    ler(ativo);
    exibir(nome);
    exibir(idade);
    exibir(ativo);
    retorne 0;
}
~~~

O programa P solicita uma linha ao mesmo console protegido dos aplicativos nativos, com identificação de PID e campo APP>. O interpretador suspende a instrução enquanto aguarda, sem consumir passos da VM. Cadeias têm até 255 bytes; inteiros são validados no intervalo de 32 bits com sinal; lógico aceita verdadeiro/falso ou 1/0. Entrada inválida pede nova tentativa. Esc/Ctrl+C cancela com status 130. O teclado das outras janelas não é entregue ao processo.

O console tem uma única sessão ativa independente do tipo de processo. Dois programas P que pedem entrada são atendidos cooperativamente, sem misturar dados. Nenhuma linha digitada é adicionada ao histórico ou log serial pelo console. Constantes e vetores/matrizes como um todo não podem ser destinos de ler; elementos indexados podem (capítulo 75). A leitura de real continua disponível no runtime ELF, não na VM nativa atual.

make testar-p-vm-entrada verifica texto, inteiro mínimo, lógico, foco, cancelamento, espera BRSH e dois programas concorrentes. A ABI 73–75 de aplicativos ELF permanece compatível.


## 75 | Matrizes e vetores tipados na VM P

O compilador nativo do Furya Code aceita vetores com uma dimensão e matrizes com duas dimensões. Cada elemento pode ser inteiro, cadeia ou lógico. As dimensões são inteiros constantes positivos; o limite por quadro de função permanece 64 células, incluindo todas as variáveis. Os índices começam em zero e linha/coluna são validadas separadamente, antes de ler ou gravar.

~~~text
inicio() {
    inteiro matriz[2][3];
    cadeia nomes[2][2];
    logico ativo[2];
    matriz[0][1] = 19;
    matriz[1][2] = 23;
    nomes[0][0] = "Furya";
    nomes[1][1] = " OS";
    ativo[1] = 7;
    exibir(nomes[0][0] + nomes[1][1]);
    exibir(matriz[0][1] + matriz[1][2]);
    exibir(ativo[1]);
}
~~~

EXEMPLO matrizes abre a versão pronta no editor. Pressione F7. Elementos de cadeias participam da coleta de lixo da VM e lógicos são normalizados. ler(matriz[1][2]) ou ler(vetor[0]) solicita entrada para um único elemento válido; índice inválido falha antes de capturar o teclado. Inicialização de conjunto, mais de duas dimensões e constantes vetoriais não são suportadas; atribua elemento por elemento.

make testar-p-matrizes comprova matriz tipada, concatenação, coleta de lixo, limites e entrada de elemento no QEMU.


## 76 | Registros escalares na VM P

Defina registros antes das funções e inicio(). Cada tipo contém até 16 campos de inteiro, cadeia ou lógico, sem ponteiros. A VM suporta até oito tipos de registros por programa; cada campo usa uma das 64 células do quadro local. Uma declaração cria uma instância independente, com campos inicializados em zero, cadeia vazia ou falso.

~~~text
registro Pessoa {
    cadeia nome;
    inteiro idade;
    logico ativo;
}
inicio() {
    Pessoa p;
    Pessoa outra;
    p.nome = "Pedro";
    p.idade = 37;
    p.idade++;
    p.ativo = verdadeiro;
    outra.nome = "Furya";
    exibir(p.nome);
    exibir(p.idade);
    exibir(outra.nome);
}
~~~

EXEMPLO registros abre um programa pronto no Furya Code. O ponto acessa um campo conhecido, cuja posição e tipo são resolvidos no compilador; a VM não usa ponteiros C para registros. Expressões, atribuições, concatenação, incrementos e ler(p.nome) operam sobre o campo escalar. Cadeias em campos são preservadas pela coleta de lixo. Registros locais em funções têm instâncias separadas.

Campos inexistentes ou repetidos, incompatibilidade de tipo e acesso ao registro inteiro como valor são rejeitados. Registros aninhados e matrizes de registros são descritos no capítulo 99. A VM aceita passagem/retorno de registros por valor (capítulo 107), mas não ponteiros; o frontend ELF oferece recursos mais amplos.

make testar-p-registros verifica os campos, instâncias, coleta, entrada e recuperação após diagnóstico de compilação, no host e QEMU.


## 77 | Módulos BRFS no compilador P nativo

Divida um programa P em fontes .lp. Crie e salve uma biblioteca com funções ou registros no Furya Code, por exemplo matematica.lp:

~~~text
funcao inteiro dobro(inteiro n) {
    retorne n * 2;
}
~~~

Na mesma pasta, crie principal.lp:

~~~text
usar "matematica.lp";
inicio() {
    exibir(dobro(21));
    retorne 0;
}
~~~

Pressione Ctrl+J para verificar ou F7 para executar diretamente; o resultado é 42. O fonte principal pode estar alterado e não salvo; bibliotecas são lidas do BRFS. Importações devem anteceder declarações e podem ter ponto e vírgula. Bibliotecas podem importar outras bibliotecas; cada fonte é resolvida e compilada uma vez, antes de quem a utiliza. O arquivo principal deve ter inicio(); os demais só declaram funções e registros.

Os caminhos são relativos à pasta do fonte que importa e devem estar contidos na árvore do programa principal. O compilador recusa caminhos absolutos, segmentos .., ciclos, módulos ausentes e arquivos não textuais. Limite de oito fontes e 65535 bytes ao todo, além dos limites normais de funções, registros e instruções da VM. Os nomes seguem um espaço compartilhado; duplicidades são rejeitadas. Não há importação do sistema hospedeiro.

Erros trazem arquivo, linha e coluna; o painel PROBLEMAS mostra o nome da biblioteca quando o diagnóstico vem de outro arquivo. Falhas de execução também indicam a unidade quando há módulos. make testar-p-modulos valida a compilação em memória e dependências reais em BRFS no QEMU.


## 78 | Arquivos privados de texto na VM P

Programas da VM podem persistir texto no BRFS sem acessar o disco do computador hospedeiro. No editor, crie e salve /diario.lp:

~~~text
inicio() {
    se (arquivo_existe("nota.txt")) {
        exibir(ler_arquivo("nota.txt"));
    } senao {
        escrever_arquivo("nota.txt", "Meu primeiro diário.");
    }
    retorne 0;
}
~~~

Na primeira execução, F7 grava a nota. Na próxima, mesmo após reiniciar a VM, exibe o conteúdo. A identidade é o caminho canônico completo do programa principal: /diario.lp usa /dados-p/diario.lp/nota.txt. Bibliotecas importadas usam a identidade do principal, não a sua própria. Outro programa não consegue ler a nota por estas funções. O terminal administrativo do Furya pode inspecioná-la com VER /dados-p/diario.lp/nota.txt; isto não é isolamento multiusuário do volume.

O nome de dados deve ser simples, até 31 caracteres de letras ASCII, números, hífen, sublinhado ou ponto interno não consecutivo. O caminho total no BRFS deve caber em 63 bytes. A VM armazena até 511 bytes de texto por arquivo. Caminhos absolutos, travessias, fontes P, executáveis e conteúdo binário são recusados. O BRFS confirma gravações e conserva o conteúdo anterior se a gravação falhar. ler_arquivo exige um arquivo existente; arquivo_existe consulta antes de ler. A falha de acesso encerra o programa com diagnóstico, sem afetar o sistema.

As funções são nativas da VM e não requerem GCC. make testar-p-arquivos demonstra a persistência após reiniciar, separação de programas, módulo, sobrescrita e tentativas inválidas no QEMU.


## 79 | Reais decimais e matemática na VM P

A VM oferece o tipo real decimal de quatro casas, com intervalo de -214748.3648 a 214748.3647. O valor é armazenado como inteiro escalado; o kernel não executa ponto flutuante do usuário. A variante ELF do frontend original usa reais x87 e tem outra faixa e precisão.

~~~text
funcao real total(real preco, inteiro qtd) {
    retorne preco * qtd;
}
inicio() {
    real preco = 7.25;
    real resultado = total(preco, 6);
    exibir(resultado);
    exibir(raiz(2.25));
    exibir(arredondar(resultado));
}
~~~

EXEMPLO reais abre o exemplo no Furya Code; F7 imprime total 43.5, raiz 1.5 e arredondamento 44. Reais funcionam em campos de registro, variáveis, constantes, vetores, matrizes, parâmetros e retorno. Atribuição e chamada aceitam promoção de inteiro para real dentro dos limites. Operações +, -, *, /, comparações mistas e compostas escalares são suportadas; o resto % exige inteiros. Multiplicação e divisão truncam excedentes de precisão para zero; arredondar() arredonda para o inteiro mais próximo, afastando empates de zero. raiz() aceita não negativos, potencia() aceita expoente inteiro de -31 a 31 e real_para_cadeia() produz texto decimal conciso. Excesso de faixa, divisão por zero, raiz negativa e literal com mais de quatro casas são rejeitados.

ler(x) aceita real com ponto ou vírgula no console APP>, com nova tentativa se o valor for inválido. Em código use ponto decimal. make testar-p-reais valida 10000 pares de operações com referência inteira, tipos e execução real no QEMU, incluindo entrada, limites e recuperação.


## 80 | Abas independentes no Furya Web

Ctrl+T abre uma aba vazia (até três), Ctrl+Tab alterna e Ctrl+W fecha a aba atual. Também é possível clicar no título, no x ou no + da faixa de abas. Cada aba mantém o documento, endereço, histórico (até 16 visitas), rolagem e seleção de link próprios. Ao fechar a última aba, uma nova aba vazia é mantida.

Ctrl+L (ou F6) seleciona o endereço. Um domínio simples como example.com é interpretado como HTTPS em entrada direta; links relativos de páginas continuam sendo resolvidos pelo endereço da aba. Ctrl+R ou F5 recarrega a página; Backspace retorna pelo histórico daquela aba. F7 mantém o painel de favoritos do perfil, compartilhado entre abas.

A pilha TCP oferece um transporte web por vez: uma transferência pode continuar em segundo plano enquanto você consulta outra página já recebida; ao iniciar outra navegação, a transferência anterior é interrompida e a aba anterior mostra uma mensagem para retomar com F5. No REDE=1 os domínios públicos continuam bloqueados; REDE=2 permite o gateway público opt-in e TLS verificado no host. Não há JavaScript, autenticação moderna ou TLS nativo. Nenhum histórico de abas é gravado no volume.

make testar-web-abas comprova três documentos, históricos, transferência em segundo plano, atalhos, cliques e bloqueio de acesso público no laboratório.


## 81 | Imagens reais no Furya Web

Com REDE=1, abra F11, Ctrl+L, digite /galeria e Enter. O HTML apresenta a legenda da imagem e um link; selecione com Tab e Enter ou clique. O sistema recebe um PPM binário por HTTP/TCP e decodifica os pixels com o mesmo decodificador seguro de imagens do Furya. A imagem permanece na aba ao alternar; Backspace volta à galeria. Uma imagem inválida é recusada sem congelar o sistema.

O navegador aceita imagens PPM P6 e BMP sem compressão até os limites de 32 KiB da resposta, 8960 pixels do navegador e dimensões máximas do decodificador. Elementos img do HTML são exibidos com legenda alt e link, nunca baixados automaticamente; uma imagem dentro de um link preserva o destino do link. Isto evita pedidos externos inesperados de rastreadores e não executa SVG ou JavaScript.

No REDE=2, o gateway opt-in pode receber PNG, JPEG, WebP, GIF e BMP públicos, validar o destino e TLS no host e converter o primeiro quadro para PPM de até 112 x 80 pixels. Essa conversão opcional requer Pillow no host; sem ele, imagens públicas são recusadas, mas texto e imagens de laboratório continuam funcionando. O limite original é 1 MiB, até 2048 pixels por dimensão e quatro milhões de pixels; metadados e animação não são enviados à VM. O Furya não armazena nem interpreta o original comprimido. Por exemplo, https://httpbin.org/image/png foi recebido e exibido em QEMU com TLS validado no gateway.

requisitar() da LinguagemP continua aceitando somente texto, não corpos de imagem. make testar-web-imagens verifica o laboratório; make testar-web-imagens-publicas inclui o endpoint HTTPS público opt-in. Não é suporte a toda a web moderna.


## 82 | Localizar texto no Furya Web

Ctrl+F abre a busca local da aba. Digite uma palavra ou expressão curta. O navegador conta ocorrências nas linhas renderizadas, destaca a linha e o trecho, e rola até a ocorrência atual. Enter, seta para baixo ou o botão > avança; seta para cima ou < retrocede. Após o último resultado, volta ao primeiro. Esc fecha a busca.

A comparação ignora maiúsculas e minúsculas ASCII; acentos são comparados como grafemas UTF-8 registrados. A busca ocorre nas linhas renderizadas, não em scripts ou estilos descartados, e não atravessa a quebra de uma linha. O estado de busca permanece na aba enquanto você consulta outra aba e é limpo ao navegar para outro documento. Nenhuma consulta é enviada à rede.

Com REDE=1, abra /grande, Ctrl+F e busque linha. O documento de laboratório tem 200 ocorrências. make testar-web-busca comprova contagem, navegação circular, ausência de resultado, abas e nenhuma requisição de rede causada pela busca.


## 83 | Seleção, área de transferência e histórico no Furya Code

Selecione texto com Shift + setas, Shift + Home/End, Ctrl+A (documento inteiro) ou arrastando o mouse na área de texto. A seleção aparece com realce e contagem de bytes na barra de estado. Uma seta sem Shift encerra a seleção; Esc a limpa.

- Ctrl+C copia; Ctrl+X recorta; Ctrl+V cola, inclusive em outra aba. Se houver seleção, a colagem ou a digitação substitui o trecho inteiro.
- Ctrl+Z desfaz a operação inteira de corte, colagem, substituição ou Tab; Ctrl+Y refaz, desde que não haja edição nova. A conclusão de código também é uma operação.
- A área de transferência é interna ao Furya (até 8192 bytes), não acessa o clipboard do host. O histórico de cada aba suporta até 128 operações e 16384 bytes de alterações; operações antigas completas são descartadas ao atingir o limite. Se uma alteração de bloco ultrapassar esse limite, o editor recusa e preserva o texto.
- Salvar usa F5/Ctrl+S; F7 salva e executa P. O estado alterado e o histórico permanecem separados em cada aba.

make testar-ide-selecao comprova seleção por teclado e arraste, cópia entre abas, desfazer/refazer de bloco e trecho de 512 bytes salvo em BRFS.


## 84 | Recuo automático e ir para linha no Furya Code

Na edição de código .lp, Enter mantém o recuo da linha atual e acrescenta quatro espaços depois de uma chave de abertura. Ao digitar uma chave de fechamento no começo de uma linha recuada, reduz quatro espaços. Enter entre {} abre a linha interna e posiciona o cursor nela. Ctrl+I alterna o recuo automático P; arquivos de texto comuns não recebem esse recuo automático.

Tab sem seleção insere espaços até a próxima coluna múltipla de quatro. Com seleção, Tab recua as linhas selecionadas; Shift+Tab reduz até quatro espaços de suas margens, ou reduz a margem da linha atual sem seleção. Um recuo de bloco é uma única alteração no histórico: Ctrl+Z desfaz todo o bloco, Ctrl+Y refaz.

Ctrl+G abre Ir para linha, digite o número da linha de fonte a partir de 1 e pressione Enter. Linhas quebradas visualmente não alteram a numeração. Esc fecha o campo e um número fora do documento não muda a posição do cursor.

make testar-ide-recuo comprova código P digitado com recuo, execução, ir para linha, blocos com undo/redo, Enter antes de uma chave de fechamento e toggle.


## 85 | Efeitos e relógio na VM LinguagemP

Uma função P pode declarar seus efeitos:

~~~text
funcao inteiro pausa() efeitos relogio, hardware {
    inteiro inicio_tempo = agora();
    esperar(100);
    retorne agora() - inicio_tempo;
}
inicio() {
    exibir(pausa());
}
~~~

O compilador calcula efeitos das instruções e segue as chamadas até o ponto fixo, inclusive módulos, chamadas futuras e recursão. Se uma função anotada usa um efeito não declarado, EFX001 identifica a função e o arquivo; EFX002 indica nome desconhecido ou repetido. Os nomes são io (exibir/ler), fs (arquivos), rede, relogio, hardware e aleatorio. Declarações de chamadas também são propagadas conservadoramente. A extensão nativa efeitos nenhum exige uma função pura. Funções antigas sem anotação continuam aceitas por compatibilidade; seus efeitos reais ainda são inferidos e conferidos em chamadores anotados. Isso não significa que todos os efeitos do frontend original já tenham provedores nativos.

agora() retorna os milissegundos do relógio monotônico virtual (pulsos de 10 ms, representação inteira de 32 bits). esperar(ms) aceita 0 a 600000 e cede ao escalonador, sem consumir passos da VM enquanto dorme; outras janelas e o terminal continuam responsivos. A função requer relogio e hardware conforme o frontend original. aleatorio() retorna um inteiro não negativo pseudoaleatório por processo, não serve para senhas ou criptografia.

make testar-p-efeitos valida cadeia transitiva, módulos, recursão, erros e espera cooperativa. A VM QEMU comprova intervalo de 3 s, terminal ativo durante a espera e recuperação após um diagnóstico.


## 86 | HTTP/HTTPS na VM LinguagemP

A LinguagemP executada diretamente no Furya Code agora tem serviço HTTP cooperativo:

~~~text
funcao cadeia consultar(cadeia url) efeitos rede {
    retorne requisitar(url);
}
inicio() {
    exibir(consultar("/"));
    exibir(tamanho_texto(requisitar_trecho("/longo")));
}
~~~

Em REDE=1, execute o exemplo no editor para receber o texto do laboratório e 511 bytes do documento longo. Em REDE=2, um endereço público como https://httpbin.org/robots.txt usa o gateway opt-in, com TLS e IP validados no host. A VM não dispõe de DNS/TLS públicos nativos nem sockets arbitrários; GET segue o mesmo validador de URL e HTTP do Furya Web, sem credenciais/cookies/esquemas não HTTP/hosts privados.

requisitar exige uma resposta de texto completa que caiba em 511 bytes; requisitar_trecho é uma extensão nativa que devolve o prefixo com aviso explícito se a resposta for maior. Imagens e binário são recusados. Se houver erro, a função devolve cadeia vazia e imprime o código: -75 (limite), -403 (acesso externo bloqueado), -100 (rede indisponível), -16 (transporte ocupado). São até três redirecionamentos locais, 32 KiB de resposta e prazo total de 15 s; cada programa possui o pedido pelo PID. O único socket compartilhado com navegador e ELF não pode ser usado por outro processo enquanto ocupado. PARAR libera a conexão; a VM não consome passos enquanto aguarda.

make testar-p-vm-rede confirma GET real, prefixo, limites, redirecionamento, concorrência, cancelamento e modo offline. make testar-p-vm-rede-publica inclui teste HTTPS público da cadeia.


## 87 | Escolha, caso e padrão na VM P

~~~text
inicio() {
    inteiro opcao=2;
    escolha(opcao) {
        caso 1: exibir("um");
        caso 2: exibir("dois");
        padrao: exibir("outro");
    }
}
~~~

EXEMPLO escolha abre o exemplo nativo no Furya Code; Ctrl+J verifica e F7 executa. O seletor inteiro ou lógico é avaliado uma vez. Cada caso é um literal inteiro assinado ou lógico, sem duplicatas; padrao é opcional e deve ficar por último. Até 32 casos por escolha. O ramo selecionado executa seus comandos e sai implicitamente da escolha, sem passagem automática para o próximo ramo. Variáveis locais de um caso não vazam aos demais. pare termina a construção mais interna (escolha ou laço), enquanto continue procura o laço externo mais próximo e não continua a escolha.

make testar-p-escolha comprova casos, padrão, negação, aninhamento, escopos, pare, continue externo, erros de duplicidade e execução nativa. Expressões constantes não literais em caso ainda não são aceitas pela VM.


## 88 | Refinamentos de intervalo na VM P

~~~text
funcao inteiro obter() {
    retorne 7;
}
inicio() {
    inteiro{1..12} mes = obter();
    real{0.0..10.0} nota = 8.5;
    exibir(mes);
    exibir(nota);
}
~~~

Os limites são inclusivos e literais do tipo numérico. O refinamento inteiro/real exige inicializador e variável escalar local, podendo ser constante. O compilador rejeita intervalos invertidos, literais que comprovadamente violam a faixa e usos inválidos; toda inicialização e atribuição simples é guardada em execução, inclusive resultados de funções. Uma violação dinâmica encerra apenas o programa com REF001 e localização, antes de gravar o valor inválido. A VM admite até 32 refinamentos por programa.

Use um temporário sem refinamento para ler do console e depois atribua ao destino refinado. Atribuições compostas, incremento direto, contador de para refinado e matrizes de refinamento são recusados para não contornar a guarda. Assinaturas refinadas, campos de registro refinados, análise estática geral de intervalos e refinamentos de ponteiro ainda não estão disponíveis na VM; o frontend original ELF possui recursos diferentes.

EXEMPLO refinamento abre a demonstração. make testar-p-refinamento comprova literais, tipos, guardas de valor dinâmico, diagnóstico e recuperação.


## 89 | Blood tests na VM nativa LinguagemP

~~~text
blood test soma {
    afirmar(20 + 22 == 42, "soma correta");
}
blood test arquivo_ficticio {
    prover fs = "conteudo ficticio";
    afirmar(ler_arquivo("nota.txt") == "conteudo ficticio");
}
inicio() {
    exibir("P APOS TESTES");
}
~~~

EXEMPLO testes abre a demonstração no Furya Code. Ctrl+J apenas verifica o programa; F7 compila, executa cada teste antes de inicio() e transfere o controle ao programa principal somente se todos passarem. Até oito testes no arquivo principal após registros e funções. Prover e afirmar só são aceitos em testes; afirmar recebe condição inteira/lógica e uma mensagem de cadeia opcional.

prover fs/rede recebe uma cadeia, relogio/aleatorio recebe um inteiro. Os serviços reais são substituídos apenas durante cada teste: FS não lê nem grava o volume, rede não abre socket, relógio/aleatório usam o valor fornecido ou zero, esperar não dorme, ambiente é vazio. Provedores são descartados entre testes e protegidos pela coleta de lixo enquanto ativos. Ler do console não abre entrada real: é uma falha do teste. Uma falha de afirmação ou de execução isolada marca o teste como falho; os testes restantes ainda são executados, e inicio() é bloqueado com retorno 1 caso haja falha. O limite geral de passos da VM continua valendo.

make testar-p-blood-vm comprova testes hospedados e QEMU sem rede, provedores limpos, nenhuma gravação real, nenhuma captura do console, falhas e execução apenas após sucesso.


## 90 | Posse local (ownership) na VM LinguagemP

~~~text
inicio() {
    cadeia origem = "Furya";
    {
        cadeia leitura = emprestar origem;
        exibir(leitura);
    }
    cadeia destino = mover origem;
    juntar(destino, " OS");
    exibir(destino);
}
~~~

EXEMPLO posse demonstra empréstimo e transferência na VM. mover e emprestar são permitidos somente em inicializador de escalar de tipo igual (inteiro, lógico, real ou cadeia), sem refinamento, registro, vetor ou ponteiro. mover exige origem mutável no mesmo escopo, sem empréstimos ativos; marca a origem indisponível e limpa sua célula. emprestar cria alias de leitura, que mantém a origem inacessível para mutação até sair do bloco. Blocos com chaves permitem sombreamento lexical; empréstimo se refere à variável original, não só ao nome.

O compilador recusa uso após mover, alteração da origem emprestada ou do alias, transferência entre escopos, empréstimo de alias e fuga por atribuição, retorno ou argumento de função do usuário. As regras de fuga são conservadoras; ponteiros e propriedade de objetos compostos ainda não fazem parte da VM. juntar(destino, origem) como comando altera uma cadeia escalar mutável, respeitando a posse; em expressão, juntar(a,b) continua produzindo uma cadeia nova, como nas versões anteriores. Cadeias são imutáveis abaixo da referência e coletadas pela VM.

make testar-p-ownership-vm comprova a fonte de ownership do frontend original executada diretamente no Furya, sombra e quatro diagnósticos; o teste hospedado cobre 12 recusas.

## 91 | Modelos finitos nativos da LinguagemP

EXEMPLO modelo abre a demonstração da catraca. A VM verifica estados, transições com guardas e invariantes por busca em largura antes de iniciar o programa. Em caso de violação, mostra o caminho mínimo até o estado inválido, como trancada -> liberada -> erro. Ctrl+J apresenta diagnósticos MODV001/MODV002. Limites: oito modelos, 64 estados e 256 transições por modelo, nomes de até 23 caracteres e até 32 níveis de expressão. É uma verificação de segurança de grafo finito, não uma prova de qualquer programa. make testar-p-modelos-vm executa a fonte original e exemplos válidos e inválidos.

## 92 | Vetor de registros na LinguagemP

~~~text
registro Pessoa {
    cadeia nome;
    inteiro idade;
}
inicio() {
    Pessoa grupo[2];
    grupo[0].nome = "Furya";
    grupo[0].idade = 42;
    exibir(grupo[0].nome);
    exibir(grupo[0].idade);
}
~~~

EXEMPLO regvetor demonstra vetores de registros planos em uma dimensão. A VM suporta membros escalares, leitura, atribuição simples e ler(grupo[i].campo). O limite é 64 células por vetor achatado; índices e multiplicação são verificados, cadeias coletadas pelo GC. Registros aninhados e matrizes de registros também são suportados (capítulo 99); passagem por valor é descrita no capítulo 107; atribuição composta indexada não é suportada. make testar-p-regvetor cobre os casos válidos e limites.

## 93 | Controle de fluxo do BRSH

~~~text
VARIAVEIS N=0
ENQUANTO TESTAR $N -LT 3
    IMPRIMIR $N
    CALCULAR N + 1
FIM-ENQUANTO
SE TESTAR $N -EQ 3
    IMPRIMIR Concluido
SENAO
    IMPRIMIR Inesperado
FIM-SE
~~~

SE/SENAO/FIM-SE e ENQUANTO/FIM-ENQUANTO funcionam em scripts. PARE e CONTINUE (ou CONTINUAR) controlam o laço mais próximo. TESTAR suporta -E/-F/-D (caminho), -Z/-N (cadeia), -V (variável), =/!=, -EQ/-NE/-LT/-LE/-GT/-GE (inteiros). CALCULAR VAR +|-|X|/|% inteiro preserva o estado de exportação e recusa estouro/divisão por zero. Condição usa estado zero como verdadeiro e outros como falso, inclusive trabalhos aguardados. O script verifica a estrutura antes de executar, com 16 níveis, 128 linhas e 4096 passos. make testar-shell-controle verifica estrutura, comparações, laços, continuação e limite.

## 94 | Substituição de texto no Furya Code

Ctrl+H abre/fecha o painel de localizar e substituir. Tab alterna os campos. Enter no campo de busca localiza a próxima ocorrência; Enter no campo de substituição troca a ocorrência atual. Ctrl+Enter substitui todas as ocorrências não sobrepostas. Esc fecha o painel. A operação inteira pode ser desfeita/refeita de uma vez; substituição vazia remove o texto. Busca distingue maiúsculas e minúsculas, não é regex. O limite da substituição global é 8192 bytes no trecho resultante, além da capacidade do volume, e 16 KiB no registro de desfazer; uma troca que exceda esses limites é recusada antes de alterar o conteúdo. Ctrl+S salva em BRFS. make testar-ide-troca comprova troca, desfazer/refazer, remoção e persistência.

## 95 | Argumentos dos programas P nativos

EXEMPLO argumentos abre um programa que lista o caminho e os argumentos de sua execução.

~~~text
EXECUTAR /exemplo-argumentos.lp "texto com espaços" segundo
VARIAVEIS nome=Pedro
EXECUTAR-APP /exemplo-argumentos.lp "$nome"
~~~

quantidade_argumentos() conta argumentos do usuário; argumento(0) é o caminho e argumento(1) até argumento(quantidade_argumentos()) são as cadeias recebidas. A execução do editor não recebe argumentos extras. EXECUTAR preserva o texto literal e interpreta aspas/escapes; EXECUTAR-APP usa os argumentos já expandidos pelo shell. São até nove argumentos de 95 bytes cada, inclusive vazios. Índice inválido interrompe o programa com diagnóstico. Cada processo tem sua cópia, não acessa argumentos de outros processos, e blood tests não recebem dados reais da linha de comando. Essas funções são extensões da VM nativa, não do frontend original hospedado. make testar-p-argumentos-vm verifica os dois modos, limites e recuperação.


## 96 | Abertura rápida do Furya Code

Ctrl+P lista arquivos editáveis de todo o BRFS, em ordem de caminho. Digite parte do nome ou caminho; setas escolhem, Enter ou clique abre, Esc cancela. Não cria arquivos ausentes nem lista executáveis/imagens. Se as três abas estiverem modificadas, abrir outro arquivo é recusado até salvar ou fechar uma aba. O filtro ignora caixa ASCII; os caminhos reais continuam sensíveis a caixa. make testar-ide-rapido verifica filtro, cancelamento e proteção contra perda de alterações.

## 97 | Consultas GET no Furya Web

Na página de teste /consulta, selecione [Consulta GET] com Tab e Enter ou mouse. Digite um termo público e Enter para enviar; Esc cancela e limpa a entrada. A consulta é codificada e enviada via GET pelo transporte HTTP existente. Aceita um campo text/search com nome simples, no máximo quatro formulários por página, endereço de ação inicialmente na mesma origem. Não envia automaticamente, não oferece POST, campos ocultos, senha, múltiplos campos, botão com valor nomeado, cookies, JavaScript ou autenticação. O campo possui 63 bytes e a URL continua limitada a 127 bytes (rota local 63). Não digite informações privadas em GET. make testar-web-form verifica consulta, cancelamento, codificação e resposta; testar-navegador testa parser e bloqueios.

## 98 | PATH virtual e execução por nome no BRSH

~~~text
IMPRIMIR $PATH
QUAL calculo
INSTALAR calculo
calculo
VARIAVEIS PATH=/bin:/apps
QUAL /bin/ola.lp
EXECUTAR-APP ola "argumento expandido"
~~~

PATH começa exportado com /apps, pode receber diretórios BRFS absolutos canônicos separados por dois-pontos. Caminhos relativos ou componentes vazios são recusados; PATH vazio ou removido desativa busca. Comandos internos sempre têm prioridade. Um comando nu pesquisa os diretórios na ordem configurada, por extensões .brx, .elf, .exe e .lp; aplicativos nativos continuam restritos à instalação em /apps, P pode morar em outro diretório. Caminhos explícitos como ./ola.lp funcionam mesmo sem PATH. EXECUTAR e EXECUTAR-APP mantêm compatibilidade com caminhos relativos explícitos, buscam PATH se o arquivo não existe e preservam os modos literal/expandido. QUAL mostra comando interno ou a rota exata de um executável, status 127 se ausente. AJUDA enumera executáveis disponíveis. Não consulta o PATH do Nobara. make testar-shell-path verifica os modos, prioridade, rejeições e herança.

## 99 | Estruturas aninhadas e matrizes de registros P

~~~text
registro Endereco { cadeia cidade; inteiro numero; }
registro Pessoa { Endereco casa; logico ativa; }
inicio() {
    Pessoa equipe[2][2];
    equipe[1][0].casa.cidade="Furya";
    equipe[1][0].casa.numero=42;
    exibir(equipe[1][0].casa.numero);
}
~~~

EXEMPLO estruturas abre o exemplo completo. Um campo pode conter um registro declarado anteriormente, com até oito tipos e dezesseis campos por registro; não há tipos recursivos nem referência à frente. O armazenamento é achatado em células escalares no quadro de 64 células. Cada eixo começa em zero e é validado antes de acessar o campo ou pedir entrada; um índice de coluna fora do limite nunca redireciona para outra linha. Campos cadeia participam do coletor de lixo. Acesso, atribuição simples e ler funcionam em campos escalares aninhados. Cópias de registros por valor são descritas no capítulo 102. Passagem e retorno de registros por valor são descritos no capítulo 107; sem campos de referência nem matrizes com três dimensões. make testar-p-estruturas comprova estrutura, coleta, limites e entrada real, além dos testes de registros e vetores anteriores.

## 100 | Paleta de comandos do Furya Code

Ctrl+Shift+P abre a paleta. Digite uma ação ou parte de um atalho, escolha com setas ou mouse e Enter executa o comando real do editor. Disponíveis: abrir arquivo, salvar, executar/verificar/depurar P, localizar/substituir, ir para linha, alternar recuo/explorador, sugestões, próxima/fechar aba, desfazer/refazer e selecionar tudo. A busca aceita nomes sem acentos; Esc fecha sem alteração. A paleta não ignora proteção de abas e usa os mesmos comandos do teclado. make testar-ide-paleta comprova salvar, verificar, executar e abrir.

## 101 | Completar comando e caminho por Tab

Tab completa comandos internos, aplicativos do PATH virtual e caminhos BRFS. Quando há mais de uma opção, completa apenas o prefixo comum; pressione Tab novamente para mostrar até doze sugestões e digite mais letras. Diretórios recebem uma barra final, arquivos/comandos completos recebem espaço. A conclusão só atua no fim de uma linha simples; não altera entrada em modo LER, palavras com aspas, escapes, variáveis, curingas ou operadores de fluxo. Nunca executa um comando automaticamente. make testar-shell-completar comprova comandos, caminhos, opções, executáveis PATH e preservação de aspas.


## 102 | Cópia por valor de registros P

~~~text
registro Dado { cadeia nome; inteiro valor; }
inicio() {
    Dado grupo[2];
    grupo[0].nome="Furya";
    grupo[0].valor=42;
    grupo[1]=grupo[0];
    grupo[0].valor=7;
    Dado copia=grupo[1];
    exibir(copia.valor);
}
~~~

EXEMPLO copia demonstra inicialização e atribuição de registros do mesmo tipo nominal, incluindo subregistros e elementos de vetores ou matrizes. A cópia é feita nas células do quadro, com os índices avaliados uma vez e validados antes de gravar. As cadeias são imutáveis e gerenciadas pelo coletor; trocar o campo do destino não modifica a origem. O registro não pode inicializar a si mesmo e tipos distintos são recusados. Não há cópia de vetor inteiro ou ponteiros; funções que recebem/retornam registros são descritas no capítulo 107. make testar-p-copia-registro cobre independência, coleta e limites.

## 103 | Depurador cooperativo P no Furya Code

Ctrl+D (ou paleta Depurar programa P) salva e compila o fonte, abre o terminal e pausa antes da primeira instrução. DEPURAR arquivo.lp [args] faz o mesmo a partir do BRSH. PROGRAMAS mostra Pausado DEP.

~~~text
DEP-ESTADO 1
DEP-PASSO 1
DEP-LINHA 1
DEP-LOCAL 1 0
DEP-CONTINUAR 1
~~~

DEP-PASSO executa uma instrução VM; DEP-LINHA executa até a próxima posição de linha/unidade, no máximo 128 instruções. DEP-ESTADO mostra arquivo, próxima linha e coluna, PC, número de passos, quadro e pilha; DEP-LOCAL pid célula lê o inteiro bruto de 0 a 63 do quadro ativo (não adivinha tipo ou nome). DEP-PAUSAR pausa processo ativo; DEP-CONTINUAR libera a execução normal; PARAR termina. Os outros programas continuam cooperativamente. Entrada, rede e espera pendentes são atendidas pelo scheduler sem executar a próxima instrução pausada. AGUARDAR em programa pausado é recusado até retomar. Não há breakpoint arbitrário, inspeção de símbolo tipada ou depuração ELF/PE/BRX. make testar-p-depurador verifica passo, linha, estado, célula, temporizador e recuperação.

## 104 | Salvar conteúdo recebido no Furya Web

Ctrl+S exporta o documento completo recebido com sucesso: texto renderizado .txt (título e linhas visíveis) ou imagem decodificada .ppm. Informe nome simples, sem extensão, em /downloads; Enter salva, Esc cancela, Ctrl+A seleciona o nome. Arquivo existente ou aba alterada no mesmo caminho bloqueia sobrescrita; escolha outro nome. A exportação não acessa a rede de novo, não salva HTML ativo ou dados do host. Documentos parciais, HTTP de erro e acesso externo sem confirmação do gateway são recusados. O limite por arquivo do BRFS é respeitado; imagens maiores podem requerer BRFS3. make testar-web-salvar verifica conteúdo persistido, todos os pixels, hash de banco e recusa de nome duplicado em imagem temporária.

## 105 | Personalização visual

TEMA informa a paleta atual. TEMA furya aplica a identidade FANG de acento verde ácido e carvão; TEMA nebula aplica violeta/azul; TEMA ambar usa luz dourada. A escolha altera a interface, não os pixels das imagens e superfícies de aplicativos nativos. A preferência é armazenada em /furya-tema.txt no BRFS se disponível; caso contrário vale apenas na sessão. Na inicialização, nome inválido no arquivo é ignorado. Nenhuma configuração do Nobara é alterada. make testar-tema verifica a composição gráfica e a escolha depois de desligar e reiniciar QEMU.

## 106 | Apelidos brasileiros e filtros do BRSH

LISTAR-DIRETORIO, CRIAR-DIRETORIO, REMOVER-DIRETORIO, FILTRAR, LISTAR-PROCESSOS e IMPRIMIR-TEXTO são apelidos de comandos nativos efetivos do Furya, mostrados em AJUDA e reconhecidos por QUAL/Tab. COPIAR-PARA e MOVER-PARA identificam tipo de origem e aplicam operação de arquivo ou pasta com as proteções existentes. LISTAR-PASTA aceita -A/--TODOS (ocultos já são incluídos). BUSCAR/FILTRAR aceita -I/--IGNORE-CASE (caixa ASCII), -V/--INVERTER e -- para terminar opções.

~~~text
LER-ARQUIVO /notas.txt | FILTRAR -I furya
LER-ARQUIVO /notas.txt | FILTRAR -V segredo
COPIAR-PARA /notas.txt /copia.txt
~~~

Os apelidos não executam programas Linux externos nem emulam todas as flags do GNU. make testar-shell-apelidos confirma cópia, movimentação, filtros, alias e ajuda.


## 107 | Funções P com registros por valor

~~~text
registro Dado { cadeia nome; inteiro valor; }
funcao Dado criar(inteiro n) {
    Dado d; d.nome="Furya"; d.valor=n;
    retorne d;
}
funcao inteiro alterar(Dado d) {
    d.valor=7;
    retorne d.valor;
}
inicio() {
    Dado original=criar(42);
    inteiro outro=alterar(original);
    exibir(original.valor);
    exibir(outro);
}
~~~

EXEMPLO funcoes-registro mostra parâmetros e retorno de registros do mesmo tipo nominal. O valor passa como células copiadas para o quadro da função; mudanças no parâmetro não mudam o argumento original. Retorno de registro pode inicializar/atribuir variável, subregistro, elemento ou ser argumento de outra função de tipo correspondente. O coletor conserva cadeias retornadas e os limites são verificados em cada quadro/pilha. Até oito parâmetros e 64 células totais de parâmetros; profundidade de doze quadros e 128 valores de pilha continuam valendo. Tipos incompatíveis são recusados; uma função de registro que chega ao fim sem retorno explícito falha com diagnóstico. Não há passagem de vetor inteiro, ponteiros, acesso direto a campo de resultado temporário ou descarte implícito de retorno agregado. make testar-p-funcoes-registro comprova tipo, cópia, retorno, recursão, cadeia dinâmica, matriz/subregistro e falha sem retorno.


## 108 | Terminal integrado do Furya Code

Ctrl+crase (tecla grave ao lado do 1) ou a paleta Terminal integrado abre/fecha um painel BRSH dentro do editor. Clique na área de código ou terminal para escolher o foco. O painel usa a sessão real do shell (mesmas variáveis, histórico e processos), não um simulador separado. F7 e Ctrl+D executam/depuram P mantendo o editor aberto quando o painel está visível; DEP-* pode ser usado no painel. Ctrl+P, Ctrl+Shift+P e Ctrl+Tab retornam o foco ao editor. Se a janela não tiver altura suficiente, o painel fica oculto e F1 continua disponível. Fechar o painel não encerra o shell nem processos. make testar-ide-terminal confirma execução, depuração e fechamento.

## 109 | Histórico do Furya Web

Ctrl+H abre histórico de navegação da aba atual; setas/Home/End selecionam, Enter ou clique abre a entrada sem acrescentar duplicata. Delete limpa o histórico da aba, mantendo somente a página atual; Esc fecha. As três abas têm até 16 URLs cada, sem arquivo de histórico em disco. Fechar uma aba descarta sua lista. Favoritos continuam separados e persistentes por F7. make testar-web-historico comprova salto, retorno, limpeza e independência entre abas.

## 110 | Pesquisa reversa de histórico no BRSH

Ctrl+R inicia pesquisa de texto no histórico de até 500 comandos da sessão. Digite parte do comando para achar a ocorrência mais recente (caixa ASCII ignorada). Ctrl+R recua para ocorrência anterior, Ctrl+S avança, Backspace edita a consulta. Enter recupera a linha para edição, sem executar; confirme com outro Enter apenas se desejar. Esc/Ctrl+C cancela e preserva a linha anterior. Não pesquisa dados do host e não cria histórico persistente. make testar-shell-busca-hist comprova seleção sem execução, recuperação e cancelamento.

## 111 | Pares automáticos de delimitadores P

Ctrl+Shift+B ou paleta Alternar pares automáticos liga/desliga a inserção de parênteses, colchetes, chaves e aspas em fontes .lp. Desativado inicialmente para manter o modo anterior. Ao digitar um delimitador de abertura com espaço livre, o fechamento é inserido junto, como uma operação de desfazer. Digitar o fechamento imediatamente existente avança o cursor; Backspace entre um par vazio remove os dois juntos. Selecione texto e digite abertura para envolvê-lo. A análise léxica evita abertura de pares em cadeias e comentários; Enter entre chaves mantém o recuo automático existente. Não é um verificador sintático; use Ctrl+J. make testar-ide-pares comprova código executado, fechamento, undo e seleção.

## 112 | Biblioteca de cadeias da VM P

~~~text
inicio() {
    cadeia palavra="ação";
    exibir(tamanho_caracteres(palavra));
    exibir(trecho_texto(palavra,1,2));
    exibir(cadeia_para_inteiro("42"));
    exibir(substituir_texto("FURYA OS","OS","P"));
}
~~~

EXEMPLO textos2. tamanho_caracteres valida UTF-8 e conta pontos de código (não grafemas compostos); tamanho_texto continua contando bytes. trecho_texto(cadeia,inicio,quantidade) usa índice zero e preserva fronteiras UTF-8; intervalo inválido é erro. cadeia_para_inteiro e cadeia_para_real convertem texto com validação de sintaxe/faixa; falha é diagnóstico, não um resultado silencioso. contem_texto e substituir_texto fazem busca literal de bytes, sensível a caixa, sem regex; substituição troca ocorrências não sobrepostas e rejeita busca vazia. maiusculo/minusculo convertem letras ASCII e acentos latino-1 comuns do português, preservando demais pontos de código válidos. Cada cadeia dinâmica continua limitada a 511 bytes; operações rejeitam trecho superior à capacidade e não cortam resultado. São extensões da VM nativa, sem alteração no frontend original hospedado. make testar-p-texto comprova Unicode, conversões, coleta e limites inclusive literais longos.


## 113 | Contratos refinados em funções P

~~~text
funcao inteiro{1..12} mes(inteiro{1..12} n) {
    retorne n;
}
funcao real{0.0..10.0} nota(real{0.0..10.0} n) {
    retorne n;
}
inicio() {
    exibir(mes(7));
    exibir(nota(8.5));
}
~~~

EXEMPLO ref-funcao. Parâmetros e retornos escalares inteiro/real podem declarar intervalo fechado. O compilador rejeita literais fora do intervalo e emite guarda dinâmica no argumento antes de entrar na função e no valor de retorno antes de entregá-lo ao chamador. A variável de parâmetro permanece refinada dentro do corpo, incluindo atribuição simples; operações compostas e ler direto continuam recusados para evitar violar a restrição. Função refinada que chega ao fim sem retorno falha, em vez de retornar zero implícito. Intervalos idênticos reutilizam a guarda. Não há análise simbólica geral de contratos, refinamento de registros/arrays/ponteiros ou prova automática de invariantes arbitrários. make testar-p-ref-assinatura verifica tipos, parâmetros, retorno, real e diagnósticos.

## 114 | Inspeção de arquivos pelo BRSH

ARVORE [pasta] exibe a hierarquia BRFS com diretórios ordenados alfabeticamente por caminho e tamanho em bytes de cada arquivo. ESPACO [caminho] soma conteúdo lógico de arquivos e conta arquivos/pastas descendentes (não mede setores, metadados ou disco do hospedeiro). BUSCAR-ARQUIVO [-I] texto [pasta] procura a substring no nome final de arquivos ou pastas, incluindo descendentes; -I ignora caixa ASCII. Sem resultados, retorna 1; argumento inválido, 2. Podem enviar saída a pipe ou > arquivo, sujeitos ao limite de fluxo de 4096 bytes. Exemplos: ARVORE /apps, ESPACO /, BUSCAR-ARQUIVO -I .lp / | CONTAR LINHAS. Não altera arquivos nem diretório atual. make testar-shell-arquivos valida estas operações.

## 115 | Pontos de parada na Linguagem P

Inicie com DEPURAR arquivo.lp ou Ctrl+D no Furya Code, que pausa antes do primeiro passo. DEP-PONTO pid linha [fonte] registra até oito pontos por PID (fonte principal padrão; módulos por caminho canônico). A linha precisa corresponder a uma instrução do bytecode, não comentário/linha vazia. DEP-PONTOS [pid] lista; DEP-REMOVER-PONTO pid linha [fonte] remove enquanto pausado. DEP-CONTINUAR retoma até entrar em outra linha marcada, sem repausar em cada instrução da mesma linha. Na próxima passagem por essa linha após outra, pausa novamente. Pontos acabam com a execução, não persistem nem interferem em outros PIDs. DEP-PASSO e DEP-LINHA continuam disponíveis. make testar-p-pontos comprova isolamento, registro/remoção, ciclo e retomada.

## 116 | Variáveis nomeadas durante depuração

DEP-VARS [pid] lista variáveis visíveis no quadro atual após inicialização; DEP-VALOR pid nome consulta uma. Inteiro, real, lógico e cadeia aparecem com tipo e valor; cadeia dinâmica é lida com segurança e visualização limitada a 80 bytes, com escapes. Vetores/registros mostram tamanho em células; referência local mostra tipo e indicação, sem revelar endereço bruto. Variáveis movidas indicam <movido>. Escopo lexical, nomes sombreados, parâmetros, volta de função e coleta de cadeias são considerados. Somente durante pausa sem operação pendente; limite de 256 descrições por programa, sem alterar bytecode executado. DEP-LOCAL continua disponível para inspeção bruta. make testar-p-variaveis.

## 117 | Zoom de leitura no Furya Web

Ctrl+= (ou Ctrl+mais) amplia o texto a 200%; Ctrl+- ou Ctrl+0 retorna aos 100%. O botão A 100%/A 200% também alterna. A mudança é por aba, em memória, sem pedido HTTP. O texto é dividido visualmente por colunas e espaços; links e consultas continuam clicáveis com a área toda, e Ctrl+F realça o termo mesmo se ocupar mais de uma linha visual. O zoom não altera imagens, dados exportados, favoritos nem o documento original. make testar-web-zoom comprova renderização, pesquisa e navegação.

## 118 | Configurações gráficas

Clique Configurações no canto superior direito de qualquer aplicativo ou digite CONFIGURACOES no BRSH. O painel mostra prévias de Furya, Nebula e Âmbar; clique numa cor ou pressione 1/2/3. Tema real é aplicado e salvo no volume virtual quando persistente. Escolha teclado ABNT2 básico com 4 ou US com 5; teclado salvo no volume virtual persistente se a preferência for válida e gravável (capítulo 144). Esc, x ou clique fora fecham e retornam ao aplicativo anterior. Não modifica configurações do Nobara. make testar-configuracoes valida mouse, teclado, pixels, persistência e terminal intacto.

## 119 | Símbolos do arquivo no Furya Code

Ctrl+Shift+O (ou paleta Símbolos do arquivo) indexa o buffer .lp atual, inclusive sem salvar. Filtre por nome/tipo, setas e Enter saltam ao início do identificador; também pode clicar. Mostra linhas de funções, registros, modelos, testes blood e entrada inicio. Comentários/cadeias são ignorados e assinaturas refinadas reconhecidas. Até 64 entradas; análise lexical tolerante a edição incompleta, não substitui o compilador nem procura em todo o projeto. Ctrl+P/Ctrl+Shift+P alternam para arquivos/comandos e Esc fecha. make testar-ide-simbolos.

## 120 | Referências locais de um e dois níveis P

~~~text
inicio() {
    inteiro valor = 10;
    inteiro* p = &valor;
    inteiro** pp = &p;
    *p = 20;
    **pp = *p + 22;
    exibir(valor);
}
~~~

EXEMPLO referencias. Sintaxe original Tipo* e Tipo** para escalares inteiro/real/cadeia/lógico. A VM guarda índices de células no quadro atual; não são endereços físicos/virtuais. Inicialização obrigatória por &nome ou cópia de referência do mesmo tipo; reatribuição direta permitida a alvo de vida igual ou mais longa. Desreferencie todos os níveis para leitura ou atribuição simples. O compilador recusa saída de escopo, constantes, refinamentos, alvos movidos/emprestados, passar referência como valor, inicialização arbitrária, ler direto e parâmetros/retornos de referência. Endereçar um alvo impede mover/emprestar esse alvo pelo restante do escopo, conservadoramente. Não há ponteiros crus, aritmética de endereço, indireção de agregados, passagem entre quadros, desreferência parcial nem nível superior a dois. O modo hospedado mantém a sintaxe original e recursos legados, com limites distintos. make testar-p-referencias comprova tipos, vida lexical, reatribuição, isolamento, proteção e erros.

## 121 | Seções e âncoras HTML

O Furya Web indexa até 32 identificadores HTML id ou name de links, ignorando script/style/head e mantendo a primeira ocorrência. Um link #capitulo salta à seção recebida sem novo GET; # volta ao topo. Endereço /pagina#secao baixa a página uma vez e procura a seção; também funciona por link HTTP/HTTPS permitido pelo gateway. Um nome inexistente mostra aviso, e nomes longos ou caracteres fora de ASCII alfanumérico, hífen, sublinhado, ponto e dois-pontos são recusados. Âncoras são posição no documento, não entradas separadas de histórico; endereços canônicos e favoritos não incluem o fragmento. O parser HTML preserva unidades UTF-8 na quebra de texto. make testar-web-ancoras verifica salto, topo, ausência e navegação entre páginas; make testar-navegador inclui provas do parser.

## 122 | Apelidos pessoais do BRSH

APELIDO nome comando cria até 16 atalhos na sessão; APELIDO sozinho lista, REMOVER-APELIDO nome apaga. Exemplo: APELIDO diga IMPRIMIR, depois diga ola; APELIDO ache FILTRAR permite diga texto | ache texto. Nomes ASCII sem espaços, não podem sobrescrever comandos incorporados ou executável atualmente no PATH. Alvo deve ser comando catalogado, sem prefixo de argumentos, texto executável ou outro apelido pessoal. Apelidos aceitam argumentos normais, AJUDA e QUAL mostram o destino, Tab completa, pipes e redirecionamentos mantêm as regras existentes. As definições não persistem; para reutilizar numa próxima sessão, guarde as linhas APELIDO num script e rode explicitamente. make testar-shell-alias.

## 123 | Variáveis globais privadas na Linguagem P

~~~text
inteiro contador=40;
cadeia nome="Furya "+"OS";
funcao inteiro avancar() efeitos estado {
    contador+=1; retorne contador;
}
inicio(){
    avancar();
    exibir(avancar());
}
~~~

EXEMPLO globais. Até 32 nomes globais, inclusive escalares (inteiro, real, lógico, cadeia), declarados em módulos e no fonte principal fora de funções e antes de inicio()/blood tests. Inicialização em ordem, literais/expressões e globais anteriores; sem chamadas de função no inicializador, sem referência a global posterior. Constantes/refinamentos exigem valor, e refinamentos são verificados também na atribuição. Funções e módulos podem acessar as globais; locais/parâmetros com mesmo nome as sombreiam. Cada PID recebe células próprias e cadeias participam do GC. Blood tests restauram as globais iniciais mesmo após falha, inclusive cadeias dinâmicas. Acesso global é efeito estado; funções explicitamente anotadas devem declará-lo (inclui propagação). DEP-VARS/DEP-VALOR mostram globais inicializadas não sombreadas. Vetores, matrizes e registros globais são descritos nos capítulos 146–147; ler e para sobre globais mutáveis no capítulo 142. Não há referência global nem mover/emprestar de global. make testar-p-globais.

## 124 | CLI P no terminal

P arquivo.lp [args] compila/executa diretamente na VM cooperativa, usando caminhos BRFS e PATH existente. P --VERIFICAR arquivo.lp analisa sem executar e exibe sucesso ou arquivo:linha:coluna e mensagem (status 1 se erro). P --DEPURAR arquivo.lp [args] inicia pausado. P --AJUDA lista opções. P sem argumentos mantém a demonstração pré-compilada histórica. Até nove argumentos; fonte vazia/binária ou ausente é recusada. Não compila para ELF dentro do guest: modo hospedado permanece separado. make testar-p-cli.

## 125 | Relógio RTC real

DATA no BRSH mostra data/hora do relógio CMOS da máquina virtual em formato AAAA-MM-DD HH:MM:SS. Barra superior mostra RTC HH:MM; amostra estável, conversão BCD/binária e modo 12/24 h, validação de dias e bissextos. Século CMOS ausente usa 2000–2099. QEMU padrão trabalha em UTC; Furya não altera relógio/fuso do hospedeiro nem assume horário local. DATA pode alimentar um pipe. make testar-rtc usa RTC virtual fixado, sem modificar a hora do Nobara.

## 126 | Busca gráfica de arquivos BRFS

No Explorador (F8), selecione BRFS e clique Buscar ou Ctrl+F. Digite parte do nome/caminho no volume interno; busca ignora caixa ASCII e lista caminhos ordenados. Setas/Home/End, Enter ou clique sobre resultado já selecionado revelam o item na pasta sem executá-lo. Outro Enter abre o item pela regra normal; F7 dá ações. Esc retorna ao diretório anterior, F5 atualiza os resultados. Não pesquisa mídia FAT externa, prévias ou arquivos do host. make testar-explorador-busca.

## 127 | Formatar recuo de fonte P

Ctrl+Shift+I ou paleta Formatar recuo P no Furya Code normaliza espaços no início das linhas conforme chaves de blocos (4 espaços por nível). Conteúdo das expressões, cadeias e comentários não é reescrito; linhas internas de comentário/cadeia multilinha preservam recuo. Até 8 KiB de entrada/saída, operação única de desfazer/refazer e posição do cursor preservada conforme a linha. Ctrl+S salva explicitamente. Não é formatador sintático geral nem roda código. make testar-ide-formatar comprova idempotência e execução equivalente.

## 128 | Data e hora RTC na Linguagem P

data_hora() retorna cadeia AAAA-MM-DD HH:MM:SS do RTC virtual, efeito relogio, independente de agora() (milissegundos de atividade). Exemplo exibir(data_hora());. Não converte fuso. Em blood test, prover relogio=90061000 representa ms desde 1970-01-01 00:00:00 e produz 1970-01-02 01:01:01; sem provedor data de época, negativo falha, sem consultar RTC real. Fora de teste, RTC inválido causa diagnóstico. make testar-p-data.

## 129 | IPC P e aplicativos nativos

EXEMPLO ipc-receptor e EXEMPLO ipc-emissor; execute primeiro o receptor com F7, depois o emissor. A VM compartilha caixas postais do kernel com ELF/BRX/PE, quatro slots P adicionais; endpoints P são 0x40000000 + PID P, IDs nativos abaixo dessa faixa. ipc_publicar(nome), ipc_localizar(nome), ipc_enviar(destino, texto), ipc_receber(), ipc_fechar(), ipc_status() e ipc_origem() operam sem bloquear. Nome exclusivo ASCII de até 24 caracteres; filas privadas FIFO de oito mensagens, até 128 bytes, status negativo para erro (por exemplo -11 fila cheia/vazia, -13 não publicado/teste, -2 destino ausente). Para dados binários, ipc_enviar_hex(destino, hex) converte pares de dígitos, ipc_receber_hex() devolve hex minúsculo exato; recebimento textual de binário/UTF-8 inválido é descartado com -22. Mensagem vazia não existe; recepção retorna cadeia vazia em erro, consulte ipc_status() e ipc_origem(). Use esperar() para poll cooperativo, sem loops ocupados. IPC no BRSH mostra ambos os tipos de endpoints. Canais são liberados no retorno, parada e falha; blood tests nunca acessam IPC real (-13). Função com efeito explícito deve declarar ipc. make testar-p-ipc comprova P↔P, P↔ELF incluindo binário, isolamento e limpeza.

## 130 | Ir para definição P no Furya Code

Posicione o cursor sobre chamada de função ou nome de registro/modelo e pressione Ctrl+Shift+G (ou paleta Ir para definição P). Procura no arquivo atual e módulos usar reais, seguindo a mesma resolução BRFS do compilador (até oito fontes, 64 KiB, sem .. fora da árvore). Consulta buffers abertos, inclusive alterações ainda não salvas, ou fonte do disco; se houver mais de uma definição, avisa ambiguidade em vez de escolher. Abre a aba e posiciona cursor no identificador/linha, respeitando abas alteradas. Não resolve variáveis locais ou tipos inferidos e não é servidor de linguagem completo. Ctrl+Shift+O agora lista também escalares globais, sem confundir parâmetros. make testar-ide-definicao e testar-ide-simbolos.

## 131 | Navegador offline BRFS

Digite brfs:/pasta/pagina.html em Furya Web (F11, Ctrl+L). Abre documentos HTML, TXT/MD/LP/BRSH como texto e imagens BMP/PPM limitadas, diretamente do disco virtual, sem pedido HTTP; links relativos e #seções funcionam, assim como pesquisa, zoom, histórico, favoritos explícitos e exportação. Não executa scripts nem lê file:// ou arquivos do Nobara; links de páginas externas para brfs: são bloqueados. Caminhos BRFS ASCII sem espaços, consulta ou fragmento no nome, documentos de texto até 32 KiB. Links externos HTTP/HTTPS seguem as regras de rede/gateway já existentes. Página inexistente/tipo binário recusado não sobrescrevem dados. make testar-web-brfs.

## 132 | Leitura estruturada HTML

A apresentação de HTML estático preserva espaços, tabulação de quatro colunas e quebras de código em pre (fundo de destaque), suporta h1–h6, citações, linhas/células de tabela em texto e entidades numéricas decimais/hexadecimais Unicode válidas. Pesquisa, zoom e exportação preservam o texto apresentado. Não é renderização CSS/JavaScript, tabelas são separadas por | em texto. make testar-web-leitura verifica código e tabela real no navegador, e testar-navegador cobre parser/HTTP/gateway.

## 133 | JSON e APIs HTTP na Linguagem P

EXEMPLO json. json_valido(documento) retorna lógico compatível; json_tamanho(objeto_ou_vetor) conta membros; json_existe(objeto,chave), json_obter(objeto,chave) e json_indice(vetor,índice_zero). Strings retornam texto decodificado, número/bool/null e objeto/vetor retornam representação JSON textual; funções podem ser encadeadas (por exemplo json_indice(json_obter(d,"itens"),2)). O parser valida todo o documento: até 511 bytes, 16 níveis, escapes Unicode incluindo pares substitutos, número estrito, sem NUL decodificado em cadeia. JSON001 inválido, JSON002 ausente, JSON003 tipo, JSON004 chave duplicada ambígua, JSON005 cadeia impossível. json_valido retorna falso em documento inválido, json_existe retorna falso em chave ausente. São funções puras. HTTP e gateway aceitam application/json e application/problem+json mantendo limites e segurança existentes; requisitar retorna até 511 bytes, trecho parcial não é JSON completo. Gateway conserva bytes JSON, recusa UTF-8 inválido e sinaliza truncamento. make testar-p-json usa parser, VM e GET real no laboratório.

## 134 | Manipulação de dados privados P

EXEMPLO arquivos-util. listar_arquivos() retorna nomes de arquivos válidos da pasta privada do fonte principal em ordem, uma linha por nome (até 511 bytes, sem subpastas). anexar_arquivo(nome,texto) devolve tamanho total ou status negativo; renomear_arquivo(origem,destino) e remover_arquivo(nome) devolvem 0 ou erro. Não sobrescreve destino da renomeação, não permite travessia, executáveis, fontes ou outras identidades. Dados anteriores permanecem intactos em falha; editor alterado bloqueia gravação, remoção de documento aberto é recusada, nomes de abas se sincronizam após renomear. Provas blood não tocam volume: listagem vazia e mutações negativas -13; efeito fs. Status -22 inválido, -2 ausente, -17 destino existe, -28 limite, -16 conflito de edição, -5 gravação falhou. make testar-p-fs-util.


## 135 | Área de transferência interna

Furya OS tem uma área compartilhada de texto de até 8 KiB em RAM (não é a do Nobara, não persiste ao reiniciar). No Furya Code, Ctrl+C/X copiam/cortam a seleção e Ctrl+V cola, com undo. No BRSH Ctrl+Shift+C copia a linha de edição; Ctrl+V ou Ctrl+Shift+V cola no cursor sem executar. Colagem com quebra de linha, controles ou excesso de tamanho é recusada. No Furya Web Ctrl+C copia URL ou campo em foco, Ctrl+V cola sem navegar/enviar; no Explorador Ctrl+Shift+C copia caminho BRFS selecionado. A cópia anterior fica intacta se a nova for recusada. make testar-clipboard.

## 136 | Comentar linhas P no Furya Code

Ctrl+/ ou Comentar linhas P na paleta alterna prefixo // após o recuo da linha atual ou das linhas selecionadas. Se todas as linhas não vazias tiverem prefixo //, remove esse prefixo e um eventual espaço; caso contrário adiciona // a cada linha não vazia, inclusive às já comentadas. Linhas vazias e recuo original ficam preservados. É uma operação de edição reversível, até os limites de 8 KiB de trabalho e 16 KiB de histórico; não altera arquivo salvo até Ctrl+S. Não transforma outras linguagens nem é parser semântico. make testar-ide-comentar.

## 137 | Perfil de atalhos BRSH e privacidade

APELIDO --SALVAR /atalhos.txt grava os atalhos pessoais atuais em perfil BRFS de dados com marca FURYA-BRSH-APELIDOS 1, nunca um script. APELIDO --CARREGAR /atalhos.txt substitui os atalhos da sessão somente se todo o perfil for válido. Até 16 nomes únicos, sem sombra de comandos/PATH, sem aliases encadeados ou argumentos; destino arbitrário existente e alterações não salvas no editor bloqueiam gravação. Nenhum perfil executado no boot ou no host. APELIDO sem argumentos lista; HISTORICO --LIMPAR zera histórico de edição em RAM, não apaga saída gráfica nem logs diagnósticos existentes. LIMPAR apaga a saída gráfica. make testar-brsh-perfil.

## 138 | Copiar página e abrir links em outra aba

No Furya Web, Tab seleciona link e Ctrl+Enter resolve o endereço na página de origem e abre outra aba (limite total de três, sem envio de formulário). Endereços relativos e seções são tratados, links externos para BRFS continuam bloqueados. Ctrl+Shift+C copia a apresentação textual completa (título e linhas, até 8 KiB), sem HTML ativo, formulários ou busca de rede; Ctrl+C copia URL/campo. Conteúdo parcial, imagem, erro HTTP ou página acima do limite não substitui a cópia anterior; use Ctrl+S para exportação de documentos maiores. Cole no Furya Code. make testar-web-copiar.

## 139 | Globais em módulos P

Além do fonte principal, módulos importados por usar podem declarar globais escalares. Dependências são ordenadas antes de seus importadores e deduplicadas; inicializadores leem só globais anteriores, não chamam funções. Limite total de 32 nomes por programa, sem namespaces; globais agregadas nos capítulos 146–147; nomes repetidos são erro. Cada processo tem estado próprio, efeito estado e isolamento blood já existentes. Erros de inicialização identificam arquivo/linha do módulo correto. make testar-p-globais-modulos e testar-p-globais.

## 140 | Scrollback do BRSH

Ctrl+PgUp mostra saída anterior, Ctrl+PgDn volta em direção à saída ao vivo. O terminal mantém até 256 linhas visuais em buffer circular em RAM, inclusive no terminal do editor. A barra superior da saída indica quantas linhas atrás; o prompt continua editável, Enter volta à saída ao vivo. Ao encher, as mais antigas são descartadas; LIMPAR zera o buffer e sai da revisão. Setas e PgUp sem Ctrl continuam acessando histórico de comandos. Não grava saída no disco. make testar-brsh-rolagem.


## 141 | Sugestões de módulos no Furya Code

Ctrl+Espaço no fim de um identificador P consulta primeiro tokens locais e símbolos declarados nas dependências reais de usar. A pesquisa percorre até 8 fontes/64 KiB, deduplica caminhos, considera buffers abertos não salvos e restringe a raiz BRFS tal como o compilador. Sugestões importadas exibem M; Enter ou Tab completam o nome (não executam). Não completa dentro de cadeias/comentários, não promete inferência de tipos ou sugestões completas de escopo. make testar-ide-modulo-auto.

## 142 | Entrada e laços com globais P

ler(global) aceita inteiro, real, lógico e cadeia mutáveis sem refinamento; a VM usa temporário local cooperativo e só grava a global após entrada válida, com ambos efeitos io e estado. Entrada cancelada encerra o processo sem publicar valor. para(contador de 1 ate 42) e para(contador=0;contador<42;contador++) usam global inteira mutável, não refinada. Constantes, referências e globais agregadas como contador continuam recusadas. ler de elemento/campo global é suportado após validação do índice. make testar-p-globais-entrada e testar-p-globais.

## 143 | Arquivos P em blocos maiores

anexar_arquivo(nome, cadeia) agora anexa até o limite lógico do volume BRFS (cada cadeia até 511 bytes), com validação prévia e proteção contra editor alterado; devolve tamanho total ou status negativo. tamanho_arquivo(nome) retorna bytes (-2 ausente, -22 inválido/binário). ler_trecho_arquivo(nome, deslocamento_em_bytes, maximo) retorna até 511 bytes, valida UTF-8 inteiro, deslocamento em início de ponto de código e evita cortar caracteres. Deslocamento no fim retorna cadeia vazia. Intervalo inválido ou tamanho incapaz de conter próximo caractere gera diagnóstico; use maximo >=4 para recortes UTF-8 genéricos. O próximo deslocamento é anterior + tamanho_texto(trecho). Dados somente da pasta privada do fonte principal, efeito fs. Em blood, provedor fs é usado como arquivo fictício, sem acesso ao volume. make testar-p-fs-blocos.

## 144 | Preferência de teclado e prancheta privada

TECLADO US / TECLADO ABNT2 ou teclas 4/5 do painel Configurações aplicam o layout virtual. A preferência pode ser persistida em /furya-teclado.txt (us ou abnt2); configuração inválida ou documento alterado é preservado e a mudança vale só na sessão. Boot lê somente dados válidos. PRANCHETA mostra número de bytes do clipboard sem expor texto; PRANCHETA --LIMPAR ou tecla 6 em Configurações limpa integralmente a área de transferência virtual. Não altera as preferências nem clipboard do Nobara. make testar-config-privacidade.

## 145 | Cabeçalho inteligente do BRSH

O terminal mostra diretório atual BRFS e código de saída real do último comando (0 em verde, erro em vermelho); estados SCRIPT, ENTRADA e AGUARDANDO indicam trabalho cooperativo real. Em painel integrado estreito/baixo, a faixa pode ser omitida para preservar o espaço de texto. Prompt e saída serial continuam compatíveis. make testar-brsh-status.

## 146 | Vetores e matrizes globais P

inteiro v[3]; cadeia nomes[2][2]; real taxa[2]; logico ativo[2]; são declarações globais válidas no módulo ou fonte principal. Zero inicial por célula (cadeia vazia), até 64 células por agregado e até 32 nomes globais no programa. Leitura/escrita por índice, limites por eixo, ler(elemento), funções com efeito estado, cadeias coletadas sem perder valores vivos; blood isola snapshot integral. Sem constante vetorial/refinamento do agregado nem inicialização/copiar o vetor inteiro; atribua por índices. DEP-VARS mostra agregados e número de células. make testar-p-globais-vetores.

## 147 | Registros globais e funções por valor

Declare registro Pessoa { cadeia nome; inteiro idade; } Pessoa p; Pessoa equipe[2][2]; fora das funções. Campos começam zerados, inclusive registros aninhados. Acesso por campo e índice, cópia por valor entre globais/locais ou subregistros, argumentos e retorno de funções por valor nominal; ler de campo escalar. Cada agregado ocupa até 64 células, efeito estado, GC e snapshot blood. Limites conservadores: sem constante/ponteiro global, sem inicialização agregada com = na declaração, sem cópia de vetor inteiro, atribuição indexada simples. make testar-p-registros-globais.

## 148 | Biblioteca textual brasileira P

aparar_texto(s) remove espaços, tabs e quebras ASCII apenas nas extremidades. comeca_com(s,prefixo) / termina_com(s,sufixo) comparam literalmente, vazio é verdadeiro. repetir_texto(s,n) limita resultado a 511 bytes, n inteiro não negativo. contar_partes(s,sep), parte_texto(s,sep,indice_zero) separam por literal não vazio, preservam partes vazias e delimitadores finais, erro para índice inexistente. maiusculo/minusculo validam UTF-8 e convertem ASCII/latino-1 dos acentos mais usados no português (ação, café, órgão); não é case folding Unicode completo. São funções puras. make testar-p-texto-br e testar-p-texto.

## 149 | Menu Iniciar pesquisável

Clique Iniciar ou Ctrl+Esc/Super no teclado virtual. Digite nome ou descrição do aplicativo, busca ignora maiúsculas e acentos latino-1; setas/Home/End escolhem, Enter abre, Esc cancela. Busca vazia lista os aplicativos reais, nenhuma seleção é enviada ao BRSH. F1–F11 continuam atalhos de aplicativos. Dashboard mostra total real de programas P e processos nativos ativos. make testar-menu-pesquisa.

## 150 | Monitor de programas P e nativos

F4 abre Monitor; 1 Nativos ou 2 Linguagem P, Tab alterna, setas/PgUp/PgDn revisam tabelas sem passar do rodapé. Nativos: PID, estado, programa, fatias, chamadas, IPC e pai conforme espaço. P: PID, estado/pausa, fonte, passos reais e retorno quando finalizado. Cartões mostram heap e quadros físicos ocupados, tempo e apps ativos; não simulam porcentagem de CPU. PARAR <pid> (P) e ENCERRAR <pid> (nativo) no terminal. make testar-monitor-vm.


## 151 | Novo arquivo no IDE

Ctrl+N cria um buffer novo; informe caminho BRFS válido, confirme e salve com Ctrl+S. O editor não sobrescreve arquivo ocupado ao criar. Abas alteradas continuam protegidas; o menu de comandos oferece a mesma opção.

## 152 | Pesquisa no projeto

Ctrl+Shift+F procura texto literal na pasta BRFS atual, sem distinguir maiúsculas ASCII. Considera buffers abertos ainda não salvos. Selecionar resultado abre arquivo na linha correspondente. Limites: 64 KiB examinados, 48 resultados. Não pesquisa disco físico do host.

## 153 | Projeto modular P

P --NOVO pasta cria pasta nova, principal.lp, util.lp e README.txt. Use P pasta/principal.lp; consulte P --AJUDA. A criação recusa colisões e desfaz alterações próprias se falhar.

## 154 | Exportar BRFS em segurança

Com a VM desligada e uma cópia do disco virtual, use make exportar-brfs IMAGEM=/caminho/copia.img ORIGEM=/projeto DESTINO=/caminho/destino-novo. O extrator lê BRFS1/2/3, valida bancos, gerações, hash e caminhos, usa destino inexistente e nunca grava a imagem. Não aponte para dispositivo físico. make testar-brfs-exportar.

## 155 | Inspecionar elementos P

DEP-ELEMENTO pid nome indice [coluna] lê um elemento escalar de vetor/matriz enquanto o processo está pausado. Respeita escopo local/global, tipo e limites de cada dimensão. Não altera dados.

## 156 | Depurador no editor

Ctrl+Shift+D inicia o painel de depuração P do IDE. Controles gráficos permitem passo, continuar, inspecionar variáveis e parar; a linha indicada corresponde ao fonte compilado. Salve alterações antes da execução/depuração.

## 157 | Interface gráfica P residente

Na VM P, grafico_abrir() reserva uma superfície privada 320x200. grafico_limpar(cor), grafico_retangulo(x,y,l,a,cor), grafico_texto(x,y,cor,texto), grafico_apresentar(), grafico_tecla() e grafico_fechar() manipulam somente sua própria janela; cor_rgb(r,g,b) calcula RGB. Efeito io, exceto cor_rgb puro. Uma superfície P por vez, apresentação em buffer duplo, encerramento recupera recursos. Blood não abre UI real.

## 158 | Linhas, círculos e mouse P

grafico_linha(x,y,fx,fy,cor), grafico_circulo(x,y,raio,cor) desenham dentro da superfície. grafico_clique() retorna 0 sem evento ou 1+x+y*65536 para clique recebido na superfície selecionada. Decodifique n-1 com resto/divisão por 65536. Não acessa mouse físico do host.

## 159 | Jogo da velha nativo em P

EXEMPLO jogo-velha disponibiliza um jogo gráfico para duas pessoas, com vitória, empate, reinício e saída. O fonte também está em programas/p/jogos/jogo_da_velha.lp. A capacidade da VM residente aumenta de 512 para 2048 instruções compiladas; os demais limites continuam documentados. Não é um motor gráfico geral.

## 160 | Projetos gráficos P

P --NOVO-GUI pasta gera projeto modular interativo com interface de exemplo. EXEMPLO --LISTAR mostra catálogo atual, inclusive jogos e gráficos; consulte o fonte para adaptar. Make testar-p-projeto-gui comprova o fluxo.

## 161 | Página inicial offline do Furya Web

furya:inicio é página interna do navegador, disponível mesmo sem rede. O botão Início retorna à página local; com REDE=1 o laboratório continua acessível, com REDE=2 o gateway é opcional. Nenhum GET é emitido para a página interna.

## 162 | Visualizar fonte HTML

Ctrl+U alterna a exibição inerte do HTML retido na aba. Use pesquisa e Ctrl+S para exportar os bytes do original a um arquivo .txt em BRFS. Voltar à leitura normal não faz novo GET. Não executa scripts nem adiciona suporte a JavaScript, estende apenas inspeção de HTML textual.


## 163 | SDK gráfico: linhas, círculos e clique privado

ABI 77 lê clique (0 sem evento; 1+x+y*65536); 78 fecha somente a superfície do processo sem encerrá-lo; 79 desenha linha entre posições empacotadas; 80 desenha círculo. SDK C em programas/nativos/abi.h, grafico_clique, grafico_fechar, grafico_linha, grafico_circulo. Coordenadas e cores limitadas, sem acesso ao framebuffer ou aos eventos de outros processos.

## 164 | P compilado com interface gráfica

O frontend P incorporado também compila as funções gráficas da VM (capítulos 157–158) para ELF32. Use make p-elf FONTE=programas/p/avancado/grafico.lp NOME=grafico no host, e execute o ELF no Furya. A superfície pertence a um processo nativo. Blood não abre janela nem recebe eventos, cor_rgb é pura. O teste comprova duas aplicações gráficas concorrentes e clique entregue à selecionada.

## 165 | Texto brasileiro na Linguagem P compilada

As funções de texto dos capítulos 148 e anteriores também estão disponíveis na saída ELF: tamanho_caracteres, trecho_texto, contem_texto, maiusculo, minusculo, substituir_texto, aparar_texto, comeca_com, termina_com, repetir_texto, contar_partes, parte_texto. Operações UTF-8 até 511 bytes, erros não corrompem outro processo. Não é Unicode case folding completo.

## 166 | Argumentos de aplicativos P ELF

quantidade_argumentos() e argumento(i) analisam a linha de comando nativa (até 127 bytes ASCII, no máximo 9 argumentos de 95 bytes). Aspas, escapes e vazio são preservados. argumento(0) recebe o nome próprio do processo via ABI 81; em blood, zero argumentos e nome vazio. O índice inválido termina somente o aplicativo.

## 167 | Arquivos privados na Linguagem P ELF

ABI 82–87 lista, remove, renomeia, anexa texto, consulta tamanho e recorta UTF-8 no diretório privado do próprio executável. Funções P: arquivo_existe, listar_arquivos, remover_arquivo, renomear_arquivo, anexar_arquivo, tamanho_arquivo e ler_trecho_arquivo. Append até 511 bytes por chamada, até o limite do volume; listagem ordenada até 511 bytes; nome simples, fonte/executável e traversal recusados, sem sobrescrita de rename. FD protege alterações não salvas do editor. Mock FS é somente leitura; operações mutáveis devolvem -13 em teste. Nunca acessa arquivos do host.

## 168 | Roda do mouse

Driver PS/2 negocia IntelliMouse e confirma quatro bytes por pacote; retorna ao modo padrão de três bytes quando necessário. A roda atua na janela visível sob o cursor, sem mudar foco, clicar ou digitar. Navegador, manual e scrollback BRSH suportam três linhas por pulso; mouse sem roda mantém movimento e clique.

## 169 | JSON e cadeias no compilador P ELF

O mesmo analisador JSON limitado a 511 bytes da VM é compilado no ELF; json_valido, json_tamanho, json_existe, json_obter e json_indice são puros. Chave duplicada consultada é erro JSON004; sem execução de texto. O lexer hospedado decodifica aspas escapadas, barra invertida, tabulação e quebras de linha; limite de 255 bytes por literal. O gerador escreve os bytes escapados em C e imprime strings como dados, inclusive sinais de porcentagem, nunca como formatos.

## 170 | IPC da Linguagem P ELF

Funções ipc_publicar, ipc_localizar, ipc_enviar, ipc_enviar_hex, ipc_receber, ipc_receber_hex, ipc_status, ipc_origem e ipc_fechar usam as caixas reais da ABI 20–25. Funções que utilizam esses serviços declaram efeitos ipc (início assume os efeitos). Limite 128 bytes por mensagem, UTF-8 validado ou hex; origem real após recebimento, status -11 sem mensagem. Blood não comunica com processos reais. Os exemplos ipc_receptor.lp e ipc_emissor.lp são compilados para ELF e demonstram mensagem/resposta binária.

## 171 | RTC brasileiro na Linguagem P ELF

data_hora() consulta ABI 88, RTC virtual, retorna AAAA-MM-DD HH:MM:SS; efeito relogio. Blood usa provedor relogio em milissegundos a partir de 1970-01-01, sem consultar hardware real. esperar limita 0–600000 ms e não dorme durante blood.

## 172 | Rolagem nativa do editor

A roda do mouse percorre linhas visuais sem mover o cursor nem editar o documento; barra vertical clicável, retorno ao cursor ao editar. Abas preservam seus próprios estados de visualização quando alternadas. O explorador lateral, terminal integrado, monitor e explorador de arquivos também recebem a roda no painel correspondente. Nenhuma rolagem salva ou executa código.


## 173 | DNS IPv4 nativo

Em REDE=3, digite DNS example.com no BRSH. A pilha RTL8139 transmite consulta UDP A ao resolvedor virtual QEMU 10.0.2.3; valida identificador, pergunta, compressão, tamanho e CNAME, aceita somente IPv4 público e mantém resultado de sessão. Não usa DNS TCP, IPv6 ou DNSSEC. O padrão REDE=0 segue sem placa; REDE=1 laboratório isolado, REDE=2 gateway restrito. Use REDE=3 deliberadamente para DNS/HTTP direto.

## 174 | HTTP público direto e HTTPS

Inicie com make internet-direta (equivale a make executar REDE=3). No Furya Web, Ctrl+Shift+D alterna preferência HTTP direta por aba; F5 recarrega. Conexões HTTP diretas consultam DNS, enviam ARP ao roteador virtual, estabelecem TCP com o IPv4 público na porta 80 e validam a resposta Content-Length, FIN ou chunked. Endereços privados e portas diferentes são recusados. Não use credenciais por HTTP. HTTPS usa gateway opt-in com TLS e certificado verificados no host, nunca finge TLS nativo. REDE=3 habilita NAT opcional; REDE=2 continua restrito e recomendado para HTTPS. Não há JavaScript, navegador de uso geral, login moderno, DNSSEC ou TLS nativo.

## 175 | Perfil gráfico HD

make iso-hd gera build/kernel-hd.iso, GRUB/VESA 1024x768x32, independente da ISO 800x600 padrão. make executar-hd REDE=2 inicia a versão HD; REDE=3 também pode ser escolhido. O editor, monitor e explorador aproveitam a área maior. Os testes usam discos temporários, não dados/disco.img. Não executar em hardware físico.

## 176 | Aparência proporcional e desktop

A interface usa atlas Furya UI antisserrilhado derivado de fonte aberta OFL (licença incluída), mantendo Noto Sans Mono no código, terminal e fonte HTML. F12 ou botão F12 exibe a área de trabalho e restaura janelas sem descartar documentos. Cabeçalhos, menu, dock, boot, navegador e indicadores reais de rede/processos/volume usam a tipografia nova; rolagem de navegador inclui barra clicável.

## 177 | Modo leitura da internet

Ctrl+Shift+R alterna preferência de leitura para sites públicos pelo gateway. HTML grande acima de 28 KiB é reduzido automaticamente a uma versão estática limitada; scripts, estilos, forms, menus e elementos ativos não são executados. O gateway lê até 1 MiB HTML, produz no máximo 28 KiB e sinaliza recortes. Ctrl+U rotula fonte da versão reduzida, que não é o HTML original. Para HTTP direto, leitura reduzida do gateway não se aplica.

## 178 | Endereços maiores

Furya Web/gateway aceitam endereços até 255 bytes ASCII e pedido HTTP total até 1024 bytes. TCP segmenta pedidos em até 512 bytes respeitando a janela remota; valida o buffer de usuário em blocos antes de transmitir. P residente e ELF compartilham validador, mas requisitar não retorna silenciosamente HTML reduzido quando exige resposta integral. Ainda não suporta URLs arbitrariamente longas.

## 179 | Pesquisa pública

Ctrl+K abre a caixa com prefixo ? e aguarda Enter. Em ? termo pesquisa DuckDuckGo Lite; ?w termo pesquisa Wikipédia em português. Termos são codificados UTF-8/percentual, não são enviados ao digitar. Resultado usa leitor e HTTPS gateway. Serviços públicos podem mudar ou indisponibilizar conteúdo, não há promessa de compatibilidade com todo mecanismo de busca.

## 180 | Redimensionar janelas

Arraste o triângulo do canto inferior direito para redimensionar. Limites mínimos dependem do aplicativo e não ultrapassam a tela. Maximizar/restaurar continuam disponíveis. A operação não salva, fecha ou altera texto. Testado em HD com Furya Code mantendo documento e cursor.

## 181 | Leitura focada no conteúdo

Quando o HTML possui região principal identificável (article/main, role=main ou conteúdo Wikimedia), o gateway prefere essa região, preserva título, links seguros e texto; menus laterais, formulários, scripts e elementos ocultos são descartados. Sem região reconhecida, reduz o documento de forma conservadora. Não é interpretação completa de HTML/CSS.

make testar-internet-publica é teste opcional online com endpoints públicos e discos temporários. A suíte padrão continua restrita/offline e testa parser DNS/HTTP, URLs longas, renderização e HD sem acessar internet.


## 182 | Diagnóstico gráfico de rede

Abra furya:rede no endereço do Furya Web ou clique no cartão Rede da área de trabalho (F12 mostra o desktop). Exibe placa RTL8139, DHCP, IPv4, concessão, contadores reais e último DNS público nativo. A página é interna e não envia GET; atualize com F5. Links de laboratório, HTTPS público e HTTP direto permitem testar explícitamente a conexão, sem confundir IPv4 ativo com internet confirmada.

## 183 | Imagens coloridas e salvamento

O leitor de imagens decodifica BMP indexado de 8 bits com paleta RGB, além dos formatos anteriores. O gateway público transforma JPEG/PNG/WebP/GIF em imagem estática PPM ou BMP paletizado, até 26.880 pixels e 28 KiB. Animações não são executadas. Ctrl+S preserva os bytes BMP indexados recebidos; outras imagens são exportadas como PPM. Abra a imagem salva no explorador ou via brfs:. Não é um visualizador de mídias arbitrárias.

## 184 | Favoritos e sugestões de endereço

Ctrl+D salva o endereço atual; Ctrl+B ou F7 abre favoritos. Ctrl+Shift+T reabre a última aba fechada desta sessão, preservando preferências de modo de rede/leitura e realizando a navegação explicitamente. Após dois caracteres na barra, até cinco endereços de histórico e favoritos locais aparecem; setas selecionam, Tab preenche sem navegar, Enter ou clique abre. Não consulta serviços de sugestão externos.

## 185 | Full HD e renderização

make iso-fhd gera build/kernel-fhd.iso (1920x1080x32), independente de 800x600 e HD. make executar-fhd REDE=0 abre offline; make internet-fhd usa gateway público HTTPS, make internet-fhd-direta usa REDE=3. O núcleo reserva 8.294.400 bytes de RAM física mapeada exclusivamente para o back-buffer e exclui essa região do alocador de quadros. A VM padrão usa 64 MiB; não execute em hardware físico. Superfícies de 320x200 podem ser apresentadas em escala 4, com hit-test correspondente; a rasterização usa cópias/fills de linhas otimizados.

## 186 | Papel de parede

No painel Configurações, tecla 7 ou botão Papel alterna Aurora, Grade e Minimal. No BRSH, PAPEL informa a preferência; PAPEL aurora, PAPEL grade e PAPEL minimal aplicam a escolha. Preferência salva em /furya-papel.txt no BRFS quando persistente. A interface não altera o papel de parede do computador hospedeiro. F12 mostra e restaura as janelas.

## 187 | Painel do Furya Web em Full HD

Em janela larga (ao menos 1400 pixels e altura útil), o navegador apresenta ações de pesquisa, favoritos, histórico, salvamento, cópia do endereço e diagnóstico de rede. Passar o mouse sobre um link destaca a linha e mostra seu destino sem navegar; clique ou Enter continua necessário. O painel não é um navegador moderno e não executa JavaScript. Histórico local apenas em RAM, exceto favoritos escolhidos.

## 188 | Furya Draw e ponteiro privado (Linguagem P)

No menu Iniciar procure Furya Draw ou Desenho. A tela de 320x200 oferece quatro cores, desenho ao pressionar/arrastar, botão Limpar e tecla Q/Esc para encerrar. EXEMPLO desenho abre o código P editável; F7 compila e roda. O arquivo programas/p/avancado/desenho.lp também compila como ELF32. Desenho é temporário nesta versão.

grafico_ponteiro() é ABI nativa 89 e função P (efeito io), retorna -13 sem superfície ou durante blood, 0 quando solto/fora do canvas ou sem foco, ou inteiro positivo cujo quociente por 16777216 é a geração do gesto (1–127). Subtraia 1 do resto por 16777216; x é o resto por 65536 e y o quociente por 65536. Gestos iniciam no canvas, são cancelados ao sair, e nunca consultam coordenadas de outras janelas/processos. grafico_clique() continua a fila de cliques; o novo ponteiro é uma amostra, não captura todos os eventos intermediários. A superfície P selecionada recebe orçamento de 32 instruções por ciclo para melhorar fluidez (demais processos 4), com verificação de cada breakpoint e limites preservados.

## 189 | Internet: última resposta confirmada

furya:rede distingue IPv4 obtido por DHCP de última resposta pública aceita pelo Furya Web. Registra em RAM código HTTP, modo HTTP direto / HTTP gateway / HTTPS gateway e segundos desde a resposta, sem guardar URL adicional. O cartão Rede mostra que houve resposta pública nesta sessão, não que a conexão ainda esteja disponível. Erros do gateway sem cabeçalho de origem não confirmam internet. Atualize a página interna com F5; teste real apenas ao abrir um link. make testar-web-status-publico exige internet e usa QEMU temporário, não é parte da regressão padrão.

## 190 | Cache de DNS e confiabilidade TCP

O DNS nativo mantém até oito endereços públicos em cache de RAM, com TTL mínimo da cadeia CNAME/A limitado a 300 segundos. TTL zero ou resultados privados não são armazenados; nova descoberta DHCP limpa o cache; renovação do mesmo IPv4 preserva o cache até o TTL. A consulta BRSH DNS nome sempre consulta o resolvedor; recarregar HTTP direto pode reaproveitar resultado válido. O diagnóstico mostra entradas e acertos. Não há DNSSEC nem DNS TCP.

TCP guarda segmentos fora de ordem dentro do limite total de resposta de 32 KiB e só entrega bytes contíguos ao socket. Retransmissões conflitantes e sequências fora da janela são rejeitadas; FIN antecipado espera o preenchimento da lacuna. Continua limitado a um transporte por vez e não equivale a uma pilha TCP completa de produção. Testar DNS cache com serviços públicos é opcional: make testar-dns-cache-publico.

## 191 | Dock Full HD e encaixe de janelas

O dock centralizado de 1920x1080 apresenta ícones e estado das oito janelas. Ctrl+Alt+esquerda/direita encaixa a janela ativa em uma metade da tela; repetir o lado ou Ctrl+Alt+baixo restaura a geometria anterior. Ctrl+Alt+cima maximiza. Arrastar o título até uma borda lateral em Full HD apresenta contorno de prévia e encaixa ao soltar. Arrastar título encaixado restaura o tamanho original. Resoluções menores só encaixam quando os limites mínimos do aplicativo permitem. As operações não alteram documentos, rede ou arquivos.

## 192 | Furya Dev: aplicativo P com API real

No menu Iniciar busque Furya Dev, ou EXEMPLO dev e F7. O programa escrito em Linguagem P consulta o endpoint público GitHub API /repos/python/cpython/languages somente após R ou clique Consultar. Valida JSON, converte bytes em KiB e apresenta quatro linguagens (Python, C, C++, Shell) em barras; não são todas as linguagens do repositório. Use make internet-fhd ou REDE=2/3. HTTPS é verificado pelo gateway do host. Offline ou API indisponível resulta em mensagem controlada, sem números inventados. O exemplo também compila como ELF32; make testar-p-dev-publico é opcional online e testar-p-dev-offline não acessa a internet.

## 193 | Fila de navegação das abas

O único transporte TCP permanece limitado; solicitações explicitamente iniciadas em outra aba aguardam em fila FIFO de até três abas, sem interromper a transferência anterior. Fila tem prazo de 30 segundos. Esc ou fechar aba cancela a espera, fechar navegador cancela todos os pedidos ativos e pendentes. Uma aba em fila não envia GET até obter transporte. Os históricos e documentos continuam separados. Não equivale a múltiplas conexões simultâneas.

## 194 | Atalhos de janelas e menu

Alt+Tab alterna entre a janela ativa e a anterior aberta; Alt+F4 fecha a janela ativa (buffers do editor mantêm seu estado existente). Clique duplo no título maximiza/restaura. O menu Iniciar ajusta a quantidade de resultados à altura, aceita roda/setas e exibe barra de rolagem quando necessário. Ctrl+Alt+setas continua a controlar encaixe; Esc fecha menus.

## 195 | Compressão HTTP do gateway

O gateway público pode solicitar e descomprimir gzip/deflate no host: entrada comprimida até 1 MiB + 64 KiB, saída descomprimida até 1 MiB, integridade do fluxo validado pelo zlib, sem múltiplos membros nem lixo ao final. Fluxos inválidos, compressão desconhecida e expansão excessiva são recusados. Se HTML válido exigir mais de 1 MiB descomprimido, o gateway tenta uma única vez a mesma URL com identity para permitir leitura parcial limitada; não aplica esta alternativa a JSON ou imagens. A VM recebe conteúdo sem compressão; os limites de 28 KiB e leitor continuam válidos. HTTP direto nativo ainda solicita identity, sem descompressão nativa.

## 196 | Progresso e interrupção do navegador

Na transferência ou espera de rede, o botão R vira X para interromper. Esc também cancela; F5 solicita recarga explicitamente. Quando ainda não há documento renderizado, o cartão mostra fila/conexão/resposta e bytes realmente recebidos no buffer de 32 KiB (incluindo cabeçalhos); a barra representa ocupação do limite, não porcentagem de download. Após cancelar, uma resposta anterior não deve substituir a próxima página.

## 197 | Conversões de cadeia na Linguagem P

cadeia_para_inteiro aceita sinal opcional, espaços horizontais e dígitos decimais, faixa -2147483648 a 2147483647. cadeia_para_real aceita ponto ou vírgula, sinal, até quatro casas decimais e faixa -214748.3648 a 214748.3647. Na VM os reais são ponto fixo; no ELF são double/x87, portanto comparações de fronteira devem respeitar a representação numérica. Entrada inválida ou overflow falha de forma isolada, não retorna um número fictício. EXEMPLO conversoes demonstra e make testar-p-conversoes valida VM, ELF e falhas.

## 198 | Abrir Web pelo BRSH

NAVEGADOR sem argumentos abre o aplicativo; NAVEGADOR https://example.com/ abre endereço explícito; NAVEGADOR --REDE abre furya:rede sem GET inicial. NAVEGADOR --PESQUISAR linguagem c consulta DuckDuckGo Lite e NAVEGADOR --WIKI linguagem c consulta Wikipédia. Para HTTP nativo, NAVEGADOR --DIRETO http://example.com/ requer VM REDE=3; endereços privados são recusados. Comando aceito/encaminhado não significa resposta recebida; consulte o navegador. Use URL entre aspas quando contiver operadores do shell, como &.

## 199 | Página inicial Full HD

O Furya Web em janela ampla apresenta marca, estado da rede, cartão de busca e controles. Clique Pesquisar coloca o foco no campo; nenhuma consulta é transmitida antes de Enter. Os links, busca local e histórico da página furya:inicio continuam funcionando sem internet. Janelas menores mantêm layout compacto.

## 200 | Suavização de imagens

BMP indexado de 8 bits é exibido com interpolação bilinear RGB de aritmética inteira no navegador/explorador. PPM, outras imagens e superfícies nativas permanecem com amostragem original. A suavização é exclusivamente visual: Ctrl+S exporta bytes do BMP recebido, não a imagem interpolada. Cores, origem, dimensões e limites de arquivo continuam válidos.

## 201 | Abrir documentos pelo explorador

No BRFS, selecione HTML, TXT, MD, JSON, LP, BRSH ou BMP/PPM e pressione Ctrl+Enter para abrir no Furya Web. Em janela larga há botão Abrir Web no rodapé. A busca do explorador também admite Ctrl+Enter sobre o resultado. A abertura é local brfs:/ sem alterar arquivo nem fazer GET. FAT externo deve ser importado antes. Imagens acima do limite do navegador continuam disponíveis no explorador.

## 202 | Desktop e métricas

As cartas mostram processos ativos, RAM livre em MiB, entradas reais no BRFS; Full HD mostra segundos de atividade e KiB de arquivos. F12 exibe a área de trabalho. Clique no cartão Furya Code para abrir o editor e no cartão Rede para diagnóstico. Nenhum indicador presume disponibilidade de internet sem resposta pública anterior.

## 203 | Entrada de mouse entre quadros

O driver PS/2 mantém uma fila circular de até 31 bordas do botão com coordenadas e pulsos do relógio. O desktop consome as bordas em ordem mesmo quando a rasterização Full HD ocupa um quadro; o movimento contínuo continua coalescido e a última posição do arraste é aplicada antes de soltar. Em saturação a fila antiga é descartada e o estado vivo reconcilia a borda recente. Duplo clique usa o timestamp do evento e continua sujeito à janela temporal do gesto. A API P grafico_ponteiro continua amostra da superfície; grafico_clique mantém sua fila privada.

## 204 | Desligar a máquina virtual
No painel superior, clique em Desligar; pelo teclado, Ctrl+Esc, procure Desligar e pressione Enter. A caixa de confirmação explica que alterações não salvas serão perdidas. Salve antes; Esc, Enter ou Cancelar fecham a caixa sem desligar. Clique no botão vermelho Desligar ou pressione D para confirmar. O Furya sincroniza o disco virtual BRFS persistente e solicita S5 ao QEMU/TCG com chipset PC PIIX4. Se a sincronização falhar ou o ambiente virtual não for reconhecido, mantém o sistema ligado e informa a falha. Não desliga o computador físico. No QEMU GTK, Ctrl+Alt+F alterna tela cheia e Ctrl+Alt+G libera a captura de mouse/teclado. make testar-desligamento testa cancelamento, fechamento real em 800x600 e Full HD, plataforma não suportada e arquivo persistente em disco temporário.

## 205 | Laboratório x86-64: execução Linux e Windows

A edição gráfica estável do Furya é x86-32; o laboratório x86-64 separado valida modo longo, CPL3, VM, ELF64 e PE32+. Para construir e testar sem disco real: make -C experimentos/x86_64 testar. O perfil PROC_PREEMPT_LOCAL=1 comprova dois processos com CR3/páginas/pilhas/TLS/SSE separados, preempção PIT a cada cerca de 20 ms e isolamento de seis exceções de usuário (PF supervisor, GP, UD, escrita RX, execução NX e scratch supervisor). Kernel não preemptado em CPL0; sem fork/exec geral ou SMP. O perfil padrão permanece separado.

O laboratório Linux usa ELF real, glibc local opt-in, chamadas de memória, arquivos, threads, sinais clássicos, duplicação de descritores e temporários privados. eventfd2: contador não bloqueante, semáforo e aliases. epoll: ADD/MOD/DEL, nível, 8 registros por descritor e cursor circular, pipe/eventfd/timerfd. timerfd: CLOCK_MONOTONIC PIT 100 Hz, one-shot/periódico/absoluto, contagem de expirações. poll/epoll: prazo finito 1–10000 ms em processo single-thread, HLT entre interrupções; timeout 0 imediato. epoll_pwait: máscara NULL. Esperas indefinidas/multithread, sockets completos e APIs gráficas Linux estão pendentes.

PE32+ aceita um descritor KERNEL32.dll, 1–11 imports suportados por nome, IAT RO/NX e shim RX: GetCurrentProcessId, ExitProcess, GetStdHandle, WriteFile, CreateFileA, ReadFile, CloseHandle, SetFilePointerEx, GetFileSizeEx, VirtualAlloc, VirtualFree. VirtualAlloc no perfil de teste: 8 regiões privadas até 64 KiB, 64KiB alinhadas, reserva+commit e RO/NX ou RW/NX; VirtualFree release exato. Arquivos persistentes abertos pelo Win64 permanecem somente leitura. Não é Wine/Windows completo, não carrega DLLs gerais e não instala Chrome. Consulte docs/COMPATIBILIDADE_CHROMIUM.md e docs/CI_CD.md no repositório para os comandos de regressão específicos. Github Actions valida ISO x86-32 e os perfis x64, sem dados pessoais.

## 206 | Migração técnica da Linguagem P para código de máquina

A sintaxe PT-BR e os exemplos existentes são preservados. A estratégia é reimplementar o compilador/VM nativos por módulos em Assembly x86, montados em instruções reais, com interfaces estáveis e testes diferenciais antes de retirar a implementação antiga. O compilador hosted original (P para C e ELF32) continua sendo uma ferramenta separada, não parte da migração da VM do Furya. Não se declara a reescrita integral antes de validar paridade dos tipos, controle, funções, módulos, IO, erros e depuração. A documentação técnica acompanha cada etapa.

## 207 | Linguagem P: ALU e aritmética decimal nativas (Assembly)

A ALU da VM P agora usa instruções x86 montadas de nucleo/p_numerico.S. ADD/SUB/IMUL/IDIV/SETcc, comparação de 64 bits por pares de 32 bits, verificação de overflow e divisão por zero; divisão INT_MIN/-1 não dispara exceção de CPU. Operações retornam status separado e só escrevem o resultado no sucesso. Inteiro assinado de 32 bits, decimal real fixo de 4 casas (escala 10000), intervalo -214748.3648 até 214748.3647, divisão com truncamento em direção a zero; arredondamento de meio afasta de zero. Entrada/saída decimal, conversão, operações, raiz por busca binária, potência inteira -31..31 e arredondamento escritos em Assembly. Não há FPU/SSE, libc ou libgcc no núcleo numérico i386.

A sintaxe da linguagem permanece: real x = 1.25; real y = x * 2; exibir(y);. As mensagens de erro de divisão por zero e overflow continuam controladas pela VM. O compilador de bytecode e as regras de tipos/efeitos/serviços ainda são C; migração integral é gradual. A versão C anterior existe somente como referência de testes fora do kernel. make testar-p-numerico compara operações em AMD64 e i386 freestanding, make testar-p-reais executa programas e diagnósticos reais na VM QEMU, e make testar-manual verifica os exemplos. Não modifica os projetos LinguagemP ou Shell originais.

## 208 | Compilar P para código de máquina dentro do Furya

No editor Furya Code, crie /soma.lp, digite o programa abaixo e salve com Ctrl+S. Pressione F1 para abrir o terminal. Execute COMPILAR-P /soma.lp soma. O compilador dentro do guest cria /apps/soma.brx, com código de máquina i386, entrada e checksum BRX1. Use VER /apps/soma.brx para validar o pacote e EXECUTAR-APP /apps/soma.brx para rodar em ring3. A saída esperada é resultado 42 e retorno 0. Não exige compilação no Nobara. F7 continua executando via VM P, inclusive recursos ainda não portados ao backend nativo.

~~~lp
inicio(){
    inteiro a=20;
    inteiro b=22;
    exibir("resultado ");
    exibir(a+b);
    retorne 0;
}
~~~

Para recompilar um aplicativo existente: COMPILAR-P /soma.lp soma --SUBSTITUIR. A gravação só acontece após frontend e backend validarem a fonte completa; erro de compilação preserva o pacote anterior. O backend suporta inicio() simples, locais inteiros/lógicos/constantes, + - * / %, negação, comparações, controle de fluxo e laços, exibir inteiro ou texto literal e retorne. Erros aritméticos imprimem diagnóstico português e retornam 1. Máximo 4 KiB de código e textos por BRX, 64 células locais e pilha de operandos 128. Textos são enviados em blocos de até 256 bytes conforme ABI; cadeias vazias não geram chamada de saída. No marco inicial ainda não gerava reais ou funções; as extensões são descritas nos capítulos 211 e 218. Agregados, módulos, objetos dinâmicos e serviços gráficos/rede/IPC continuam na VM F7. Este backend produz instruções x86 diretas (sem interpretação) e inclui rotinas de impressão em Assembly; o frontend residente ainda é C enquanto avança a migração. Teste técnico: make testar-p-nativo, em QEMU offline com disco descartável.

## 209 | Laboratório x64: executáveis vindos do volume BRFS

O perfil de teste EXEC_BRFS_LOCAL=1 BRFS_LOCAL=1 executa, em QEMU descartável, dois arquivos x64 que não existem no binário do kernel. O loader resolve VFS BRFS3 RO, valida bytes, carrega ELF64 estático e PE32+ com três APIs KERNEL32, cria imagem privada, executa ring3 e recupera 4096 quadros após exit. ELF/PE truncados são recusados antes de criar VM. Somente a fixture com marcador sintético específico é executada; modo padrão e volume sem marcador não iniciam arquivos. Não use disco pessoal nessa prova. Reproduzir: make -C experimentos/x86_64 BRFS_LOCAL=1 EXEC_BRFS_LOCAL=1 testar. Veja docs/COMPATIBILIDADE_CHROMIUM.md para perfil completo e limites. Ainda não é integração de desktop x64/Chrome ou execução geral de binários Linux e Windows.

## 210 | Driver de rede RTL8139 do laboratório x64

O perfil RTL64_LOCAL=1 enumera PCI barramento 0, identifica RTL8139 (10ec:8139), valida BAR de E/S de 16 bits e reserva quatro páginas supervisor RW/NX de RAM física 0x213000–0x217000 para DMA. Configura reset, RX/TX por polling sem IRQ da placa, envia ARP e valida a resposta do gateway virtual 10.0.2.2 para o endereço 10.0.2.15. Prazo de dois segundos pelo PIT, no máximo 32 quadros descartados, comprimento/endereços/MAC/CRC delimitados; desliga DMA e restaura configuração PCI (bus mastering fica desabilitado se reset falhar). Na ausência de placa não habilita DMA. Teste: make -C experimentos/x86_64 RTL64_LOCAL=1 testar. QEMU restrict=on; não há DHCP, DNS, TCP, TLS ou internet x64 nesta prova.

Na edição estável x86-32, o anel RX RTL8139 de 8 KiB passa a ter margem física adicional para cabeçalho/CRC e quadro no limite do DMA. Os buffers RX/TX são zerados após reset concluído e antes de ativar a placa; índices e CAPR continuam circulares. make testar-rede usa somente QEMU e servidores sintéticos; não testa placas físicas.

## 211 | Funções e recursão no compilador P nativo

Agora COMPILAR-P aceita funções escalares próprias, até oito, com até oito parâmetros inteiros/lógicos, retorno inteiro/lógico ou vazio, locais/constantes e chamadas aninhadas/recursivas. Exemplo: salve /fatorial.lp no Furya Code, execute COMPILAR-P /fatorial.lp fatorial e EXECUTAR-APP /apps/fatorial.brx. Resultado esperado 720 e retorno 0.

~~~lp
funcao inteiro fat(inteiro n){
    se(n<=1){retorne 1;}
    retorne n*fat(n-1);
}
inicio(){
    exibir(fat(6));
    retorne 0;
}
~~~

ABI interna i386: argumentos da esquerda para a direita na pilha, CALL/RET reais, frame EBP privado de 64 células (256 bytes) zeradas, retorno EAX e descarte dos argumentos pelo chamador. A entrada principal é separada; salto nunca atravessa função, chamada entra no prólogo, laço vai ao corpo. O compilador analisa a altura de pilha de cada domínio e o maior uso de operandos; antes de alocar frame checa a página de pilha de 4 KiB e a profundidade máxima de 12 (contando inicio). Recursão excedente termina com diagnóstico e retorno 1, não com page fault. A capacidade efetiva pode ser menor conforme a expressão; o executável permanece limitado a 4 KiB incluindo runtime e textos. Este marco suportava inteiros/lógicos; reais foram adicionados no capítulo 218. Registros, parâmetros agregados/refinados, referências e módulos ainda ficam na VM F7. Teste: make testar-p-nativo, QEMU offline.

## 212 | Memória da máquina virtual P em Assembly

A execução F7 continua com a mesma sintaxe e depurador; o núcleo de pilha e endereçamento local agora é Assembly x86 (nucleo/p_memoria.S). Sete rotinas: p_vm_empilhar/retirar/local/salto/referencia/vetor/matriz. Pilha de 128 operandos, 64 células por quadro, 2048 instruções. Pop nunca cruza base do quadro, salto precisa de índice não negativo menor que o total de instruções. Referências aceitam um ou dois níveis, cada célula 0..63; vetores e matrizes validam descritor e índice antes de ler/escrever. Retorno 1 sucesso, 0 descritor/limite inválido, -1 índice inválido. Em falha, SP/PC e saída não são alterados. C adapta somente diagnóstico e estado; outros serviços/dispatch da VM ainda são C. Teste: make testar-p-memoria, i386 freestanding e AMD64; make testar-p-referencias testar-p-matrizes testar-p-fluxo.

## 213 | Scanner do compilador P em Assembly

O compilador residente agora usa scanner Assembly em nucleo/p_lexer.S, tanto no caminho F7 quanto no COMPILAR-P. Classificação ASCII de letras/dígitos; nomes começam com letra ou sublinhado, até 23 bytes, dígitos permitidos depois do primeiro. Palavras-chave exigem fronteira de token; inicio_extra não é inicio. Espaços, tab, LF, CR, comentários #, // e /* ... */; comentário sem fechamento gera diagnóstico na posição final. Número literal positivo até 2147483647, rejeição de overflow antes da multiplicação; lookahead decimal com ponto e dígito seguinte. Texto UTF-8 passou a ser copiado e decodificado pelo scanner Assembly (capítulo 267). Cursor não avança quando símbolo/palavra não casa; nomes longos/parcial numérico conservam posição diagnóstica. O parser recursivo, tipos, IR e parte do backend ainda são C. O marco inicial executava 300 mil entradas; ampliação dos capítulos 267–270/275 comprova 800 mil casos por ABI e manual com 28 exemplos.

## 214 | IPv4 real no driver RTL8139 x64 (laboratório)

RTL64_LOCAL=1 agora envia DHCP DISCOVER e REQUEST por UDP/Ethernet; valida OFFER e ACK (transação, MAC, portes, tamanhos, checksum IP/UDP quando presente, máscara /24, servidor 10.0.2.2, lease positiva, IP concedido). A rede QEMU restrict=on pode omitir opção de roteador; quando presente deve ser 10.0.2.2, o gateway desta fixture. A prova usa o IP concedido 10.0.2.15 para ARP real e ICMP echo com nonce/checksum verificados. Os quatro descritores TX são usados em sequência e o buffer DMA só é reusado depois de a posse retornar ao host; RX circular e prazo PIT de 2 s por fase. O teste captura somente os pacotes virtuais e verifica DORA 1/2/3/5, ARP pedido/resposta, ICMP echo/resposta. Ausência de placa não habilita DMA; no fim reseta a placa. Reproduzir: make -C experimentos/x86_64 RTL64_LOCAL=1 testar. Ainda não é pilha de rede residente, DNS/TCP/TLS ou internet x64; a edição estável possui Furya Web separado.

## 215 | Socketpair Linux no laboratório x86-64

A syscall 53 socketpair(AF_UNIX, SOCK_STREAM|SOCK_NONBLOCK, 0, sv) cria um par privado de extremos, ambos RDWR, opcional SOCK_CLOEXEC. Um par por runtime de laboratório, duas filas circulares de 4 KiB supervisor; descritores 3..10 compartilhados com VFS. read/write dão bytes em ambos os sentidos, escrita parcial quando falta espaço, EAGAIN quando vazia/cheia, EOF após consumo e fechamento do par, EPIPE sem SIGPIPE se escritura impossível. dup/dup2/dup3 preservam descrição aberta e só o último close remove a fila própria; fstat anuncia S_IFSOCK, fcntl exige NONBLOCK. Poll/epoll de nível integrados, sem comunicação externa. Não há bind/listen/connect geral, socket IP, SCM_RIGHTS, bloqueio, IPC entre processos genéricos ou SIGPIPE. Trace Linux de 1024 registros em quatro páginas supervisor; duas páginas para filas, validação no mapa Multiboot. make -C experimentos/x86_64 GLIBC_LOCAL=1 MODULO_LIBC=1 testar.

## 216 | VirtualProtect no perfil Windows PE32+ x64

O carregador aceita agora 1–12 imports próprios KERNEL32.dll por nome, incluindo VirtualProtect. A chamada VirtualProtect(addr,size,PAGE_READONLY/PAGE_READWRITE,&old) arredonda para páginas, valida o intervalo dentro de uma única alocação VirtualAlloc existente e todas PTEs/grupos antes da mudança. Old corresponde à primeira página; buffer de saída RW validado e disjunto do intervalo alterado. Somente RO/NX e RW/NX; flags executáveis, sobreposição, tamanho/ponteiro inválido ou cruzamento de grupo retornam FALSE sem mudar páginas nem o valor antigo. ReadFile em buffer recém RO falha; voltar a RW preserva conteúdo. Ainda não oferece PAGE_EXECUTE, VirtualQuery, DLL geral ou Wine/Windows completo. make -C experimentos/x86_64 testar executa prova PE real, IAT RO/NX e shim RX.

## 217 | Send, recv e shutdown em socketpair

No par AF_UNIX privado, send usa syscall 44 (sendto com destino NULL e tamanho 0), flags MSG_DONTWAIT e MSG_NOSIGNAL; recv syscall 45 aceita MSG_DONTWAIT e MSG_PEEK, com origem NULL. PEEK copia sem consumir. shutdown (48) aceita SHUT_RD/WR/RDWR: bytes já recebidos continuam legíveis, EOF após drenagem, direção oposta usa EPIPE quando encerrada. Poll e epoll suportam RDHUP (0x2000), disponibilidade e HUP; saída de erro não confunde estado da fila. Sem sendmsg/recvmsg/SCM_RIGHTS, AF_INET, bloqueio de processos ou rede externa. A prova glibc confirma DONTWAIT, PEEK, troca nos dois sentidos, shutdown parcial, RDHUP, EOF e EPIPE; todos descritores e filas recolhidos no fim.

## 218 | Reais no código de máquina P compilado

COMPILAR-P agora aceita decimal fixo de quatro casas (escala 10000), faixa -214748.3648..214748.3647, promoções de inteiro verificadas, + - * /, negação, comparações mistas, raiz, potencia, arredondar, exibir real, parâmetros e retorno reais. A representação é a mesma da VM F7; não usa ponto flutuante x87 ou SSE. Modelo i386 de 1536 bytes montado a partir de p_numerico.S, independente de posição, sem relocação externa e byte a byte idêntico no host AMD64/alvo i386. É copiado para RX do BRX somente se o programa usa operações reais; chamadas cdecl e resultado na pilha privada, com reserva de runtime de 128 bytes no prólogo. Limite total ainda 4 KiB. Overflow, divisão zero, raiz negativa e potência inválida terminam com diagnóstico e retorno 1. Conversões para cadeia dinâmica e agregados permanecem na VM.

~~~lp
funcao real dobro(real x){retorne x*2;}
inicio(){
    real x=dobro(1.25);
    exibir("real ");
    exibir(x);
    exibir(" raiz ");
    exibir(raiz(4));
    exibir(" pot ");
    exibir(potencia(2.0,3));
    exibir(" arred ");
    exibir(arredondar(-1.5));
    se(x>2){exibir(" ok");}
    retorne 0;
}
~~~

Salve /reais.lp, COMPILAR-P /reais.lp reais, EXECUTAR-APP /apps/reais.brx. Resultado: real 2.5 raiz 2.0 pot 8.0 arred -2 ok. make testar-p-nativo comprova compilação e execução ring3 real, comparação mista, promoção, erros controlados e preservação de pacote anterior.

## 219 | Reserva supervisor e margem do kernel x64

O mapa Multiboot RAM tipo 1 agora valida op11, oito páginas 0x21d000–0x225000: pipe 4 KiB, snapshot de pressão 4 KiB e tabela de quadros ampla 24 KiB (3072 entradas de 64 bits). O módulo de boot é copiado antes de limpar a região, mapeada supervisor RW/NX, sem sobreposição com DMA, socketpair/trace, pool de usuário ou kernel. O fechamento final de pipe zera a fila física; a liberação de VM apaga snapshot e entradas. A checagem do kernel abaixo de 2 MiB não foi relaxada; a relocação recupera margem para os próximos serviços. make -C experimentos/x86_64 testar valida mapa, recursos, PTEs e recolhimento.

## 220 | Transferência UDP/TFTP no laboratório x64

RTL64_LOCAL=1 estende DHCP/ARP/ICMP com UDP real para servidor TFTP virtual 10.0.2.2: RRQ de prova64.txt, valida DATA bloco 1 e bytes da fixture, responde ACK, verifica posse do descritor TX antes de resetar. UDP com checksum, IP/MAC/portas validados e payload pequeno, sem gravar arquivo; ordem RRQ/DATA/ACK verificada na captura PCAP temporária. QEMU restrict=on, diretório TFTP descartável, nenhum arquivo pessoal ou internet pública. A placa ainda é resetada no fim; o próximo passo é driver residente e sockets UDP. Teste make -C experimentos/x86_64 RTL64_LOCAL=1 testar.

## 221 | Despacho de instruções básicas da VM em Assembly

Oito opcodes de bytecode são interpretados inteiramente pelo despacho p_vm_basico em nucleo/p_memoria.S: VALOR, LER, GUARDAR, ZERAR, SALTO, SALTO_FALSO, SALTO_VERDADE e DESCARTAR. Contexto com ponteiros de locais/pilha/SP/PC, base do quadro e comprimento do código; IDs e offsets da ABI verificadas por _Static_assert. Empilhar/retirar dentro de 128 operandos, local em 0..63, comprimento e salto validados. ZERAR valida base e tamanho antes de rep stosd; salto condicional consome condição como antes. Retorna 1 executado, 0 não tratado, códigos negativos específicos de diagnóstico. C somente adapta estado e mensagens destes opcodes; outros ainda são despachados em C. make testar-p-memoria verifica 100 mil estados diferenciais em AMD64/i386, e F7 continua com depurador.

## 222 | Quadros de chamada e retorno P em Assembly

p_vm_chamada/p_vm_retorno em nucleo/p_memoria.S gerenciam quadro de 264 bytes: 64 células de 32 bits, PC de retorno e base da pilha. Cada processo até 12 quadros, parâmetros escalares/agregados validados pela assinatura C e número de células (até 64); valida profundidade, base/SP, entradas/retornos do código e todas as referências do contexto antes de mudar quadro. Novo quadro zerado, argumentos copiados na ordem de declaração, SP volta à base dos argumentos e PC aponta para a função. Retorno grava valor na pilha do chamador, restaura PC/SP, decrementa profundidade e zera quadro inativo. Erros controlados, sem publicação parcial. O compilador verifica tipos/assinaturas e outros serviços ainda em C. make testar-p-memoria prova 30 mil estados diferenciais, inclusive falta de argumentos, limites e guards; make testar-p-funcoes-registro testar-p-depurador confirma paridade de funções e depuração.

## 223 | Driver de rede residente e socket UDP IPv4 no laboratório

NET64_LOCAL=1 exige RTL64_LOCAL=1, GLIBC_LOCAL=1 e MODULO_LIBC=1. Após DHCP/ARP/ICMP/TFTP, o driver fica ativo até o final do laboratório, com estado PCI, IP, fila RX e DMA privados do kernel; no final zera DMA, restaura PCI e desliga a placa. Antes de habilitar qualquer DMA verifica a assinatura CPUID do QEMU TCG; mesmo com NIC presente, se assinatura ausente não transmite (PCAP vazio). Não usar em máquina física.

A syscall 41 socket(AF_INET, SOCK_DGRAM|SOCK_NONBLOCK, 0) abre um FD UDP privado (protocolo 0/17, CLOEXEC opcional), ENETDOWN sem NIC/TCG, um socket por vez, porta local rotativa 49153..49215. sendto (44) exige sockaddr_in IPv4 do gateway virtual 10.0.2.2, porta TFTP 69 ou a porta da resposta previamente validada; tamanho até 512 bytes, flags DONTWAIT/NOSIGNAL. Outros IPs são recusados. recvfrom (45) lê datagrama validado por IP/MAC/checksum/portas, devolve sockaddr_in do par se solicitado; DONTWAIT, EAGAIN sem dados, buffer e comprimento de saída validados antes de receber. Cópias entre ring3 e supervisor conferem todas as PTEs; fstat tipo socket, dup e último close limpam estado privado. Não é UDP público ou implementação completa: sem bind/connect, DNS, TCP, TLS, sendmsg, bloqueio ou renovação geral DHCP. Prova real glibc cria socket, pede fixture TFTP e confirma DATA/ACK capturados separadamente do teste interno do driver.

## 224 | Disponibilidade do socket UDP e cache de datagrama

O socket IP de laboratório participa de poll e epoll: uma datagrama de até 512 bytes pode ser capturada em cache supervisor independente do buffer de transmissão; poll/epoll não a consomem, somente recvfrom. EFAULT ao receber não descarta a datagrama; POLLIN permanece até leitura, POLLOUT quando TSD disponível, POLLERR em falha. O prazo finito do PIT já existente devolve cedo com pacote disponível. Último close zera cache e origem, porta rotaciona no próximo socket para evitar dados antigos. A prova glibc valida EAGAIN, destino recusado, ponteiros supervisor rejeitados, poll/epoll e recuperação de DATA após EFAULT; PCAP verifica a segunda sessão TFTP por socket AF_INET de ring3. Sem hardware ou rede pública. Reproduzir: make -C experimentos/x86_64 RTL64_LOCAL=1 NET64_LOCAL=1 GLIBC_LOCAL=1 MODULO_LIBC=1 testar.

## 225 | Vetores e matrizes locais em código P nativo

COMPILAR-P aceita vetores/matrizes locais de elementos escalares (inteiros, reais, lógicos ou índices literais de texto) dentro das 64 células privadas do frame. O backend verifica descritores base/comprimento e base/linhas/colunas antes de emitir. Cada acesso usa comparação sem sinal para rejeitar índice negativo ou além da dimensão, ANTES de calcular endereço SIB baseado em EBP. P_ZERAR inicia todas células; acesso de matriz calcula linha*colunas+coluna após validar ambos os eixos. Erro imprime diagnóstico e encerra com retorno 1. Exemplo:

~~~lp
funcao inteiro soma(inteiro n){
    inteiro v[3]; inteiro m[2][2];
    v[1]=n; m[1][0]=2;
    retorne v[1]+m[1][0];
}
inicio(){
    real r[2]; r[1]=1.25;
    exibir("arrays "); exibir(soma(40));
    exibir(" real "); exibir(r[1]*2);
    retorne 0;
}
~~~

Salve arrays.lp, COMPILAR-P /arrays.lp arrays, EXECUTAR-APP /apps/arrays.brx. Resultado arrays 42 real 2.5. O limite de 4 KiB do pacote continua; parâmetros de agregados gerais seguem VM. make testar-p-nativo verifica descritores adulterados e índices inválidos (retorno 1) em ring3.

## 226 | Quatro sockets UDP privados com cache por porta

No COMBO NET64_LOCAL=1 há até quatro sockets AF_INET DGRAM/NONBLOCK, porta local rotativa 49153..49215 sem colisões entre slots ativos, peer de resposta e cache independentes. O dispatcher recebe UDP do gateway virtual validado, procura a porta local nos slots ativos, guarda para o destino correto mesmo quando outro FD está em poll/recv. Cache comporta uma datagrama até 512 bytes e, se cheia, preserva a primeira. Cada último close zera somente seu slot, cache e peer; alias mantém o socket. Prova glibc faz três transferências TFTP, duas simultâneas, verifica bytes e ACKs nas portas correspondentes e limita quinto socket (inclusive alias). Continua restrito ao gateway virtual e sem bind/connect UDP geral. Reproduzir: make -C experimentos/x86_64 RTL64_LOCAL=1 NET64_LOCAL=1 GLIBC_LOCAL=1 MODULO_LIBC=1 testar.

## 227 | Prazo de concessão DHCP no driver residente

Relógio de rede monotônico de boot separado de ticks reajustados por aplicações Linux: incremento PIT 100 Hz; lease DHCP anunciada deve ser positiva, uso limitado a 24h e prazo verificado antes de TX, RX e consulta de prontidão. Se expirou, o driver reseta, zera DMA, desabilita estado ativo e retorna ENETDOWN; não usa endereço vencido. A renovação automática geral ainda não está implementada. No laboratório NET64, teste explícito ao final injeta expiração e confirma desligamento e código ENETDOWN; ausência de NIC/TCG continua segura.

## 228 | TCP/HTTP real em rede virtual do laboratório x64

TCP64_LOCAL=1 requer NET64_LOCAL=1/RTL64_LOCAL=1/GLIBC_LOCAL=1/MODULO_LIBC=1. Depois de DHCP, ARP, ICMP e TFTP, a prova do driver resolve ARP de 10.0.2.100, conecta TCP para porta 8080, valida SYN-ACK, confirma ACK, envia GET /prova64 HTTP/1.0 e reconstrói resposta de texto da fixture (limite fixo), valida IP/TCP checksum, portas, MAC aprendido/gateway e números de sequência/ACK. ACK para dados e FIN do servidor, envia FIN e espera ACK. Prazo PIT e limite de quadros; falhas não inventam resposta. O servidor é programa Python stdio criado por guestfwd QEMU restrict=on, não serviço de rede pública. Captura PCAP comprova SYN/SYN-ACK, GET, corpo HTTP e FIN dos dois lados; TCG oculto bloqueia tráfego. É uma prova interna do driver, não socket TCP de aplicação ainda; não possui TLS, DNS público ou navegador x64.
Teste: make -C experimentos/x86_64 RTL64_LOCAL=1 NET64_LOCAL=1 TCP64_LOCAL=1 GLIBC_LOCAL=1 MODULO_LIBC=1 testar.

## 229 | Registros locais e parâmetros por valor no compilador P nativo

COMPILAR-P aceita campos de registros locais, registros aninhados e vetores de registros dentro das 64 células do frame; cópia por valor preserva snapshot de todas as células, inclusive sobreposição. Atribuição/argumento registro usa EMPILHAR/GUARDAR_REGISTRO com limites do intervalo antes de copiar; funções podem receber registro por valor e devolver escalar inteiro/lógico/real. ABI cdecl interna copia todas as células dos argumentos para frame privado (até 64/máximo 8 parâmetros), preserva ordem; caller-clean de 32 bits. Retorno de registro como agregado, referências, globais, módulos e cadeias dinâmicas ainda não suportados neste backend.

~~~lp
registro item{inteiro n;real x;}
funcao inteiro altera(item a){a.n=7;retorne a.n;}
inicio(){
    item a; a.n=42; a.x=1.25;
    item b=a;
    exibir("reg "); exibir(altera(b)); exibir(" ");
    exibir(a.n); exibir(" "); exibir(b.n); exibir(" ");
    exibir(b.x); retorne 0;
}
~~~

Resultado reg 7 42 42 1.25; a alteração do parâmetro não modifica o argumento do chamador. Prova QEMU verifica vetor de registros e cópia independente, código inválido não publica BRX parcial. make testar-p-nativo.

## 230 | Retorno de registros P em código de máquina

COMPILAR-P suporta agora função que devolve registro local por valor. A largura (1..64 células de 32 bits) é deduzida dos P_RETORNAR_REGISTRO e verificada em todo o domínio antes de validar as chamadas, inclusive recursivas. O callee conserva EBP do chamador e endereço de retorno em registradores; REP MOVSD copia as células da pilha de operandos para a região do chamador, substituindo os argumentos. A origem termina abaixo de EBP-256; o destino inicia no mínimo em EBP-248. O callee restaura ESP/EBP, decrementa o contador de quadros e executa RET real. Sem apontadores para kernel, sem alias e sem extensão do frame. Retorno ausente em caminho alcançável termina com diagnóstico e status 1. Limites: 64 células/128 operandos/12 quadros, BRX 4 KiB; módulos, globais, cadeias dinâmicas e empréstimos ainda no F7.

~~~lp
registro item{inteiro n;real x;}
funcao item criar(inteiro n){
    item r;r.n=n;r.x=1.25;retorne r;
}
inicio(){
    item a=criar(42);
    exibir("ret ");exibir(a.n);exibir(" ");exibir(a.x);
    retorne 0;
}
~~~

Salve regret.lp, COMPILAR-P /regret.lp regret, EXECUTAR-APP /apps/regret.brx. Saída: ret 42 1.25. Provas incluem recursão, retorno de função sem argumentos e caminho sem retorno (status 1). make testar-p-nativo e make testar-manual.

## 231 | Socket TCP de aplicação Linux x64

TCP64_LOCAL=1 mantém opt-in, exige NET64_LOCAL/RTL64_LOCAL/GLIBC_LOCAL/MODULO_LIBC. Aplicação glibc em CPL3 abre AF_INET SOCK_STREAM|SOCK_NONBLOCK (CLOEXEC opcional, protocolo 0/6), conecta somente a 10.0.2.100:8080, EINPROGRESS até SYN-ACK confirmado. Um socket TCP, portas locais 49216..49231 rotativas; EBUSY se outro TCP ou UDP aberto, para não disputar DMA. Máquina de estados supervisor: fechado, SYN_SENT, estabelecido, erro; valida MAC/IP/portas, checksum, sequência e ACK. RX privado 1024 bytes, TX até 512 bytes, janela anunciada e controle de um envio pendente, prazos PIT; sem retransmissões gerais. poll/epoll indicam POLLOUT após handshake, POLLIN e RDHUP para dados/FIN, POLLERR em falha. getsockopt SOL_SOCKET/SO_ERROR devolve erro; send/recv, read/write e MSG_PEEK com PTEs validadas, EFAULT não consome dados; EOF após FIN e drenagem. shutdown(SHUT_WR) envia FIN, EPIPE em novo envio; último close limpa estado e tenta confirmar FIN dentro do prazo. fstat e dup/alias preservam descrição; sem bind/listen/accept, SHUT_RD ou TLS. Não é TCP geral nem acesso a sites públicos; servidor Python stdio e PCAP QEMU restrict=on confirmam duas conexões reais (driver e usuário), GET/resposta/FIN, ausência de NIC e bloqueio sem assinatura TCG. Reproduzir: make -C experimentos/x86_64 RTL64_LOCAL=1 NET64_LOCAL=1 TCP64_LOCAL=1 GLIBC_LOCAL=1 MODULO_LIBC=1 testar.

## 232 | Referências P locais de um e dois níveis em código x86

P_LER_REF e P_GUARDAR_REF passam a gerar instruções reais: referência é índice de célula 0..63, não endereço de memória arbitrário. Descritor estático verifica base e nível 1/2; MOV carrega índice, CMP unsigned/JAE rejeita negativo ou fora de limite antes de cada desreferência, NEG e SIB EBP-4-4*índice acessam somente frame privado. Valor a gravar fica em EBX; nenhum destino é alterado antes de validar toda a cadeia. Frontend preserva verificações de tipo, escopo e posse. Não permite ponteiros de hardware, referências a outro frame, globais, parâmetros por referência ou empréstimos. Erro controlado status 1.

~~~lp
funcao inteiro muda(inteiro n){
    inteiro a=n;inteiro b=1;
    inteiro *p=&a;inteiro **q=&p;
    **q=42;p=&b;*p=7;
    exibir("refs ");exibir(a);exibir(" ");exibir(**q);
    retorne b;
}
inicio(){
    real x=1.25;real *rp=&x;*rp=2.5;
    inteiro z=muda(40);exibir(" ");exibir(z);exibir(" ");exibir(x);
    retorne 0;
}
~~~

Salve refs.lp, COMPILAR-P /refs.lp refs, EXECUTAR-APP /apps/refs.brx. Saída: refs 42 7 7 2.5. make testar-p-nativo valida no QEMU e rejeita descritores adulterados no host; make testar-manual valida a semântica no interpretador F7.

## 233 | Globais P nativas compactadas em RAM de usuário

COMPILAR-P valida até 32 globais: escalares, constantes, vetores/matrizes e registros. A página RW/NX USUARIO_DADOS de 4096 bytes contém contador de quadros (offset0), bitmap de inicialização (offset4), células compactadas a partir do offset8. Cada agregado até 64 células; capacidade total 1022 células. Descritores são verificados antes de emissão, incluindo dimensão, identificador e capacidade. Inicialização em ordem, P_ZERAR_GLOBAL e P_GUARDAR_GLOBAL definem bit; leitura checa bit; escrita de constante inicializada termina status 1. Índices são validados por eixo com CMP unsigned; SIB absoluto usa apenas a região estática privada. Registros globais usam snapshot na pilha e checagem de largura antes de copiar. Cada processo BRX recebe página zerada, sem persistir valores de execução anterior. Sem módulos ou cadeias dinâmicas neste backend.

~~~lp
inteiro base=40;constante inteiro delta=2;
inteiro v[3];inteiro m[2][2];
funcao inteiro soma(){
    v[1]=base;m[1][0]=delta;
    retorne v[1]+m[1][0];
}
inicio(){
    exibir("glob ");exibir(soma());
    base=7;exibir(" ");exibir(base);retorne 0;
}
~~~

Salve globais.lp, COMPILAR-P /globais.lp globais, EXECUTAR-APP /apps/globais.brx: glob 42 7. Reexecução retorna a mesma saída; registro global greg 42 1.25 e índice negativo testados, capacidade inválida rejeitada no host.

## 234 | Multiplexação UDP e TCP na interface x64

O driver residente passa a encaminhar protocolos em ambas direções: tcp_pump valida e enfileira datagramas UDP; runtime_recv valida e encaminha segmentos TCP ao estado de conexão. Quatro slots de fila supervisor com 520 bytes, vinculados por ID e porta UDP ativa (op15/16); preserva o primeiro datagrama por slot, descarta não registrado/duplicado e limpa no close. A fila do driver e caches do kernel não expõem ponteiros ao usuário. Um TCP e até quatro UDP podem coexistir; ainda uma conexão TCP e sem bind/listen. Prova glibc envia RRQ, conecta TCP, consulta TCP primeiro, recupera UDP, depois envia GET e consulta UDP durante chegada de segmentos TCP, recebe HTTP completo e conclui FIN. PCAP confirma a quarta transferência TFTP de ring3 na porta49161 e a conexão TCP49216. Perfil sem TCP mantém o driver UDP anterior. Só rede virtual QEMU restrict=on.

## 235 | Retransmissão TCP limitada, relógio e perda de prova

Stop-and-wait: mantém cópia privada do segmento pendente (até512 bytes), sequência, flags, comprimento e prazo. ACK válido do par confirma e zera a cópia. Se não confirmado, retransmite a mesma sequência pelo timer monotônico de boot: reenvio após 25 ticks, depois 50 e 100, até três tentativas respeitando prazo máximo de 200 ticks para SYN/dados e 100 para FIN; ETIMEDOUT quando expira. Não é controle de congestionamento completo, nem reordenação genérica. TCP64_RETRY_LOCAL=1 (exige TCP64_LOCAL=1) injeta descarte do primeiro SYN da prova de usuário ANTES do DMA, sem injetar em perfil normal; o temporizador transmite o SYN reservado e o PCAP confirma handshake e GET. A prova de laboratório verifica marcador de reenvio real, não afirma simular perda na internet. Reproduzir make -C experimentos/x86_64 RTL64_LOCAL=1 NET64_LOCAL=1 TCP64_LOCAL=1 TCP64_RETRY_LOCAL=1 GLIBC_LOCAL=1 MODULO_LIBC=1 testar.

## 236 | Intervalos refinados P no backend de código de máquina

P_GUARDA_REFINAMENTO gera CMP signed e JL/JG para valores fora de [min,max], inclusivo, respeitando inteiro e real de escala10000. Até 32 descritores; min<=max, ID e tipos de parâmetros/retorno verificados, lógica e registro refinados não permitidos. A guarda de argumento/atribuição é emitida pelo frontend, valor de retorno refinado também verificado no epílogo. Erro REF001 antes de armazenar valor inválido; caminho sem retorno refinado também termina status1. Globais escalares refinadas usam a mesma guarda. Relocalizações de destinos especiais mantêm faixa uint16 sem wrap (_Static_assert), BRX máximo 4 KiB.

~~~lp
inteiro{0..100} g=42;
funcao inteiro{1..12} mes(inteiro{1..12} n){retorne n;}
funcao real{0.0..10.0} nota(real{0.0..10.0} n){retorne n;}
inicio(){
    exibir("refina ");exibir(mes(7));exibir(" ");
    exibir(nota(8.5));exibir(" ");exibir(g);retorne 0;
}
~~~

Salve refina.lp, COMPILAR-P /refina.lp refina, EXECUTAR-APP /apps/refina.brx: refina 7 8.5 42. QEMU verifica argumento/retorno dinâmicos fora do intervalo e função sem retorno; host recusa metadados adulterados.

## 237 | Pool supervisor de rede x64 e margem do kernel

Op12 do validador Multiboot exige duas páginas RAM tipo1 completas de 0x225000 até 0x227000, sem sobreposição com intervalos reservados. Após copiar e validar o módulo de boot, checa PDE supervisor RW/NX e zera 8192 bytes. Layout: 0x225000 estado até4000 bytes, 0x226000 requisição TX 520, 0x226208 RX 520, 0x226410 caches UDP 4*520. As verificações NASM/ABI asseguram que não se sobrepõem. O estado não ocupa BSS abaixo de 2 MiB; DMA permanece separado em 0x213000..217000 e reservado op9. Ao desligar driver, zera/verifica pool, inclusive ausência NIC/TCG. Testes de mapa recusam reserva incompleta/sobreposição; QEMU e captura confirmam ausência de transmissão em modo não autorizado. Kernel máximo integrado termina 0x1fb07a.

## 238 | Relógio monotônico Win64 em ring 3

O contador boot_ticks64 é incrementado pelo IRQ0 PIT (~100 Hz) e não reinicia com o runtime de processo. O driver residente de rede usa o mesmo relógio. GetTickCount64 devolve contador*10 em milissegundos; QueryPerformanceCounter escreve LARGE_INTEGER de ticks e QueryPerformanceFrequency escreve 100 Hz. Resolução real ~10 ms, não é contador de alta precisão. As duas consultas validam toda a região de 8 bytes RW antes de escrever; ponteiros supervisor/IAT RO retornam FALSE sem alterar memória. Planner PE admite 15 imports distintos por nome, endereços próprios shim RX, IAT RO/NX, sem DLL externa; prova PE26 verifica monotonicidade, frequência e ponteiros inválidos, status43 e 4096 quadros recuperados. Reproduzir make -C experimentos/x86_64 testar.

## 239 | Cadeias literais P: operações sem alocação

COMPILAR-P usa identificadores de literal como deslocamentos na tabela de texto RX. O modelo i386 em nucleo/p_modelos_x86.S resolve o handle somente após validar índice e terminador NUL dentro da tabela. Tamanho em bytes, igualdade/diferença por conteúdo e contem_texto (busca byte a byte com limites), inclusive vazio e termo ausente; parâmetros e retorno cadeia por valor transportam handle, não endereço arbitrário. Modelo Assembly é idêntico no host e alvo i386, sem relocações; make testar-p-nativo verifica os bytes e execução.

~~~lp
funcao cadeia nome(cadeia a){retorne a;}
inicio(){
    cadeia s=nome("furya os");
    exibir("txt ");exibir(tamanho_texto(s));exibir(" ");
    exibir(contem_texto(s,"os"));exibir(" ");
    exibir(s=="furya os");exibir(" ");exibir(s!="outro");
    exibir(" ");exibir(contem_texto(s,""));
    exibir(" ");exibir(contem_texto(s,"ausente"));
    exibir(" ");exibir(""=="");retorne 0;
}
~~~

Salve textoops.lp, COMPILAR-P /textoops.lp textoops, EXECUTAR-APP /apps/textoops.brx: txt 8 1 1 1 1 0 1. Não é contagem de caracteres Unicode, transformação de caso ou normalização; operações dinâmicas suportadas constam nos capítulos242–243.

## 240 | Renovação DHCP ociosa na rede x64

No instante da concessão calcula T1=metade da lease limitada a 86400s e prazo final em ticks de boot. Antes de criar socket, se nenhum TCP/UDP aberto e T1 atingido, driver envia DHCPREQUEST unicast ao gateway virtual validado, fonte/ciaddr igual ao endereço concedido, sem opções de IP solicitado50 ou server identifier54. ACK deve ter mesmo endereço/MAC/XID, opções válidas e lease positiva; só então atualiza T1/prazo. Falha conserva concessão anterior e posterga até 10s ou expiração; no prazo final desativa DMA e retorna ENETDOWN. Atualmente não renova durante conexões ativas, nem trata alteração de endereço ou rebind geral. Teste QEMU força T1 somente depois de todos os FDs fechados, PCAP comprova DORA e novo REQUEST/ACK unicast, depois força expiração. Perfil UDP sozinho também aprovado. Sem rede pública. Reproduzir make -C experimentos/x86_64 RTL64_LOCAL=1 NET64_LOCAL=1 GLIBC_LOCAL=1 MODULO_LIBC=1 testar.

## 241 | GetLastError e SetLastError no perfil PE32+ Win64

Estado DWORD privado da execução PE26, zerado na entrada e na limpeza após recuperar quadros. SetLastError grava valor, GetLastError consulta; sucessos preservam o último erro no recorte testado. Falhas de CreateFileA/ReadFile/CloseHandle/SetFilePointerEx/GetFileSizeEx, WriteFile de arquivo privado, VirtualAlloc/Free/Protect e QPC/QPF mapeiam caminhos específicos: arquivo ausente2, limite de descritores4, acesso negado5, handle inválido6, falta de memória8, parâmetro inválido87, nome inválido123, endereço inválido487, ponteiro não acessível998. Nem todos os casos Win32 são implementados; o estado é por execução do PE de laboratório, não TLS por thread. Importações por nome distintas até17, próprias em shim RX, IAT RO/NX. O executável PE real confirma persistência de erro após sucesso, erro de ponteiro/IAT, acesso negado e retorno43, 92/93 syscalls e quadros livres. Reproduzir make -C experimentos/x86_64 testar.

## 242 | Cadeias dinâmicas nativas, arena e coleta conservadora

Quando o backend usa concatenação/conversão em cadeia, a entrada BRX pede 8 páginas ao alocador nativo pela syscall13: 32 KiB RW exclusivos do processo (i386 sem NX por página). Arena de 64 slots x512 bytes com NUL, conteúdo até511 bytes; handle positivo 0x40010000|slot não é endereço; ponteiro/base/bitmap de ocupação guardados no cabeçalho da página privada USUARIO_DADOS offsets4080–4091. Ao usar operações de cadeia, reserva os últimos 16 bytes (globais até1018 células). Resolver valida tag, slot ocupado, faixa e alinhamento do heap e NUL, ou índice/terminador RX para literal. juntar/operador + e inteiro_para_cadeia (inclui negativo e INT_MIN) alocam slot e copiam conteúdo; exibir, tamanho, igualdade/diferença e contém aceitam os dois tipos de handle. Ao atingir capacidade, GC conservador Assembly marca possíveis handles na pilha alinhada ESP..USUARIO_TOPO, todos os frames/argumentos atualmente vivos, e dados0..4080. Ocupação fica intersectada com marcas; falsos positivos retêm slots, mas não liberam handle vivo. Slot reutilizado é zerado em 512 bytes. Limite de 511 bytes ou 64 slots todos vivos termina status1; alocador do kernel recolhe todas páginas ao sair. Sem GC preciso, movimentação de objetos, alocação além de 64 ou completa biblioteca de strings. Páginas privadas e F7 permanecem independentes.

~~~lp
cadeia g="fixo";
inicio(){
    cadeia a=inteiro_para_cadeia(42);g=juntar(g,a);
    inteiro i=0;
    enquanto(i<150){cadeia t=inteiro_para_cadeia(i);i+=1;}
    exibir("gc ");exibir(a);exibir(" ");exibir(g);retorne 0;
}
~~~

Salve arenagc.lp, COMPILAR-P /arenagc.lp arenagc, EXECUTAR-APP /apps/arenagc.brx: gc 42 fixo42. Provas também concatenação em função, duas execuções, 64 slots vivos e comprimento 520 recusados; make testar-p-nativo.

## 243 | Conversões nativas cadeia, inteiro e real

cadeia_para_inteiro resolve handle e valida espaços/tab, sinal opcional, dígitos e fim; acumula em unsigned com guarda 214748364 e último dígito 7/8, aceita INT_MIN e rejeita transbordo. Cadeia_para_real usa modelo Assembly p_real_ler montado dentro da imagem BRX, valida sinal, casas fracionárias até4 e intervalo fixo escala10000. A saída numérica é escrita em célula RW da pilha validada (não confundir retorno negativo com código de erro). real_para_cadeia chama modelo real_texto, limita buffer temporário a 20 bytes na pilha e copia resultado terminado para slot privado; rotinas têm ABI interna, sem libc. Modelo texto é byte a byte igual no host/i386 e sem relocadores externos. Guarda de pilha ampliada no caso real+texto. Erro de conversão imprime diagnóstico e status1 antes de publicar resultado. Sem operações Unicode completas, conversões de formatos externos ou gerência de módulos.

~~~lp
inicio(){
    cadeia a=real_para_cadeia(-12.5);
    exibir("conv ");exibir(a);
    real x=cadeia_para_real(a);
    inteiro n=cadeia_para_inteiro(" -2147483648 ");
    exibir(" ");exibir(x);exibir(" ");exibir(n);retorne 0;
}
~~~

Salve converte.lp, COMPILAR-P /converte.lp converte, EXECUTAR-APP /apps/converte.brx: conv -12.5 -12.5 -2147483648. make testar-p-nativo testa overflow "2147483648" e precisão "1.00001" como erros controlados.

## 244 | Texto Unicode P em código de máquina

O modelo i386 seletivo valida UTF-8 (1–4 bytes por ponto de código, rejeita overlong, surrogate e > U+10FFFF), com entradas resolvidas por handle RX/arena. tamanho_caracteres conta pontos de código, não grafemas; comeca_com e termina_com comparam bytes após validar ambas cadeias. trecho_texto recebe início a partir de zero e quantidade de pontos de código. maiusculo/minusculo convertem ASCII e Latin-1 (sequências C3 implementadas), não todos os idiomas. aparar_texto remove espaço, TAB, LF e CR das bordas; repetir_texto verifica multiplicação e o teto de 511 bytes. substituir_texto faz substituição byte a byte sem sobreposição; contar_partes e parte_texto validam UTF-8, delimitador não vazio, índice base zero, preservam partes vazias. Retorno de cadeia ocupa slot privado; tamanho inválido/UTF-8 malformado sai status1. Sem normalização Unicode nem segmentação de grafemas.

~~~lp
inicio(){
    cadeia a=aparar_texto("  ação café  ");
    exibir(tamanho_caracteres(a));exibir(" ");
    exibir(maiusculo(a));exibir(" ");
    exibir(trecho_texto(a,0,4));exibir(" ");
    exibir(repetir_texto("ç",3));retorne 0;
}
~~~

Salve unicode.lp com UTF-8, COMPILAR-P /unicode.lp unicode, EXECUTAR-APP /apps/unicode.brx: 9 AÇÃO CAFÉ ação ççç. Teste QEMU com FAT descartável usa fontes com acentos e UTF-8 malformado, partes, separador vazio, índices e excesso de 511 bytes.

## 245 | Tempo, relógio e aleatório P nativos

agora() chama syscall4 e multiplica ticks PIT por10 (ms, contador 32 bits com wrap). esperar(ms) aceita 0..600000, arredonda para cima a ticks, dorme cooperativamente via syscall12 em blocos de até1000 ticks e não retorna valor; o kernel continua escalonando outros processos. aleatorio() usa estado xorshift32 privado (USUARIO_DADOS+4092), inicializado a partir de PID e ticks, retorna 0..2147483647. Não é gerador criptográfico. data_hora() usa RTC syscall88, cadeia de19 bytes, sem fuso horário automatizado.

Exemplo: inicio(){inteiro a=agora();esperar(30);exibir(agora()-a>=30);exibir(" ");exibir(tamanho_texto(data_hora()));retorne 0;} Saída esperada 1 19. QEMU também prova espera de10010 ms em dois blocos e rejeição de espera negativa.

## 246 | BRX2: código i386 multipágina

Cabeçalho continua família BRX1, versão2/ABI1, tamanho de código e checksum verificados, entrada menor que o comprimento. Imagem de código/textos/rotinas até32768 bytes (8 páginas) mapeada em USUARIO_IMAGEM 0x40020000, apenas leitura para CPL3. Última página é zerada além do comprimento; falha de alocação reverte os quadros; base/entrada conferidas. Página BRX1 em 0x40000000 mantém ABI antiga de 4096 bytes, e em BRX2 recebe uma instrução de erro UD2 para não executar conteúdo antigo. Pilha, dados e heap privados preservados; o i386 sem NX por página não oferece o bit NX do laboratório x64. O limite de armazenamento é também condicionado ao volume BRFS (BRFS2 ~6 KiB por arquivo; BRFS3 suporta arquivos maiores). COMPILAR-P publica BRX2, apenas após validar toda imagem. VER exibe versão/bytes. SDK externo BRX1 permanece padrão.

Reproduzir make testar-p-nativo: cabeçalhos e mutações host, BRX2 Unicode >4096 bytes em QEMU, BRX1 cálculo 42, tentativa de escrever segunda página RX gera PF vetor14 código7 (somente processo termina), kernel ativo, todos os quadros recuperados. Não é ELF dinâmico nem compatibilidade Linux geral.

## 247 | Arquivos privados P nativos

ler_arquivo(nome), escrever_arquivo(nome, texto), arquivo_existe(nome), listar_arquivos(), remover_arquivo(nome), renomear_arquivo(origem,destino), anexar_arquivo(nome,texto), tamanho_arquivo(nome), ler_trecho_arquivo(nome,início,quantidade). Modelo Assembly usa syscalls BRX64–70, 82–87 no ring3. Escrita transacional e leitura snapshot em blocos até256 bytes; fechamento confirma, erro aborta. Cadeia de texto no máximo511 bytes, sem NUL interno; nomes validados pelo kernel, sem travessia de diretórios. Namespace BRX /dados-apps/<nome do BRX>, distinto da VM P /dados-p/<fonte>.lp. Não acessa disco real nem arquivos pessoais do hospedeiro.

Exemplo: inicio(){escrever_arquivo("nota.txt","Furya");exibir(tamanho_arquivo("nota.txt"));exibir(" ");exibir(ler_arquivo("nota.txt"));remover_arquivo("nota.txt");retorne 0;} Compilar/rodar como BRX: 5 Furya. QEMU prova escrita em dois blocos, anexar, renomear, listar, reexecução, isolamento entre apps e rejeição de ../escape.txt.

## 248 | IPC entre programas P e executáveis nativos

ipc_publicar(nome) cria endpoint próprio (nome ASCII minúsculo, dígitos, _ e -, até24 bytes); ipc_localizar(nome) devolve PID ou errno negativo; ipc_enviar(pid,texto) aceita 1..128 bytes UTF-8 válido, sem NUL/DEL ou controles exceto TAB/LF/CR. ipc_enviar_hex(pid,hex) aceita pares hexadecimais 2..256 caracteres, incluindo bytes NUL. ipc_receber() e ipc_receber_hex() retornam cadeia (hex minúsculo). ipc_status() consulta último resultado e ipc_origem() último PID recebido; valores negativos indicam erro (fila vazia -11, payload inválido -22, endpoint inexistente -2). O modelo i386 usa syscalls20–24, offsets dados4072/4076 separados das globais, fila kernel8 mensagens por canal. IPC não abre rede; ipc_fechar() encerra, saída de processo limpa caixa. Texto recebido inválido é consumido, status -22 e origem0; recebimento sem dados retorna cadeia vazia. Sem bloco de espera implícito: esperar(10) em laço se status -11.

Exemplo: inicio(){ipc_publicar("p_self");inteiro p=ipc_localizar("p_self");ipc_enviar_hex(p,"4f4b002a");exibir(ipc_receber_hex());ipc_fechar();retorne 0;} Saída BRX: 4f4b002a. QEMU confirma BRX↔ELF, UTF-8, hex misto, origem, fila vazia, controles rejeitados, ciclo de vida e quadros recuperados.

## 249 | Argumentos e ambiente privado P nativos

quantidade_argumentos() e argumento(i) analisam linha ASCII até127 bytes obtida pela syscall71, até9 itens de95 bytes, aspas simples/duplas, escapes fora de aspas simples, vazio permitido; índice0 é nome próprio do BRX pela syscall81 (na VM P é o caminho da fonte). Índices negativos, acima da quantidade, aspas/escape incompletos e décimo argumento causam diagnóstico e status1. EXECUTAR-APP expande parâmetros do shell e reconstrói linha com aspas; EXECUTAR preserva sintaxe literal. ambiente(nome) consulta snapshot privado recebido na criação por syscall76: nome até31, valor até95 bytes, ausente/inválido retorna cadeia vazia. Não lê ambiente do Linux host. Reprodução: EXPORTAR MODO=primeiro; EXECUTAR-APP /apps/args.brx "texto com espacos" "" terceiro. A prova QEMU verifica nome, contagem3, vazio, mudança de snapshot entre execuções, 9 argumentos e erro no décimo.

~~~lp
inicio(){
    exibir(quantidade_argumentos());exibir(" ");
    exibir(tamanho_texto(ambiente("AUSENTE")));retorne 0;
}
~~~

Sem argumentos e variável ausente: 0 0.

## 250 | DNS sobre TCP no laboratório x64

DNS64_LOCAL=1 exige TCP64_LOCAL=1. Mantém política de rede virtual: conexão somente 10.0.2.100:8080 (HTTP) ou 10.0.2.100:53 (DNS). O servidor de prova QEMU guestfwd usa stdin/stdout, sem rede pública. O aplicativo glibc em CPL3 abre segundo socket TCP após fechar HTTP: consulta DNS com prefixo de comprimento, ID 0x4242, pergunta A demo.furya.test, valida resposta completa e ponteiro comprimido, A 10.0.2.100, FIN. Captura PCAP comprova protocolo real e dados sintéticos. Sem resolvedor getaddrinfo, DNS público, DNS/UDP, TLS ou Chrome. Reproduzir make -C experimentos/x86_64 GLIBC_LOCAL=1 MODULO_LIBC=1 RTL64_LOCAL=1 NET64_LOCAL=1 TCP64_LOCAL=1 DNS64_LOCAL=1 testar.

## 251 | Metadados de sockets Linux AMD64

getsockopt(55) SOL_SOCKET: SO_TYPE, SO_DOMAIN, SO_PROTOCOL e SO_ERROR para socketpair AF_UNIX e sockets IPv4 UDP/TCP no laboratório; TCP consulta e limpa erro latente via driver após validar ambas regiões de escrita, UDP/UNIX sem fila assíncrona de erros. Opção não suportada retorna ENOPROTOOPT. getsockname(51)/getpeername(52) geram sockaddr em pilha supervisor, validam len e cada página de saída antes da cópia, aceitam truncamento consciente e devolvem comprimento real (AF_UNIX sem nome2, IPv4 16). TCP consulta porta local e remota reais via op20 do driver, IP concedido DHCP; sem conexão local 0.0.0.0:0 e getpeername ENOTCONN; UDP recebe porta local reservada desde socket() (diferença do Linux unbound), aprendizado TFTP não é connect e getpeername retorna ENOTCONN. Não permite novo destino, bind geral, listen ou opções de controle não implementadas. QEMU prova getpeername após HTTP, portas reais, EFAULT preserva len, cópia truncada, metadados UDP e AF_UNIX. Sem comunicação pública.

## 252 | FILETIME UTC e espera Win64

GetSystemTimeAsFileTime devolve FILETIME de 64 bits: segundos UTC desde 1970 (amostra RTC CMOS validada 1970–2099) ×10000000 +116444736000000000 + ticks PIT×100000 (100 ns por unidade FILETIME, resolução efetiva ~10 ms). Não há ajuste NTP, sincronização permanente nem precisão de 100 ns; tempo aproxima a amostra por ticks enquanto o PIT avança. Valida 8 bytes RW, ponteiro inválido preserva memória/LastError998; RTC indisponível mantém saída e LastError1117. Sleep(0..2000 ms) no perfil PE26 de laboratório usa ticks de boot com arredondamento conservador e espera sti/hlt; zero retorna imediatamente, intervalo fora do recorte (incluindo INFINITE) retorna sem esperar com LastError87. Sucessos preservam último erro; APIs são void e o comportamento de erro é recorte Furya, não SEH/Win32 geral. Até19 imports distintos próprios em IAT RO/NX e código RX. Prova PE real verifica diferença de pelo menos35 ms no relógio e FILETIME, erros e status43, 106/107 syscalls, 4096 quadros recuperados.

## 253 | Validação JSON nativa P

json_valido(cadeia) retorna 1 ou 0; json_tamanho(cadeia) conta elementos imediatos de vetor ou campos de objeto (duplicatas contam como campos nesta operação), JSON001 para documento inválido e JSON003 para tipo escalar. Modelo Assembly i386 valida documento completo, bytes UTF-8, whitespace, escapes, par surrogate alto/baixo, literais true/false/null, inteiro/fração/expoente sem avaliar valor numérico, vírgulas, chaves/colchetes e ausência de lixo após o documento. Máximo511 bytes, profundidade16 e recursão com guarda de pilha. NUL escapado é permitido em JSON válido, não NUL literal. As operações de extração de campo/índice e existência estão no capítulo254. Reproduzir make testar-p-nativo; QEMU testa casos válidos/inválidos, acentos, escapes, profundidade limite, tipo e quadros recuperados.

~~~lp
inicio(){
    exibir(json_valido("[1,true,null]"));exibir(" ");
    exibir(json_tamanho("[0,[],{},null]"));exibir(" ");
    exibir(json_valido("[1,]"));retorne 0;
}
~~~

Salve json.lp, COMPILAR-P /json.lp json, EXECUTAR-APP /apps/json.brx: 1 4 0.

## 254 | Extração de JSON em BRX P nativo

json_existe(doc,chave) retorna 0/1; json_obter(doc,chave) e json_indice(doc,índice) devolvem cadeia. Documento validado integralmente antes da busca. Campos do objeto são comparados por chave UTF-8 decodificada (inclusive escapes Unicode e pares surrogate), não somente bytes literais; duplicata equivalente produz JSON004, nunca seleciona arbitrariamente. Chave ausente em existe retorna0; campo/índice ausente em obter/indice produz JSON002; tipo incompatível JSON003. Índice zero-based. Valores cadeia são decodificados com escapes e UTF-8; NUL escapado no Valor obtido produz JSON005. Objeto/vetor/booleano/número/nulo retornam trecho original do documento sem whitespace exterior. Parser i386 usa buffer temporário de512 bytes e guarda de pilha adicional; profundidade16 e entrada511 bytes. Alocação após seleção compartilha arena e coleta de cadeias. QEMU prova chave literal/escapada, emoji de par surrogate, valor vazio, duplicata, ausência, NUL, índice negativo, 130 extrações e raízes GC.

~~~lp
inicio(){
    cadeia d="{\"a\":\"ação\",\"b\":[1,2]}";
    exibir(json_obter(d,"a"));exibir(" ");
    exibir(json_existe(d,"ausente"));exibir(" ");
    exibir(json_indice(json_obter(d,"b"),1));retorne 0;
}
~~~

Salve consulta.lp, COMPILAR-P /consulta.lp consulta, EXECUTAR-APP /apps/consulta.brx: ação 0 2.

## 255 | Aplicativos gráficos P compilados em código de máquina

cor_rgb(r,g,b) valida componentes 0..255 antes de combinar RGB24; inválido termina status1. grafico_abrir/apresentar/tecla/fechar/clique/ponteiro usam diretamente syscalls7,9,10,78,77,89 e superfície privada 320×200 do processo BRX. grafico_limpar, retangulo(x,y,l,a,cor), linha(x,y,fx,fy,cor), circulo(x,y,raio,cor), texto(x,y,cor,cadeia) empacotam coordenadas após verificar limites; dimensões do retângulo positivas são cortadas ao canvas; raio0..320, texto até64 bytes, vazio permitido. Cor inválida ou geometria fora da tela devolve -22 quando superfície aberta; sem superfície, -13. Apresentar copia quadro privado ao compositor. Tecla/clique sem evento retornam zero, use esperar(10) para aguardar sem busy-loop. O fechamento e a saída limpam superfície; não acessa framebuffer ou eventos host diretamente.

Exemplo: inicio(){grafico_abrir();grafico_limpar(cor_rgb(10,20,30));grafico_retangulo(20,20,100,80,cor_rgb(95,241,190));grafico_texto(5,5,16777215,"Furya P");grafico_apresentar();enquanto(grafico_tecla()==0){esperar(10);}grafico_fechar();retorne 0;} QEMU comprova pixels de retângulo/linha/círculo, texto, clique, ponteiro, tecla Enter10, coordenadas grandes recusadas e recuperação de quadros.

## 256 | Entrada de console P nativa e limite de escrita

ler(variável) aceita escalar cadeia/inteiro/lógico/real, vetor, matriz e globais mutáveis pelo temporário do frontend. O emissor calcula endereço da célula no frame, índices unsigned conferidos antes de abrir console. Modelo Assembly usa syscalls73/74/75, espera cooperativa5 ticks em caso de console ocupado ou leitura pendente, buffer privado256. Inteiro aceita espaço/TAB, sinal e INT_MIN; lógico 0/1 ou falso/verdadeiro sem distinguir caso; real usa modelo fixo de quatro casas; cadeia aloca slot. Valor inválido não altera destino e reabre a entrada; Esc termina retorno130, libera console no kernel. Console APP> mantém foco independente das outras janelas. Teste QEMU digita cadeia, número inválido, INT_MIN, lógico inválido/verdadeiro, real inválido/2.5, matriz, global, cancelamento e nova abertura.

Exemplo: inicio(){inteiro idade;exibir("Idade: ");ler(idade);exibir(idade);retorne 0;} Compilar e executar, digitar no campo APP> e confirmar Enter.

A syscall1 de impressão possui agora validação explícita de n<=256 antes da cópia para buffer kernel257, além do limite já existente na validação de páginas; n=0 retorna0 sem acessar ponteiro, n>256 retorna -22 e endereço inválido retorna -14. Prova BRX1 em CPL3 envia 257 e 1024 (recusados), zero com endereço supervisor (sem leitura), 1 com endereço inválido e 256 válidos; kernel e quadros preservados. É defesa em profundidade, não evidência de exploração anterior.

## 257 | HTTP cooperativo da Linguagem P em BRX

requisitar(url) e requisitar_trecho(url) são compilados em instruções x86 reais. Modelo residente usa syscalls90 (copiar URL até255 bytes e iniciar GET validado), 91 (poll, buffer512 RW conferido em blocos256 antes de qualquer cópia) e92 (cancelar), espera5 ticks entre EAGAIN. Identidade BRX = 0x80000000|PID, separada dos programas VM P; uma solicitação compartilhada no serviço GET, sem socket arbitrário nem conflito de PID. Saída do processo cancela sua própria solicitação; outro processo recebe -16 enquanto ocupada. Tempo limite15s, até3 redirecionamentos locais conforme serviço existente. Resposta textual até511 bytes; grande em requisitar produz cadeia vazia (-75), requisitar_trecho permite 511 bytes e informa parcial, erro offline/URL/imagem/HTTP mantém vazio e diagnóstico. A política de gateway é a mesma do navegador Furya Web estável: local virtual e, somente quando o usuário inicia explicitamente gateway de internet, HTTP/HTTPS com TLS no host. Não é TLS nativo, nem Chromium ou internet x64 livre.

Exemplo local em make executar REDE=1: inicio(){cadeia resposta=requisitar("/");exibir(resposta);retorne 0;} COMPILAR-P /rede.lp rede e EXECUTAR-APP /apps/rede.brx. Teste usa somente QEMU restrict=on/servidor virtual stdio, GET, limite, trecho, redirect, concorrência VM↔BRX, encerramento e offline.

## 258 | Compilação P com módulos BRFS

COMPILAR-P resolve usar "relativo.lp" a partir da árvore do fonte principal, no máximo8 fontes e 64 KiB totais, recusa travessia ../, caminhos absolutos, fonte ausente ou dependência circular. Deduplica dependências, declara registros/assinaturas/globais antes da emissão e compila o conjunto em uma imagem BRX2; funções, globais e tipos são resolvidos pelo frontend, sem módulos carregados dinamicamente em runtime. O backend valida unidade de origem de cada instrução e pode informar nome do arquivo e linha/coluna em erro de compilação. Falha não substitui BRX anterior. Executável continua isolado e usa namespace privado do nome BRX. Não há mapeamento de linha de runtime ou depurador nativo; Blood tests puros e relatórios de modelos verificados estão no capítulo259; provedores/efeitos de teste completos e depuração F7 permanecem na VM P.

Exemplo: base.lp contém funcao inteiro dobro(inteiro n){retorne n*2;}; main.lp contém usar "base.lp";inicio(){exibir(dobro(21));retorne 0;}. COMPILAR-P /main.lp main, EXECUTAR-APP /apps/main.brx: 42. QEMU testa três fontes, deduplicação de usar repetido, ciclo, confinamento, falta e erro em módulo, preservação do BRX e divisão zero em runtime.

## 259 | Blood tests puros e modelos verificados em BRX

A versão inicial de Blood test nativo permite cálculo, tipos, cadeias, JSON, chamadas transitivamente puras, mudanças de dados globais privadas, condicionais e laços. O backend verifica metadados de início/fim/resumo, pilha equilibrada, sequência e saltos confinados à faixa do teste, e percorre funções chamadas para recusar efeitos externos independentemente do caminho executado. No recorte original do marco106 todos os efeitos externos eram recusados; os provedores dos marcos107/109/110 estão descritos nos capítulos261/263/264. Entrada interativa e impressão arbitrária dentro de Blood permanecem recusadas no nativo. No modo nativo, aloca snapshot privado de uma página ou nove páginas com arena (syscall27), copia estado global, bitmap/raiz e 32 KiB de cadeias, zera locais e restaura integralmente após cada teste. Erros controlados de runtime saltam para o fim do Blood test restaurando ESP/EBP, registram falha, permitem os seguintes; afirmar falso imprime diagnóstico; resumo com falhas termina status1 antes de inicio. Não é recuperação de page fault de hardware, nem sandbox para executar código BRX arbitrário. Os relatórios de modelos finitos já verificados na compilação exibem nome e razão de estados alcançáveis/total; o código nativo não recalcula o modelo.

Exemplo: inteiro g=5;blood test muda{g=7;afirmar(g==7);}blood test restaura{afirmar(g==5);}inicio(){exibir(g);retorne 0;}
COMPILAR-P /blood.lp blood e EXECUTAR-APP /apps/blood.brx: dois Blood tests passam, resumo 2 passaram, 0 falharam, inicio exibe 5. QEMU prova GC, restauração de globais/arena, asserção falsa, divisão por zero e índice encerrando apenas o teste, continua próximo, bloqueia inicio, recusa efeito não suportado e modelo catraca 2/3.

## 260 | statx, getcwd, uname e limites Linux AMD64

statx(332) usa a mesma resolução e metadados privados de fstat/newfstatat; valida flags/máscara reservada, buffer de 256 bytes RW antes de gravar. Máscara devolvida 0x71f (tipo/modo/links/UID/GID/inode/tamanho/blocos); timestamps reais, btime, mount ID e atributos não implementados ficam zerados sem anunciar suporte. Blocos de512 são cálculo lógico do tamanho, bloco preferido4096, nlink1 (diretórios2), temporário aberto após unlink tem nlink0. AT_EMPTY_PATH consulta descritor, caminho relativo usa dirfd; sem symlink ou montagem real host. No marco inicial, getcwd(79) devolvia "/" + NUL; a partir do capítulo 274 há chdir/fchdir, caminho canônico e validação do buffer. uname(63) escreve seis campos de65 bytes em buffer validado: FuryaOS, furya-lab, x64-lab, versão experimental, x86_64 e (none); não falsifica identidade Linux. prlimit64(302) e getrlimit(97) consultam STACK real do contexto, NOFILE11 (3 padrão +8 privados) e CORE0; não alteram limites. QEMU glibc compara statx com stat legado, unlink/fstat, máscaras/erros, getcwd, identidade e limites reais. Não torna o laboratório uma distribuição Linux completa.

## 261 | Provedores Blood em código i386

Prover fs/rede recebe cadeia, relogio/aleatorio recebe inteiro. Dados privados reservados 4008–4027: máscara nos 4008 e quatro DWORD de estado nos 4012/4016/4020/4024. Globais começam em offset8 e neste recorte ocupam até1000 células. Cada teste zera provedores antes/depois do snapshot, cadeias dos mocks são raízes da coleta conservadora. O compilador valida bit de provedor e confinamento de todos os testes e funções transitivamente chamadas. Cada operação simulável emite CMP do estado TEST_FIM e desvio que impede a ABI real durante teste, inclusive dentro de funções usadas também por inicio. Fora de testes a ABI real permanece igual.

ler_arquivo e requisitar/requisitar_trecho devolvem cadeia do provedor ou vazia, arquivo_existe indica presença, escrever_arquivo descarta dados sem gravar, listar_arquivos retorna vazio, anexar/remover/renomear retornam -13; tamanho_arquivo devolve bytes ou -2 sem provedor. agora/aleatorio retornam mock ou zero; esperar valida 0–600000ms sem dormir. Sem rede, disco ou relógio reais durante essas operações. Exemplo: blood test t{prover relogio=42;afirmar(agora()==42);}inicio(){exibir("OK");retorne 0;} COMPILAR-P /t.lp t, EXECUTAR-APP /apps/t.brx. QEMU testa quatro provedores, ausência de gravação, função compartilhada usando tempo real após os testes, GC120 cadeias e resets.

## 262 | Pool supervisor VFS e PIE AMD64

Reserva op13 valida intervalo físico integral 0x227000 até 0x22c000 (20KiB, cinco páginas tipo1) sem sobreposição com op12. Usa 0x227000 para caminho VFS Linux/Win64, 0x228000 para destino de rename e 0x229000–0x22c000 para cópia mutável de ELF PIE das provas negativas; comprimento da cópia limitado a12KiB. Depois da cópia do módulo de boot e validação da PDE supervisor RW/NX, zera pool. No fim do laboratório zera e verifica os 20KiB. Endereços não mapeados para ring3; nenhum disco host. Teste de mapa recusa lacuna e região reservada sobreposta. Imagem máxima passou de 0x1ff07e para 0x1faa06, abaixo de2MiB, recuperando aproximadamente17KiB líquidos antes de novas APIs. Reproduzir bash ferramentas/ci_furya.sh x86-64 preempt-ata (TCG, rede virtual restrita e disco descartável).

## 263 | Recorte de bytes do provedor de arquivos

ler_trecho_arquivo(nome,offset,max) durante Blood usa modelo Unicode i386 op11, sem syscall de disco. Resolve handle do provedor, valida toda cadeia UTF-8, exige offset dentro do comprimento e em fronteira de caractere, max0–511. Fim é min(offset+max,n) recuado até fronteira; max positivo sem progresso enquanto ainda há bytes é erro. Offset no final e max0 em fronteira devolvem vazio. Provedor ausente, offset no meio de código UTF-8 ou tamanho inválido encerram apenas o teste, depois o próximo executa. Exemplo: prover fs="AçB"; afirmar(ler_trecho_arquivo("a",1,2)=="ç"); afirmar(tamanho_arquivo("a")==4);. QEMU também verifica recuo, vazio, ausência e três falhas independentes.

## 264 | Data, IPC, gráficos e argumentos simulados em Blood

data_hora() usa o provedor relogio em ms desde 1970-01-01 UTC; divide inteiros i386 e escreve AAAA-MM-DD HH:MM:SS na cadeia privada; int32 não negativo, máximo 1970-01-25 20:31:23 truncado a segundos, negativo é erro de teste. quantidade_argumentos()=0; argumento(0) e ambiente() devolvem vazio, outros índices falham. IPC publicar/localizar/enviar/fechar devolvem -13 e status -13; receber/hex devolvem vazio, status -13 e origem0. O estado IPC é zerado em ambas fronteiras. Gráficos de janela/eventos e desenhos devolvem -13, sem abrir superfície; cor_rgb continua pura. Exemplo: prover relogio=90061000; afirmar(data_hora()=="1970-01-02 01:01:01"); afirmar(grafico_abrir()==-13);. Entrada ler() e impressão arbitrária dentro de teste são recusadas estaticamente (diagnósticos Blood permanecem); funções transitivas também. F7 preserva implementação VM. Provas QEMU sem rede verificam data limite, ausência de IPC/GUI, argumentos, erros de data/índice e continuidade. Ainda não é compilador inteiramente Assembly nem depurador nativo.

## 265 | Tempo e topologia Linux AMD64

clock_getres(229) aceita CLOCK_REALTIME ou CLOCK_MONOTONIC, devolve timespec 0s/10.000.000ns, ponteiro opcional. Resolução é a frequência PIT100Hz real, não precisão de nanossegundos. gettimeofday(96) converte RTC UTC e PIT em segundos/microssegundos múltiplos de10.000, timezone UTC (estrutura opcional zerada). Valida ambos os destinos antes de gravar; se RTC não validado retorna EIO. time(201) retorna segundos e opcionalmente grava time_t64; ponteiro inválido EFAULT. getcpu(309) devolve CPU0/node0 no runtime monoprocessado; ambos ponteiros opcionais são validados antes de qualquer escrita. sched_getaffinity(204) consulta PID/TID próprio ou0, outros ESRCH; máscara mínima8 bytes alinhada a8 e retorna 8 bytes com bit0, não escreve a cauda. Não há setaffinity/SMP. Glibc real compara relógios/intervalos, confirma precisão, wrapper CPU_COUNT, erros de ID, ponteiros e atomicidade das cópias. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc.

## 266 | GetSystemInfo e GetNativeSystemInfo Win64

Perfil PE32+ de laboratório aceita 21 imports próprios KERNEL32, os dois novos resolvidos em shim RX nos offsets1088/1152, IAT continua RO/NX. Ambas APIs usam syscall interna 0x46590011; SYSTEM_INFO x64 48 bytes RW validados antes de escrever, arquitetura9 (AMD64), página4096, endereço mínimo0x400000, máximo fim da janela virtual menos1 (0xffffff no perfil PE amplo), afinidade1/CPU1, tipo8664, granulação 65536 dos slots VirtualAlloc; nível e revisão obtidos de CPUID família/modelo/stepping. Não há WOW64 ou SMP. Sucesso preserva LastError, ponteiro inválido mantém memória e configura 998, sem corrupção da IAT. Provas host recusam import ausente/duplicado e terminadores, aceitam subconjuntos em ordem livre; QEMU compara as duas estruturas e os campos reais. Perfil máximo 244 confirmações e10 ATA, kernel fim0x1fba06; padrão182 em build incremental. Não equivale a Windows completo.

## 267 | Literais de cadeia e posição do compilador em Assembly

p_lex_texto em i386 cdecl e AMD64 SysV lê desde após aspas iniciais, copia bytes UTF-8 preservados, decodifica escapes barra/aspas/n/t, reserva NUL e nunca ultrapassa capacidade informada. Status1 sucesso,0 sem aspas finais,-1 capacidade,-2 escape desconhecido,-3 escape incompleto; cursor no primeiro erro e n indica bytes copiados. C apenas associa o diagnóstico e publica texto_usado; erros não geram pacote BRX. p_lex_posicao conta linha/coluna de bytes a partir de1, truncadas a16 bits, pacote linha nos bits0–15 e coluna16–31. Mantém diagnósticos e dados de depurador originais; não conta grafemas. Host diferencial 100 mil textos com escapes/fronteiras, QEMU JSON Unicode/escapes e Blood nativo passaram.

## 268 | Literais numéricos e refinamentos no frontend Assembly

p_lex_literal_num usa buffer de32 (31 bytes + NUL), flags bit0 sinal negativo, bit1 permite fração; reconhece ponto decimal apenas seguido de dígito, preserva separador .. dos refinamentos. Retorna1 inteiro,2 decimal,0 ausente,-1 longo,-2 fração proibida, cursor exato. p_lex_numero_sinal acumula até 2147483647 ou magnitude2147483648 quando negativo, aceita INT_MIN e recusa excesso antes de publicar valor final. decimal_literal, limite_refinamento e caso_literal usam essas rotinas e o núcleo numérico Assembly existente. Escala real10000 inalterada. 100 mil fontes numéricas adicionais no teste diferencial dual ABI, host e QEMU escolha, refinamentos e reais aprovados.

## 269 | Tabela de nomes e símbolos do frontend em Assembly

p_lex_reservada consulta tabela ASCII exata e estática de45 palavras no código, sem alocação ou libc; case sensitivity original. p_lex_buscar_nome recebe base de registros cujo primeiro campo é char[24], n<=256 e passo24..65536. Compara até24 bytes, exige NUL, retorna índice ou -1. Busca inversa dos locais mantém sombreamento, direta para globais, funções, registros, campos, modelos, estados e nomes Blood. Os descritores e seu tipo/escopo seguem validados pelo parser C. 100 mil tabelas aleatórias, duplicatas e busca reversa/direta comparadas com oráculo dual ABI; palavra reservada, prefixo, ausência e campo sem NUL conferidos. Não é um parser inteiramente reescrito em Assembly.

## 270 | Publicação de instruções P em Assembly

p_front_emitir recebe base de instruções, contador, capacidade e descritor de quatro DWORD. Valida ponteiros não nulos, limite<=65536, índice menor que capacidade, unidade<=255 antes de escrever 16 bytes (opcode0,arg4,linha8,coluna10,unidade12 e padding zerado), incrementa contador somente no sucesso e retorna índice ou -1. Static_assert cobre layout no compilador. p_front_corrigir valida índice e altera apenas DWORD arg, preservando metadados. C continua descida recursiva, tipos, escopos, resolução de efeitos e templates do backend x86; F7 VM e depurador preservados. Teste diferencial com 100 mil emissões/correções e buffers sentinela; execução dual ABI. Comando make testar-p-lexer; make testar-manual iso verifica exemplos e gera imagem.

## 271 | ppoll e epoll_pwait2 AMD64

ppoll(271) recebe pollfd, quantidade e timespec RW; epoll_pwait2(441) recebe descritor, eventos, limite e timespec RO. Prazo finito 0..10s, nanossegundos 0..999999999, arredonda para cima a milissegundo e usa PIT100Hz (espera nunca termina antes do prazo por truncamento). ppoll bruto atualiza restante pela diferença de ticks, inclusive zero na expiração; epoll_pwait2 preserva timespec. Não permite máscara temporária de sinais nem infinito (ENOSYS), espera positiva multithread permanece recusada. EFAULT/EINVAL antes de modificar timeout ou eventos; reaproveita poll/epoll e validadores. Glibc prova: timeout30ms, timer antes do prazo, restante positivo, timespec inalterado em epoll, ponteiros e máscaras recusados. Perfil máximo245 confirmações +10 ATA, glibc203, final da imagem0x1fba06. Reproduzir bash ferramentas/ci_furya.sh x86-64 preempt-ata.

## 272 | RTL8139 fila TX e contenção DMA i386

O cursor circular escolhe o primeiro dos quatro TSD cujo OWN (bit13) indica disponibilidade de CPU, sem desistir apenas porque o próximo slot está ocupado. Se todos indisponíveis retorna falso e contabiliza erro; não toca buffer em DMA ativo. Guarda ponteiro nulo, comprimento e alinhamento 256 bytes; buffers têm endereços físicos identitários abaixo de RAM_PISO=32 MiB (não 16 MiB; o layout atual coloca-os perto de29 MiB). Kernel valida identidade supervisor no boot. Em falha de reset, escreve CR0/IMR0, tenta retirar bus master PCI pelo comando de16 bits, verifica leitura e registra falha de desativação; deixa driver indisponível, sem afirmar que hardware defeituoso confirmou DMA parado. Prova host todas 64 combinações de disponibilidade/cursor. QEMU rede restrict=on confirma DHCP, TFTP multibloco, ARP/ICMP, TCP/HTTP e recuperação do link, zero erros (35 confirmações). Não é driver genérico de placas reais nem teste de falha física de reset.

## 273 | Back-buffer padrão menor e reserva HD i386

Buffer estático supervisor dimensionado para 800x600x32 (1.920.000 bytes), antes 1024x768 (3.145.728 bytes), recupera 1.225.728 bytes da região de kernel limitada a32 MiB. Resoluções com mais pixels, inclusive perfil HD 1024x768, usam paginacao_reservar_video: mapa Multiboot tipo1 válido, sequência física livre alinhada, reserva antes da paginação e mapeamento identidade supervisor, checagem de sobreposição framebuffer e módulos. Se mapa não é válido e precisa de buffer maior não inicia modo gráfico; padrão mantém fallback estático. Sem alteração da resolução ou paleta da área de trabalho. Reproduzir make testar-video-hd testar-desktop (QEMU, discos temporários e sem rede); perfil HD mostrou back-buffer reservado 3145728 bytes no serial, desktop aprovado; kernel fim 0x1ed1588 no marco119.

## 274 | Diretório de trabalho e caminhos canônicos Linux AMD64

chdir(80) resolve o caminho com VFS privada e só altera cwd se o objeto for diretório; fchdir(81) valida descritor ativo do tipo diretório. O estado é ID de objeto, reiniciado na raiz a cada execução sequencial e compartilhado pelas threads do contexto. Caminhos absolutos ignoram cwd, AT_FDCWD relativo usa cwd, dirfd explícito mantém sua base. getcwd(79) usa op8 VFS_CWD_PATH: percorre pais com limite, monta cadeia canônica num scratch supervisor, calcula bytes incluindo NUL; alias /lib64 devolve /sistema/bibliotecas e /tmp devolve /temporarios. Diretório BRFS montado mantém caminho sob /volumes/brfs. ERANGE sem escrita se capacidade insuficiente, EFAULT em destino inacessível, ENOTDIR/EBADF/ENOENT preservam cwd. Escape acima da raiz continua EACCES, deliberadamente restrito. Provas host cobrem alias, raiz, caminho BRFS e buffer sentinela; glibc real cria/renomeia/remove temporário relativo, lê fixture relativa, valida chdir e fchdir. Não há acesso ao host, mkdir ou montagem geral.

## 275 | Emissão x86 e relocalização em Assembly

p_x86_anexar recebe base, contador, capacidade <=32768, origem e comprimento. Valida toda extensão antes de cópia REP MOVSB, inclusive wrap do contador; operação vazia é aceita, ponteiros nulos para dados não vazios recusados. Não suporta origem/destino sobrepostos. Sucesso incrementa usados; erro não publica bytes ou contador. p_x86_fix32 valida que os quatro bytes já foram emitidos e grava DWORD little-endian. Backend C chama essas rotinas em byte/u32/bloco, ajustes relativos e relocalização absoluta, preserva falhou sticky e nunca publica BRX parcial. Verificador de relocações limita quantidade/posição/ID a16 bits. Templates de instruções e validação continuam em C; a publicação de código e correção de DWORD agora executam instruções Assembly dual ABI. Teste adicional 100 mil blocos/relocações com sentinelas, total800 mil casos por ABI; host -Werror e módulo BRX em QEMU aprovados.

## 276 | GetFileType e GetCurrentThreadId Win64

Perfil PE32+ próprio: GetFileType via syscall0x46590012 distingue handles de stdout/stderr (FILE_TYPE_CHAR=2) e arquivos regulares VFS ativos (FILE_TYPE_DISK=1, inclusive RAMFS). Handle inválido devolve0 e LastError6; sucesso preserva LastError. GetCurrentThreadId usa syscall186, ID real do contexto sequencial; não cria threads Win64. Imports adicionais elevam tabela a23, ambos shims RX em offsets1216 e1280 da página; IAT RO/NX e validações de nomes/terminadores/duplicatas preservadas. Prova PE usa handle válido, inválido, console e ID do contexto e não acessa disco host.

## 277 | Recepção UDP IPv4: PEEK, TRUNC e sockaddr curta

recvfrom em AF_INET UDP aceita MSG_DONTWAIT, MSG_PEEK e MSG_TRUNC. Cache por slot conserva datagrama e prontidão de poll/epoll quando PEEK; TRUNC devolve comprimento integral mesmo se o buffer é menor (incluindo tamanho zero), sem copiar além do limite. Sem PEEK, consumo descarta o excedente e limpa cache. Antes de consultar cache/DMA, valida buffer e sockaddr apenas até min(addrlen,16), valida addrlen RW; comprimento negativo recusado, comprimento zero não escreve endereço, retorno addrlen=16. addr NULL ignora addrlen. EFAULT não consome datagrama; origem continua restrita ao gateway TFTP virtual. Prova glibc real lê prefixo/len integral sem consumir, sockaddr 2/0 bytes e sentinela, poll/epoll continuam prontos, truncamento consome apenas uma vez e TFTP ACKs reais confirmam protocolo. Não habilita rede pública ou connect UDP genérico.

## 278 | Pool de planos e relocações AMD64

Amplia reserva op13 a sete páginas tipo1 no intervalo supervisor 0x227000–0x22e000. Mantém dois caminhos VFS e cópia mutável PIE, acrescenta plano PT_INTERP 3352 bytes em 0x22c000 e tabela de relocações 2072 bytes em 0x22d000; plano principal conserva armazenamento original para uso durante validação do módulo no boot. Após copiar módulo e validar PDE RW/NX supervisor, zera todo pool; ao final verifica zero nos 28 KiB. O host recusa intervalos parciais/sobrepostos, QEMU testa relocações ELF/PE e negativos PT_INTERP. Sem acesso ring3 ao pool, nenhum dado de usuário persistente. Reduz crescimento da imagem de 2MiB: marco123 0x1fda06 para marco124 0x1fc4d6; 252 confirmações máximas +10 ATA.

## 279 | Modelos ALU inteiros em código x86 real

15 operações escalares têm modelo i386 montado em p_modelos_x86.S: somar/subtrair/multiplicar/dividir/resto, negar/valor absoluto, não/normalização booleana e seis comparações com sinal. Operandos saem da pilha (EBX direito, EAX esquerdo quando binário); resultado volta à pilha. Overflow usa JO/JZ explícitos para erro, divisão valida divisor0 e INT_MIN/-1 antes de IDIV, resto de INT_MIN por -1 devolve0 sem exceção. Comparações usam SETcc e MOVZX; saltos internos são resolvidos pelo assembler. Campos rel32 externos têm rótulos e são registrados pelo backend somente se dentro do modelo; modo real conserva modelo numérico e erro próprio. Modelos compilados host/i386 idênticos byte a byte. Prova QEMU do executável BRX verifica todas operações, 9 falhas independentes (divisor zero, overflow inteiro/real, abs/neg etc.) em dois programas Blood respeitando limite de oito testes; depois teste seguinte passa e quadros voltam ao total. Reproduzir python3 ferramentas/testar_p_nativo_alu.py build/kernel.iso (após make iso); incluido em testar-p-nativo. Não remove frontend/validador C nem depurador.

## 280 | Enumeração de pontes PCI i386

O buscador PCI usa fila de até256 barramentos e bitmap de visitados de256 bits, começa pelo bus0, respeita cabeçalho multifunção e explora pontes tipo1 classe0604 já configuradas pelo firmware. Lê 0x18 (primary/secondary/subordinate), exige primary igual ao atual, secondary não nulo/diferente do atual e <=subordinate. Nunca reprograma a ponte; ciclos e bus repetido são descartados. Callback único serve pci_buscar e PCI (listagem imprime bus:device.function). Acesso ao espaço de configuração usa a proteção de interrupção existente. Seleção host 65.536 combinações de registros de ponte; prova QEMU com pci-bridge e RTL8139 no bus secundário, 37 confirmações incluindo DHCP, TFTP, HTTP, ICMP e recuperação do link, zero erros do driver, sem tocar dispositivos reais do host. Reproduzir make testar-pci-topologia testar-rede-ponte (rede virtual restrita); não é descoberta PCIe ECAM nem configuração de recursos quando o firmware deixou ponte desativada.

## 281 | PCI e RTL8139 em barramento secundário AMD64

A prova RTL64 enumera PCI convencional por configuração 0xCF8/0xCFC, partindo do barramento0. A fila de256 bytes e o bitmap de256 bits visitam cada barramento no máximo uma vez. Para ponte classe0604 cabeçalho tipo1, lê primary/secondary/subordinate em 0x18; exige primary igual ao atual, secondary não nulo/diferente e <=subordinate. Não altera a programação do firmware. Mantém BDF escolhido no estado supervisor e informa RTL PCI BUS; seleção por vendor/device10ec:8139 e classe0200. A verificação TCG antecede DMA, e a placa segue limitada às janelas virtuais e buffers existentes. O perfil de rede qualifica DMA, DHCP DORA, ARP, ICMP, UDP TFTP, TCP, DNS e ausência segura de NIC. Prova adicional em pci-bridge confirmou barramento1, 29 confirmações; sem assinatura TCG não houve DMA/tráfego. No laboratório AMD64, execute python3 testar_rtl64.py <ISO-x64> --ponte --udp-socket --tcp-fixture --dns-tcp --tcp-retry no diretório experimentos/x86_64, com ISO do perfil preempt-ata; não é driver PCIe ECAM nem suporte universal a hardware real.

## 282 | Relógios Linux AMD64 RAW, COARSE e BOOTTIME

clock_gettime(228) e clock_getres(229) aceitam CLOCK_REALTIME(0), CLOCK_MONOTONIC(1), CLOCK_MONOTONIC_RAW(4), CLOCK_REALTIME_COARSE(5), CLOCK_MONOTONIC_COARSE(6) e CLOCK_BOOTTIME(7). Todos têm resolução declarada de 10.000.000ns (PIT100Hz); RAW/coarse monotônico compartilham contador do contexto experimental; BOOTTIME usa boot_ticks64 global, sem reinício entre contextos. REALTIME/coarse consultam RTC disponível e avançam pelos pulsos, EIO quando ausente. gettime exige timespec RW16 bytes; getres aceita NULL para consultar ID, rejeita ID desconhecido com EINVAL e destino inválido com EFAULT. Não implementa relógios CPU, alta resolução, NTP, suspensão nem ajuste de hora; timers e nanosleep conservam o recorte anterior. A prova glibc executa consulta e resolução RAW/COARSE/BOOTTIME e valida nanossegundos. Perfil máximo experimental: 253 confirmações, mais 10 ATA; QEMU com placa atrás de ponte testado separadamente.

## 283 | DNS i386: pergunta, consistência A/CNAME e TTL

dns_pedido calcula a extensão integral da consulta (18 + bytes do domínio ASCII) antes de escrever, devolve0 sem modificar o buffer se capacidade insuficiente. dns_resposta_ttl só trata TC após validar ID, QR, opcode, pergunta, QTYPE A e QCLASS IN; pergunta truncada ou divergente retorna -22 e é ignorada pelo receptor. No encadeamento de até8 nomes, cada conjunto de respostas é inspecionado antes de publicar endereço: A e CNAME coexistentes ou CNAME contraditórios no mesmo nome são recusados; escolhe primeiro IPv4 público do conjunto A e TTL mínimo de todo conjunto e da cadeia CNAME. TTL zero invalida cache, máximo300s já aplicado; saída IP fica preservada e TTL0 no erro. O parser continua limitado a512 bytes/32 respostas/16 registros úteis, não implementa DNSSEC, IPv6 ou fallback TCP i386. Teste make testar-dns-parser testar-http-direto-parser SANITIZADORES="-fsanitize=undefined -fsanitize-undefined-trap-on-error -Werror" valida todos os casos e 200 mil entradas pseudoaleatórias/mutadas; rede QEMU restrita 35 confirmações, DHCP/TFTP/HTTP/ICMP e recuperação sem erros do driver.

## 284 | Registro de relocalizações P em Assembly

p_x86_registrar recebe tabela, contador, capacidade <=4096, bytes emitidos <=32768 e descritor de três DWORD (posição, alvo, absoluto). Valida ponteiros, espaço, extensão de quatro bytes já emitidos, alvo <=65535 e absoluto0/1. Registro de6 bytes: posição WORD0, alvo WORD2, flag byte4 e reservado0 byte5. Somente após todos os testes grava e incrementa a contagem; falha retorna0 sem alterar tabela/contador. Static_assert verifica tamanho/offsets e limites BRX. O emissor C chama a rotina Assembly dual ABI para saltos/chamadas/endereços e preserva falhou sticky, resolução semântica em C e correção DWORD pela rotina p_x86_fix32. Teste diferencial 100 mil registros com sentinelas e limites; soma 900 mil casos de lexer/frontend/backend por ABI AMD64/i386 freestanding. Reproduzir make testar-p-lexer, make iso e python3 ferramentas/testar_p_nativo_alu.py build/kernel.iso. Não é reescrita integral do compilador, F7/depurador continuam disponíveis.

## 285 | faccessat, faccessat2 e AT_EMPTY_PATH no VFS AMD64

access(21), faccessat(269) e faccessat2(439) compartilham o resolvedor VFS e cálculo de modo de stat, evitando divergência entre consulta de acesso e metadados. Modo F_OK/R_OK/W_OK/X_OK em bits0..2; bits desconhecidos EINVAL. ABI bruta 269 ignora quarto argumento; 439 permite AT_SYMLINK_NOFOLLOW(0x100), AT_EACCESS(0x200) e AT_EMPTY_PATH(0x1000). Não há links simbólicos no recorte nem separação entre IDs real/efetivo. Aplicam-se bits do dono sem bypass privilegiado: arquivo fixo0444, temporário0600, diretórios0555 e temporário0700; flags não ampliam acesso. Caminho absoluto ignora dirfd, relativo usa diretório ou cwd. Caminho vazio exige AT_EMPTY_PATH e usa descritor ativo (inclusive metadados do console/arquivo admitido) ou cwd se AT_FDCWD; esta correção também serve a statx/newfstatat. EFAULT para ponteiro inválido, EBADF/ENOTDIR para descritor inadequado, ENOENT para ausência, EACCES para permissão negada. Não aceita NULL como caminho vazio, ACL, links simbólicos, credenciais próprias nem todos os tipos de descritor Linux. Prova glibc real consulta absoluto, relativo, arquivo, diretório, cwd vazio, modo e flags inválidos, permissões e EFAULT; Fstatat vazio confirma inode/modo com stat("."). Nenhum acesso ao host. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

Perfil glibc isolado: 208 confirmações; perfil máximo: 254 confirmações e fim da imagem 0x1fc4d6 (inferior a 2 MiB).

## 286 | mincore e madvise no pool privado AMD64

mincore(27) consulta páginas reservadas no pool mmap privado, inclusive PROT_NONE: quadros físicos já residentes, portanto vetor de um byte 1 por página arredondada a 4KiB. Endereço alinhado, tamanho zero sem acesso ao vetor; ENOMEM em intervalo fora do pool ou com lacuna, EFAULT no vetor RW inválido; valida tudo antes de publicar. madvise(28) aceita NORMAL/RANDOM/SEQUENTIAL/WILLNEED como dicas de páginas residentes. DONTNEED valida a extensão integral e bitmap de1024 páginas anônimas, recusa cópias privadas de arquivos e área de thread viva (EBUSY). Zera quadros físicos sem modificar PTE, permissão, grupo, identificação ou quota. MAP_FIXED atualiza o bit apenas no commit da troca; munmap limpa e encerramento verifica ausência de bits residuais. Conselho desconhecido ou desalinhamento EINVAL. Não implementa paginação por demanda, DONTNEED de arquivo, brk/texto/stack, swap nem todos os conselhos Linux. Prova glibc consulta PROT_NONE, valida sentinelas EFAULT/ENOMEM, descarte parcial, e mistura anônimo/arquivo recusada antes de zerar; três RELRO do loader e duas chamadas mprotect da própria prova, PTEs e quadros recuperados. Perfil glibc209 e máximo255 confirmações; fim 0x1fc556 abaixo de2MiB. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

ATA sintético: 10 confirmações; ponte PCI: 29, barramento secundário 1, ausência de placa e assinatura TCG oculta sem DMA.

## 287 | RTL8139 RX: validação do anel, estado e capacidade

Anel padrão 8192 bytes, offsets alinhados a4. rtl_rx_planejar classifica espera (comprimento0xfff0), reinício seguro (offset inválido, tamanho impossível <18 ou >1518), descarte ou entrega. Comprimento inclui CRC4: exige >=64 e ROK exclusivo entre bits0..5 (FAE/CRC/LONG/RUNT/ISE ausentes) para entrega; multicast/unicast/broadcast de status superior não invalidam. Calcula início de dados e ponteiro seguinte com alinhamento e máscara8191, contabiliza passagem do fim do anel. rtl_rx_copiar exige destino capaz, sem cópia parcial, omite CRC e preserva sentinelas, inclusive quadro cruzando fronteira. API rtl_receber recebe capacidade explícita; chamada da pilha usa sizeof quadro, no descarte avança CAPR sem publicar dados, overflow reinicia como antes. Estatística Voltas RX no comando REDE permite diagnóstico. Host UBSan: 16.384 combinações offset/comprimento, 65.536 status, 64 TX. QEMU com placa em ponte PCI: 12 HTTP completos incluindo oito respostas longas adicionais, 3 voltas reais do anel, zero erro, TFTP/ICMP/DHCP e recuperação, 38 confirmações; reproduzir make testar-rtl-fila e make testar-rede-ponte. Não altera NIC física do host, permanece polling e DMA limitado.

## 288 | Parser P: reconhecimento e associatividade em Assembly

p_lex_operador recebe cursor e família 0 multiplicativos (* / %), 1 aditivos (+ -), 2 comparação (== != <= >= < >), 3 lógico (&&, e, E), 4 lógico (||, ou, OU). Códigos estáveis1..13, ausência0 não move cursor. Comparações usam maior token primeiro; palavras exigem fronteira de identificador ASCII e conservam aceitação de maiúsculas exatas; espaço/comentário tratado separadamente pelo lexer para manter posição e diagnóstico. p_parse_binarios recebe contexto opaco e quatro callbacks (ler, operador, combinar, continuar). Lê operando inicial, consulta erro/continuidade, reconhece operador, lê operando direito, combina, repete à esquerda. AMD64 SysV preserva registradores e alinhamento16 antes de chamada; i386 cdecl preserva EBX/ESI/EDI e pilha kernel4. Valida ponteiros dos quatro callbacks e contexto; retorno -1 em descritor inválido. O parser C delega termo e soma ao fluxo Assembly, inclusive concatenação via callback semântico; comparação única e curto-circuito E/OU preservam bytecode e diagnósticos anteriores. Ainda C: fator, tipos, resolução, estruturas de controle, semântica e depurador F7. 100 mil casos de operadores e 100 mil cadeias com callbacks/erros, total1,1 milhão de casos por ABI, UBSan Werror e i386 freestanding. VM fluxo/reais/cadeias/refinamento/escolha 59 confirmações, ALU BRX e módulos aprovados, ISO. Reproduzir make testar-p-lexer testar-p-fluxo testar-p-reais testar-p-cadeias testar-p-refinamento testar-p-escolha e testar-p-nativo.

## 289 | ioctl FIONREAD e FIONBIO em descritores privados AMD64

ioctl(16) reconhece FIONREAD(0x541b) e FIONBIO(0x5421); nenhum pedido segue ao host. Valida FD ativo e buffer int de4 bytes (RW para FIONREAD, RO para FIONBIO). FIONREAD informa bytes restantes do arquivo regular (zero se offset além do EOF), bytes do pipe (ambos extremos), fila do socket UNIX, comprimento do próximo datagrama UDP preservado no cache e bytes contíguos TCP (op21 driver supervisor, sem consumir); UDP sem dados retorna0, TCP não conectado ENOTCONN. PTE inválida EFAULT antes de consultar DMA, FD inválido EBADF, comando/descritor sem suporte ENOTTY. FIONBIO lê zero/qualquer não zero, usa F_SETFL de descrição compartilhada, preserva O_APPEND/acesso. O perfil não bloqueante de IPC/rede recusa desativá-lo com ENOSYS; arquivo regular permite ambas. Prova glibc arquivo/offset/dup, pipe, socketpair, UDP TFTP e TCP HTTP, sentinelas/erros; 213 confirmações glibc em build limpo, 256 máximo, fim0x1fd556. Não oferece ioctl gráfico, TTY, dispositivos reais nem modo de bloqueio geral. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

ATA sintético: 10 confirmações e ponte PCI: 29, ambas exit0.

## 290 | DHCP T1 i386 não bloqueante

Concessão até86400s para aritmética modular de32 bits, PIT100Hz; opção58 T1 válida menor que janela, senão metade. Estado DHCP3 permanece ativo durante renovação. No T1, quando não há fase de rede ou socket em uso, envia DHCPREQUEST unicast UDP68→67 para gateway virtual 10.0.2.2 e MAC52:55:0a:00:02:02, IPv4 origem e ciaddr iguais ao concedido, flags0, XID novo, sem opções50/54. O receptor exige origem IP/MAC do gateway, XID/cookie/MAC cliente, opções delimitadas, servidor, máscara /24 e lease positiva; ACK com mesmo IPv4 atualiza prazos sem resetar ARP/DNS/socket, NAK válido dispara descoberta; ACK divergente/atrasado é descartado. Timeout2s mantém IP até expiração e agenda tentativa em até10s limitada à lease. Expiração cancela serviços e refaz descoberta. DHCP mantém comportamento de descoberta completa, DHCP RENOVAR solicita renovação imediata se ocioso; REDE mostra total confirmado. Sem rebind T2, DHCP universal ou negociação de DNS. Host UBSan 100 mil prazos (wrap, T1, retry limitado), QEMU ponte 42 confirmações incluindo 12 HTTP, 3 voltas RX, duas renovações reais, timeout preservando IP, ICMP após recuperação e PCAP ciaddr/unicast sem opções50/54. Manual e AJUDA atualizados; catálogo 125 comandos/63 apelidáveis, COMPILAR-P ordenado e descrição curta, 14 confirmações em SD/FHD. CI rápida passa a verificar ajuda e prazos. Reproduzir make testar-dhcp-prazos testar-rede-ponte testar-shell-ajuda.

## 291 | WriteConsoleW UTF-16 no perfil PE32+ AMD64

24º import próprio KERNEL32, shim RX offset1344 e syscall privada0x46590013 apenas PE26. ABI Microsoft x64: handle stdout/stderr, fonte UTF-16LE, DWORD unidades (máx2048), contador DWORD opcional, reservado NULL. Valida extensão RO, contador RW (se houver), sobreposição e todos os pares surrogate antes de emitir; codifica U+0000..10FFFF em UTF-8 serial, sem alocação, sem DLL externa. Contador relata unidades UTF-16 e sucesso preserva LastError. Handle inválido6, parâmetro/reservado/tamanho/sobreposição87, ponteiro inválido998 e surrogate inválido1113; validação falha sem emissão parcial. A prova PE escreve "ação Ω" e emoji em stdout, mensagem opcional em stderr, recusa surrogate inválido com prefixo não emitido, testa zero e ponteiros/handle/reservado/sobreposição. IAT RO/NX, módulo RX, 24 imports + DIR64 e quadro de retorno preservados; perfil padrão192 confirmações. Não implementa buffer de tela, atributos de cor, redirecionamento, console de entrada nem Win32 geral. Referência de assinatura: https://learn.microsoft.com/pt-br/windows/console/writeconsole (comportamento do Furya explicitamente restrito).

Perfil máximo com glibc/rede/BRFS: 261 confirmações, fim 0x1fe556.

## 292 | Pool supervisor AMD64: tabelas de mmap fora da imagem

Op13 valida 13 páginas RAM tipo1 completas de0x227000 até0x234000, sem intervalo reservado sobreposto. As sete páginas VFS/PIE/planos anteriores permanecem nos mesmos endereços. Acrescenta 0x22e000–0x230000 (1024 grupos QWORD), 0x230000–0x232000 (1024 quadros físicos QWORD), 0x232000–0x234000 (1024 novos quadros temporários QWORD), total24KiB. Todos os consumidores de mmap, munmap, mprotect, Win64, rollback e threads usam endereços supervisor fixos, fora da imagem e do pool de alocação de usuário. Após cópia do módulo de boot e validação PDE supervisor RW/NX, zera o pool de 53248 bytes. Cada contexto continua verificando liberação íntegra; no final testa as três tabelas vazias ANTES de zerar o pool, depois verifica todos os bytes. Host verifica intervalo exato, lacuna e sobreposição na última página. Perfil padrão197 confirmações (incluindo provas de PE e memória). Recupera 24KiB de BSS para evoluir APIs sem ultrapassar 2MiB; nenhum acesso ring3 aos metadados. Reproduzir bash ferramentas/ci_furya.sh x86-64 padrao e preempt-ata.

Perfil máximo: 263 confirmações, fim da imagem 0x1f8556 em vez de 0x1fe556 (24.576 bytes recuperados, margem 31.402 bytes até 2 MiB).

ATA sintético: 10 confirmações; ponte PCI: 29, barramento 1, ambas exit0.

## 293 | statfs/fstatfs: capacidade e limites reais do VFS AMD64

statfs(137) resolve caminho e fstatfs(138) usa objeto de FD regular/diretório. Estrutura Linux x86-64 de120 bytes, campos de64 bits, fsid de8, flags e reservado; destino RW validado integralmente antes de copiar do supervisor. Cada namespace tem magic próprio (raiz FURY 0x46555259, temporários FRTM 0x4652544d, snapshot BRFS BRF3 0x42524633), bloco/fragmento4096. O catálogo fixo é somente leitura, conta IDs distintos (aliases não duplicam) e não anuncia blocos alocáveis. RAM /tmp: oito slots de4KiB, um bloco por slot reservado, livres/arquivos livres contam slots ainda desocupados; arquivo desvinculado com FD vivo continua consumindo quota até último close. BRFS snapshot RO: blocos arredondados pelos bytes montados, quantidade de objetos+raiz, livres0 (não representa capacidade física de disco). Flag NOSUID/NODEV, RO onde aplicável; nomes63 temporário/BRFS, 31 catálogo. Sem statfs de dispositivo/sockfs/pipefs nem capacidade externa. Host ctypes verifica estrutura/aliases/quotas e saída inalterada em objeto ausente; glibc consulta /, /tmp e FD desvinculado, EFAULT/ENOENT/EBADF e snapshot BRFS real. Perfil glibc222, máximo265, fim0x1f8556. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

ATA sintético: 10 confirmações; ponte PCI: 29, ambas exit0.

## 294 | Curto-circuito lógico P: preparação de salto em Assembly

p_parse_binarios amplia descritor opaco de callbacks com preparar opcional (quinto ponteiro). Após operador válido e antes de ler RHS, chama preparar(ctx,esquerda,operador); o retorno é passado à combinação como identificador do desvio. AMD64 SysV mantém alinhamento de pilha e valores em registradores preservados; i386 cdecl restaura pilha e guarda o retorno. Sem preparar, fluxo anterior inalterado. E/OU usam esse fluxo Assembly para que callback semântico emita P_SALTO_FALSO ou P_SALTO_VERDADE antes de compilar RHS, normalize resultado e corrija alvos com P_BOOL/P_SALTO/P_VALOR, constante0 ou1 no ramo curto. Precedência e associatividade à esquerda, diagnóstico de tipos/erros e não execução de efeitos do RHS curto-circuitado preservados. Oráculo 100 mil cadeias com preparação, contagem e ordem de callbacks e erro interrompendo próxima iteração; total1,2 milhão casos por ABI, host UBSan/Werror e i386 sem libc. QEMU VM fluxo/escolha/cadeias27 OK, ALU BRX4, Blood15; F7 e callbacks semânticos C ainda existem. Reproduzir make testar-p-lexer testar-p-fluxo testar-p-escolha testar-p-cadeias e testar-p-nativo.

## 295 | mremap: redimensionamento anônimo AMD64 transacional

mremap(25) atua em grupo mmap anônimo privado completo, páginas 4KiB, proteção uniforme (PROT_NONE/R/RW/RX), somente flags0 ou MAYMOVE1. Valida tamanho positivo, alinhamento, extensão no pool, grupo único não partido, bitmap anônimo, quadro/PTE correspondente e guarda de thread viva. Igual tamanho arredondado devolve endereço original; redução libera sufixo; crescimento tenta alocar vagas adjacentes via FIXED_NOREPLACE e une grupos somente depois do commit. Sem vagas, MAYMOVE reserva região nova integral, copia quadros físicos das páginas antigas sob supervisor, conserva proteções W^X, zera cauda pela alocação e libera origem somente após cópia. Falha de memória não modifica originais; EINVAL para flags/tamanho/grupo/proteção incompatíveis ou mapa de arquivo, ENOMEM se falta quadros/extensão, EBUSY stack/guard viva. Não implementa MREMAP_FIXED, DONTUNMAP, mapa compartilhado/arquivo, nem subfaixa de grupo. Prova glibc crescimento no lugar, redução, movimentação por vizinho, bytes e zeros, origem desmapeada, erro sem mudança; pressão física no kernel recusa expansão e MAYMOVE com origem e vizinho intactos (contagens8/7/8), clone3 impede mremap stack/guard viva. Glibc223; padrão200 e máximo268, ATA10/ponte29 aprovados, fim0x1f9556. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 296 | Pilha de laços e saídas P em Assembly

p_front_laco_abrir publica dois DWORD (início, primeiro índice PARE) em até8 registros; UINT32_MAX identifica ESCOLHA, que CONTINUE ignora na busca reversa p_front_laco_continue. p_front_pare_anexar grava índice<=65535 em lista de até64 e incrementa contador só no sucesso. p_front_laco_fechar verifica topo, contadores e primeiro índice, limpa registro retirado e restaura quantidade de saídas. p_front_corrigir_lista recebe instruções16 bytes, quantidade<=65536, lista<=64 e alvo<=quantidade: valida todos índices antes de corrigir DWORD arg, sem publicar parcial; tamanho zero aceito. O parser residente delega abertura/fechamento de enquanto, sempre, para e escolha, saídas condicionais e CONTINUE; verificação de gramática/tipos e geração do corpo ainda em C. Diagnósticos prévios mantidos, F7 e backend BRX continuam. Host100 mil pilhas/pares e 100 mil lotes com sentinelas e casos inválidos, total1,4 milhão casos por ABI dual; UBSan/Werror e i386 freestanding. Provas VM fluxo/escolha/cadeias27, ALU4, módulos24, manual/ISO. Reproduzir make testar-p-lexer testar-p-fluxo testar-p-escolha testar-p-cadeias testar-manual e testar-p-nativo.

## 297 | PS/2: perda de bytes, prefixos e recuperação de entrada

Decodificador mouse independente em ps2_estado.h: pacote3/4 bytes, sincroniza pelo bit3 inicial, espera máxima de200ms entre bytes (PIT100Hz, diferença modular), descarta parcial vencido. Sinal de 9 bits e overflow por eixo, roda 4-bit signed, botão e estado só publicados ao receber pacote completo; posição limitada à tela e bordas atômicas permanecem. Status 8042 bits6/7 (timeout/paridade) descarta byte, reseta parcial correto; teclado também limpa modificadores/acentuação pendentes sem alternar CapsLock. Prefixo E0 e sequência Pause E1 1D 45 E1 9D C5 são tratados sem falso Ctrl, prefixo incompleto expira e byte divergente é reprocessado; CapsLock alterna apenas na transição make, não em repetição. Durante configuração, ACK/BAT/ID aceitos somente de porta auxiliar, teclado válido encaminhado, RESEND0xfe até3 tentativas; mantém IntelliMouse e fallback3 bytes. Não prova hardware físico universal. Host UBSan 100 mil pacotes e casos de timeout/wrap, prefixos e caps. QEMU 52 confirmações (roda, desktop, terminal IDE, privacidade e persistência de layout); ISO padrão/HD. Reproduzir make testar-ps2 testar-mouse-rolagem testar-desktop testar-ide-terminal testar-config-privacidade. CI rápida inclui host PS/2.

## 298 | Teclado ABNT2: AltGr, NumLock e navegação

Alt direita E0 38 atua como AltGr exclusivamente no layout ABNT2, antes de atalhos Ctrl; em US funciona como Alt de atalhos. Terceiro/quarto nível mapeia subconjunto representável Latin-1 (por exemplo Q→/, W→?, E→°, 2→², 3→³, C→©, M→µ), Shift+6 de ABNT2 inicia trema, compõe vogais maiúsculas/minúsculas. Símbolos fora de Latin-1 não são inventados. Mapa teclas validado com referência local XKB ABNT2/latin, sem alterar preferências do host. NumLock virtual inicia ligado, alterna apenas no make (não repeat); numérico 0–9 e decimal vírgula em ABNT2/ponto US, Shift inverte seleção numérica, modo navegação usa mesmos eventos Home/End/setas/PgUp/PgDn/Delete. Enter/divisão estendidos emitem LF e barra; modificador direito limpo em erro PS/2 e troca de layout. QEMU real prova AltGr /? na linha BRSH (expansão de curinga continua funcionando), 12,3 em ABNT2, 4.5 em US, navegação keypad esquerda e NumLock. Host100 mil pacotes PS/2 mais mapa; make testar-ps2 testar-teclado-abnt. Não é layout Unicode completo nem integração com teclado host; CI rápida inclui prova QEMU.

## 299 | getrandom AMD64 de até 4 KiB por chamada

Syscall318 aceita flags0 e GRND_NONBLOCK1; flags desconhecidas EINVAL mesmo com tamanho0 (zero válido não toca ponteiro). Limita cada chamada a4096 bytes e valida toda a extensão do prefixo RW antes de gerar. Pedido maior retorna quantidade parcial até4KiB, permitindo repetição pelo aplicativo; bytes restantes ficam intactos. RDRAND somente se CPUID anuncia suporte, dez tentativas por palavra64; falha inicial EAGAIN, falha após progresso devolve bytes parciais. Sem RDRAND ENOSYS para pedido não vazio e não fabrica entropia. AT_RANDOM existente continua duas palavras reais independentes em auxv, sem fonte alternativa falsa. Prova glibc pedido4200 retorna4096 e preserva últimas104 sentinelas, segundo bloco diferente, flags inválidas e EFAULT; perfil glibc226 confirmações, testes base com/sem RDRAND preservados. Não é pool de entropia Linux completo nem CSPRNG de produção para TLS. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 300 | Sincronização do VFS volátil AMD64

Syscalls fsync74 e fdatasync75 recebem FD Linux inteiro; syncfs306 recebe FD de arquivo ou diretório da mesma VFS privada. O descritor deve estar vivo e ser VFS_REG ou VFS_DIR; consulta o objeto real por VFS_STATFS antes de retornar. Temporários têm escrita síncrona na RAM, inclusive após unlink enquanto existir FD; snapshots BRFS e catálogo fixo são somente leitura. Resultado0 significa que não há gravação assíncrona pendente nesse namespace, **não** persistência após reinício. Não há I/O ATA, escrita em disco, flush do host, nem publicação BRFS nesta ABI. Descritor fechado/inválido EBADF; console, pipe e outros descritores sem VFS dão EINVAL em fsync/fdatasync e EOPNOTSUPP em syncfs/fstatfs. Prova glibc statvfs(/tmp), quota8, posições e conteúdo preservados com dup/unlink, alias vivo após close original, erros sem consumir pipe, fixture RO e BRFS snapshot. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 301 | Scanner nativo para atribuições na Linguagem P

Família5 de p_lex_operador identifica ++, --, +=, -=, *=, /=, %= e = com códigos14..21. Consome dois bytes para compostos/incrementos e um para =; ausência devolve0 e deixa cursor inalterado. O lexer C chama p_lex_espaco antes, mantendo comentários e posição do diagnóstico. O parser semântico valida tipo, escopo, posse e refinamento: incremento/decremento inteiro e real, aritmética composta, concatenação += para cadeia, %= apenas inteiro. A atribuição simples continua com mesma precedência; vetores e referências seguem suas regras anteriores. Código de máquina i386 cdecl / AMD64 SysV montado do GNU as; VM F7 e compilador BRX compartilham scanner. Oráculo100 mil casos adicionais com bytes arbitrários, prefixos válidos e NUL, comparando código retornado e cursor; total1,5 milhão por ABI. Provas VM e BRX testam oito operações, cadeia, real e erros. Reproduzir make testar-p-lexer testar-p-reais e python3 ferramentas/testar_p_nativo_alu.py build/kernel.iso. O restante do parser e tipos ainda inclui C.

## 302 | CreateFileW e caminhos Unicode no laboratório Win64

25º import próprio Kernel32, shim RX 0x4a0580 e syscall privada 0x46590014, ABI MS x64, argumentos empacotados como CreateFileA. Aceita GENERIC_READ, SHARE_READ, OPEN_EXISTING, atributos0/NORMAL e segurança/template NULL, caminho absoluto C:\ com UTF-16 terminado em NUL. Valida prefixo6 bytes e cada unidade16 com PTE de usuário antes de ler; pares surrogate válidos viram código até U+10FFFF e UTF-8 de2/3/4 bytes. Buffer supervisor VFS de256 bytes, reserva o código inteiro antes de copiar; limite255 bytes mais NUL, sem publicar descritor antes de resolver. Recusa controle, DEL, caracteres Windows proibidos, componente vazio, ponto/espaço final e travessia; drive e namespace privados, case-sensitive, sem normalização Unicode, outros volumes, escrita ou host. Erros: acesso5, parâmetro87, nome123, ponteiro998, surrogate inválido1113, ausente2, limite FD4. Handle opaco RO reutiliza ReadFile e CloseHandle. CreateFileA mantém ASCII. PE real lê o alias sintético C:\ação-😀.txt (mesmo inode/bytes de furya-fixture.txt), testa surrogate, travessia, ponteiro, escrita e comprimento; VFS host confirma alias UTF-8 e IAT RO/NX com26 relocações totais (1 DIR64 +25 imports). Sem alegar Win32 completo. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 303 | Renovação DHCP i386 durante conexões ativas

Substitui a limitação ociosa descrita no capítulo290: T1 unicast e DHCP RENOVAR não exigem fase0 nem socket livre. O REQUEST conserva IP, MAC, XID independente, portas UDP68→67, ciaddr igual ao IP e sem opções50/54. ACK válido do gateway conserva fase, socket, ARP/DNS e dados, atualiza prazos conforme DHCP; timeout mantém lease até expiração e agenda nova tentativa. A função pura dhcp_proceder prioriza expiração, timeout de tentativa e então T1; nenhum estado de TCP/DNS/TFTP entra na decisão. Lease vencida invalida sessão antes de RX, reinicia DHCP com XID novo, não aceita nem envia TCP/ARP/DNS/ICMP/TFTP com endereço vencido; socket retorna erro e aplicação pode tentar novamente. A descoberta completa DHCP continua bloqueada enquanto operação ativa. Host100 mil prazos inclui precedência e wrap; QEMU P BRX /lento-p verifica sessão TCP estabelecida, renovação ACK recebida antes da resposta, conteúdo integral e retorno0; teste ponte stress mantém 12 HTTP, três voltas RX, timeout e recuperação/PCAP. Somente gateway virtual, sem DHCP universal/T2. Reproduzir make testar-dhcp-prazos testar-rede-ponte e python3 ferramentas/testar_p_nativo_rede.py build/kernel.iso.

## 304 | sysinfo AMD64 com memória e tempo medidos

Syscall Linux99 recebe ponteiro struct sysinfo de112 bytes, offsets uptime0, loads8, totalram32, freeram40, procs80, mem_unit104. Valida extensão RW inteira antes de qualquer escrita; EFAULT sem publicação parcial inclusive em fronteira de página PROT_NONE. Zera padding e campos não medidos; uptime = boot_ticks64/100 em segundos inteiros. Totalram4096 e freeram do alocador físico real quadros_chamar op3, mem_unit4096; bytes = valor×4096, capacidade16MiB do pool privado de usuário, não RAM inteira da VM ou host. Procs = principal + filhos thread_ativo, perfil Linux do laboratório (sem contagem de processos host). Swap, highmem, memória compartilhada/buffers e load averages não são contabilizados e ficam0; sem métricas de produção inventadas. Prova glibc sysinfo verifica tempo BOOTTIME, queda de pelo menos4 quadros em mmap16KiB, recuperação ao munmap e sentinela numa falha EFAULT. Pthread real compara quatro tarefas vivas e uma após join. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 305 | Estados e diagnóstico do ATA PIO i386

O driver mestre BRFS e escravo FAT/BRIM usa ATA PIO LBA28, IRQ de disco desativada (nIEN), palavra16 e setores512. Antes de emitir comandos, IDENTIFY e FLUSH CACHE, o status do dispositivo selecionado precisa estar sem BSY e sem DRQ. Após comando de dados espera DRQ=1; após transferência de 256 palavras, espera DRQ=0. Status0/255 indica ausência; BSY torna outros bits transitórios; ERR/DF somente são interpretados quando BSY=0. O polling fica limitado a 10 segundos do PIT quando IRQ0 está ativa, ou a 20 milhões de leituras como limite independente no boot/syscall com IF=0 (não corresponde a tempo real garantido). Não repete gravação incerta nem desprotege BRFS: o volume continua bloqueado ao falhar a transação e o banco válido anterior é recuperável conforme os cabeçalhos, geração e hash. Diagnóstico serial decimal registra fase (seleção, DRQ, fim, FLUSH), opcode, LBA, drive (0/1), status e registrador de erro quando ERR está válido. O objetivo é reduzir falsos términos com DRQ pendente e distinguir timeout de erro/ausência; uma falha intermitente de BRFS no CI146 não teve causa física identificada. Não é suporte AHCI/NVMe nem garantia de durabilidade em hardware real. Teste host: make testar-ata-estado (512 combinações de status/fase, 100 mil prazos com wrap); QEMU TCG: make testar-brfs testar-brfs3 testar-fat testar-p-nativo, somente imagens temporárias geradas pelos testes.

Prova EIO real: make testar-ata-falha usa blkdebug no QEMU para injetar erro de escrita no primeiro setor de dados do banco inativo. Verifica diagnóstico de fase/LBA, bloqueio de nova escrita, banco ativo inteiro byte-idêntico antes/depois, arquivo não publicado ausente e remontagem sem injeção permitindo nova gravação. Incluída na CI rápida.

## 306 | Identidade virtual Linux AMD64: UID, GID e grupos

Os syscalls getresuid118 e getresgid120 devolvem respectivamente UID/GID real, efetivo e salvo: os três valores são 1000, coerentes com getuid/geteuid/getgid/getegid e AT_UID/AT_EUID/AT_GID/AT_EGID da auxv. Cada destino é uid_t/gid_t de32 bits; valida todas as três faixas RW de usuário antes de publicar qualquer DWORD. Ponteiro ausente/inacessível dá EFAULT, sem tocar destinos válidos; aliases são aceitos pois as três identidades coincidem. getgroups115 recebe gidsetsize int32: negativo EINVAL, consulta size0 devolve 0 e tamanho positivo também retorna 0 sem tocar ponteiro, pois a lista suplementar é vazia. Nenhuma identidade real do host, grupos administrativos, troca de credencial, setuid ou namespaces avançados são oferecidos. Prova glibc real confirma 5 getresuid, 3 getresgid e 4 getgroups, incluindo sentinelas, alias e auxv; reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 307 | BRFS: diagnóstico das fases de uma transação interrompida

BRFS1/2/3 conserva o protocolo de dois bancos: dados no inativo, FLUSH dos dados, gravação do cabeçalho com geração e hash, FLUSH do cabeçalho, releitura/validação. A mensagem genérica do terminal permanece, e a serial agora identifica BRFS TX: dados, flush dados, publicar cabecalho, flush cabecalho, reler cabecalho, cabecalho divergente ou validar dados. Não registra caminhos/conteúdos. Verifica também a marca do cabeçalho na releitura. Em qualquer falha, o caller restaura a visão em RAM e bloqueia gravação até remontar; a geração anterior não foi modificada. Se o cabeçalho chegou ao disco antes de falhar FLUSH/releitura, a publicação é incerta: após remontar pode aparecer a geração nova se íntegra, portanto não prometer rollback persistente nem repetir cegamente. O teste host usa oito falhas por fase (dados, flush dos dados, cabeçalho, flush do cabeçalho, releitura, leitura de dados, corrupção de cópia do cabeçalho/dados) com banco ativo byte-idêntico e recuperação consistente antes/depois de publicar. QEMU blkdebug confirma ATA erro fase=fim escrita e BRFS TX: dados com LBA real, proteção e retomada. Reproduzir make testar-brfs testar-ata-falha testar-brfs3. Sem modificar discos reais.

## 308 | Entrada e conversão inteira/lógica da VM P em Assembly

p_vm_entrada_inteiro e p_vm_entrada_logica em nucleo/p_lexer.S substituem os parsers C da VM para ler(inteiro/logico) e cadeia_para_inteiro. Contrato: string NUL válida; espaços ASCII e TAB apenas nas bordas, sinal +/− opcional sem espaços internos, ao menos um dígito, limite exato −2147483648..2147483647. Verifica magnitude antes de IMUL/ADD, inclusive último dígito7/8, e só grava DWORD em caso válido; 0 em falha preserva sentinela. Lógico aceita 0/1 e falso/verdadeiro ASCII em caixa mista, sem modificar a string. CR/LF, token extra, símbolo de mais isolado, overflow ou formato inválido são recusados; a interface F7 mantém a tentativa novamente e cancelamento. Implementações dual ABI i386 cdecl e AMD64 SysV, sem libc, com nomes/string tabelados locais. Oráculo diferencial 100 mil entradas adicionais, total1,6 milhão por ABI, compara conversões, sentinelas e extremos; testes VM reais entrada e cadeias. F7/depurador e BRX permanecem; modelos BRX já existentes não foram substituídos. Reproduzir make testar-p-lexer testar-p-vm-entrada testar-p-cadeias. Parser semântico C ainda em migração.


## 309 | Decodificador de fronteiras UTF-8 da VM P em Assembly

p_vm_utf8_passo(const char *s, uint32_t n) retorna a largura 1..4 do primeiro ponto escalar, ou 0 para ponteiro nulo, extensão zero, prefixo/continuação inválidos, sequência truncada, codificação longa demais, surrogate U+D800..U+DFFF ou valor acima de U+10FFFF. A rotina testa n antes de acessar qualquer continuação, não aloca nem altera memória; ABI i386 cdecl e AMD64 SysV. NUL é ASCII válido no decoder, mas os serviços de texto/arquivo conservam a política existente (sem NUL embutido). O comprimento e os índices VM contam pontos escalares, não grafemas; recortes de arquivo preservam bytes e fronteiras, sem normalizar Unicode. F7 e testes Blood permanecem, os modelos nativos BRX não mudam. Testes dual ABI: todos os 1.114.112 valores de 0..10FFFF (incluindo surrogates recusados) com todos os truncamentos, 327.680 combinações de prefixo/limite e 100 mil sequências aleatórias; guard page PROT_NONE no host confirma ausência de leitura além de n, inclusive n=0. Reproduzir make testar-p-lexer testar-p-texto testar-p-cadeias testar-p-fs-util testar-p-texto-br. A camada semântica C continua em migração.


## 310 | stat/lstat AMD64 e proprietário virtual do VFS

Syscalls Linux AMD64 4 (stat) e 6 (lstat) recebem caminho NUL e destino struct stat de144 bytes. Reutilizam newfstatat262 com AT_FDCWD e flags0 ou AT_SYMLINK_NOFOLLOW, resolução canônica absoluta/relativa e validação integral RW do destino; lstat equivale a stat porque o VFS não implementa links simbólicos. ENOENT/EFAULT e demais erros de resolução são retornados sem alterar struct. Inodes do sistema/BRFS RO pertencem a UID/GID0; /temporarios, arquivos RAM privados e descritores virtuais da sessão (console/socket/evento) a UID/GID1000, coerentes com getresuid/getresgid/auxv. stat/FSTAT/newfstatat e statx usam a mesma regra. Um inode temporário desvinculado mas ainda aberto tem nlink0 sem perder tamanho/identidade. A consulta temporario_sem_links não escreve struct; stat usa nlink de64 bits em offset16; statx usa32 em offset16 e UID/GID em20/24, evitando sobrescrever UID vizinho. Sem chown, ACL, symlinks ou alteração de credenciais; não lê host. Provas glibc reais: 5 stat, 3 lstat (trace), aliases/cwd, buffers EFAULT incluindo página PROT_NONE, UID/GID de arquivo e descritor, unlink com FD vivo. A prova freestanding de console valida mode/UID/GID separadamente. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 311 | Publicação transacional de leitura ATA PIO i386

disco_ler e disco_ler_importacao recebem destino de512 bytes não nulo. O driver consome 256 palavras do registrador de dados em buffer local de512 bytes (little-endian), verifica estado final BSY=0/DRQ=0 e ausência de ERR/DF antes de copiar ao destino. Se seleção, DRQ, leitura final ou prazo falhar, destino e bytes vizinhos ficam intactos; não há retry. disco_gravar recusa origem nula antes de acessar portas. Mantém limites LBA28 e mestre BRFS de32768 setores, escravo de importação somente leitura; não é driver AHCI/NVMe nem garantia física. O build de teste ATA_TESTE_HOST substitui exclusivamente operações de porta por fixtures em memória: o mesmo driver C lida com endereçamento/mestre/escravo, falha na seleção/DRQ, ERR/DF final depois de256 palavras, DRQ preso e ausência final, além de limites e nulos sem qualquer I/O. Código real verifica em QEMU TCG com mídia BRFS/FAT descartável. Reproduzir make testar-ata-estado testar-ata-falha testar-brfs testar-brfs3 testar-fat.


## 312 | GetFileInformationByHandle no laboratório Win64

O 26º import Kernel32 próprio usa shim RX em 0x4a05c0 e syscall privada 0x46590015: ABI MS x64, RCX handle de arquivo regular aberto, RDX destino BY_HANDLE_FILE_INFORMATION de52 bytes. Valida integralmente handle ativo e intervalo RW de usuário antes das 13 escritas DWORD (zeragem inicial), sem alterar cursor do arquivo. Offsets: atributos0=READONLY(1), três FILETIME4..27 zerados porque o VFS não guarda datas reais, serial28=0x46555259 (namespace virtual Furya, não serial físico), tamanho alto32/baixo36 do objeto, links40=1 (não há hardlinks), índice alto44=0/baixo48=ID real VFS. Aliases UTF-8 do mesmo inode apresentam índice igual; IDs só têm validade no namespace atual. Sucesso BOOL1 preserva LastError; handle inválido/fechado=6 ou destino inválido/RO=998, BOOL0 sem publicar bytes. Sem acesso a host, escrita, DLLs Windows completas ou volumes reais. Plano PE32+ valida 26 imports (27 relocações contando DIR64), IAT RO/NX, página RX própria; desconhecidos/duplicados recusados. A prova PE real consulta alias Unicode, objeto RAM/BRFS, tamanho, sentinelas ao cruzar RW/RO e handle fechado; kernel verifica IAT e 4096 quadros livres. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 313 | Busca de bytes das cadeias P em código de máquina

p_vm_buscar_bytes(s,n,termo,m) em nucleo/p_lexer.S retorna primeiro offset assinado ou -1, 0 para termo vazio com ponteiros não nulos. n deve caber em int32; m>n, ponteiro nulo ou extensão inválida são recusados antes de ler. As extensões informadas devem ser legíveis; o algoritmo limita cada candidato a n-m e cada comparação a m, não usa NUL mágico nem escreve memória. O Assembly dual ABI i386 cdecl/AMD64 SysV substitui a busca C e a comparação de prefixo/sufixo, partição e substituição da VM. Partes usam correspondências não sobrepostas, preservando partes vazias e delimitador vazio recusado; substituir copia trechos dentro do buffer de512 bytes, longa demais falha sem publicar cadeia. Os serviços que exigem UTF-8 continuam validando fronteiras separadamente; pesquisa compara bytes e distingue caixa, não grafemas/normalização. F7 e modelos BRX permanecem. Oráculo100 mil casos adicionais por ABI (NUL embutido, sobreposição, tamanhos e limites); 2178 provas host com duas guard pages PROT_NONE. Reproduzir make testar-p-lexer testar-p-texto testar-p-texto-br testar-p-cadeias testar-p-fs-util.

## 314 | Validação de FIN e dados sobrepostos TCP i386

O TCP de pedido único conserva janela/buffer de32KiB e bitmap do prefixo contíguo. Antes de publicar ACK cumulativo UNA ou janela remota, valida se FIN reconhece todos os bytes enviados (ACK=nxt e pedido integral transmitido) e não contradiz dados futuros armazenados. FIN inválido gera ACK do estado atual, sem confirmar o pedido nem cancelar a retransmissão agendada. Retransmissão sobreposta é comparada também à parte contígua já entregue, dentro do prefixo ainda conservado; bytes recebidos antes do início são ignorados. Sufixo de retransmissão contraditória não é publicado. Não altera limite do socket, descarte após DHCP expirado nem finito timeout existente. Sequências de32 bits permanecem modulares; teste host da implementação real comprova FIN inválido com ACK novo e retry, discrepância após leitura, retransmissão válida e wrap 0xffffffff→0 com FIN futuro. Alvo testar-tcp incluído na CI rápida. Rede QEMU TCG restrita, ponte virtual, stress de RX e P BRX HTTP em fixture; sem TLS, TCP completo de produção ou navegação pública do laboratório AMD64. Reproduzir make testar-tcp testar-rede-ponte e python3 ferramentas/testar_p_nativo_rede.py build/kernel.iso.


## 315 | preadv/pwritev: I/O vetorial posicional Linux AMD64

Syscalls 295/296 recebem FD de32 bits, iovec AMD64 {ponteiro64,len64}, contagem e offset assinado de64 bits em R10. R8 alto não participa do offset nesta ABI de64 bits, confirmado no kernel Linux host usando memfd anônimo (sem arquivos pessoais) e glibc do laboratório. Valida FD vivo, arquivo regular e offset não negativo, reusa o motor readv/writev (16 vetores/4096 bytes ao total, cópia dos descritores no supervisor e validação de todos os buffers antes do I/O). Salva posição da descrição compartilhada, executa sob CPL0 sem preempção e restaura posição original em todo retorno, inclusive EOF, transferência parcial ou EFAULT/ENOSPC. Aliases dup não observam posição transitória. O_APPEND conserva o comportamento pwrite Linux do laboratório: escreve no fim, sem alterar posição. VFS RO aceita somente preadv; escrita é restrita a temporários RAM. Valida offset >4GiB (EOF), vetor zero, inválido, FD/diretório e posição compartilhada; stdio/pipe/socket sem posição retornam ESPIPE no recorte. Não implementa preadv2/pwritev2, flags novas, volumes externos ou persistência. Prova glibc real escreve/lê, alias, append, EFAULT sem escrita parcial, EOF/ENOSPC e chamada bruta com R8 não zero. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 316 | ATA IDENTIFY obrigatório antes de transferir dados i386

Mestre BRFS e escravo de importação (somente leitura) só recebem comandos READ/WRITE após IDENTIFY DEVICE (0xEC) completo, sem BSY/DRQ/ERR/DF no fim. Cache independente por unidade, consultado na primeira operação; sem hotplug. Palavra0 bit15 recusa tipo de dispositivo incompatível, palavra49 bit9 exige LBA, palavras60/61 exigem capacidade não zero e limitam LBA28 a 0x10000000 setores. Palavra106 válida (bits15:14=01) com bit12=1 sinaliza setor lógico maior que512 bytes e é recusada (4Kn); 512e com lógico512 é aceito. Word106 legado inválido conserva setor lógico512 por padrão. Cada LBA deve ser menor que a capacidade reportada e limite anterior, mestre 32768 setores; FLUSH também exige IDENTIFY. Falha/incompatibilidade não libera dados/FLUSH durante a sessão; não tenta reset, ATA48, AHCI/NVMe ou hotplug. Recusa antes de operação de dados, preserva estágio de leitura transacional. Host executa driver real com portas em memória: LBA28, 512e, capacidade parcial e saturação, 4Kn/ATAPI/sem LBA/capacidade0 recusados antes de READ/WRITE/FLUSH, seis falhas de fase. QEMU TCG com BRFS/FAT descartável, nunca hardware real. Reproduzir make testar-ata-estado testar-ata-falha testar-brfs testar-brfs3 testar-fat.

## 317 | Resolução de recortes UTF-8 P integralmente em Assembly

p_vm_utf8_recorte(s,n,off,max) em nucleo/p_lexer.S retorna comprimento em bytes de pontos escalares completos na extensão solicitada ou -1. Valida n bytes inteiros (inclusive após o recorte), rejeita NUL embutido e decodificação inválida, exige off<=n em fronteira, max<=INT32_MAX. Calcula alvo=off+min(max,n-off) sem overflow; avança com decoder p_vm_utf8_passo, jamais lê fora da extensão. Max0 em fronteira resulta0; off=n permite vazio; se max>0 e primeiro ponto não cabe em recorte não vazio, retorna -1. Stack de56 bytes, cdecl i386 e SysV AMD64 com chamada do decoder e registros não voláteis preservados; não grava conteúdo/saída do caller. Wrapper p_fs_texto_trecho mantém cap/limite511, traduz erro para -22, só copia e termina NUL após sucesso. Sem mudança na codificação ou política de texto dos serviços VM/Blood; modelos BRX e F7 permanecem. Oráculo200 mil consultas por ABI, truncamento/surrogates/NUL/bordas e guard page host, provas VM FS/texto/Português/Blood. Reproduzir make testar-p-lexer testar-p-fs-util testar-p-texto testar-p-texto-br testar-p-blood-vm.


## 318 | VirtualQuery na arena de memória Win64

O 27º import Kernel32 usa shim RX 0x4a0600 e syscall privada 0x46590016 (ABI Microsoft x64: RCX endereço, RDX destino, R8 comprimento). A arena do perfil Win64 tem oito slots de64KiB, páginas4KiB; VirtualQuery aceita endereços desta arena apenas e retorna48 bytes de MEMORY_BASIC_INFORMATION AMD64. BaseAddress0 arredondado para página, AllocationBase8 e AllocationProtect16 originais do grupo VirtualAlloc, RegionSize24 até o primeiro limite de grupo/proteção, State32=MEM_COMMIT(0x1000), Protect36=PAGE_READONLY/READWRITE derivados da PTE real, Type40=MEM_PRIVATE(0x20000). Verifica identidade do grupo, quadro supervisor, PTE PRESENTE/USER e NX. Páginas livres são verificadas contra grupos/quadros/PTE vazios; State=MEM_FREE(0x10000), demais campos reservados de alocação/proteção/tipo zerados, região até a próxima não livre dentro da arena. Padding/PartitionId zero. Sem modificar mapeamentos. Comprimento menor que48=87, buffer inválido/RO=998, fora do recorte ou grupo inconsistente=487, retorno0 sem escrita parcial; sucesso preserva LastError. VirtualAlloc grava proteção inicial, VirtualFree limpa estado, recolhimento final zera três tabelas. PE real prova duas páginas RW, consulta por endereço não alinhado, RO após VirtualProtect, IAT RO, tamanho curto/sentinelas, região livre após VirtualFree. 28 relocações totais (27 imports + DIR64), IAT RO/NX e 4096 quadros recolhidos. Não oferece VirtualQuery geral de imagem/stack, MEM_RESERVE isolado, heap Windows ou DLLs completas. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 319 | Contabilidade de conclusão TX RTL8139 i386

Quadros TX continua contando submissões ao TSD, não entrega remota. Cada slot entre quatro tem bit de pendência registrado antes do disparo DMA. Na leitura do TSD, OWN bit13 devolvido ao host retira a pendência exatamente uma vez; TOK bit15 confirma sucesso local, OWN sem TOK contabiliza falha e incrementa erros do driver. Um TSD livre/antigo sem pendência jamais gera evento. A consulta acontece antes de escolher novo slot, no polling RX e ao consultar REDE; sem IRQ e sem retransmissão pelo driver. Reset contabiliza separadamente pendências interrompidas (não inventa sucesso/falha de hardware), sem repetir quadros. REDE mostra TX concluídos, falhas, interrompidos e pendentes; a conservação módulo32 é submissões = concluídos+falhas+interrompidos+pendentes. Host4096 combinações de snapshots OWN/TOK e máscaras de pendência, recolhimento repetido e conservação, além das provas RX existentes. QEMU TCG restrito com ponte PCI, stress e DHCP; verifica contagem TX após pelo menos12 HTTP. TOK não garante recepção pelo servidor nem segurança física; nenhuma nova capacidade DMA fora da VM. Reproduzir make testar-rtl-fila testar-rede-ponte e python3 ferramentas/testar_p_nativo_rede.py build/kernel.iso.

## 320 | Contagem e fronteiras UTF-8 P em Assembly

p_vm_utf8_marcas(s,n,marcas,cap) valida texto inteiro sem NUL embutido, n<=INT32_MAX, e retorna quantidade de pontos escalares ou -1. Decoder p_vm_utf8_passo é chamado com extensão restante; primeira passagem não escreve destino. Com marcas nulo apenas conta. Com marcas não nulo, cap mede elementos DWORD; requer quantidade+1 para gravar o offset inicial de cada escalar e o offset final n. Segunda passagem publica somente após texto e capacidade validados. A origem e destino devem ser válidos, disjuntos e não alterados durante a chamada; sem normalização/grafemas. Stack56, ABI i386 cdecl e AMD64 SysV, preserva não voláteis. A VM texto_marcas mantém limite511 bytes e diagnósticos, delega contagem, comprimento, índice/recortes definidos por escalares, prefixo/sufixo e partição; F7 e BRX permanecem. Oráculo200 mil consultas por ABI, saturação e sentinelas, guard pages entrada/saída no host; provas VM texto/cadeias/FS. Reproduzir make testar-p-lexer testar-p-texto testar-p-texto-br testar-p-cadeias testar-p-fs-util.


## 321 | openat2 Linux AMD64 com estrutura validada e criação privada

Syscall437 recebe dirfd, caminho NUL de usuário, ponteiro struct open_how e tamanho em R10. A estrutura básica tem24 bytes: flags64, mode64 e resolve64. Aceita 24..64 bytes com toda a extensão legível e bytes além de24 zerados. Tamanho curto EINVAL, extensão desconhecida não zero ou tamanho>64 E2BIG, ponteiro/página inválida EFAULT. Faz essas verificações antes de iniciar resolução ou criação. Flags limitadas às já implementadas por openat (mask 0xb8ec3), acesso3 inválido, mode=0 sem O_CREAT e exatamente0600 para criação privada, O_CREAT|O_DIRECTORY recusado. Resolve somente NO_MAGICLINKS e NO_SYMLINKS (bits1/2), pois o VFS não cria symlinks; não afirma BENEATH, IN_ROOT, NO_XDEV ou CACHED. Caminho absoluto ignora dirfd conforme resolvedor, relativo usa região canônica. Reutiliza openat, sem alterar chamadas open legadas. Criação somente RAM privada, O_EXCL/CLOEXEC, tipo/UID/GID0600/1000, RO no sistema. Prova glibc real faz 14 syscalls437, duas páginas com PROT_NONE no fim da estrutura e erro antes de publicação, aliases, erro de flags/resolve/mode e arquivo privado criado/removido. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata. Não é openat2 Linux completo nem segurança por namespaces reais.

## 322 | RTL8139 i386: habilitação de DMA após reset e readback

Na descoberta PCI 10ec:8139, ativa inicialmente somente I/O e verifica bus mastering desligado; processamento de reset mascara IMR, interrompe RX/TX, retira bus mastering via comando PCI com leitura de retorno e aguarda reset. Pendências TX interrompidas são contabilizadas sem reenviar quadros. Se desligamento/reset falhar, retorna inativo sem limpar/programar buffers. MAC local deve ser unicast e não zero. Limpa buffers somente após quiescência, escreve RBSTART e quatro TSAD com endereços supervisor alinhados de256 bytes previamente validados abaixo da região de RAM de usuário; releitura dos cinco endereços deve coincidir. Configura CAPR/RCR/TCR, habilita bus mastering+I/O com confirmação e RX/TX por último, verifica os bits de habilitação. Falha mascara IRQ, interrompe RX/TX e tenta retirar bus mastering, sem afirmar que hardware defeituoso obedeceu. Host verifica MAC e inconsistências readback; QEMU TCG ponte virtual comprova inicialização, 157 TX confirmados sob stress, DHCP/ICMP/TFTP/HTTP e ausência de erros. Não é autorização de boot em placa física nem IOMMU. Reproduzir make testar-rtl-fila testar-rede-ponte e python3 ferramentas/testar_p_nativo_rede.py build/kernel.iso.

## 323 | Substituição de cadeias P em código de máquina transacional

p_vm_substituir_bytes(s,n,antes,m,depois,k,saida,cap) recebe oito argumentos no ABI cdecl i386 ou SysV AMD64 (seis registradores e dois na stack). Busca padrão não vazio por offsets não sobrepostos com p_vm_buscar_bytes; tamanho de entrada/reposição/cap dentro de INT32_MAX, cap inclui NUL. Primeira passagem mede todos os trechos com soma verificada e exige resultado<cap; nenhuma escrita antes de confirmar. Segunda passagem copia byte a byte em blocos (REP MOVSB, DF limpo), termina NUL e retorna comprimento. Erro -1, inclusive nulo/cap vazio/padrão vazio/overflow, não modifica destino. Origem, padrão e reposição devem ser legíveis e estáveis, destino válido e disjunto; busca distingue bytes/caixa, UTF-8 preserva semântica existente. Wrapper texto_trocar VM mantém diagnóstico para padrão vazio, limite511 e só cria cadeia após sucesso. Oráculo100 mil casos por ABI, expansões, remoção, sobreposição, NUL em dados raw e guard pages origem/destino, VM texto/cadeias/FS. Modelos BRX e F7 mantidos; não é reescrita completa de P. Reproduzir make testar-p-lexer testar-p-texto testar-p-texto-br testar-p-cadeias testar-p-fs-util.

## 324 | preadv2/pwritev2 Linux AMD64: posição corrente e flags

Syscalls327/328 recebem fd, iovec, contagem, offset assinado64 em R10 e flags32 em R9D; R8 alto é ignorado nesta ABI. Suporta flags=0 exclusivamente; outras retornam EOPNOTSUPP antes de alterar arquivos ou posição. Offset -1 diferencia v2 das syscalls295/296: usa a posição efetiva da descrição compartilhada e a avança pelos bytes efetivamente transferidos, inclusive aliases dup e O_APPEND. Offset>=0 utiliza o motor posicional, restaura posição após retorno. Offset<-1 é EINVAL. Validação integral dos iovecs (16/4096 bytes), EFAULT sem escrita parcial, arquivos temporários RAM graváveis e VFS RO somente leitura; escopo apenas arquivos regulares, não stdin/pipe/socket, sem RWF_* nem persistência. Prova glibc real valida offset -1, posição explícita, R8 ignorado, flags, EFAULT, EOF acima de4GiB, append e VFS RO. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc e preempt-ata.

## 325 | Filtragem Ethernet e IPv4 antes da entrega de protocolos

O perfil i386 aceita Ethernet de14..1514 bytes em RX apenas se destino for MAC local ou broadcast e origem for unicast não zero. MAC local também deve ser válido. Frames truncados, fonte multicast/broadcast/zero e destino estranho incrementam ignorados antes de ARP/DHCP/IP; não são entregues aos protocolos nem alteram caches. IPv4 recusa TTL zero e flag de fragmentação reservada, além de comprimento, versão, checksum, fragmentos e origens já verificados; DF permanece permitido. Não há suporte multicast, VLAN, autenticação ARP ou prevenção geral de spoofing. O teste host cobre 768 combinações de origem/destino e limites, além do anel RX/estado TX. Reproduzir make testar-rtl-fila testar-rede-ponte e python3 ferramentas/testar_p_nativo_rede.py build/kernel.iso em rede virtual restrita; sem afirmar prova em NIC física.

## 326 | aparar_texto P em Assembly com capacidade transacional

p_vm_aparar_bytes(s,n,saida,cap) recebe bytes explícitos, exige ponteiros válidos/disjuntos, n<=INT32_MAX, 1<=cap<=INT32_MAX. Remove só os quatro brancos ASCII (espaço, TAB, LF, CR) das extremidades; conserva brancos internos e bytes UTF-8 sem normalização. Mede intervalo antes de escrever; cap deve conter bytes restantes mais NUL. REP MOVSB com DF limpo, retorna comprimento ou -1 sem escrever. Dupla ABI cdecl i386 e AMD64 SysV, preserva registradores não voláteis. A VM valida UTF-8 integral antes de chamar e conserva limite511 e comportamento do compilador nativo; F7/BRX mantidos. Oráculo independente100 mil entradas por ABI, entradas vazias, fonte/destino nulos, saturação e guard pages. Reproduzir make testar-p-lexer testar-p-texto testar-p-texto-br testar-p-cadeias testar-p-fs-util.

## 327 | Testes adicionais de fronteira de preadv2/pwritev2

A prova glibc AMD64 exercita o último byte da capacidade de arquivo temporário (4095), escrita vetorial parcial de um byte e avanço de alias para4096, ENOSPC sem novo avanço, EOF sem tocar sentinelas, leitura parcial de um byte, iovcnt=0 com iovec nulo e dois iovecs de comprimento zero. Offsets negativos diferentes de -1 retornam EINVAL, fd inexistente EBADF e contagem acima de16 EINVAL, sem mutar posição válida. O recorte continua flags0/arquivos regulares. Reproduzir bash ferramentas/ci_furya.sh x86-64 glibc, preempt-ata.

## 328 | Parser IPv4 de recepção e validação antes da publicação

rede_ipv4_validar(h,n,plano) lê cabeçalho somente após n>=20; exige IPv4, IHL20..60, total>=IHL e total<=n, TTL não zero, ausência de fragmentos e bit reservado (DF permitido), checksum completo de complemento de um. Padding Ethernet depois de total não entra no payload. Só publica os dois comprimentos no plano após validar; nenhum estado de transporte é atualizado em erro. A filtragem por origem e destino, DHCP/ARP/TCP/UDP continua na pilha. Não interpreta semanticamente opções IPv4, nem implementa remontagem ou endereçamento fora do laboratório. Host cobre 65536 campos de fragmentação, 16640 combinações versão/IHL/extensão e 160 corrupções de bit, TTL, padding e ponteiros nulos. Reproduzir make testar-rtl-fila testar-rede-ponte.

## 329 | Caixa de texto P em Assembly: ASCII e latim-1 limitado

p_vm_caixa_bytes(s,n,saida,cap,modo) recebe fonte UTF-8 previamente validada, n<=INT32_MAX, cap>n e <=INT32_MAX, destino disjunto, modo0 minúsculas ou1 maiúsculas. Converte ASCII A–Z/a–z e o conjunto U+00C0..U+00DE/U+00E0..U+00FE, excluídos multiplicação/divisão, mantém demais escalares e todos os comprimentos em bytes. Não faz expansão, normalização Unicode, conversão contextual nem mapeamento completo (ß/ÿ permanecem). Não lê além da extensão explícita; todos os parâmetros/capacidade verificados antes das escritas, termina NUL e retorna n ou -1 sem publicar. ABI cdecl i386 e AMD64 SysV. VM mantém validação UTF-8 integral anterior, limite511 e semântica do runtime. Prova por recodificação de todos os escalares Unicode não NUL nos dois modos, 100mil cadeias por ABI, bordas e guard pages. Reproduzir make testar-p-lexer testar-p-texto testar-p-texto-br testar-p-cadeias testar-p-fs-util.

## 330 | ATA PIO AMD64: término DRQ, diagnóstico e leitura privada

O CI master179 falhou uma prova de publicação incerta com BRFS TX status -1, antes da publicação prevista; 12 repetições locais exatas passaram e a reexecução CI aprovou. A causa específica não foi reproduzida. O laboratório AMD64 agora unifica a espera de seleção/fim e dados: BSY invalida outros bits; exige DRQ presente em transferência, ausente antes de próxima operação e após transferência, ERR/DF/0/ff recusados. Limite de20 milhões de leituras de status no boot com PIT/IRQ mascarado; não é timeout de parede. IDENTIFY aguarda seleção antes do comando. A leitura usa setor512 privado na stack e só publica ao destino após fim confirmado. A escrita e FLUSH usam a mesma espera, jamais reenviam gravações após falha. Registro da última falha física: operação ATA decimal, LBA (no FLUSH último setor de contexto), fase1 seleção,2 DRQ,3 fim,4 pré-FLUSH,5 fim FLUSH e status; erros deliberados no modelo não confundidos com EIO. Em QEMU blkdebug EIO real no setor2049 do banco inativo, status65/ERR, op48/fase3, banco antigo8 byte a byte preservado, montagem recusada naquela execução e recuperada após nova inicialização da imagem descartável. Mantém limites de geometria, marcador e perfil de gravação opt-in; sem teste em hardware físico. Reproduzir bash ferramentas/ci_furya.sh x86-64 preempt-ata.

## 331 | Plano UDP IPv4 validado antes de DHCP/DNS/TFTP

rede_udp_validar(a,b,u,n,plano) exige ponteiros válidos, n8..1480 para Ethernet local não fragmentado e comprimento UDP igual ao payload IPv4; se checksum não zero, verifica pseudoheader de4+4 bytes de IPv4, protocolo17, extensão e complemento de um sobre palavras big-endian (byte final ímpar no alto). Checksum zero recebido permanece permitido no UDP IPv4; valor calculado zero na transmissão é enviado como ffff. Publica portas16 e tamanho do payload somente no pacote válido; protocolo continua a verificar fase, MAC, IP e portas esperados. Host compara 1473 extensões, pares/ímpares, corrupção e pseudoheader, checksum ausente/zero/ffff e sentinelas. Reproduzir make testar-rtl-fila testar-rede-ponte e python3 ferramentas/testar_p_nativo_rede.py build/kernel.iso; rede restrita, não autenticação de datagramas.

## 332 | repetir_texto P: produto validado e cópia nativa

p_vm_repetir_bytes(s,n,qtd,saida,cap) recebe extensão explícita, quantidade não negativa, limite n/qtd/cap<=INT32_MAX, fonte legível e destino disjunto. Cap inclui NUL. Multiplicação unsigned verifica parte alta e produto<cap antes de publicar, inclusive multiplicação que estouraria 32 bits; produto zero gera cadeia vazia sem ler a fonte. REP MOVSB com DF limpo, retorna comprimento ou -1 sem alterar saída. VM valida UTF-8 integral antes da chamada e conserva limite511 e diagnóstico de repetição fora do limite, mesma semântica de bytes do runtime anterior. ABI cdecl i386 e AMD64 SysV, prova diferencial100mil cadeias/ABI, estouros, vazio, bordas e guard pages. Reproduzir make testar-p-lexer testar-p-texto testar-p-texto-br testar-p-cadeias testar-p-fs-util.
## 333 | RWF_APPEND por chamada no Linux AMD64 e trilha de diagnóstico

pwritev2 (syscall328) aceita RWF_APPEND (0x10) isolado no VFS RAM temporário; offset explícito válido preserva posição da descrição aberta, -1 usa posição corrente e avança para o fim escrito. EOF é escolhido dentro do motor de escrita após validar todos os vetores. O_APPEND em F_GETFL permanece inalterado, outras escritas não herdam a flag. preadv2 com RWF_APPEND e demais combinações de flags retornam EOPNOTSUPP; offset menor que -1, EINVAL. Transferência parcial na capacidade 4096, zero bytes, ENOSPC, EFAULT e FD RO conservam os limites anteriores. Sem RWF_NOAPPEND, RWF_ATOMIC, sincronização de disco ou pipes. A prova glibc real passou no marcador RWF_APPEND mas a trilha antiga de 1024 chamadas esgotou antes do encerramento. O limite diagnóstico passa a 2048 registros (número/retorno de64 bits) na reserva 0x234000–0x23c000, oito páginas RAM tipo1 validadas pelo op14 antes de zerar; mapa supervisor RW/NX, fora das áreas VFS/mmap e pool do usuário. O espaço anterior permanece reservado, não reutilizado. Reproduzir bash ferramentas/ci_furya.sh x86-64 preempt-ata.

## 334 | DHCPv4: opções TLV e plano de recepção

rede_dhcp_opcoes(d,n,servidor,out) recebe somente as opções após cookie, n1..1232, dentro do datagrama UDP já validado. PAD é ignorado; END obrigatório; para cada TLV exige comprimento disponível antes de ler e ignora opções desconhecidas limitadas. Tipos OFFER2/ACK5/NAK6 e servidor fixo (op54) obrigatórios, duplicatas de53/54/1/3/51/58 recusadas, /24 e primeiro roteador compatíveis com gateway SLIRP. Option overload52 é recusado (não implementado). Plano local de tipo/máscara/lease/T1 só publicado no END válido; validações de XID, MAC, cookie, endereço e estado continuam no chamador, assim como lease não zero para OFFER/ACK. Não autentica DHCP nem suporta roteadores arbitrários. Prova host: todos truncamentos de fixture, 1536 variações de extensão, 256 tipos, duplicatas, PAD/END, desconhecidas e sentinelas. Reproduzir make testar-rtl-fila testar-rede testar-rede-ponte, laboratório QEMU restrito.

## 335 | RWF_NOAPPEND por chamada e semântica de leitura

pwritev2 AMD64 aceita RWF_NOAPPEND (0x20) para ignorar O_APPEND apenas naquela transferência; posição explícita conserva a descrição aberta e offset -1 usa/avança a posição corrente. F_GETFL continua com O_APPEND e writev normal volta a acrescentar ao EOF. RWF_APPEND e RWF_NOAPPEND isolados são no-op em preadv2, conforme oráculo Linux 6.18; correção do recorte anterior que recusava RWF_APPEND na leitura. Conflito simultâneo (0x30) retorna EINVAL; combinações com flags desconhecidas continuam recusadas. Zero bytes, EFAULT, ENOSPC, escrita parcial e FD RO mantêm invariantes. Teste glibc cobre aliases e flags observáveis; sem RWF_ATOMIC, sync ou vetor em pipe. Reproduzir bash ferramentas/ci_furya.sh x86-64 preempt-ata.

## 336 | DNS: rótulos wire sem ambiguidade textual

O resolvedor IPv4 de laboratório rejeita cada octeto de rótulo DNS antes de copiar para o nome expandido: letras ASCII, algarismos e hífen somente no interior do rótulo (LDH). Byte ponto ou NUL embutido não equivale a separador/terminador textual. A mesma regra vale para pergunta, dono RR e alvo CNAME, inclusive por ponteiro comprimido. Prova reproduziu aceitação indevida de um único rótulo wire com ponto antes da correção; agora falsos ponto/NUL, dono falso e todos 256 valores em interior de rótulo são testados. Mantém limites de tamanho, cadeia e saltos, TTL zero em erro e IP de saída intacto. Não implementa DNSSEC, nomes arbitrários binários, IDNA completo ou TCP DNS i386. Reproduzir make testar-dns-parser testar-http-direto-parser testar-rtl-fila.

## 337 | Interpretador ELF64: PT_LOAD de tamanho zero

GNU ld 2.44 em Debian pode emitir PT_LOAD vazio para seção sem bytes; o interpretador próprio recusava a biblioteca válida no estágio18. Após validar tipo, arquivo, extensão virtual <=64KiB, alinhamento, flags R e ausência W+X, um segmento com p_filesz=p_memsz=0 é ignorado: não conta segmento, não cria página e não confere permissões. Segmentos não vazios continuam sujeitos à verificação de sobreposição e de permissões por página. Teste host modifica apenas cópia da biblioteca própria em diretório temporário: LOAD vazio válido, W+X, filesz>memsz, alinhamento não potência de2, endereço fora do limite e desalinhado; mantém as três provas anteriores de símbolo, destino RX e dependência inválida. Na nuvem Debian, as três provas agora passam, assim como o executável dinâmico próprio dentro do QEMU; a falha posterior de capacidade do scratch foi corrigida no marco338; suíte AMD64 padrão aprovada, glibc Debian ainda não aprovada. Reproduzir bash ferramentas/ci_furya.sh x86-64 padrao no CI Fedora.

## 338 | Scratch de mutação PIE: reserva de 16 KiB validada

A suíte Debian produziu aplicativo_pie64.so de 13840 bytes; a prova negativa copiava o ELF para scratch de 12288 bytes e parava antes de testar relocação (comparação de capacidade). A reserva muda para 0x23c000–0x240000, quatro páginas RAM tipo1 verificadas no op15 antes de zerar, supervisor RW/NX e adjacente (não sobreposta) ao trace. A capacidade passa a 16384, sem reduzir verificações do ELF/relocador; arquivos acima do limite são recusados antes da cópia. Scratch zerado antes de uso e após prova; conferência final exige quatro páginas zero. Reserva anterior permanece separada, não reutilizada. Host comprova extensão exata, curta e sobreposição com tipo2; QEMU AMD64 padrão completo na nuvem Debian, incluindo as provas de relocação negativas e proteção. Reproduzir bash ferramentas/ci_furya.sh x86-64 padrao.

## 339 | Namespace Linux multiarch Debian

A VFS AMD64 expõe /lib (inode4, oculto na raiz nativa), /usr/lib como alias do mesmo diretório, e o componente x86_64-linux-gnu apontando à biblioteca canônica /sistema/bibliotecas (inode18). /lib64 e /usr/lib64 permanecem. libc.so.6 continua recurso opcional, inode3 e somente leitura; nenhum arquivo é copiado nem exposto do host. getdents64, stat/statfs, caminhos relativos, getcwd canônico, módulos ausentes e travessia/escapes são testados. A prova guest exige os aliases Fedora e Debian; o preflight no host usa fallback multiarch somente quando o caminho Fedora não existe. A cópia de ld.so é comparada byte a byte à transformação reproduzida objcopy --strip-debug do original em arquivo temporário, além da saída --version (GNU libc ou GLIBC de distribuição). Antes da correção, Debian 13/glibc2.41 não localizava libc.so.6 no Furya; após localizar, revelou a reserva mmap maior que o arquivo, tratada no capítulo340. Reproduzir make -C experimentos/x86_64 testar-vfs64 e bash ferramentas/ci_furya.sh x86-64 glibc com LD_SO_LOCAL e LIBC_LOCAL da distribuição.

## 340 | mmap privado: reserva protegida além do EOF

O ld.so Debian 2.41 reserva 2047568 bytes da libc de 1995216 bytes antes de mapear separadamente os segmentos. O recorte anterior recusava a extensão com EINVAL. O kernel agora aceita reserva privada com início dentro do arquivo, até o limite do pool; copia somente bytes existentes e zera a cauda da última página. Páginas totalmente além do EOF mantêm quadros reservados e PTE não presente, marcados em bitmap supervisor; mprotect não as torna acessíveis, mincore reporta0, madvise DONTNEED recusa arquivo e acesso direto gera #PF (a ABI SIGBUS específica ainda não está implementada). MAP_FIXED_NOREPLACE preserva a reserva e retorna EEXIST; MAP_FIXED anônimo dentro do pool pode substituir a guarda, zerando os bytes e o marcador. Offset no EOF ou além continua recusado. A preparação aloca todos os quadros antes de publicar o plano e preserva o rollback; munmap/encerramento limpam o bitmap, com verificação integral de 4096 quadros. Prova guest recusa buffer da guarda antes e depois de mprotect, verifica residência, substituição, offset inválido, leitura da cauda e escrita anônima. Debian 13 glibc2.41 genuína executou o aplicativo dinâmico completo com exit0, três RELRO, malloc/calloc/realloc/free e provas de ABI; não implica compatibilidade genérica nem navegador Chromium. Reproduzir bash ferramentas/ci_furya.sh x86-64 padrao e glibc.

## 341 | Win64 GetFileAttributesW no namespace protegido

O módulo RX próprio do laboratório PE32+ passa a resolver 28 imports por nome, 29 relocações com DIR64, IAT RO/NX. GetFileAttributesW (shim 0x4a0640, syscall privada 0x46590017) consulta somente o tipo do objeto da VFS, reutilizando o parser UTF-16 limitado de CreateFileW, sem abrir descritor nem alterar posição. Arquivo regular apresenta FILE_ATTRIBUTE_READONLY (1) na visão Win64 somente leitura; diretórios e a raiz C:\ retornam FILE_ATTRIBUTE_DIRECTORY (0x10). Falhas retornam INVALID_FILE_ATTRIBUTES (DWORD 0xffffffff) e GetLastError no recorte: ausente2, nome/escape/limite123, UTF-16 inválido1113 e ponteiro inacessível998. Sucesso preserva LastError. A consulta exige caminho absoluto C:\, nomes sensíveis a caixa, máximo de 255 bytes UTF-8, sem UNC, dispositivos ou barras finais genéricas. Prova PE consulta alias com acento e surrogate, raiz, diretório, vinte repetições sem consumo de FD, negativas e caminho BRFS presente/ausente; o perfil Linux recusa a syscall privada. O parser host testa nome novo, duplicata/terminador/IAT, subconjuntos independentes e ordem livre. Referência ABI: https://learn.microsoft.com/pt-br/windows/win32/api/fileapi/nf-fileapi-getfileattributesw. Reproduzir bash ferramentas/ci_furya.sh x86-64 padrao e preempt-ata. Sem DLL proprietária, alteração de atributos ou Win32 completo.

## 342 | TCP i386: validação de opções e MSS do peer

No receptor tcp_http.c, depois da validação do comprimento e checksum, o parser caminha pelos bytes de opções do cabeçalho, aceita NOP, EOL com padding exclusivamente zero e opções desconhecidas cujo comprimento completo seja pelo menos2. MSS (tipo2) exige comprimento4, valor não nulo, apenas em SYN e ocorrência única. Segmento inválido incrementa contador e não publica handshake, ACK, janela ou dados. O SYN-ACK válido fixa o teto dos segmentos de pedido e retransmissão em min(SEG_MAX=512,MSS recebido); sem MSS mantém512. A recepção mantém janela/bitmap independentes. Prova determinística rejeita oito cabeçalhos malformados, aceita MSS8 com NOP/opção desconhecida/EOL, envia 17 bytes em 8+8+1, mantém a retransmissão e recusa MSS em segmento não-SYN sem publicar bytes/ACK. Mantém o perfil de uma conexão/pedido de laboratório, não implementa SACK, escala de janela, timestamps, controle de congestionamento ou TCP geral; janela e fila TX pequenas ainda limitam desempenho. Referência de enquadramento: https://www.rfc-editor.org/rfc/rfc9293.html. Reproduzir make testar-tcp; CI exercita QEMU restrito. Não implica internet pública segura/TLS.

## 343 | Planos ELF/PE e BRFS fora da BSS inicial

O perfil Fedora preempt-ATA do candidato205 não ligou: o ASSERT kernel_fim64 < 2 MiB detectou crescimento da imagem (a prova PE aumentou). O limite permanece intacto. Os planos de carregamento ELF/PE (3352 bytes) e de montagem BRFS (5144 bytes) mudam para 0x240000 e 0x241000 dentro de três páginas 0x240000–0x243000, validadas no mapa Multiboot como RAM tipo1 pelo op16. A PDE identidade de 2 MiB é supervisor RW/NX, base e permissões conferidas antes da limpeza. O boot com módulo libc não zera o pool até copiar e comparar toda a fonte do módulo, que pode ocupar o destino temporariamente; sem módulo, zera imediatamente após validar. Os parsers, montador BRFS, consultas VFS e transações usam os mesmos planos por endereço absoluto. No final do laboratório o pool inteiro é zerado e verificado; buffers de usuário nos dois endereços são recusados. Não há acesso ao disco físico e a área não faz parte do pool de quadros de usuário. A BSS diminuiu 8496 bytes; no perfil Debian completo, kernel_fim64 baixou de 0x1f762f para 0x1f54ff. Provas host de extensão, salto e faixa reservada, QEMU padrão/glibc/BRFS, cat/pthread e preempção serial e execução de fixtures ELF/PE em volumes descartáveis. O contador exato da prova Win64 foi corrigido para 210 chamadas com BRFS montado e 211 com fallback RAMFS, preservando os checks de saída, IAT e limpeza. Reproduzir bash ferramentas/ci_furya.sh x86-64 padrao, glibc, brfs e preempt-ata (este último no CI completo).

## 344 | TCP AMD64: MSS negociado e validação transacional

O driver experimental RTL8139 AMD64 valida os bytes de opções TCP depois do checksum e do comprimento de cabeçalho. NOP, EOL com padding zero e opções desconhecidas completas são aceitos; MSS deve ser único, tipo2/comprimento4, não nulo e exclusivamente em SYN. O parser só publica o segmento depois de validar todas as opções. SYN e retransmissão anunciam MSS512; o SYN-ACK fixa min(512,MSS remoto), com fallback512. Na ABI Linux, a escrita retorna a quantidade efetivamente reservada (limitada por janela e MSS), e o buffer privado de retransmissão preserva somente esse trecho. A prova fixa de boot HTTP não segmenta o pedido; recusa MSS inferior ao tamanho do pedido em vez de enviar acima do limite. O recorte de uma conexão virtual continua sem TLS, SACK, escala de janela, controle de congestionamento completo ou rede externa. Prova host com UBSan reproduziu aceitação indevida antes da correção e agora rejeita oito opções malformadas, MSS fora de SYN, confirma estado e ACK intactos, MSS8 com divisão lógica 8+8+1, janela3/0, SYN emitido com MSS512 e checksums. O CI captura SYN e retransmissão reais, inclusive DNS opcional, e confirma o limite de payload TX. Reproduzir make -C experimentos/x86_64 testar-tcp64-host e bash ferramentas/ci_furya.sh x86-64 preempt-ata no CI integral; não implica suporte geral a navegadores.

## 345 | Furya Web: enquadramento HTTP limitado e publicação segura

O parser do gateway (web_http_resposta) e o de HTTP direto (web_direto_resposta) validam a linha de status e todos os valores de cabeçalho, inclusive desconhecidos: HTAB, espaço, caracteres visíveis e obs-text são permitidos, controles C0 restantes e DEL recusados. O limite de busca de CRLF é aplicado durante a varredura, não depois: 130 bytes na linha de status, 1024 bytes totais nos cabeçalhos do gateway e 4096 no direto; linhas chunked e trailers também têm limites. O gateway recusa duplicação de X-Furya-Truncated, mesmo quando os valores são iguais. O direto recusa trailers que tentem redefinir Content-Length, Transfer-Encoding, Content-Type, Content-Encoding ou Location e jamais aceita X-Furya como prova de gateway. Ambos montam web_resposta em plano local e publicam somente após sucesso; em falha o chamador deve descartar o buffer direto, que pode ter sido compactado por chunked. Testes host reproduziram antes a aceitação de controles; após correção, 9 casos gateway (incluindo NUL embutido na URL) e 6 direto recusados sem alterar a estrutura de saída, além de linhas longas, HTAB válido e trailer inerte. Referência https://www.rfc-editor.org/rfc/rfc9110.html. Reproduzir make testar-web-parser testar-http-direto-parser SANITIZADORES='-fsanitize=undefined -fsanitize-undefined-trap-on-error'; CI rápido executa ambos. Medição isolada opcional: gcc -O2 -I nucleo ferramentas/medir_web_parser.c nucleo/web.c -o build/medir_web; build/medir_web. Em três rodadas locais Debian GCC14, mediana CPU de 20000 respostas de 32 KiB sem CRLF caiu de 191,386 para 1,236 ms (status) e de 393,085 para 12,267 ms (campo); página válida pequena de 2,282 para 2,631 ms, custo da validação extra. Isso mede parser host, não renderização ou internet. TLS segue validado no gateway, HTTP direto sem criptografia.

## 346 | Furya Web: prazo total de consulta no gateway

O timeout de 5 s por operação de socket permanece, mas não limita sozinho uma origem que envia bytes continuamente ou uma resolução DNS bloqueada. O servidor QEMU guestfwd passa a chamar resposta_limitada: valida URL antes de criar um worker Python local de uso único, executado por subprocess sem shell. Um único prazo de até 9 s engloba resolução, conexão, TLS, redirecionamentos, leitura, descompressão e conversão; considera o tempo já consumido pelo servidor e reserva 1,5 s do watchdog externo de 12 s para responder. Em timeout, subprocess.run mata e recolhe o filho, devolvendo HTTP 504 sem corpo parcial nem metadados. Falha de processo ou envelope inválido devolve 502. Worker mantém watchdog padrão SIGALRM de 10 s para não permanecer órfão indefinidamente se o processo pai terminar; o watchdog externo continua sendo a última defesa, inclusive contra bloqueio de entrada/saída. Limitações: criação de processo pode não ser interrompível instantaneamente; não é sandbox de segurança nem TLS nativo. O HTTPS continua com validação de certificado e hostname no host, DNS pinado e bloqueio de destinos privados. O envelope binário tem quatro comprimentos u16 big-endian, status64/tipo128/corpo28KiB/metadados768, sem pickle e validado integralmente antes de publicar; nenhuma conexão é aberta no pai. Provas host: worker real com URL proibida sem rede; subprocess que dorme 30 s interrompido com prazo de 150 ms, timeout 504 sem parcial, limite zero sem processo, envelope truncado/excedente recusado e servidor real devolve 403 a IP literal privado antes de conectar. Reproduzir make testar-web-parser testar-http-direto-parser. Processo adicional tem custo fixo de inicialização: em 11 execuções frias locais de python3 ferramentas/gateway_web.py --worker com JSON ["file:///etc/passwd",false] via stdin, sem rede e medindo relógio monotônico do pai, mediana 48,71 ms (43,71–66,67 ms), não uma medição de navegação. Evitar tarefas persistentes ou caches de credenciais. Não alegar que todo site responde em 9 s.

## 347 | Win64 GetFileAttributesA no namespace protegido

O módulo RX próprio PE32+ passa a resolver 29 imports (30 relocações totais na prova de arquivos), incluindo GetFileAttributesA em 0x4a0680, syscall privada 0x46590018. A versão A usa o parser CreateFileA de caminho absoluto ASCII C:\, com bit0 distinguindo a codificação e bit1 a consulta; a versão W continua UTF-16/UTF-8 restrita. Não abre descritor, não muda posição e preserva GetLastError no sucesso: arquivo regular retorna READONLY1, raiz/diretório DIRECTORY0x10; ausente2, caminho inválido/escape/não ASCII123 e ponteiro inacessível998 retornam DWORD 0xffffffff. Não emula codepages ANSI, dispositivos, UNC, alteração de atributos ou Windows completo. A syscall permanece exclusiva do perfil PE26, Linux recebe -ENOSYS. A prova guest adiciona arquivo real RAMFS, raiz, diretório, LastError preservado e quatro negativas; o perfil mantém provas W para Unicode e BRFS, e checa exatamente 223 chamadas com BRFS montado ou 224 com fallback RAMFS. O parser rejeitou a fixture com 29 imports antes da implementação (-7); após a correção, 103 confirmações host incluem nome novo, subconjuntos A/W em ordem livre, terminadores, duplicações e IAT RO/NX. Reproduzir make -C experimentos/x86_64 testar-pe64 e bash ferramentas/ci_furya.sh x86-64 padrao, glibc, brfs e preempt-ata (CI integral). Referência ABI https://learn.microsoft.com/windows/win32/api/fileapi/nf-fileapi-getfileattributesa. Sem DLLs proprietárias.

## 348 | Parser PE freestanding: independência do compilador

O candidato do marco210 passou no GCC Debian, mas o GCC Fedora gerou referências externas a memset ao inicializar a cauda de tabelas de imports com 29 entradas. O parser PE usa somente o prefixo validado: quatro regiões fixas e uma por import efetivamente presente. Agora inicializa explicitamente as quatro regiões fixas, e cada iteração válida publica região, tamanho e shim local antes de comparar sobreposições ou copiar relocações. Caudas não utilizadas não são lidas. Nenhum memset externo, alteração na ABI ou relaxamento de validação; não adicionar dependência libc ao kernel. Provas host 103 e nm -u em objeto freestanding sem símbolos indefinidos, mais suítes AMD64 padrão/glibc/BRFS. CI Fedora precisa confirmar novamente antes de promover.

## 349 | Catálogo de programas: GNU cat original instalado em BRFS3 de laboratório

Com CAT_LOCAL=1 e EXEC_BRFS_LOCAL=1, o teste instala o executável GNU cat da distribuição de compilação em /volumes/brfs/programas/cat e gera catalogo-programas.json com versão, licença GPL-3.0-or-later, origem, tamanho e SHA-256. O marcador sintético existente é obrigatório. O kernel resolve arquivo regular pela VFS, compara tamanho e todos os bytes com o cat de referência incorporado e só então entrega ao carregador ELF/glibc o endereço dos bytes reais BRFS (não o endereço da referência). Usa o perfil18, argv com caminho do relatório BRFS, PT_INTERP validado, RELRO dos dois ELF RO/NX, CPL3/CR3 e recuperação de 4096 quadros. A prova serial distingue CAT BRFS de CAT LOCAL. Nos dois bancos, saída deve corresponder ao relatório da geração montada e exit deve ser 0; adulterar um byte com marcador válido ou invalidar marcador impede essa execução. A imagem permanece com SHA-256 idêntico após QEMU. Debian13: GNU coreutils9.7, cat 47592 bytes. Reproduzir bash ferramentas/ci_furya.sh x86-64 preempt-ata. Consulte docs/CATALOGO_PROGRAMAS.md. Trata-se de instalação em imagem descartável e autorização exata de laboratório, não gerenciador de pacotes, instalação operacional, assinatura digital ou execução geral de ELF dinâmico externo. Binários GNU/GLIBC permanecem fora do Git e de artefatos de distribuição.
