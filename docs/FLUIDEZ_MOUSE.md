# Fluidez do mouse no Furya OS

## Diagnóstico

O movimento PS/2 anteriormente marcava a cena inteira como suja em cada
pacote. Em 1920×1080 isso recompunha janelas, tipografia, papel de parede
e imagens e copiava 8.294.400 bytes por apresentação. O cursor estava
dentro desse mesmo quadro e só aparecia após a composição completa.

## Correção

- O cursor é desenhado diretamente no framebuffer, separado da cena.
  Ao mover, restaura-se somente a forma anterior a partir do back-buffer
  limpo; então a forma nova é desenhada. Limites da tela e formato RGB
  são respeitados, inclusive no canto inferior direito.
- A composição inteira permanece necessária quando o conteúdo muda, ao
  arrastar/redimensionar janelas, ao clicar/rolar e quando o mouse entra
  ou sai de regiões com realce (incluindo links do navegador). Movimento
  neutro não exige repintura. A atualização periódica começa 500 ms após
  a conclusão do quadro, sem acumular repinturas atrasadas.
- Eventos de borda do botão e posição viva são coletados atomicamente.
  A fila comporta 127 bordas e, se saturar, conserva as mais recentes;
  o estado vivo reconcilia o botão. Movimento permanece coalescido.
- O delta PS/2 de nove bits usa os sinais do byte de estado e trata
  overflow separadamente por eixo.

## Medição reproduzível

`make testar-mouse-fluidez` executa QEMU TCG sem disco e sem rede, com
movimentos via QMP, consulta das coordenadas e capturas do framebuffer.
O teste verifica o desenho real da seta, a restauração do fundo sem
rastros, clique curto, continuidade, recorte e regiões neutras onde
não há nova composição.

Amostra nesta máquina, 01/01/2027, seis movimentos neutros por perfil:
mediana entre envio QMP e captura com cursor no destino, incluindo a
sobrecarga da captura (não é latência física do mouse/display):

| Perfil | Mediana |
| --- | ---: |
| Full HD anterior | 198,9 ms |
| Full HD corrigido | 13,4 ms |
| 800×600 corrigido | 5,6 ms |

No Full HD corrigido, 22 de 24 movimentos não precisaram de nova
composição; mediana até a posição de cursor apresentada de 3,4 ms,
medida via inspeção QMP sem captura. As amostras individuais variam:
uma das seis amostras Full HD corrigidas demorou cerca de 202 ms: a rasterização completa ainda pode causar uma pausa, especialmente
durante arrastes ou em cenas pesadas. Não é uma medição do modo GTK
tela cheia, nem garantia de latência no computador físico. O teste de
uso real pode ser feito reiniciando a VM com `make internet-fhd`; não
é necessário alterar o Nobara.

## Regressões

172 confirmações OK nos testes da edição corrigida, além da medida
comparativa anterior: eventos/rolagem PS/2, desktop e menu, gráficos,
aplicativos P e ELF, redimensionar HD, dock Full HD e arraste para
encaixe, duplo clique, navegador e destaque de link, cartão de sistema,
desenho arrastado em P e ELF e desligamento seguro com persistência de
arquivo em disco temporário. Menu: teste antigo presumindo Furya Web
como último item foi atualizado (Desligar foi acrescentado antes desta
correção); o teste ajustado passou antes e depois. Nenhum disco pessoal
ou configuração do host foi alterado.

## Próximos passos

Se o cursor ainda aparentar travamentos durante arrastes ou sobre páginas
pesadas, medir duração de composição e avaliar regiões sujas por janela,
cache de superfícies e apresentação parcial. Manter eventos de clique,
rolagem e isolamento de aplicativos; não alterar discos do usuário.
