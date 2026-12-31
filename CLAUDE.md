# VIceMenu: instruções para o Claude Code

O VIceMenu é o menu dentro do jogo do VIceStation: um plugin C++ (`VIceMenu.asi`) que roda sobre o ViceHook em todos os ports. Este repositório é o menu **novo, com código próprio** e, no teleporte e na honra, partes adaptadas do Bogdy Menu, com crédito. Autor: Nicknrss.

Responda sempre em português, com acentuação correta. Leia nesta ordem antes de programar:

1. `GUIA.md`: o que será feito, decisões, visual e etapas.
2. `docs/INTEGRACAO.md`: o contrato com o VIceStation. Não pode ser quebrado.
3. `docs/FUNCOES.md`: a lista de funções a cobrir.
4. `PROGRESSO.md`: onde o trabalho parou. Atualize ao fim de cada etapa.

## Regras que não mudam

- **Bogdy Menu: pode consultar e adaptar, sempre com crédito** (decisão do usuário em 2026-12-31). Vale para o código de `N:\VIceStation\_native\bogdy-menu`, que é MIT e vem do Kerosene. Cada parte adaptada é dita no topo do arquivo, em "Sobre" e no README, e a licença vai no pacote (`third_party/bogdy-menu-LICENSE`). O visual, os textos, as listas e as imagens continuam nossos. Antes de usar uma parte que veio de outro projeto, confira a origem e a licença dela.
- **O que é de terceiros e fica com crédito:** Bogdy Menu e Kerosene (MIT), ViceHook (MIT), MinHook dentro dele (BSD 2-Clause) e a NativeDB em `natives.h` (CC BY 4.0). Avisos em `third_party/vicehook`; vão junto no pacote.
- **Sem Z-ROX** e sem nada derivado dele.
- **Só modo história.** Nada que toque no online.
- Não extrair arquivos `.rpf` do jogo nem colocar arquivos do jogo no repositório.
- Nome sempre **VIceMenu** e **VIceStation**: V e I maiúsculos.
- Não abrir nem fechar o jogo, nem copiar o menu novo para a pasta de um port, sem combinar com o usuário.
- Commit, push, criação do repositório no GitHub e releases: só quando o usuário pedir.
- Não apresentar como testado no jogo o que só compilou.
- O VIceStation é trabalhado em outra sessão, em `N:\VIceStation`. Não edite nada lá; mudanças no contrato são anotadas em `docs/INTEGRACAO.md`.
