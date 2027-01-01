# Furya OS

[![CI Furya OS](https://github.com/pedroantonioheinrich/kernel-project/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/pedroantonioheinrich/kernel-project/actions/workflows/ci.yml)

![Marca Furya OS](assets/furya-marca.svg)

Furya OS é um protótipo educacional de sistema operacional próprio, em C e Assembly x86 de 32 bits, com comandos e interface em português brasileiro. O kernel não depende do Linux durante a execução; o Nobara serve de ambiente de desenvolvimento.

![Desktop Furya OS Full HD, captura real no QEMU](assets/furya-desktop.png)

**Comece aqui:** [Manual em português](docs/MANUAL.md) · [Paridade do BRSH e Linguagem P](docs/PARIDADE_BRSH_LINGUAGEMP.md) · [Histórico técnico](docs/ROTEIRO_MADRUGADA.md) · [CI/CD](docs/CI_CD.md)

**Próxima arquitetura:** [Roteiro para Chromium e prova experimental x86-64](docs/COMPATIBILIDADE_CHROMIUM.md). A prova é independente do kernel estável.

## Executar

Ferramentas: GCC, NASM, binutils, GRUB (grub2-mkimage/grub2-file), genisoimage, QEMU x86 e Python 3; Pillow opcional para conversão de imagens no gateway. Os testes de mídia usam mtools e dosfstools.

| Comando no Nobara | Perfil |
|---|---|
| `make executar` | 800×600, offline |
| `make executar-hd REDE=0` | 1024×768, offline |
| `make executar-fhd REDE=0` | 1920×1080, offline |
| `make internet-fhd` | Full HD; HTTP/HTTPS pelo gateway público (TLS verificado no host) |
| `make internet-fhd-direta` | Full HD; REDE=3, DNS e HTTP direto quando selecionado |
| `make testar` | Regressão offline/laboratório com discos temporários |

No Furya, pressione **F12** para a área de trabalho, **F2** para Furya Code, **F7** para executar um programa P no editor, **F9** para o manual e **F11** para Furya Web. Alt+Tab alterna janelas; Ctrl+Alt+setas encaixa/restaura. Ctrl+K no navegador abre a pesquisa pública e Enter confirma a consulta.

**Desligar:** botão Desligar no painel superior ou Ctrl+Esc → procure Desligar. Confirme com D ou clique; Esc cancela. No QEMU, Ctrl+Alt+F alterna tela cheia e Ctrl+Alt+G libera mouse/teclado. O controle encerra somente a VM QEMU/TCG suportada, não o computador físico.

No BRSH: `NAVEGADOR --REDE` mostra diagnóstico interno; `EXEMPLO desenho` e `EXEMPLO dev` abrem aplicativos P editáveis. Os mesmos aplicativos estão no menu Iniciar. `PAPEL aurora`, `PAPEL grade` ou `PAPEL minimal` personalizam o desktop.

A imagem inicializa via GRUB/Multiboot 1 em QEMU. Não utiliza discos físicos; a rede fica desativada por padrão. O comando `make executar` cria, uma única vez, a imagem dedicada `dados/disco.img` (1 MiB), com formato próprio. O arquivo fica fora de `build/` e não é apagado por `make limpar`. Feche o QEMU antes de iniciar outra instância. Não use esse kernel em hardware real. O carregador direto `qemu -kernel` não oferece o modo VBE usado por este kernel.

## Recursos

- Framebuffer RGB de 32 bits validado, perfis 800×600, HD e Full HD, fonte mono e tipografia proporcional OFL; superfícies privadas com escalas 1–4.
- IDT, PIC, PIT de 100 Hz e interrupções de teclado/mouse PS/2.
- Heap limitado do núcleo com alocação, liberação, união de blocos e autoteste; RAM é o total informado pelo carregador. Paginação x86 com mapeamento supervisor e diretórios privados para processos nativos.
- Tarefas internas cooperativas com pilhas próprias; processos nativos x86 separados em anel 3, preemptados pelo PIT e executados em diretórios de páginas próprios, via GDT/TSS e INT 0x80.
- Terminal **brsh nativo**, inspirado no shell brasileiro: `AJUDA`, `IMPRIMIR "texto"`, `LIMPAR`, `SOBRE`, `HISTORICO`, `MEMORIA`, `TEMPO`, `TAREFAS`, `TECLADO US|ABNT2`, `EDITOR`, `CALCULADORA`, `MONITOR` e `P`. Setas e histórico funcional. Layout padrão US; ABNT2 básico opcional.
- Área de trabalho com janelas móveis, redimensionamento, encaixe e foco, dock Full HD, temas, papéis de parede, menu pesquisável e indicadores reais. F1 a F4 abrem aplicativos principais.
- Editor com arquivo nomeado, salvamento (F5), recuperação (F6) e compilação/execução (F7); calculadora inteira e monitor de memória, tarefas e programas P.
- Explorador de arquivos (F8), busca BRFS, gestão de pastas, visualização de imagens, importação FAT somente leitura e abertura no editor ou Furya Web.
- Driver ATA PIO e sistema de arquivos experimental BRFS, com duas cópias alternadas dos metadados e conteúdo, checksum de integridade e recuperação da última geração válida. BRFS1: 24 entradas e 2.047 bytes por arquivo; BRFS2: 64 entradas e 6.143 bytes por arquivo; BRFS3: 64 entradas e 65.535 bytes por arquivo, com caminhos de até 63 bytes. O BRFS2 ocupa uma região reservada da mesma imagem e mantém os bancos BRFS1 intactos após migração. Se o disco dedicado estiver ausente, opera em RAM; não formata discos desconhecidos.
- Linguagem P: compilador residente/VM com até quatro processos e bibliotecas de arquivos, JSON, IPC, tempo, rede e gráficos; frontend hospedado gera ELF32 para execução nativa em Furya. São implementações diferentes; consulte a paridade documentada.
- Furya Web: navegador estático nativo com três abas, fila, favoritos, busca, modo leitura, documentos BRFS, imagens e download limitado. DNS A/CNAME e HTTP direto IPv4 opt-in; HTTPS via gateway verificado no host.
- Furya Draw e Furya Dev demonstram desenho interativo e consulta explícita de API pública em P (VM/ELF).

## Arquitetura

```
GRUB → início em Assembly → núcleo em C
                         ├── interrupções, entrada, relógio
                         ├── heap e tarefas cooperativas
                         ├── framebuffer e área de trabalho
                         ├── disco virtual e BRFS
                         ├── brsh, editor e explorador
                         └── compilador P e máquina virtual
```

O código ativo está em `nucleo/`; os arquivos antigos de boot, VGA e teclado são preservados como referência. O shell original `Shell-Portugues-BR` e a `LinguagemP` continuam sendo projetos distintos, sem alterações. O exemplo em P foi gerado pelo transpiler do autor e possui código C versionável para permitir build sem depender do compilador externo.

## Experimentar arquivos e programas

No terminal brsh:

```text
pasta meus-programas
entrar meus-programas
editor soma.lp
```

No editor, digite:

```text
inicio() {
    inteiro resultado = 19 + 23;
    exibir("Resultado: ");
    exibir(resultado);
    retorne 0;
}
```

Pressione F5 para guardar o arquivo ou F7 para guardar, compilar e executar. O terminal mostra `Resultado: 42`. Você pode fechar e reabrir o QEMU e executar `executar /meus-programas/soma.lp` novamente.

Comandos: `LISTAR [pasta]`, `ENTRAR <pasta>`, `CAMINHO`, `PASTA <nome>`, `VER <arquivo>`, `APAGAR <nome>` (não remove pastas com conteúdo), `EDITOR <arquivo>`, `ARQUIVOS`, `EXECUTAR <arquivo>`, `PROGRAMAS`, `PARAR <id>`. Caminhos absolutos e relativos são aceitos, inclusive `..`. F8 abre o explorador; F1 a F4 alternam os aplicativos anteriores.

### Subconjunto P

Aceita funções inteiras com parâmetros e retorno, recursão limitada, variáveis locais, vetores inteiros, textos imutáveis, condições com senao, enquanto, pare, continue, operadores lógicos com curto-circuito, aritmética e comparações. Limites: oito funções auxiliares, oito parâmetros, 12 quadros de chamada, 32 nomes locais e 64 células por quadro, 2048 instruções, 128 operandos e 100 mil passos; até oito unidades. A VM usa reais em ponto fixo (quatro casas) e cadeias de até 511 bytes. Erros indicam linha e coluna. Não é a LinguagemP completa.

## Editor e exemplos P

No brsh, use EXEMPLO FUNCOES, EXEMPLO VETORES ou EXEMPLO TEXTOS para preparar um arquivo editável sem sobrescrever versões anteriores. F7 compila e executa. O editor destaca a sintaxe de .lp, mostra números de linha e permite mover o cursor com setas, Home/End ou mouse.

## Manual integrado

Pressione F9 ou digite MANUAL no brsh. Use as setas para capítulos e rolagem, Page Up/Page Down, Home/End, ou clique nos controles. Pressione / para buscar (Enter percorre ocorrências, Esc sai da busca). MANUAL <termo> abre diretamente a busca. O conteúdo completo em português está em [docs/MANUAL.md](docs/MANUAL.md), incorporado à ISO por ferramentas/gerar_manual.py; não utiliza armazenamento BRFS.

## Processos nativos e proteção

No brsh, experimente:

```text
nativo ola
nativo calculo
nativo dupla
processos
nativo falha
nativo ponteiro
protecao
```

A CPU executa código real de 32 bits em anel 3. O teste DUPLA demonstra páginas físicas distintas no mesmo endereço virtual e preempção. FALHA, PRIVILEGIO, GUARDA e CODIGO são exercícios de proteção controlados, sem acesso ao host. CALCULO é compilado de C, usando a ABI de INT 0x80. F4 mostra os processos, e ENCERRAR <pid> os interrompe. Os binários do catálogo ficam na ISO; os pacotes BRX instalados são carregados do disco.

## Aplicativos instaláveis

No brsh: INSTALAR CALCULO, APLICATIVOS e EXECUTAR /apps/calculo.brx.

Para testar um aplicativo C totalmente externo à ISO, no Nobara:
~~~sh
make apps
make executar APP=build/apps/diario.brx
~~~
No brsh:
~~~text
importar
executar /apps/diario.brx
ver /dados-apps/diario/contagem.txt
~~~
O diário incrementa o contador em cada execução. Depois de reiniciar sem APP, o executável e seu arquivo continuam no disco. O pacote BRX contém código plano de x86, cabeçalho, versão e checksum; a mídia BRIM é separada do disco BRFS. O novo BRFS2 é compatível com leitura e gravação BRFS1; a migração é explícita pelo comando MIGRAR. A ABI de arquivo restringe nomes às pastas de dados por aplicativo em /dados-apps. Não importe software desconhecido.

## Volume BRFS2

Feche QEMU e inicie a nova ISO. Se seu volume já possui arquivos, o BRFS1 continua funcionando até você escolher migrar. No brsh:
~~~text
volume
migrar
volume
~~~
A migração grava e valida uma nova geração na região reservada à versão 2, sem sobrescrever os bancos legados. Volumes novos já são BRFS2. Faça uma cópia do arquivo dados/disco.img com QEMU fechado se quiser um backup externo. Depois da migração, não use uma versão anterior do kernel para gravar no volume.

COPIAR <origem> <destino> copia um arquivo; MOVER e RENOMEAR aceitam arquivo ou pasta, sem sobrescrever o destino. VOLUME mostra entradas usadas, dados armazenados e limite por arquivo. O explorador permite navegar e abrir os itens; a barra inferior exibe a capacidade.

## Aplicativos gráficos e Cobrinha

Clique em Iniciar e escolha Jogar cobrinha (ou digite JOGAR no brsh). P ou setas iniciam, setas/WASD controlam, P pausa, R reinicia, Q/Esc saem. F10 abre a janela de gráficos nativos. INSTALAR COBRA instala o jogo no BRFS; o menu e JOGAR passam a usar o BRX instalado e preservar os recordes.

O kernel oferece superfícies privadas RGB de 320 x 200 por processo, retângulos recortados, texto validado, apresentação por dois buffers, fila de teclas e repouso por pulsos do PIT. O jogo é um binário C independente em anel 3, sem acesso direto ao framebuffer. Teste a proteção com NATIVO TESTE_GRAFICO. O menu e o jogo são validados por make testar-grafico.

## Limites e próximos passos

Furya é um protótipo educacional, não um sistema para uso diário ou hardware real. BRFS não é ext4/FAT; não use para documentos importantes. Há VM P e ELF32 P, além de carregamento limitado ELF/PE32; não há compatibilidade geral com Windows, Linux, VS Code ou POSIX. O alocador físico gerencia uma faixa limitada a 256 MiB; não há NX (paginação não-PAE), AVX ou gerenciamento de energia de produção. A pilha RTL8139/DHCP/DNS A/CNAME/TCP/HTTP é orientada a QEMU IPv4, com um transporte por vez; não há Wi-Fi, IPv6, DNSSEC, TLS nativo nem JavaScript/CSS completo. HTTPS usa gateway opcional no host e valida certificado. Não informe dados sensíveis nem credenciais por HTTP.

O teste `make testar` usa uma imagem de disco temporária, valida armazenamento em duas inicializações, execução P, erros e interface gráfica; não usa nem modifica `dados/disco.img`.

A fonte bitmap deriva da Noto Sans Mono (SIL Open Font License 1.1); licença em `licencas/`.

## Rede virtual isolada

Feche a VM anterior e rode `make executar REDE=1`. No brsh, use `rede`, `ping 10.0.2.2` e novamente `rede`. O kernel implementa um driver PCI RTL8139, Ethernet, ARP, IPv4, ICMP Echo, DHCPv4, UDP e TCP/HTTP local com endereço concedido pelo QEMU. O QEMU usa `restrict=on`, sem redirecionamento de portas do host ou acesso externo. Por padrão, `make executar` mantém a rede desligada. `make testar-rede` valida a troca real dos quadros em uma VM temporária e a recuperação de perda do link. Consulte F9, capítulos 29 a 31. [Documentação QEMU](https://www.qemu.org/docs/master/system/invocation.html).

O comando `baixar ola.txt` recebe o arquivo público da pasta `programas/rede-lab` pelo TFTP somente leitura do QEMU; `udp` mostra contadores e `dhcp` solicita novo endereço. Não coloque dados privados na pasta de demonstração.

Os comandos `http`, `http /longo`, `http /erro` e `tcp` testam o cliente TCP/HTTP com servidor virtual fixo 10.0.2.100:8080. O QEMU usa guestfwd para executar apenas ferramentas/servidor_http.py, sem abrir portas no Nobara. `make testar-tcp` verifica a máquina de estados real. Referências: [RFC 9293](https://www.rfc-editor.org/rfc/rfc9293.html), [RFC 9112](https://www.rfc-editor.org/rfc/rfc9112.html).

## Memória e SDK de drivers

`PAGINAS` mostra os quadros físicos gerenciados e `NATIVO MEMTESTE` valida alocação dinâmica de até 16 páginas na arena antiga por processo. Com rede ativada, `NATIVO SOCKETAPP` usa um socket TCP de propriedade exclusiva e heap privado. `make executar-drivers` inicia laboratório QEMU EDU sem disco e sem rede; no brsh, `pci`, `drivers` e `driver edu`. Para criar um driver: `make novo-driver NOME=meu_driver`. Consulte [drivers/README.md](drivers/README.md) e F9, capítulos 32–34.

## ELF32, PE32 e SDK de aplicações

`make sdk` gera arquivos ELF32 e PE32 independentes. Use `make executar APP=build/sdk/elf_ola.elf` ou `make executar APP=build/sdk/win_ola.exe` e os comandos IMPORTAR e EXECUTAR. `win_janela.exe` demonstra MessageBoxA. O PE tem importações KERNEL32 e USER32 de um subconjunto inicial; não equivale a compatibilidade geral com arquivos Windows. Para criar aplicações: `make novo-app NOME=meu_app FORMATO=elf` (ou exe) e `make aplicativo NOME=meu_app FORMATO=elf`. Consulte [sdk/README.md](sdk/README.md) e F9, capítulos 35–40.

A compatibilidade PE32 inclui agora realocação HIGHLOW da base convencional 0x00400000 e 25 APIs Win32, incluindo GetProcAddress, LoadLibraryA virtual, heap e posicionamento de arquivos. `make aplicativo-win NOME=meu_app` gera um PE relocável; `make executar APP=build/sdk/win_dinamico_reloc.exe` demonstra o resultado.

## BRFS3 e desktop moderno

Com QEMU fechado, `make ampliar-disco` cria backup exclusivo e amplia a imagem dedicada para 16 MiB; em seguida `make executar`, e no brsh `volume`, `migrar3`, `volume`. A migração mantém o BRFS2 e BRFS1 byte a byte e habilita arquivos de até 65535 bytes e executáveis com imagem privada de até 1 MiB. `make executar APP=build/sdk/elf_grande.elf` e `make executar APP=build/sdk/win_grande_reloc.exe` demonstram binários maiores. O desktop possui ícones, cartões, novo tema e minimizar/maximizar/restaurar. Consulte F9, capítulos 41–42. `make testar-brfs3` e `make testar-desktop` verificam essas melhorias em VMs descartáveis.


## Mídias FAT16 e FAT32 (somente leitura)

O Furya OS lê volumes FAT16 e FAT32 comuns diretamente ou em uma partição MBR primária. O disco BRFS continua
independente e não precisa ser migrado. Não use dispositivos físicos.

Para experimentar a imagem de 32 MiB com pastas, textos e aplicativos do SDK:

~~~sh
make fat-exemplo
make executar FAT=build/fat-exemplo.img
~~~

Requer `mkfs.fat` (dosfstools) e `mcopy`/`mmd` (mtools) apenas para criar o
exemplo. Uma imagem existente pode ser conectada diretamente com `FAT=...`.
Feche o QEMU anterior; não combine `APP` e `FAT`.

No brsh:

- `FAT`: verifica o volume auxiliar.
- `FATLISTAR /` e `FATLISTAR /DOCS`: listam diretórios.
- `FATVER /DOCS/NOTAS.TXT`: exibe texto até 4 KiB.
- `FATCOPIAR /OLA.TXT /ola.txt`: copia para BRFS, sem sobrescrever.
- `FATAPP /OLA.ELF olaelf` e `EXECUTAR /apps/olaelf.elf`: instala e executa um aplicativo validado.
- `FATAPP /OLA.EXE olawin` e `EXECUTAR /apps/olawin.exe`: executa PE32 compatível.

Suporta nomes curtos ASCII 8.3 (A-Z, 0-9, _, -, ~), setores de 512 B, volumes
FAT16/FAT32 de até 256 MiB, diretórios e cadeias fragmentadas.
Usa a primeira entrada de nome correspondente; nomes longos via alias 8.3
quando suportados. O volume externo é somente leitura, ainda sem FAT12,
exFAT, NTFS, GPT, partições estendidas ou USB. Limites do BRFS e do carregador ELF/PE continuam
valendo. O comando `make testar-fat` exercita arquivos reais e imagens danificadas.


### FAT32 e MBR

```sh
make fat32-exemplo
make executar FAT=build/fat32-exemplo.img
```

O exemplo é um disco virtual de 65 MiB com uma partição FAT32 de 64 MiB,
iniciando no setor 2048. Os comandos FAT, FATLISTAR, FATVER, FATCOPIAR e FATAPP
são os mesmos para ambos os formatos. O comando FAT informa a variante e a
presença de partição MBR. O núcleo aceita um volume autônomo ou um disco com
uma única partição FAT primária reconhecida; recusa limites inválidos,
partições FAT ambíguas, GPT e tipos MBR incompatíveis. Para FAT32, interpreta
grupos acima de 65535, diretório raiz em cadeia, entradas de 28 bits e
a tabela ativa quando o espelhamento é desativado. Testes: `make testar-fat32`.

### Explorador gráfico de mídia externa (F8)

Conecte uma imagem FAT e pressione F8. Alterne entre BRFS e FAT pelo mouse ou
Tab; as pastas de cada volume são independentes. Abra textos externos em
prévia rolável somente leitura. Importar (F6) copia para a pasta BRFS selecionada
ou valida e instala BRX/ELF/EXE em /apps. O destino aparece no rodapé.
Sem sobrescrita e sem execução automática. Atualizar (F5) relê a mídia.
Consulte o manual, capítulo 45. Teste: `make testar-explorador-fat`.

## Comunicação entre processos (IPC)

O Furya OS oferece uma caixa postal privada por processo nativo, com nomes
públicos locais únicos, oito mensagens FIFO de até 128 bytes (inclusive
binárias), identificação do PID remetente pelo núcleo e espera com prazo
de até 1000 pulsos. Canais e mensagens são descartados na saída, falha ou
encerramento. Não se trata de memória compartilhada nem autenticação de
identidade de um usuário: aplicativos com canal publicado podem se comunicar.

No brsh: `nativo ipcdupla` demonstra troca entre dois processos, `nativo ipcteste`
testa limites, `ipc` lista canais e mensagens pendentes; F4 mostra a coluna IPC.
API em `programas/nativos/abi.h`, chamadas 20–25. Exemplo ELF independente:
`make executar APP=build/sdk/elf_ipc.elf`, depois `importar`, `nativo ipcreceptor`
e `executar /apps/elf_ipc.elf` em até 10 segundos. `make testar-ipc` valida
fila no host e a execução/isolamento no QEMU. Manual: capítulo 46.

## Ponto flutuante e SIMD

Em CPU com x87, FXSR e SSE, o núcleo preserva a área FXSAVE de cada processo,
inicializa registradores sem dados residuais e restaura o contexto após
preempção, cessão e espera. SSE2 é habilitado quando anunciado pela CPU;
não há AVX/XSAVE. O núcleo usa aritmética inteira (-msoft-float), preservando
o estado dos aplicativos.

No brsh: `fpu`, `nativo flutuante` e `nativo fpudupla`. O SDK inclui
`elf_fpu.elf` e `win_fpu.exe`, com cálculos reais em double. O teste
`make testar-fpu` valida cálculo x87/SSE2, contexto, preempção, estado limpo
ao reutilizar slots, exceções x87, ELF/PE e CPU sem FXSR/SSE. No QEMU TCG
10.2.2 o cálculo de divisão SSE por zero foi observado, mas a entrega da
exceção SIMD #XM não ocorreu; a entrega dessa exceção permanece sem validação
em hardware/KVM. Referência: [QEMU issue 215](https://gitlab.com/qemu-project/qemu/-/issues/215).
Consulte o capítulo 47 do manual.

## Gestão de memória física ampliada

O mapa Multiboot, interpretado antes da paginação, seleciona páginas inteiras
disponíveis entre os endereços físicos de 32 e 256 MiB, excluindo regiões
reservadas e framebuffer. Mantemos a reserva interna de 512 quadros para
boot sem mapa válido. Os endereços físicos fora dessa faixa não entram no
pool adicional. Em uma VM de 64 MiB, o teste mediu 8672 quadros gerenciados;
em 128 MiB, 25056. Páginas de 4 KiB são zeradas na alocação e liberação.

A arena anterior de 16 páginas (64 KiB) e seus endereços continuam iguais.
As chamadas 27/28 (`sistema_alocar_grande` e `sistema_liberar_grande`)
oferecem uma arena separada de até 512 páginas (2 MiB) por processo.
VirtualAlloc e HeapAlloc também suportam pedidos até 2 MiB, respeitando
o espaço disponível. Ainda não há swap, expansão da RAM do host, PAE
ou alocação acima do limite físico.

Use `make executar RAM=128` para iniciar QEMU com 128 MiB;
`paginas`, `memoria`, F4 e `nativo memdupla` mostram a evolução.
`make testar-ram` verifica o mapa, isolamento concorrente, limpeza,
PE32 e escalonamento da capacidade em VMs de 64, 128, 256 e 320 MiB.
Manual: capítulo 48.

## Criação e espera de processos filhos

A ABI própria permite iniciar BRX, ELF32 ou PE32 já instalados em /apps,
sem depender do terminal. As chamadas 29–31 criam o filho, esperam seu
término com timeout e coletam o retorno/estado/exceção. Até quatro registros de
filhos pendentes por pai e quatro processos ativos no sistema. Somente o pai
pode colher seu filho; o resultado permanece mesmo se o slot for reutilizado.
Se o pai terminar, filhos ainda ativos tornam-se independentes.

Demonstração no brsh: `instalar calculo`, `instalar falha`, `nativo lancador`.
O SDK inclui elf_lancador.elf, que demonstra lançar um ELF e um PE instalados.
F4 mostra PPID e `processos` exibe o pai quando houver. Não é fork/exec POSIX
nem CreateProcess Win32; argumentos de linha de comando são tratados abaixo; não há herança
automática de recursos. `make testar-filhos` valida o fluxo. Manual: capítulo 49.

## Furya Web — navegador nativo

Inicie com `make executar REDE=1` (rede virtual isolada) e pressione **F11**
ou digite `NAVEGADOR`. O Furya Web usa a pilha TCP do próprio sistema para
receber documentos do servidor de laboratório em http://10.0.2.100:8080/web.
Barra de endereço (F6), histórico, voltar/avançar, atualizar (F5), links
clicáveis e por Tab/Enter, texto e HTML estático (títulos, parágrafos e links).
O parser valida HTTP, Content-Length, status e tipo de conteúdo, descarta
scripts e estilos, aceita redirecionamentos locais limitados e exibe imagens
BMP/PPM pequenas. PNG/JPEG/WebP/GIF/BMP públicos são convertidos para PPM
limitado no gateway opcional (Pillow). Imagens HTML são links explícitos, sem
requisições automáticas. Não há downloads binários arbitrários. O transporte limita cada resposta a 32 KiB. Acesso
público opcional: `make executar REDE=2`, F11, F6 e um endereço como
`https://example.com/`. O gateway no host valida IP público e certificado HTTPS;
QEMU continua restrito. Não há TLS/DNS nativos, CSS completo, JavaScript,
cookies ou formulários. Não use credenciais ou dados privados.
Sem rede, o navegador informa o problema e o sistema permanece funcional.
Testes: `make testar-navegador` (isolado) e `make testar-internet` (HTTPS
público real). Capítulos 50 e 52 do manual.

## Identidade visual e introdução

O Furya OS possui uma marca original (vetores em `assets/`), tema escuro
com acento verde-menta e uma introdução que acompanha as etapas reais do
boot. Pressione Enter ou aguarde a abertura automática. A mesma paleta
é usada no desktop, terminal, manual, aplicativos e Furya Web.
Teste: `make testar-marca`, capítulo 51 do manual.

### Favoritos
F7 abre os favoritos do navegador. A salva a página atual, Enter abre e
Delete remove o selecionado; a lista de até 12 endereços persiste no BRFS.
O histórico de navegação não é salvo. Teste: `make testar-favoritos`, capítulo 53.

### Visualizador de imagens
F8 abre o Explorador. Selecione BMP RGB de 24/32 bits ou PPM P6 (até 320x240)
no BRFS ou FAT e pressione Enter. Visualização proporcional e somente leitura.
Teste: `make testar-imagens`, capítulo 54.

### Gerenciamento de arquivos
No Explorador BRFS, F7 abre Ações: criar pasta/texto, copiar, recortar,
colar, renomear e solicitar exclusão. Nenhuma sobrescrita automática;
exclusão exige confirmação e pastas do sistema são protegidas.
Teste: `make testar-gerencia`, capítulo 55.

### Arquivos binários nativos
A ABI 64–70 oferece três descritores por processo, leitura por snapshot,
gravação binária em blocos de 256 bytes, busca, tamanho, fechamento
transacional e aborto. O diretório de dados continua privado do aplicativo.
Conflitos são recusados antes do commit BRFS. Exemplo `elf_arquivos.elf`.
Teste: `make testar-fd`, capítulo 56.

### Argumentos de processos
`EXECUTAR /apps/args.elf --modo teste "texto com espacos"`: linha ASCII de
127 bytes, preservada no contexto privado. ABI 71/72 para recuperar
argumentos e criar filhos com argumentos; PE32 GetCommandLineA também
inclui a linha. Teste: `make testar-argumentos`, capítulo 57.

### BRSH PT-BR
Comandos longos inspirados no Shell-Portugues-BR: `IR-PARA`, `CRIAR-PASTA`,
`CRIAR-ARQUIVO`, `COPIAR-PASTA`, `LER-ARQUIVO`, `VARIAVEIS`, `LER`,
`IMPRIMIR` e outros. Aspas, expansão e sequências `; && ||`, histórico de
500 linhas e ajuda por comando. Teste: `make testar-shell-pt`, capítulo 58.
Paridade e limites: [roteiro BRSH e P](docs/PARIDADE_BRSH_LINGUAGEMP.md).

### LinguagemP ampliada
Sintaxe original `cadeia`, `logico`, `constante`, `para (i de 1 ate 5)`,
`para (inteiro i=0; i<5; i++)`, `sempre`, `e/ou/nao` e atribuições compostas.
`EXEMPLO fluxo` no brsh, F7 para executar. Teste: `make testar-p-fluxo`, capítulo 59.

### Furya Code
F2 abre o editor nativo inspirado no VS Code: Explorer, três buffers independentes,
linha ativa, realce P e barra de status. Ctrl+S salva, Ctrl+F busca,
Ctrl+Z/Y desfaz/refaz, Ctrl+B alterna painel, Ctrl+Tab alterna abas, Ctrl+W fecha uma aba salva e F7 executa P.
Teste: `make testar-ide`, capítulo 60.

### Fluxos de texto do BRSH
Pipelines com `|`, entrada `<`, saída `>`/`>>`, erros `2>`/`2>>` e
`2>&1` para comandos síncronos. Filtros BUSCAR, CONTAR e ORDENAR.
Teste: `make testar-shell-fluxos`, capítulo 61.

### Cadeias dinâmicas e funções P
Concatenação, `juntar`, `tamanho_texto`, `iguais`, conversão inteira e
coleta limitada de cadeias privadas; funções inteiro/logico/cadeia/vazio
com tipos verificados e chamadas futuras. `EXEMPLO cadeias`, F7.
Teste: `make testar-p-cadeias`, capítulo 62.

### Frontend original LinguagemP → ELF32
Frontend incorporado de LinguagemP, compilação P → C → ELF32 freestanding
e runtime executado no Furya, com registros, matrizes, reais x87, arquivos
privados, GC, módulos e refinamentos. `make testar-p-elf`.
Instruções e limites: [LinguagemP no Furya](linguagem-p/README.md).

Blood tests no ELF: `blood test`, `prover`, `afirmar`, provedores isolados de FS/rede/tempo/aleatório e retorno de falha. Manual capítulo 64.

Entrada interativa P ELF: `ler(nome)`, `ler(idade)`, `ler(altura)`; campo APP> por processo, validação e cancelamento. `make testar-p-entrada`, capítulo 65.

### Scripts, curingas e formatação BRSH
RODAR-SCRIPT/FONTE com argumentos e status, snapshot e execução cooperativa; curingas * e ? no último componente; IMPRIMIR --FORMATO S/D/U/O/X/F/E/G. `make testar-shell-scripts`, manual capítulo 67.

Furya Code: Ctrl+J verifica a VM P sem salvar/executar; painel PROBLEMAS com linha e coluna. Ctrl+Espaço abre sugestões locais de código junto ao cursor. `make testar-ide-diagnosticos`, capítulo 68.

LinguagemP ELF `requisitar(url)`: HTTP laboratório e HTTPS público opt-in por gateway, com texto/HTML, limites e efeitos; `make testar-p-rede`, capítulo 69.

Ownership local P ELF: mover/emprestar, aliases de leitura e diagnósticos OWN001–OWN006; subconjunto de escalares locais, não ownership geral de ponteiros. `make testar-p-ownership`, capítulo 70.

Modelos finitos P ELF: BFS, invariantes e contraexemplo mínimo na compilação; relatório no Furya. `make testar-p-modelos`, capítulo 71.

BRSH: `AGUARDAR $!` espera trabalhos e devolve status real a $?/&&/||; `TRABALHOS`, `EXECUTAR-APP` e retomada de LER. `make testar-shell-trabalhos`, capítulo 72.

Ambiente privado: EXPORTAR, snapshots e herança por filhos, ABI 76, `ambiente("NOME")` nas duas variantes P. `make testar-ambiente`, capítulo 73.

VM P nativa: `ler(variavel)` para cadeia, inteiro e lógico, com APP> cooperativo, foco e cancelamento; `make testar-p-vm-entrada`, capítulo 74.

VM P: matrizes de duas dimensões e vetores de inteiro, cadeia e lógico; índices verificados, GC e ler de elemento. EXEMPLO matrizes, `make testar-p-matrizes`, capítulo 75.

Registros escalares VM: declarações tipadas, instâncias locais, campos, GC e ler(campo). EXEMPLO registros, `make testar-p-registros`, capítulo 76.


Módulos na VM P: `usar "biblioteca.lp";` resolve funções e registros de arquivos BRFS, incluindo dependências transitivas; diagnósticos indicam o arquivo. Ctrl+J/F7, `make testar-p-modulos`, capítulo 77.


Serviços de dados privados da VM P: ler_arquivo, escrever_arquivo e arquivo_existe com BRFS por fonte principal, persistência e limites, sem acessar o host. `make testar-p-arquivos`, capítulo 78.


Reais decimais VM: quatro casas, funções, matrizes, registros, entrada e biblioteca matemática; EXEMPLO reais, `make testar-p-reais`, capítulo 79. A variante ELF continua usando reais x87.


Furya Web multiaba: três documentos e históricos independentes, navegação em segundo plano com um transporte TCP, Ctrl+T/Tab/W/L/R, barra clicável e domínio simples como HTTPS. `make testar-web-abas`, capítulo 80.


Furya Web imagens HTTP: /galeria no laboratório; MIME PPM/BMP limitada, PNG público HTTPS convertido em PPM pelo gateway (Pillow opcional, sem metadados/scripts), imagem preservada por aba. `make testar-web-imagens` e `make testar-web-imagens-publicas`, capítulo 81.


Ctrl+F no Furya Web: localização de texto renderizado por aba, contagem, destaque e navegação circular sem pedidos de rede. `make testar-web-busca`, capítulo 82.


Furya Code: seleção com Shift/setas, Ctrl+A e mouse, clipboard interno Ctrl+C/X/V entre abas, histórico atômico por bloco e Undo/Redo. Limite de 8 KiB de clipboard e histórico de 16 KiB por aba. `make testar-ide-selecao`, capítulo 83.


Furya Code: autoindentação P (Ctrl+I alterna), Tab/Shift+Tab para recuos de bloco com undo de uma operação e Ctrl+G para linha de fonte. `make testar-ide-recuo`, capítulo 84.


LinguagemP VM: efeitos opcionais verificados transitivamente (incluindo módulos e recursão), EFX001/002, agora, esperar cooperativo e aleatorio não criptográfico. `make testar-p-efeitos`, capítulo 85.


VM P agora faz requisições cooperativas GET: requisitar(url) para texto completo até 511 bytes, requisitar_trecho(url) para prefixo com aviso explícito, efeitos rede, REDE=1 laboratório e REDE=2 HTTPS opt-in pelo gateway. `make testar-p-vm-rede`, capítulo 86.


VM P: escolha/caso/padrao com seletor inteiro/lógico, até 32 casos, saída implícita, escopo e reconhecimento de pare/continue. EXEMPLO escolha, `make testar-p-escolha`, capítulo 87.


Refinamentos escalares na VM: inteiro{1..12}, real{0.0..10.0}, checagem de literal e guarda dinâmica em inicialização/atribuição simples. EXEMPLO refinamento, `make testar-p-refinamento`, capítulo 88.


Blood tests na VM P: provedores de FS/rede/relógio/aleatório simulados, assertivas, falhas isoladas e início condicionado ao sucesso. EXEMPLO testes, `make testar-p-blood-vm`, capítulo 89.


Ownership local VM: mover/emprestar escalares, sombra lexical, alias de leitura, proteção da origem e juntar mutável como comando; EXEMPLO posse, `make testar-p-ownership-vm`, capítulo 90.

Modelos finitos e vetores de registros nativos P: EXEMPLO modelo e EXEMPLO regvetor, capítulos 91–92. `make testar-p-modelos-vm testar-p-regvetor`.

BRSH com scripts estruturados SE/SENAO/ENQUANTO, comando TESTAR e CALCULAR; Furya Code com Ctrl+H e substituição literal atômica. `make testar-shell-controle testar-ide-troca`, capítulos 93–94.

Programas P nativos recebem argumentos literais ou expandidos: EXEMPLO argumentos, quantidade_argumentos() e argumento(i), capítulo 95 e `make testar-p-argumentos-vm`.


Furya Code: Ctrl+P abertura rápida de arquivos BRFS e Ctrl+Shift+P paleta de 18 comandos reais, sem perda de abas modificadas. `make testar-ide-rapido testar-ide-paleta`, capítulos 96 e 100.

Furya Web: consulta GET textual de um campo e ação na mesma origem, explícita, codificada e cancelável; não oferece login, POST, cookies ou JS. `make testar-web-form`, capítulo 97.

BRSH: PATH virtual inicial /apps, QUAL, execução por nome, Tab de comandos/caminhos. `make testar-shell-path testar-shell-completar`, capítulos 98 e 101.

LinguagemP: registros aninhados e matrizes de registros com limites por eixo, campo escalar e coleta. EXEMPLO estruturas, `make testar-p-estruturas`, capítulo 99.


VM P: cópia de registros por valor, elementos e subregistros; EXEMPLO copia. Ctrl+D depura P, DEPURAR/DEP-PASSO/DEP-LINHA/DEP-ESTADO/DEP-LOCAL/DEP-CONTINUAR no BRSH. `make testar-p-copia-registro testar-p-depurador`, capítulos 102–103.

Furya Web: Ctrl+S exporta texto renderizado ou imagem PPM para /downloads, nunca sobrescreve e verifica capacidade do BRFS. `make testar-web-salvar`, capítulo 104.

Personalização: TEMA furya / nebula / ambar, preferência persistente no BRFS. `make testar-tema`, capítulo 105.

Apelidos do BRSH original com comandos nativos efetivos, COPIAR-PARA/MOVER-PARA e FILTRAR -I/-V. `make testar-shell-apelidos`, capítulo 106.

LinguagemP: funções recebem/retornam registros por valor, com quadro independente e coleta de cadeias; EXEMPLO funcoes-registro, capítulo 107 e `make testar-p-funcoes-registro`.


Furya Code: terminal BRSH integrado Ctrl+crase, execução/debug no painel, pares P opcionais Ctrl+Shift+B. `make testar-ide-terminal testar-ide-pares`, capítulos 108 e 111.

Histórico: Ctrl+H do Furya Web e Ctrl+R no BRSH (recupera comando sem executar). `make testar-web-historico testar-shell-busca-hist`, capítulos 109–110.

LinguagemP: biblioteca textual com trecho/comprimento UTF-8, conversões e substituição. EXEMPLO textos2, `make testar-p-texto`, capítulo 112.

LinguagemP: contratos de parâmetros/retorno refinados, EXEMPLO ref-funcao, capítulo 113 e `make testar-p-ref-assinatura`.

BRSH: ARVORE, ESPACO e BUSCAR-ARQUIVO para inspecionar a hierarquia e localizar arquivos BRFS, capítulo 114 e `make testar-shell-arquivos`.

Depurador P: DEP-PONTO/DEP-PONTOS/DEP-REMOVER-PONTO e DEP-VARS/DEP-VALOR; capítulos 115–116. Furya Web: zoom visual 100–200% por aba; capítulo 117. Configurações gráficas para tema e teclado; capítulo 118. Furya Code: Ctrl+Shift+O para navegar por símbolos P; capítulo 119. LinguagemP: referências locais de até dois níveis, EXEMPLO referencias, capítulo 120.

Furya Web: navegação para seções HTML (#nome) sem GET extra no documento atual, links entre documentos e correção UTF-8; capítulo 121, `make testar-web-ancoras`.

BRSH: APELIDO e REMOVER-APELIDO definem atalhos de sessão para comandos catalogados; integram Tab, QUAL, AJUDA e pipes, capítulo 122.

P: globais escalares privadas e efeito estado, CLI P, data_hora() RTC real com mock de teste. Furya: DATA e relógio de barra, busca de arquivos BRFS Ctrl+F e formatação de recuo P Ctrl+Shift+I. Capítulos 123–128.

Furya OS: IPC P↔nativos real (texto/hex); Ctrl+Shift+G para definições P entre módulos; navegador offline brfs:/, código/tabelas/Unicode e JSON HTTP. P dispõe parser JSON puro e dados privados listar/anexar/renomear/remover. Capítulos 129–134.

Experiência integrada: clipboard de texto em RAM, Ctrl+/ no editor P, perfil de atalhos BRSH, histórico limpo com HISTORICO --LIMPAR, links em nova aba e cópia de página Web, globais em módulos P e scrollback Ctrl+PgUp/PgDn. Capítulos 135–140.

P: sugestões de módulos no Furya Code, ler/para global, arquivos privados em blocos, globais vetores/matrizes/registros por valor e biblioteca textual PT-BR. Furya OS: teclado persistente, prancheta limpa, cabeçalho BRSH, menu pesquisável Ctrl+Esc e monitor real P/nativos. Capítulos 141–150.


### Desenvolvimento nativo ampliado

IDE com novos buffers, pesquisa de projeto, depurador gráfico e terminal integrado. A Linguagem P residente possui biblioteca de desenho, entrada de teclado/mouse em superfície privada e jogo da velha de exemplo; `P --NOVO` e `P --NOVO-GUI` geram projetos modulares. Furya Web abre `furya:inicio` sem rede e permite visualizar HTML inerte (Ctrl+U). Para exportar um projeto BRFS a partir de uma cópia de imagem com a VM desligada, consulte o capítulo 154 do manual. Não existe compatibilidade geral com VS Code, JavaScript ou navegador moderno.


### P compilado, SDK e entrada

Além da VM residente, o frontend P hospedado gera ELF32 com gráficos privados, teclado/mouse, JSON, texto UTF-8, argumentos, arquivos e IPC reais. Consulte exemplos em `programas/p/avancado` e `make testar-p-elf-grafico`. A roda PS/2 rola navegador, manual, terminal e editor sem alterar conteúdo. O compilador hosted continua uma ferramenta no host; o ELF executa no Furya.


### Internet e interface HD

- `make executar REDE=2` ou `make internet`: gateway público HTTP/HTTPS restrito, TLS verificado no host.
- `make executar-hd REDE=2`: framebuffer 1024×768 com tipografia proporcional.
- `make internet-direta` (REDE=3): DNS A nativo e HTTP público direto por IPv4/porta 80 (Ctrl+Shift+D no Web); HTTPS continua no gateway. Sem credenciais em HTTP; sem TLS nativo/JavaScript.
- `Ctrl+K`: pesquisa pública explícita; `Ctrl+Shift+R`: modo leitura; `F12`: mostrar/restaurar desktop.
- `make testar-internet-publica`: opcional, usa serviços públicos e discos temporários. O modo padrão continua offline e a regressão padrão não acessa a internet.

O cartão Rede no desktop abre `furya:rede`, diagnóstico local sem requisição automática.

### Full HD, imagens e personalização

- `make executar-fhd REDE=0`: desktop 1920×1080; `make internet-fhd`: gateway público; `make internet-fhd-direta`: HTTP público nativo quando ativado.
- `PAPEL aurora`, `PAPEL grade`, `PAPEL minimal`: papéis de parede persistentes. Também há botão no painel Configurações (tecla 7).
- Furya Web: BMP indexado e imagens públicas estáticas via gateway, Ctrl+D favoritos, Ctrl+B painel, Ctrl+Shift+T última aba e sugestões locais. Em Full HD há painel de ações e prévia de link.
- Testes: `make testar-video-fhd testar-papel testar-web-paleta testar-web-sugestoes testar-web-painel-fhd`; foto pública opcional `make testar-web-foto-publica`.

Furya Draw é um novo aplicativo escrito em P, no menu Iniciar ou `EXEMPLO desenho` + F7. Demonstra desenho por arrastar, paleta e limpeza; o SDK ABI 89 e a VM P expõem ponteiro restrito à superfície. Consulte capítulo 188 e `make testar-desenho`. O painel Rede mostra a última resposta pública bem identificada, sem sondagem automática (capítulo 189).

HTTP direto reaproveita DNS público em cache de sessão com TTL e remontagem TCP limitada de segmentos fora de ordem; veja capítulo 190. `make testar-dns-cache-publico` e `make testar-web-status-publico` são testes online opcionais.

O dock central Full HD e o encaixe de janelas (Ctrl+Alt+setas ou arrastar título à borda) permitem usar terminal, editor e navegador lado a lado. Veja capítulo 191 e `make testar-dock-fhd`.

### Aplicações conectadas e experiência do sistema

Furya Dev (menu Iniciar ou `EXEMPLO dev`) consulta explicitamente a API pública do GitHub e desenha um gráfico real da base CPython, tanto em VM P quanto ELF32. R ou Consultar executa a consulta; Q sai. A interface offline informa se não houver dados.
O Furya Web tem fila de navegação por abas, botão X de cancelamento, indicador de bytes, página inicial Full HD e suavização de imagens BMP indexadas. O gateway suporta gzip/deflate com limites; não há TLS nativo ou JavaScript.
BRSH: `NAVEGADOR --REDE`, `NAVEGADOR https://example.com/`, `NAVEGADOR --PESQUISAR linguagem c`, `NAVEGADOR --WIKI linguagem c`, `NAVEGADOR --DIRETO http://example.com/` (REDE=3). Ctrl+Enter no explorador abre arquivo BRFS no Web. Alt+Tab, Alt+F4, duplo clique no título e cartões de desktop completam o fluxo.
Testes públicos opcionais: `make testar-p-dev-publico testar-brsh-web-publico`. A suíte `make testar` não faz consultas externas.
