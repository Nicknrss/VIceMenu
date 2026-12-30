# Funções a cobrir

Descrição do que o menu precisa fazer, não de como outro menu faz. Marque o que ficar pronto e diga se foi testado no jogo.

## Essenciais (primeira versão)

- [ ] **Jogador:** invencível, vida, colete, fôlego, velocidade, super pulo, invisível
- [ ] **Procurado:** tirar, definir e travar o nível
- [ ] **Dinheiro:** somar e definir (marcado como experimental)
- [ ] **Veículos:** lista por categoria com busca, criar, consertar, travar dano, desvirar, limpar. *Prontos, sem teste no jogo: lista de 281 modelos em 16 tipos, criar, consertar e lavar, remover o último. Faltam busca, travar dano e desvirar.*
- [ ] **Veículo especial:** modelos blindados e predefinições de fábrica
- [ ] **Oficina:** pintura, rodas, peças, desempenho
- [ ] **Veículos salvos**
- [ ] **Armas:** dar, tirar, munição, sem recarga, conjuntos salvos
- [ ] **Teleporte:** ponto marcado, lugares conhecidos, lugares salvos
- [ ] **Mundo:** hora, parar o tempo, clima, trânsito, pedestres
- [ ] **Música:** estação tocando e pular a faixa, no carro e a pé
- [ ] **Configurações:** atalho, teclas, idioma, tema, tamanho e posição
- [ ] **Favoritos, recentes e busca** em todo o menu
- [ ] **Sobre:** VIceMenu, VIceStation, ViceHook e NativeDB

## Avançadas

- [ ] Roupas e conjuntos salvos, cabelo, troca de modelo, volta ao personagem original. *Prontas, sem teste no jogo: troca de modelo (302 personagens e pedestre aleatório) e volta ao original.*
- [ ] Animações e cenários
- [ ] NPCs: criar, salvar, seguranças, relações, tarefas, inspetor
- [ ] Animais: criar e controlar
- [ ] Criador de objetos: colocar, mover, girar, prender, salvar cenas
- [ ] Câmera livre, câmera de cinema, primeira pessoa, modo de gravação limpa
- [ ] Piloto automático e direção até um lugar
- [ ] Modos de arma: explosiva, gravidade, telecinese, dinheiro, veículo
- [ ] Efeitos: chuva de meteoros, tornado, terremoto, buraco negro, zumbis, chuva de carros
- [ ] Velocímetro, radar extra, mira, painel de informações, marcadores de pessoas e veículos
- [ ] Controle remoto pelo celular na rede de casa (QR Code)
- [ ] Diagnóstico e restauração das opções

## Fora

- Página de forma do corpo do menu antigo (era baseada no Z-ROX).
- Qualquer coisa para o modo online.

## Listas de modelos

Veículos, pessoas, objetos, armas e lugares precisam de listas próprias, montadas de fonte pública com licença clara e anotada. Não copie as listas do menu antigo.

Pessoas e veículos: nomes de modelo do [gta6-hash-database](https://github.com/NotHGM/gta6-hash-database) (MIT), conferidos contra os hashes das tabelas do jogo. `tools/make_lists.py` gera `src/game/model_lists.inc`; a escolha e os grupos são nossos.
