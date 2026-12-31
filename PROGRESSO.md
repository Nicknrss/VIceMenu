# Progresso

A 0.1.0 foi aberta no jogo pelo usuário (Vodka Continued AMD, ViceHook 0.3.5): o menu abre, e a troca de personagem deixava o jogador invisível. O resto não foi testado no jogo. O que está "testado" abaixo rodou no PC, com um ViceHook simulado.

## Feito em 2026-12-30

- Pasta, guia, contrato e SDK do ViceHook no lugar.
- **Etapa 1, esqueleto:** `VIceMenu.asi` compila, abre e fecha pelo teclado (F2 no VIctory Bogdy, F4 nos outros) e pelo atalho do controle, e escreve `[VIceMenu] v0.1.0 ready`.
- **Etapa 2, motor de interface:** páginas, itens (ação, chave, lista, número, página, informação, título), rolagem, ajuda, avisos, dois temas, animações, 8 idiomas. Páginas prontas: Configurações e Sobre.
- **VIceMenu.exe** (pedido durante a etapa 2): janela e ícone próprios; liga e desliga o menu nos ports. Testado só em pastas inventadas, inclusive na janela de verdade: escolher a pasta, ligar, desligar, tirar da lista e fechar com Esc.
- **Personagens** (pedido do usuário, adiantado da etapa 5): Niko Bellic (`cs_hitman`), Brian, Vicki e mais 299, pedestre aleatório e volta ao original.
- **Veículos:** 281 modelos em 16 tipos, já entrar nele, um de cada vez, consertar e remover o último.
- Repositório público e versão 0.1.0 no GitHub, como pré-lançamento.
- Testes: `unit` (lógica, medidas, textos, instalação) e `e2e` (o `.asi` real no ViceHook simulado, também com o nome `victory-amd.exe`).

## Feito em 2026-12-31

