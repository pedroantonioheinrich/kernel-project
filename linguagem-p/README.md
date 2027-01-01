# LinguagemP no Furya OS

O frontend original foi incorporado de [LinguagemP](https://github.com/pedroantonioheinrich/LinguagemP), revisão ea31e0e8d80e163852a4b2a23da79cf43d73497c, de Pedro Heinrich. O código original permanece separado em `original/`. Nesta cópia, foram corrigidos refinamentos escalares, diagnóstico de tipos e restrição de módulos ao diretório preparado de compilação.

Existem dois caminhos de execução:

- **Nativo:** Furya Code e terminal compilam e executam P na VM do próprio sistema. Implementação parcial, sem dependência do host.
- **ELF32:** o frontend original traduz P para C no host, GCC gera ELF32 freestanding e o próprio Furya executa o programa em processo isolado. O programa P nunca é executado pelo script de compilação no host. O runtime em `runtime/` implementa reais x87, texto, GC, console de saída, biblioteca de matemática e arquivos privados pela ABI.

## Compilar e executar

```sh
make p-elf FONTE=programas/p/avancado/demonstracao.lp NOME=demonstracao
make executar APP=build/linguagem-p/demonstracao.elf
```

No terminal Furya, use `IMPORTAR` e `EXECUTAR /apps/demonstracao.elf`. O aplicativo exige BRFS3; se o disco ainda estiver em BRFS2, a migração manual e com backup é descrita no manual do sistema. Os testes usam discos temporários.

```sh
make testar-p-elf
```

Verificação real em QEMU: registros, matrizes, números reais, módulos, biblioteca, efeitos de arquivo, GC em 300 concatenações, refinamento com erro em tempo de execução, rejeição de efeito não declarado e módulo fora da área autorizada. A memória do processo é devolvida ao kernel.

Limites atuais: ainda não há compilação C completa dentro do guest. A biblioteca P usa o socket de leitura do laboratório e, em REDE=2, o gateway público opt-in. Blood tests agora estão integrados no parser e no runtime ELF, com provedores de FS, rede, relógio e aleatório. Ownership local conservador está implementado para valores escalares; a verificação geral de ponteiros/aliases permanece pendente. Modelos finitos explícitos têm verificação por BFS; não é prova automática do comportamento de programas P arbitrários. Não confundir especificação com funcionalidade implementada.


## Blood tests

Exemplo verificável em `programas/p/avancado/blood.lp`:

```lp
blood test horario {
    prover relogio = 1234;
    afirmar(agora() == 1234, "relogio controlado");
}
```

São executados antes de `inicio()` no ELF Furya. Se houver falha, o processo
termina com retorno 1 e não executa o início. Sem `inicio()`, o executável
pode conter somente testes. Provedores são válidos apenas no teste atual;
FS e rede simulados não acessam serviços reais, e relógio e aleatório
retornam zero quando não injetados. Escritas em FS ficam simuladas.
`prover` e `afirmar` fora de teste são rejeitados. Máximo de 64 testes.
Os provedores não equivalem a isolamento completo das variáveis globais.


## Entrada interativa

`ler(nome)`, `ler(idade)` e `ler(altura)` leem uma linha no terminal do Furya.
Texto aceita até 255 bytes; inteiro e real são validados, com ponto ou vírgula
decimal. Um número inválido solicita nova entrada. `ler()` retorna um real.
O campo APP> pertence apenas ao processo solicitante, Enter confirma,
Esc/Ctrl+C cancela com retorno 130, Ctrl+U limpa. Não há captura de teclas
em outras janelas. Para variáveis refinadas use uma variável temporária,
depois atribua para que o refinamento seja validado. Entrada interativa em
blood test é recusada.

Execute `make testar-p-entrada` para comprovar a leitura de texto, inteiro,
real, foco entre janelas, cancelamento e recuperação de memória.


## Rede de leitura

`requisitar("/web")` obtém o corpo de uma resposta HTTP de laboratório em
REDE=1. Com REDE=2, `requisitar("https://example.com/")` usa exatamente a
validação de URL, HTTP e gateway público do Furya Web. O TLS e DNS públicos
são verificados no host; o guest recebe texto/HTML pela rede virtual isolada.
Somente GET, sem autenticação, cookies ou transmissão de segredos. Endereços
privados e esquemas não HTTP são bloqueados. O corpo é uma cadeia bruta;
não executa HTML ou JavaScript. Um socket por vez, pedido ≤512 bytes e
resposta ≤32 KiB; erro, ausência de rede ou resposta parcial retornam cadeia
vazia com diagnóstico. Até três redirecionamentos locais, gateway controla
redirecionamentos externos. Em blood tests a rede permanece simulada.

```sh
make p-elf FONTE=programas/p/avancado/rede.lp NOME=rede
make executar REDE=1 APP=build/linguagem-p/rede.elf
make testar-p-rede
```

`make testar-p-rede-publica` é um teste opt-in com HTTPS real de example.com.


## Ownership local

Na cópia incorporada ao Furya, `cadeia leitura = emprestar origem;` cria
um alias local estático de leitura. O original não pode ser mutado ou movido
enquanto existir empréstimo ativo. O empréstimo termina ao sair do bloco,
inclusive quando outro símbolo com o mesmo nome faz sombra no escopo.
`cadeia destino = mover origem;` transfere o uso do valor; a origem torna-se
inválida para uso posterior e ambos ficam protegidos contra exposição de endereço.

Este é um subconjunto conservador, limitado a inicializadores de declarações
locais (inteiro, real, lógico, cadeia), sem vetores, registros ou ponteiros.
Mover exige a mesma região lexical. O alias emprestado não pode ser mutado,
movido, retornado, copiado diretamente ou passado a função de usuário.
Endereços anteriormente expostos impedem a operação. A coleta de lixo continua
responsável pela memória; não é uma garantia geral de segurança de todos os
ponteiros e aliases do frontend legado.

`make testar-p-ownership` testa execução no Furya e onze casos negativos
com códigos OWN001–OWN006. O repositório LinguagemP original não foi alterado.


## Modelos finitos e invariantes

A gramática do frontend Furya agora inclui modelos explícitos de estados,
transições e propriedades de segurança. Exemplo:

```lp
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
```

O compilador explora todos os estados alcançáveis por BFS (máximo 64 estados,
256 transições e 8 modelos). Estados devem ser declarados primeiro, e
verificar exige um estado inicial e pelo menos uma invariante. As condições
aceitam estado == nome, estado != nome, verdadeiro/falso, nao/e/ou e
parênteses. Guardas quando são avaliadas no estado de origem.

Uma violação impede gerar ELF e mostra o menor caminho de contraexemplo
a partir do inicial (MODV001); estruturas inválidas são MODV002.
O ELF válido imprime o resultado verificado na compilação. É verificação
de segurança do grafo declarado, não de vivacidade, concorrência ou
equivalência automática com qualquer programa P.

`make testar-p-modelos` testa sucesso, contraexemplo mínimo de dois saltos,
modelo inválido, estado desconhecido, limite de 64 estados e relatório no QEMU.

## Ambiente privado

A função `ambiente("NOME")` consulta apenas o snapshot exportado pelo BRSH ao lançar o programa (também na VM nativa). Ausente retorna cadeia vazia. Nunca lê variáveis do sistema hospedeiro. `make testar-ambiente`.
