# Furya OS — evolução de 01/01/2027

Janela autorizada: 04:36–12:36 (Brasília). Evolução por etapas verificáveis.

## Entregas prioritárias
- [x] Navegador nativo de laboratório: navegação real HTTP, texto/HTML, links, histórico, 404 e redirecionamento.
- [ ] HTTP externo opt-in, DNS e eventual HTTPS se tecnicamente viável.
- [ ] Logo original do Furya OS e identidade visual coerente, futurista, minimalista, com legibilidade e hierarquia.
- [ ] Introdução de inicialização sem bloqueio permanente, com diagnóstico e atalho para começar.
- [ ] Melhorias de estabilidade e usabilidade conforme o tempo restante.
- [ ] Pontos de restauração enviados ao branch master do repositório do projeto.

## Base preservada
Antes desta rodada: desktop, BRFS/FAT, IPC, FPU, gerenciamento de quadros físicos, processos filhos, ELF32/PE32, rede experimental restrita e manual de 49 capítulos. Testes relevantes de integração aprovados. Nenhuma alteração em disco pessoal; testes sempre com imagens temporárias.

## Critérios e limites
O navegador deve efetuar solicitações e exibir respostas reais, sem fingir compatibilidade total com navegadores modernos. HTTPS/TLS, JavaScript e acesso externo só serão anunciados se realmente implementados e verificados. A rede padrão permanece desativada; laboratório com REDE=1 permanece isolado. Nunca transmita credenciais por HTTP. Se houver opção de tráfego externo, será explícita e documentada.

Cada etapa deve registrar as funcionalidades, comandos de teste, limitações e resultado. A pasta build e os discos virtuais permanecem fora do Git.


## Etapa 1 — Furya Web de laboratório
- Ponto de restauração anterior publicado em GitHub master: b4c04eb06fa79062dba252042acf026668fb5ce7 (árvore verificada idêntica).
- Implementação: módulos web.c e navegador.c; F11, menu e terminal. Servidor virtual fornece páginas reais com HTML e links; scripts/estilos não executados.
- Teste dedicado: make testar-navegador aprovado, incluindo HTTP 200, 404, redirecionamento, mouse, teclado, histórico e rede desativada. Capturas build/diagnostico/62-web-inicio.png, 63-web-guia.png, 64-web-404.png.
- Uso: make executar REDE=1; F11. Ainda não é navegador de internet: servidor local isolado, sem TLS/JS/CSS completo. Próxima etapa de navegação: suporte a destino HTTP externo explicitamente opt-in, DNS e limites seguros.
- Regressão de rede, navegador, desktop e jogo: aprovada. Manual de 50 capítulos.
