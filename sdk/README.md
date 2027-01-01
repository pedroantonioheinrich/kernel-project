# SDK de aplicações do Furya OS

## Construir e experimentar
```sh
make sdk
make executar APP=build/sdk/elf_ola.elf
```
No brsh: `importar`, `executar /apps/elf_ola.elf`. Para PE32: `make executar APP=build/sdk/win_ola.exe` e depois `importar`, `executar /apps/win_ola.exe`. O exemplo `win_janela.exe` demonstra MessageBoxA; confirme com Enter. Use BRFS2.

## Criar o seu
```sh
make novo-app NOME=meu_app FORMATO=elf
make aplicativo NOME=meu_app FORMATO=elf
```
Edite `sdk/aplicativos/meu_app.c`. Você também pode usar `FORMATO=exe`: o modelo de janela usa `win32.h`. O gerador não sobrescreve arquivos. O build cria o executável real em build/sdk; a mídia de importação é independente do disco do sistema.

O ELF usa INT 0x80 próprias (veja programas/nativos/abi.h), sem ABI Linux. O PE32 tem base fixa 0x40020000, seções reais e importações por nome em KERNEL32.dll e USER32.dll; usa ponteiros stdcall da tabela IAT. O ambiente não oferece CRT, DLLs dinâmicas, relocação, TLS, GDI ou outras APIs Win32 ainda não implementadas. Nenhum binário foi executado no Windows real; os testes ocorrem no QEMU. Arquivos até 65535 bytes no BRFS3 (6143 no BRFS2); memória e arquivos confinados ao processo.

## Validação
`make testar-formatos` e `make testar-executaveis`. Manual integrado F9, capítulos 35–40. Referências: [ELF gABI](https://gabi.xinuos.com/elf/07-pheader.html), [Microsoft PE Format](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format).

## PE32 de base convencional com realocação

`make sdk` também gera `build/sdk/win_dinamico_reloc.exe`. Para seu código, `make aplicativo-win NOME=meu_app` produz `build/sdk/meu_app_reloc.exe` com base 0x00400000 e seção .reloc HIGHLOW. No QEMU a imagem é realocada para 0x40020000. O novo exemplo valida módulos virtuais, GetProcAddress, heap e busca em arquivo; o kernel oferece 25 APIs Win32. `make testar-reloc` verifica o fluxo.

O BRFS3 habilita os exemplos `elf_grande.elf` e `win_grande_reloc.exe`, ambos acima do limite antigo de 6 KiB. Amplie e migre o disco com backup explícito, conforme o capítulo 41 do manual.
