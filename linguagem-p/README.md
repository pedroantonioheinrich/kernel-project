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

Limites atuais: ainda não há compilação C completa dentro do guest nem rede real na biblioteca P. Blood tests agora estão integrados no parser e no runtime ELF, com provedores de FS, rede, relógio e aleatório. Ownership e modelos ainda não têm paridade comprovada. Não confundir especificação com funcionalidade implementada.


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
