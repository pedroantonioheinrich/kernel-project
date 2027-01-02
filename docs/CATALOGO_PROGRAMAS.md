# Catálogo de programas reais para Furya OS

## Estado da compatibilidade

A edição gráfica i386 e o laboratório AMD64 são distintos. O catálogo abaixo
refere-se ao **laboratório AMD64 em QEMU**, não a uma distribuição pronta.

| Programa | Origem | Situação | Limites |
|---|---|---|---|
| GNU cat | GNU coreutils, GPL-3.0-or-later | Cópia original em BRFS3; leitura real de arquivo em ring3, saída e exit 0 verificados | Requer glibc da compilação e autorização por identidade exata com o binário de referência |
| GNU true, echo, pwd, head, wc | GNU coreutils | Candidatos a próximas provas | Ainda não comprovados pelo catálogo |
| htop | Projeto de código aberto | Candidato a monitor externo | Precisa de terminal, sinais e interfaces de processos compatíveis |
| nftables | Projeto de código aberto | Referência para firewall | Exige ABI netlink e motor de filtragem; ainda não executa |
| Aplicativos Windows PE64 | Fixtures próprias | Provas controladas de carregamento, VFS e funções Win64 | Não são aplicativos Windows de terceiros |
| Gerenciador de tarefas Windows | Software proprietário | Não redistribuir | Evoluir monitor nativo de CPU, memória e processos; implementar funcionalidade independente |

## Instalação e teste de referência

O perfil experimental instala o cat original da distribuição de compilação
num volume BRFS3 descartável, com duas gerações, sob
`/volumes/brfs/programas/cat`. O manifesto `/programas/catalogo.json`
no volume inclui nome, versão, origem, licença, SHA-256, tamanho e caminho.
O mesmo manifesto é gravado em `build/ci-x64-preempt-ata/catalogo-programas.json`
quando o alvo abaixo é executado. As imagens não são distribuídas.

```sh
bash ferramentas/ci_furya.sh x86-64 preempt-ata
```

A instalação é feita pelo construtor de imagens do teste, não por um
gerenciador de pacotes operacional. O perfil CAT_LOCAL usa o executável
GNU original do host (CAT_BIN, por padrão /usr/bin/cat); a licença é
GPL-3.0-or-later. Não se incluem binários externos no Git e a ISO AMD64
não é publicada pelo CI. Uma futura distribuição precisa acompanhar
avisos e fontes correspondentes de cada pacote conforme sua licença.

O kernel só tenta esta execução com o marcador sintético de laboratório
já validado, após localizar um arquivo regular no volume e comparar todos
os bytes com o cat original incorporado no build. A comparação é uma
lista de autorização exata para esta prova, não uma assinatura de pacotes
nem uma permissão geral para executar arquivos externos. O ponteiro de
origem entregue ao carregador é o do BRFS; a cópia incorporada serve como
referência de identidade. O carregador ELF/glibc conserva a validação PT_INTERP,
RELRO, PTE NX, CR3 privado e recuperação dos 4096 quadros.

Provas: geração nova, fallback para antiga, ambas inválidas, RAM insuficiente,
capacidade incompatível, um byte adulterado com tamanho idêntico e marcador
inválido. Nos casos positivos, o programa original recebe o caminho de um
relatório no volume, lê seu conteúdo, escreve a saída esperada e sai 0.
O SHA-256 do disco é preservado em todas as execuções.

## Próximos marcos

1. Ampliar a matriz com utilitários GNU originais e argumentos/saídas distintos.
2. Autorizar pacotes de forma explícita e validar dependências/arquitetura;
   separar instalação persistente, verificação e execução por solicitação.
3. Expandir ABI para aplicações Linux e PE64 reais de código aberto, sem
   copiar componentes fechados e sem compartilhar recursos privilegiados.
4. Evoluir monitor nativo e firewall de kernel; demonstrar uso real, métricas,
   regras, bloqueio de tráfego e recuperação segura antes de expor na interface.
