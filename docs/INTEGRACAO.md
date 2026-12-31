# Contrato com o VIceStation

O VIceStation instala o menu, sincroniza o atalho e o idioma e lê se ele entrou no jogo. O código do lado dele é `electron/vicemenu.ts` e `shared/vicemenu.ts`. Mantendo o que está abaixo, a troca do menu não exige mudar o launcher.

## Pacote entregue

```
VIceMenu.asi
ViceHook.dll
VIceMenu\            dados: textos, listas, imagens, licenses\
```

O VIceStation copia tudo para a pasta de mods do port em uso (em geral `mods`, ao lado do executável). Ele sabe a versão pelo SHA-256 do `VIceMenu.asi`: quando muda, os dados são regravados. **Dados do jogador não podem ter o nome de um arquivo do pacote,** senão são sobrescritos.

## `VIceMenu\settings.ini`

Linhas `chave=valor`, em UTF-8; `#` e `;` começam comentário. O VIceStation escreve antes de abrir o jogo e preserva o resto:

| Chave | Quem escreve | Sentido |
|---|---|---|
| `menu_pad` | os dois | atalho do controle em vigor, por exemplo `RB+Down` |
| `vicestation_pad` | só o VIceStation | último atalho que ele gravou; o menu não mexe |
| `language` | os dois | idioma do menu |
| `vicestation_language` | só o VIceStation | último idioma que ele gravou; o menu não mexe |

Se o jogador troca o atalho dentro do jogo, o menu grava `menu_pad`. O VIceStation percebe a diferença ao fechar o jogo e passa a usá-lo em todos os ports.

Atalho: 2 ou 3 botões separados por `+`, nesta ordem e com estes nomes: `LB RB LT RT LS RS View Menu A B X Y Up Down Left Right`. Padrão: `RB+Down`. `auto` vale o padrão. `View+Menu` e `LB+RB+View` já abrem o menu do motor em alguns ports: aceite, mas avise.

No teclado, o VIceStation informa ao jogador que o menu abre com **F2** no VIctory Bogdy e **F4** nos outros ports. O menu precisa reconhecer o port pelo nome do executável e usar a mesma tecla, a menos que o jogador a troque.

## `VIceMenu\vicestation.ini`

Escrito com o jogo aberto, quando o usuário troca o atalho no launcher:

```
stamp=1798600000000
menu_pad=RB+Down
```

O menu relê o arquivo a cada segundo. Com um `stamp` novo, aplica o atalho na hora e o guarda no `settings.ini`.

## Log

Ao ficar pronto, o menu escreve com `logLine` uma linha no `ViceHook.log` que contenha exatamente:

```
[VIceMenu] v1.0.0 ready
```

O VIceStation procura `[VIceMenu] v<números e pontos> ready` no começo do log. Sem ela, em cinco minutos ele avisa que o menu não entrou.

## Idiomas

O VIceStation tem 14 idiomas e hoje manda ao menu: `pt-BR`, `en-US`, `es-MX`, `fr-FR`, `de-DE`, `ru-RU`, `tr-TR`, `zh-CN`. Os outros recebem `en-US`. Cobrir também italiano, holandês, polonês, árabe, japonês e coreano é desejável; o mapa `LANGUAGE` do launcher seria ampliado na troca.

## Ao trocar o menu

- Os dados salvos pelo menu antigo estão na mesma pasta `VIceMenu`, noutro formato. O novo não pode falhar ao encontrá-los nem apagá-los.
- No VIctory Bogdy o launcher guarda o `BogdyMenu.asi` do port como `.off`. Isso continua.
- `native/vicemenu`, as licenças antigas e os créditos do README do VIceStation só saem quando o menu antigo sair de fato.
- Desde a 0.6.0 o menu lê os mesmos arquivos do menu da 3.7.1 (`bookmarks.txt`, trajes, veículos salvos). Os lugares salvos na 0.5 (`places.ini`) passam uma vez para `bookmarks.txt`; os veículos e conjuntos de armas dela ficam no disco, mas não aparecem.
- O menu novo precisa do ViceHook 0.38.1 (`third_party/vicehook/bin/ViceHook.dll`). O VIceStation deve instalar essa cópia; com a 0.3.x, dinheiro, armas, oficina, roupas e gravidade não funcionam.

## Posição ao vivo, para o VIce Codex

Com "Compartilhar minha posição" ligado, o menu grava `mods/VIceMenu/live.json` uma vez por segundo e apaga ao desligar. Só neste PC; nada vai pela rede.

```
{"format":1,"time":1798700000,"x":-6600.00,"y":4229.00,"z":12.50,"heading":1.571}
```

`time` é a hora em segundos (Unix): se tiver mais de 10 segundos, o jogo fechou. `x` e `y` são metros do jogo; no `map.json` do VIce Codex, `px = (x + 12288) / 2` e `py = (12288 - y) / 2`. `heading` em radianos.
