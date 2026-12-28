# Testes no motor de verdade (Linux, sem placa de vídeo)

Scripts usados na 1.1.0 para abrir o mod no OpenJK, no EternalJK e no EternalJK do JoF compilados aqui.
Não fazem parte do `run_tests.sh`: precisam de arquivos do jogo e dos motores, e os caminhos (`/home/claude/...`)
são os da máquina de trabalho. Servem de receita.

- `build.sh`: compila os três clientes (SDL2, `rd-vanilla`). O EternalJK de 2021 pede
  `-DCMAKE_CXX_FLAGS="-include iterator -include cstdint -include string"`.
- `run.sh` e `inner.sh`: abrem um motor no Xvfb com OpenGL por software e apertam Esc para fechar o menu.
- Base mínima: `assets2.pk3` e `assets3.pk3` do jogo, boneco e esqueleto livres do jaPRO
  (`assets/japro/models/players/default` e `_humanoid`), cabos feitos por `make_hilts.py`, um mapa de CTF com a
  lista de entidades reduzida a pontos de nascimento, e arquivos de Siege, som e HUD de mentira.
- `combo.sh`: segura o ataque e lê do `rs_debug 2` o tamanho dos combos.
- `keys.sh`, `keys_hold.sh`, `keys_kick.sh` e `keys_crosshair.sh`: teclas de verdade (xdotool) para o toque, o segurar, a finta e o saque; o Xvfb repete a
  tecla segura como um teclado comum.
- `holster.sh`: fotos do coldre em quatro ângulos. `cross.sh`: um jogador de cada motor na mesma partida.
- `make_guns.py <pasta de arquivos falsos>`: armas de caixinhas (glm, md3 da primeira pessoa e ícones) no lugar das do
  jogo. `keys_guns.sh`: mira, tiro, especial, soco, chute, carga e coldre.
- `duel3.sh` (1.3.0): três jogadores, um de cada motor. Dois duelam (`duel3_a.sh`, `duel3_b.sh`) e o terceiro
  (`duel3_c.sh`) assiste, troca `rs_duelView`, entra no meio deles e golpeia. Fotos em `/tmp/d3`.
- Contato das lâminas (1.3.3): `contato_br.sh <modo>` põe dois bots lutando com `rs_contactDebug` no modo pedido
  (1 mede, 2 mede e tira foto, 3 mede sem corrigir). `contato_dm.sh <modo> <nome>` faz o mesmo com uma demo gravada:
  tocar a mesma demo nos modos 2 e 3 compara os mesmos golpes. `contato_vid.sh <nome> <rs_contact> <demo> <segundos>`
  grava em AVI com a câmera de lado (modo 4), e `contato_strip.sh <saída> <quadros>` monta as tiras de antes e depois.