- Pedido do usuário: o menu novo tem de oferecer tudo o que o da 3.7.1 oferecia, com o nosso visual. A 0.1.0 tinha só personagens e veículos.
- **Páginas novas:** Jogador, Nível de procurado, Dinheiro, Honra, Armas, Teleporte e Mundo. Em Veículos: sem rastreador, indestrutível, potência, impulso e desvirar. Tudo nos 8 idiomas. O que falta está em `docs/FUNCOES.md`.
- **Honra:** quatro natives sem nome na NativeDB, com as faixas da nota, achadas no [Honor Editor](https://github.com/noburuboer/gta6-honor-editor) (MIT, crédito em Sobre e em `licenses`).
- **Rastreador:** é uma peça do veículo. São quatro (`vehiclemod_basic_tracker`, `advanced`, `integrated`, `military`), tiradas com `_0xBAF45734DD937C4E`. **Suposição a conferir no jogo:** esses nomes são os das peças, e a native aceita tirá-las.
- **ViceHook do pacote: 0.38.1** desde 2026-12-31, por decisão do usuário (hash igual ao da release, assinatura válida). O instalador do VIceMenu.exe agora troca um ViceHook sem `moneyAdd`, `giveWeapon`, `addVehiclePart`, `outfitApply`, `raycast`, `holdGameSaves` ou `gravitySet` e guarda o antigo. Nos ports em que o VIceStation cuida do menu, é ele que instala a DLL: a cópia dele também precisa mudar.
- **Peças:** o id é o joaat do nome sem `vehiclemod_`. O rastreador usava o nome inteiro e não sairia; corrigido.
- **Quatro fibras:** menu, trabalhos, efeitos e poderes (`game/powers.cpp`, que cria coisas e espera).
- `vicestation.ini` é relido a cada segundo, como pede o contrato.
- **Personagem invisível** (visto pelo usuário no jogo, na 0.1.0): o jogo cria pessoas escondidas, e o ViceHook antes do 0.10.0 as deixa assim. Agora o menu as mostra, e o ViceHook simulado também as cria escondidas. Falta confirmar no jogo.
- O usuário quer 100% do que o menu da 3.7.1 tinha.
- O que fica ligado é mantido por uma terceira fibra (`src/game/effects.cpp`).

- **0.2.0:** catálogos, visuais, inspetor, montagens, ajustes do veículo, radar, rádio, diagnóstico, controle pelo celular e o guia do VIce Codex. A lista de funções do menu antigo foi consultada com autorização do usuário; código, textos, listas e imagens dele, não.
- **Controle pelo celular** (`src/remote`): servidor próprio, só na rede de casa, chave nova a cada vez, desligado por padrão. Para antes de o ViceHook descarregar o menu; sem esse aviso (ViceHook antes do 0.10.0) não liga.
- **Atualização:** o VIceStation 3.8 procura a versão nova nas releases deste repositório e instala o `VIceMenu-<versão>-mods.zip`, com o ViceHook. A 3.7.1 não faz isso.

- **Imagens do README:** `build/shots.exe` tira as telas do `.asi`, `tools/backdrop.html` é o fundo e `tools/make_shots.py` junta tudo em `docs/images`. Trocar por capturas do jogo quando houver.
- **Releases:** a partir da 0.2.0, normais, e não pré-lançamento (decisão do usuário).

- **0.5.0, a partir do que o usuário viu no jogo com a 0.2.0:**
  - **Teleporte debaixo da terra:** a espera era a 300 m, longe demais para o chão carregar. Agora é perto do solo, a busca acha a superfície mais alta (telhado, ponte, rua, água) e, se ele atravessar o chão logo depois, volta para cima. Opção nova: chegar de 0 a 100 m acima.
  - **Honra na hora:** escolher na lista e apertar Enter, nota de -100 a 10, linha "Agora" e trava separada, como na 3.7.1.
  - O usuário autorizou consultar o teleporte e a honra do menu antigo. O código foi escrito aqui, mas segue o método dele.
- **0.5.1:** a pedido do usuário, teleporte e honra funcionam como na 3.7.1 (mesmas alturas, tempos e notas), com crédito ao Bogdy Menu. O log diz onde cada teleporte chegou. Falta confirmar os dois no jogo.

- **0.6.0:** a pedido do usuário, a base passou a ser o código do Bogdy da 3.7.1, com o nosso visual e o que temos de diferente. O código próprio da 0.5 saiu; está no histórico do `main`. O ViceHook simulado, os testes e as imagens do README foram refeitos para a base.

## Próximos passos

1. **Testar no jogo, com o usuário:** abrir e fechar, teleporte (prédio, rua, morro, mar, dentro de um carro), honra, "Chegar mais alto", marcadores do guia, veículos, roupas e troca de personagem.
2. Traduzir os textos longos que a base deixa em inglês (cerca de 280 em português e 450 a 550 em francês, alemão, russo, turco e chinês).
3. VIce Codex ler o `live.json` (outro repositório).

## O que saber antes de mexer

- Compilar e testar: `.\build.ps1`. O pacote para o VIceStation sai em `build\package`. A arte vem de `python tools\make_art.py`; as imagens do README, de `build\shots.exe` e `tools\make_shots.py`.
- Texto novo no menu: o inglês fica no código e a tradução em `data/VIceMenu/locales`, com a chave `text.` mais o FNV-1a de 64 bits do inglês. Mudar o inglês muda a chave. Os textos nossos vão depois de `# VIceMenu 0.6`, e o teste acusa o que faltar.
- O nome "Bogdy Menu" nos textos vira "VIceMenu" ao ser mostrado (`brand()` em `i18n.cpp`).
- Teclas por port: `kAuto...` em `ui.cpp`. F2 no VIctory Bogdy, F4 nos outros. No Nerr, que não é um port do VIceStation, a base usa F5.
- A leitura dos controles da base segura o `.asi` na memória por mais um instante depois de descarregado: nos testes, espere antes de soltar o ViceHook.
- O controle só vale com o jogo na frente ou à vista (`gameInView`).
- O e2e navega pelos nomes em inglês e procura a tradução na tela.
- O ViceHook só desenha retângulos retos: cantos redondos são `Canvas::round` e `Canvas::card`, em pixels inteiros.
