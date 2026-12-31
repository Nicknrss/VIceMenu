# VIceMenu: instruções para o Claude Code

O VIceMenu é o menu dentro do jogo do VIceStation: um plugin C++ (`VIceMenu.asi`) que roda sobre o ViceHook em todos os ports. Desde a 0.6.0 ele é o **Bogdy Menu da 3.7.1 com o nosso visual e as nossas integrações**. Autor: Nicknrss.

Responda sempre em português, com acentuação correta. Leia nesta ordem antes de programar:

1. `GUIA.md`: o que será feito, decisões, visual e etapas.
2. `docs/INTEGRACAO.md`: o contrato com o VIceStation. Não pode ser quebrado.
3. `docs/FUNCOES.md`: a lista de funções a cobrir.
4. `PROGRESSO.md`: onde o trabalho parou. Atualize ao fim de cada etapa.

## Regras que não mudam

- **A base é o código do Bogdy, o mais parecido possível com o dele** (decisão do usuário em 2026-12-31). Fica em `src/menu`; cada mudança nossa ali é pequena e marcada com `VIceMenu:`. O que é nosso fica em `src/vice`: o visual, o guia do VIce Codex, a posição ao vivo e "Chegar mais alto". Não reescreva uma função que a base já tem.
- **Crédito:** nos nossos textos, só "inspirado no Bogdy Menu, de ByBogdy, e usa o código dele", sem citar o projeto de que ele veio (decisão do usuário em 2026-12-31). O texto da licença MIT vai sem alteração, porque ela exige os avisos de autoria. `third_party/bogdy-menu-LICENSE` e `bogdy-menu-NOTICE.txt` vão no pacote, e os autores aparecem em Configurações > Sobre. Também ficam creditados ViceHook (MIT), MinHook (BSD 2-Clause), NativeDB (CC BY 4.0) e os lugares do VIce Codex (CC BY 4.0).
- **Sem Z-ROX** e sem nada derivado dele.
- **Só modo história.** Nada que toque no online.
- Não extrair arquivos `.rpf` do jogo nem colocar arquivos do jogo no repositório.
- Nome sempre **VIceMenu** e **VIceStation**: V e I maiúsculos.
- Não abrir nem fechar o jogo, nem copiar o menu novo para a pasta de um port, sem combinar com o usuário.
- Commit, push, criação do repositório no GitHub e releases: só quando o usuário pedir.
- Não apresentar como testado no jogo o que só compilou.
- O VIceStation é trabalhado em outra sessão, em `N:\VIceStation`. Não edite nada lá; mudanças no contrato são anotadas em `docs/INTEGRACAO.md`.
