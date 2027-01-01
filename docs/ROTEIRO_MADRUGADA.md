# Furya OS — evolução de 01/01/2027

Janela autorizada: 04:36–12:36 (Brasília). Evolução por etapas verificáveis.

## Entregas prioritárias
- [ ] Navegador nativo com navegação real, HTTP, renderização de texto/HTML, links, histórico e tratamento de erros.
- [ ] Logo original do Furya OS e identidade visual coerente, futurista, minimalista, com legibilidade e hierarquia.
- [ ] Introdução de inicialização sem bloqueio permanente, com diagnóstico e atalho para começar.
- [ ] Melhorias de estabilidade e usabilidade conforme o tempo restante.
- [ ] Pontos de restauração enviados ao branch master do repositório do projeto.

## Base preservada
Antes desta rodada: desktop, BRFS/FAT, IPC, FPU, gerenciamento de quadros físicos, processos filhos, ELF32/PE32, rede experimental restrita e manual de 49 capítulos. Testes relevantes de integração aprovados. Nenhuma alteração em disco pessoal; testes sempre com imagens temporárias.

## Critérios e limites
O navegador deve efetuar solicitações e exibir respostas reais, sem fingir compatibilidade total com navegadores modernos. HTTPS/TLS, JavaScript e acesso externo só serão anunciados se realmente implementados e verificados. A rede padrão permanece desativada; laboratório com REDE=1 permanece isolado. Nunca transmita credenciais por HTTP. Se houver opção de tráfego externo, será explícita e documentada.

Cada etapa deve registrar as funcionalidades, comandos de teste, limitações e resultado. A pasta build e os discos virtuais permanecem fora do Git.
