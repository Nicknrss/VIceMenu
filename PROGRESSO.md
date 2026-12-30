# Progresso

Nada foi testado no jogo. O que está "testado" abaixo rodou no PC, com um ViceHook simulado.

## Feito em 2026-12-30

- Pasta, guia, contrato e SDK do ViceHook no lugar.
- **Etapa 1, esqueleto:** `VIceMenu.asi` compila, abre e fecha pelo teclado (F2 no VIctory Bogdy, F4 nos outros) e pelo atalho do controle, e escreve `[VIceMenu] v0.1.0 ready`.
- **Etapa 2, motor de interface:** páginas, itens (ação, chave, lista, número, página, informação, título), rolagem, ajuda, avisos, dois temas, animações, 8 idiomas. Páginas prontas: Configurações e Sobre.
- **VIceMenu.exe** (pedido durante a etapa 2): janela e ícone próprios; liga e desliga o menu nos ports. Testado só em pastas inventadas, inclusive na janela de verdade: escolher a pasta, ligar, desligar, tirar da lista e fechar com Esc.
- **Personagens** (pedido do usuário, adiantado da etapa 5): Niko Bellic (`cs_hitman`), Brian, Vicki e mais 299, pedestre aleatório e volta ao original.
- **Veículos:** 281 modelos em 16 tipos, já entrar nele, um de cada vez, consertar e remover o último.
- Repositório público e versão 0.1.0 no GitHub, como pré-lançamento.
- Testes: `unit` (lógica, medidas, textos, instalação) e `e2e` (o `.asi` real no ViceHook simulado, também com o nome `victory-amd.exe`).

## Próximos passos

1. **Testar no jogo, combinado com o usuário.** Conferir primeiro: a troca e a volta do personagem, morrer trocado, entrar no veículo criado (`SET_PED_INTO_VEHICLE` com assento -1) e a distância dos veículos grandes.
2. Etapa 3, o que falta do contrato: reler `vicestation.ini` a cada segundo, trocar o atalho e a tecla dentro do menu, avisar de `View+Menu` e `LB+RB+View`. Idiomas desejáveis: italiano, holandês, polonês, árabe, japonês e coreano.
3. Etapa 4, funções essenciais.

## O que saber antes de mexer

- Compilar e testar: `.\build.ps1` (`-Preview` gera as imagens). O pacote para o VIceStation sai em `build\package`. A arte vem de `python tools\make_art.py`.
- O ViceHook carrega uma cópia temporária do `.asi`: a pasta de dados é achada pelo `ViceHook.dll` (`src/core/hook.cpp`).
- Ele só tira do jogo o direcional, A e B: o menu não deve usar outros botões do controle.
- Ele não avisa repetição de tecla; quem repete é `src/input/input.cpp`.
- `spawnVehicle`, `spawnPed` e `spawnObject` esperam alguns quadros. Por isso rodam numa segunda fibra: `app.jobs.start(...)`, um trabalho por vez.
- `SET_PLAYER_MODEL` não faz nada nesta versão do jogo. A troca cria a pessoa e chama `CHANGE_PLAYER_PED` (`_0x0AB768C90340657C`); o original fica escondido e parado.
- **Salvamento automático com o personagem trocado:** o save pode abrir com a Lucia no lugar do Jason. O ViceHook 0.9.1 ou mais novo segura esses saves (`holdGameSaves`); o nosso é o 0.3.2. Por ora o menu só avisa.
- Chaves só nossas no `settings.ini` começam com `vm.`, para não colidir com as do menu antigo.
- O ViceHook só desenha retângulos retos: cantos redondos são `Canvas::round` e `Canvas::card`, em pixels inteiros.
- Texto novo: `tr("chave", "English")` e a tradução nos arquivos de `data/VIceMenu/lang`. O teste acusa a que faltar.
