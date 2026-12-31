# Guia do VIceMenu

## O objetivo

O menu do VIceStation em todos os ports. Desde a 0.6.0 a base é o Bogdy Menu 1.0.0 da 3.7.1, com o nosso visual e as nossas integrações.

Pedidos do usuário que valem aqui:

- 2026-12-31: usar "baseado somente no código do Bogdy", o mais parecido possível, "só com a nossa identidade visual e com o que a gente tem de diferente", como o VIce Codex. Substitui o pedido anterior, de código todo próprio.
- Repositório no GitHub só dele.
- Crédito só ao Bogdy Menu, como inspiração, nos nossos textos.
- Sem Z-ROX.
- Mudar um pouco as cores, "pouca coisa", mantendo a estética do GTA 6.

## Onde ele roda

Ports do VIceStation: LARP City, Vodka Continued (NVIDIA e AMD), Clancy, VIctory Bogdy, LARP More Better, Suspect e Tequila. Todos carregam os `.asi` da pasta `mods` por meio do `ViceHook.dll`. Jogo de referência: 1.0.2.1 (Xbox Series), `getGameVersion()` = 1794606036.

## Base técnica

- C++17, x64, MSVC (Visual Studio 2022 Build Tools), `/MT`, sem dependências além do ViceHook.
- SDK em `third_party/vicehook/inc`: `main.h` (funções), `types.h` e `natives.h` (natives com o grau de confiança de cada uma). Prefira as `verified-*`; trate as outras como não confirmadas.
- `ViceHook.lib` é gerada do `ViceHook.def` com `lib /def:ViceHook.def /machine:x64`.
- Um script é uma fibra: `scriptRegister`, laço infinito e `scriptWait(0)` a cada quadro. Natives só dentro da fibra.
- O jogo não tem natives de desenho. Tudo é desenhado pelo ViceHook, todo quadro, com coordenadas de 0 a 1: `drawRect`, `drawText`, `drawImage`. Cor em `0xRRGGBBAA`. `drawText` não mede a largura do texto.
- Entrada: `keyboardHandlerRegister` (teclado e controle) e `getPadState`. Com o menu aberto, chame `blockGameInput` a cada quadro. `getPadState` e `gameInView` podem faltar num ViceHook antigo: busque com `GetProcAddress`.
- Criar veículo, pessoa ou objeto: `spawnVehicle`, `spawnPed`, `spawnObject`, com a chave de 64 bits do modelo.

## Arquitetura

| Parte | Função |
|---|---|
| `src/menu` | o menu do Bogdy: páginas, navegação, funções do jogo, idiomas, opções. `ENGINE.md` explica o motor. Nossas mudanças são marcadas com `VIceMenu:` |
| `src/vice/look.*` | o nosso visual. `drawVice()` em `ui.cpp` junta o que a página aberta tem e entrega para desenhar. Os outros temas usam o desenho original |
| `src/vice/codex.*` | guia do VIce Codex, posição ao vivo e "Chegar mais alto". `codex_data.inc` vem de `tools/make_codex.py` |
| `src/ui`, `src/core`, `src/config`, `src/i18n`, `src/input` | desenho, arquivos e atalho, usados também pelo VIceMenu.exe e pelos testes |
| `src/app` | o VIceMenu.exe |
| `data/VIceMenu` | listas, `locales` (textos do menu), `lang` (textos do VIceMenu.exe), `images` |

## Visual

Clima de Vice City ao entardecer, irmão do VIceStation. O primeiro visual, de cantos retos, foi recusado em 2026-12-30 ("muito quadrado"). O atual segue o desenho do launcher: painel de vidro com contorno fino, cantos redondos, linha escolhida em rosa translúcido com contorno, ícones, campos arredondados, chaves e controles deslizantes. O usuário gostou ("tá ficando bom").

| Uso | Cor |
|---|---|
| Fundo do painel, de cima para baixo | `#2B1236` a `#15122B`, quase opaco |
| Contorno | `#6B4470` |
| Campos e cartões | `#3B2349` |
| Linha escolhida | `#7A2A5C` a `#59204A`, contorno `#FF5C93`, texto branco |
| Destaque (chaves ligadas, botão) | `#FF5C93` |
| Nome da página | `#FFAE78` |
| Detalhe frio, usado pouco | `#5AD1E0` |
| Texto e texto secundário | `#F6EDF3` e `#C9B3C6` |

- O menu atual usa rosa neon `#FF2D95` com violeta `#B45CFF` sobre quase preto. A mudança é pequena: rosa menos ácido, pôr do sol no lugar do violeta e fundo roxo.
- Contraste mínimo de 4,5:1 nos textos.
- Logotipo e faixa do título desenhados para este projeto.
- Legível numa TV a três metros, sem cobrir a mira nem o radar.

## Etapas

1. **Esqueleto:** compila, registra o script, abre e fecha pelo atalho e escreve a linha de pronto no log.
2. **Motor de interface:** páginas, itens (ação, chave, lista, número), rolagem, ajuda, avisos, tema.
3. **Integração:** o contrato inteiro de `docs/INTEGRACAO.md`, com testes.
4. **Funções essenciais:** jogador, procurado, veículos, armas, teleporte, hora e clima, música.
5. **Funções avançadas:** aparência, NPCs, criador de objetos, câmera, diversão (ver `docs/FUNCOES.md`).
6. **Teste no jogo,** port por port, combinado com o usuário.
7. **Troca no VIceStation:** o pacote entra em `assets/vicemenu`. Só depois da etapa 6.

Regra da troca: o menu atual continua nos ports até o novo cobrir as funções essenciais e estar testado no jogo.

## VIceMenu.exe, para quem não usa o VIceStation

Pedido do usuário em 2026-12-30: o menu também funciona sozinho. Um `VIceMenu.exe` só, sem instalador e com ícone próprio, leva o pacote embutido e liga ou desliga o menu na pasta de cada port. Não abre o jogo.

- Não mexe num port de que o VIceStation já cuida (`VIceMenu\.vicestation` com o `VIceMenu.asi` presente).
- Um ViceHook de outro mod fica, se tiver as funções que o menu usa. Se for trocado, volta ao desligar.
- O `BogdyMenu.asi` que vem no VIctory Bogdy é guardado como `.off` enquanto o nosso está ligado, e volta depois.
- As opções do jogador ficam guardadas ao desligar.

## Decisões do usuário (2026-12-30)

- Licença: GPL-3.0.
- Repositório público desde o começo. Criado e publicado com o aval dele; novos envios ainda dependem de pedido.
- Nenhuma função fica de fora: a lista de `docs/FUNCOES.md` vale inteira.

## Decisões em aberto

