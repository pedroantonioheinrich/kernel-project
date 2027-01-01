# Furya OS

Furya OS é um protótipo educacional de sistema operacional próprio, em C e Assembly x86 de 32 bits, com comandos e interface em português brasileiro. O kernel não depende do Linux durante a execução; o Nobara serve de ambiente de desenvolvimento.

## Construir e executar

Ferramentas: GCC, NASM, binutils, GRUB (grub2-mkimage/grub2-file), genisoimage, QEMU x86 e Python 3 para os testes.

```sh
make iso
make executar
make testar
```

A imagem inicializa via GRUB/Multiboot 1 em QEMU. Não utiliza discos físicos; a rede fica desativada por padrão. O comando `make executar` cria, uma única vez, a imagem dedicada `dados/disco.img` (1 MiB), com formato próprio. O arquivo fica fora de `build/` e não é apagado por `make limpar`. Feche o QEMU antes de iniciar outra instância. Não use esse kernel em hardware real. O carregador direto `qemu -kernel` não oferece o modo VBE usado por este kernel.

## Recursos

- Framebuffer RGB de 32 bits e renderização de fonte em Latin-1; framebuffer validado antes de escrever.
- IDT, PIC, PIT de 100 Hz e interrupções de teclado/mouse PS/2.
- Heap limitado do núcleo com alocação, liberação, união de blocos e autoteste; RAM é o total informado pelo carregador. Paginação x86 com mapeamento supervisor e diretórios privados para processos nativos.
- Tarefas internas cooperativas com pilhas próprias; processos nativos x86 separados em anel 3, preemptados pelo PIT e executados em diretórios de páginas próprios, via GDT/TSS e INT 0x80.
- Terminal **brsh nativo**, inspirado no shell brasileiro: `AJUDA`, `IMPRIMIR "texto"`, `LIMPAR`, `SOBRE`, `HISTORICO`, `MEMORIA`, `TEMPO`, `TAREFAS`, `TECLADO US|ABNT2`, `EDITOR`, `CALCULADORA`, `MONITOR` e `P`. Setas e histórico funcional. Layout padrão US; ABNT2 básico opcional.
- Área de trabalho com janelas móveis, foco, fechamento, barra de tarefas e cursor de mouse. F1 a F4 abrem aplicativos.
- Editor com arquivo nomeado, salvamento (F5), recuperação (F6) e compilação/execução (F7); calculadora inteira e monitor de memória, tarefas e programas P.
- Explorador de arquivos (F8), com navegação por diretórios, seleção e abertura no editor.
- Driver ATA PIO e sistema de arquivos experimental BRFS, com duas cópias alternadas dos metadados e conteúdo, checksum de integridade e recuperação da última geração válida. BRFS1: 24 entradas e 2.047 bytes por arquivo; BRFS2: 64 entradas e 6.143 bytes por arquivo, com caminhos de até 63 bytes. O BRFS2 ocupa uma região reservada da mesma imagem e mantém os bancos BRFS1 intactos após migração. Se o disco dedicado estiver ausente, opera em RAM; não formata discos desconhecidos.
- Compilador de subconjunto da LinguagemP integrado ao kernel (fonte → instruções de máquina virtual). Até quatro programas simultâneos, com variáveis, pilha, contador e orçamento de execução próprios.
- O exemplo original da LinguagemP traduzido para C continua no comando `P`. O comando `EXECUTAR` usa o compilador de subconjunto nativo; não é o runtime completo.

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

Aceita funções inteiras com parâmetros e retorno, recursão limitada, variáveis locais, vetores inteiros, textos imutáveis, condições com senao, enquanto, pare, continue, operadores lógicos com curto-circuito, aritmética e comparações. Limites: oito funções auxiliares, oito parâmetros, 12 quadros de chamada, 32 nomes locais e 64 células por quadro, 512 instruções, 128 operandos e 100 mil passos. Erros indicam linha e coluna. Não é a LinguagemP completa.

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

O BRFS é um formato educacional proprietário, não ext4/FAT; não é indicado para documentos importantes. Os programas P são executados por máquina virtual com armazenamento separado e sem acesso arbitrário à memória do kernel, e não são binários nativos. Os aplicativos x86 em modo usuário têm proteção por paginação, porém ainda não há alocador de páginas de toda a RAM, carregador dinâmico ELF ou Win32 completa, NX (paginação não-PAE), FPU de usuário, IPC, DNS, TLS ou sockets POSIX completos. O próximo passo é ampliar o gerenciamento de memória, ABI, LinguagemP e armazenamento. Não inicialize em hardware real.

O teste `make testar` usa uma imagem de disco temporária, valida armazenamento em duas inicializações, execução P, erros e interface gráfica; não usa nem modifica `dados/disco.img`.

A fonte bitmap deriva da Noto Sans Mono (SIL Open Font License 1.1); licença em `licencas/`.

## Rede virtual isolada

Feche a VM anterior e rode `make executar REDE=1`. No brsh, use `rede`, `ping 10.0.2.2` e novamente `rede`. O kernel implementa um driver PCI RTL8139, Ethernet, ARP, IPv4, ICMP Echo, DHCPv4, UDP e TCP/HTTP local com endereço concedido pelo QEMU. O QEMU usa `restrict=on`, sem redirecionamento de portas do host ou acesso externo. Por padrão, `make executar` mantém a rede desligada. `make testar-rede` valida a troca real dos quadros em uma VM temporária e a recuperação de perda do link. Consulte F9, capítulos 29 a 31. [Documentação QEMU](https://www.qemu.org/docs/master/system/invocation.html).

O comando `baixar ola.txt` recebe o arquivo público da pasta `programas/rede-lab` pelo TFTP somente leitura do QEMU; `udp` mostra contadores e `dhcp` solicita novo endereço. Não coloque dados privados na pasta de demonstração.

Os comandos `http`, `http /longo`, `http /erro` e `tcp` testam o cliente TCP/HTTP com servidor virtual fixo 10.0.2.100:8080. O QEMU usa guestfwd para executar apenas ferramentas/servidor_http.py, sem abrir portas no Nobara. `make testar-tcp` verifica a máquina de estados real. Referências: [RFC 9293](https://www.rfc-editor.org/rfc/rfc9293.html), [RFC 9112](https://www.rfc-editor.org/rfc/rfc9112.html).

## Memória e SDK de drivers

`PAGINAS` mostra 512 quadros reservados e `NATIVO MEMTESTE` valida alocação dinâmica de até 16 páginas por processo. Com rede ativada, `NATIVO SOCKETAPP` usa um socket TCP de propriedade exclusiva e heap privado. `make executar-drivers` inicia laboratório QEMU EDU sem disco e sem rede; no brsh, `pci`, `drivers` e `driver edu`. Para criar um driver: `make novo-driver NOME=meu_driver`. Consulte [drivers/README.md](drivers/README.md) e F9, capítulos 32–34.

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
