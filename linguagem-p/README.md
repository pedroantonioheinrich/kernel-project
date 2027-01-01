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

Limites atuais: ainda não há compilação C completa dentro do guest, entrada interativa scanf nem rede real na biblioteca P. A gramática original contém tokens e estruturas preliminares de ownership, blood tests e modelos que ainda exigem integração e verificação no parser. Não confundir especificação com funcionalidade implementada.
