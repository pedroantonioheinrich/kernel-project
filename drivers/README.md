# Ambiente de desenvolvimento de drivers em C

Este SDK faz parte do núcleo do Furya OS, x86 de 32 bits, sem libc. Os drivers executam em modo supervisor (anel 0). Use apenas a máquina virtual descartável; não inicialize em hardware real.

## Primeiro teste

```sh
make executar-drivers
```

No brsh: `pci`, `drivers`, `driver edu`. O dispositivo educacional QEMU EDU (1234:11e8) responde com fatorial de 5 = 120. Esse laboratório não anexa o disco pessoal e mantém a rede desligada. O código de referência está em edu.c.

## Novo driver

```sh
make novo-driver NOME=meu_driver
make iso
make executar-drivers
make testar-drivers
```

Edite drivers/meu_driver.c. O gerador nunca sobrescreve um driver; nomes aceitam letras minúsculas, números e sublinhado. A função iniciar do modelo retorna falso até a detecção ser implementada. Os arquivos C são incluídos automaticamente no build; REGISTRAR_DRIVER cadastra os três callbacks.

- iniciar(): identificar o periférico, verificar BAR/portas, habilitar recursos estritamente necessários; retornar true se disponível.
- atualizar(): polling breve, sem esperar indefinidamente; preserve a responsividade.
- diagnostico(): iniciar ou consultar uma operação por meio de DRIVER <nome>.

Use nucleo/driver.h e nucleo/pci.h. driver_mmio_mapear reserva uma página MMIO supervisor de endereço alto durante o boot. Acesso a registradores de 32 bits deve respeitar o alinhamento e o intervalo da página; consulte o datasheet. O serviço PCI examina o barramento primário. Não use drivers não verificados, DMA arbitrário ou alterações de disco no ambiente de testes.

## Referências
- [Dispositivo QEMU EDU](https://www.qemu.org/docs/master/specs/edu.html)
- [Emulação de dispositivos QEMU](https://www.qemu.org/docs/master/system/device-emulation.html)
- [Intel SDM](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html)

Manual integrado: F9, capítulos 32–34. O SDK não é uma ABI binária estável, não carrega módulos em tempo de execução e ainda não oferece registro genérico de interrupções ou DMA de dispositivos arbitrários.
