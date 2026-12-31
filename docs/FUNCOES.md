# Funções a cobrir

Descrição do que o menu precisa fazer, não de como outro menu faz. Marque o que ficar pronto e diga se foi testado no jogo.

## Essenciais (primeira versão)

- [ ] **Jogador:** invencível, vida, colete, fôlego, velocidade, super pulo, invisível. *Prontos, sem teste no jogo; também vida máxima, derrubar com um golpe, super soco, campo de força e pancada no chão. O colete é uma roupa do guarda-roupa.*
- [ ] **Procurado:** tirar, definir e travar o nível. *Pronto, sem teste no jogo; também "nunca procurado", ser ignorado e sem patrulhas.*
- [ ] **Honra:** o perfil criminal do Jason e o da Lucia, cada um com o seu: nota exata, perfil na hora e trava. *Pronto, sem teste no jogo.*
- [ ] **Dinheiro:** somar, definir e travar (marcado como experimental). *Pronto, sem teste no jogo.*
- [ ] **Veículos:** lista por categoria com busca, criar, consertar, travar dano, desvirar, limpar. *Pronto, sem teste no jogo: 280 modelos em 16 tipos e criar pelo nome, sem rastreador, potência, impulso, placa, velocidade máxima, aderência, freios, combustível, pulo, portas, sirene, motor, pneus, ejetar, explodir e remover.*
- [ ] **Veículo especial:** modelos blindados e predefinições de fábrica. *Blindados prontos, sem teste no jogo; faltam as predefinições de fábrica.*
- [ ] **Oficina:** pintura, rodas, peças, desempenho. *Pronto, sem teste no jogo: cinco cores e cor própria, 3.962 peças de carroceria, 475 rodas, película, neon, motor, câmbio, altura, nitro, blindagem. Volta às peças de antes.*
- [ ] **Veículos salvos.** *Pronto, sem teste no jogo.*
- [ ] **Armas:** dar, tirar, munição, sem recarga, conjuntos salvos. *Pronto, sem teste no jogo. Tirar armas é a parte mais incerta: a native foi vista funcionando com outro item.*
- [ ] **Teleporte:** ponto marcado, lugares conhecidos, lugares salvos. *Pronto, sem teste no jogo: 35 lugares conhecidos, 306 cidades e postos, os 7.791 do guia do VIce Codex e "meus momentos". Chega em cima do que houver no ponto, ou de 0 a 100 m acima.*
- [ ] **Mundo:** hora, parar o tempo, clima, trânsito, pedestres. *Pronto, sem teste no jogo; também a velocidade do jogo.*
- [ ] **Música:** estação tocando e pular a faixa, no carro e a pé. *Pronto, sem teste no jogo; também escolher entre as 24.*
- [ ] **Configurações:** atalho, teclas, idioma, tema, tamanho e posição. *Pronto, sem teste no jogo.*
- [ ] **Favoritos, recentes e busca** em todo o menu. *Pronto, sem teste no jogo. Os recentes valem até o jogo fechar.*
- [ ] **Sobre:** VIceMenu, VIceStation, ViceHook e NativeDB

## Avançadas

- [ ] Roupas e conjuntos salvos, cabelo, troca de modelo, volta ao personagem original. *Prontos, sem teste no jogo: visuais em arquivo, com o cabelo, tirar peça por peça e 4.341 roupas para o guarda-roupa.*
- [ ] Animações e cenários. *12 cenas e 1.595 animações, sem teste no jogo.*
- [ ] NPCs: criar, salvar, seguranças, relações, tarefas, inspetor. *Pronto, sem teste no jogo.*
- [ ] Animais: criar e controlar. *260 animais e as tarefas, sem teste no jogo.*
- [ ] Criador de objetos: colocar, mover, girar, prender, salvar cenas. *Prontos, sem teste no jogo, com 3.300 objetos e montagens em arquivo.*
- [ ] Câmera livre, câmera de cinema, primeira pessoa, modo de gravação limpa. *Prontas, sem teste no jogo.*
- [ ] Piloto automático e direção até um lugar. *Pronto, sem teste no jogo.*
- [ ] Modos de arma: explosiva, gravidade, telecinese, dinheiro, veículo. *Pronto, sem teste no jogo; também congelar, fogo, apagar e teleportar.*
- [ ] Efeitos: chuva de meteoros, tornado, terremoto, buraco negro, zumbis, chuva de carros. *Pronto, sem teste no jogo; também motim, pânico, chuva de pessoas, vento e gravidade.*
- [ ] Velocímetro, radar extra, mira, painel de informações, marcadores de pessoas e veículos. *Prontos, sem teste no jogo.*
- [ ] Controle remoto pelo celular na rede de casa (QR Code). *Pronto. A página abriu num navegador e o código foi lido por um leitor; falta testar com um celular e o jogo.*
- [ ] Diagnóstico e restauração das opções. *Prontos.*

## Vindas do VIce Codex

- [ ] Guia: 7.791 lugares em 45 grupos, ir ao mais perto, marcar os que estão em volta, 98 cofres com o código. *Pronto, sem teste no jogo. Os nomes dos lugares estão em português.*
- [ ] Posição ao vivo em `live.json`, desligada por padrão. *Pronta aqui; falta o VIce Codex ler.*

## Fora

- Página de forma do corpo do menu antigo (era baseada no Z-ROX).
- Qualquer coisa para o modo online.

## Listas de modelos

Veículos, pessoas, objetos, armas e lugares precisam de listas próprias, montadas de fonte pública com licença clara e anotada. Não copie as listas do menu antigo.

Pessoas e veículos: nomes de modelo do [gta6-hash-database](https://github.com/NotHGM/gta6-hash-database) (MIT), conferidos contra os hashes das tabelas do jogo. `tools/make_lists.py` gera `src/game/model_lists.inc`; a escolha e os grupos são nossos.

Objetos, roupas, peças, animações, animais e cidades: `tools/make_catalogs.py`, das mesmas fontes e das tabelas do ViceHook (MIT). O guia: `tools/make_codex.py`, do VIce Codex, com os dados do Open GTA 6 Map e do gtadb.org (CC BY 4.0).
