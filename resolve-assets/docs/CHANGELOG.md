# RESOLVE — histórico de versões

## 1.3.5 — 29/12/2026
Correção para Linux. O combate, os menus e as regras são os da 1.3.4.

- **Linux mais antigo**: os `.so` da 1.3.4 ainda pediam a libstdc++ do GCC 13 e não abriam no Ubuntu 22.04 nem no Debian 12, nem no servidor dedicado; a 1.3.4 só tinha resolvido o glibc. Agora pedem a de 2015 (`rs_libstdcxx.cpp`), e o `package.sh` confere as duas bibliotecas e recusa um pacote que passe do limite. Conferido com as bibliotecas do Ubuntu 22.04.
- **Versão de rede** (`RS_NET_VERSION`): separada da versão do pacote. Servidores e jogadores da 1.3.4 e da 1.3.5 jogam juntos. `tests/resolve/net_version.py` acusa quem mudar uma regra de rede sem mudar a versão.

## 1.3.4 — 28/12/2026
Administração do servidor, pedida pelo Bruno em 28/12. Tudo nos três módulos, sem tocar no motor.

- **Contas** (`rs_admin.c`, `cg_resolve_admin.c`, `rs_sha.h`): moderador, admin e dono, por convite ou código que vale uma vez (7 dias). O primeiro dono usa o código que o servidor mostra na janela e em `rs_owner_code.txt`. A senha não viaja nem fica guardada: o cliente prova que a sabe (SHA-256, sal por conta, sorteio por entrada, no estilo do SCRAM). Cinco erros seguidos, espera. O login fica lembrado por servidor em `rs_logins.txt` do jogador. O dono muda o nível de qualquer conta, remove ou troca a senha; o último dono não se remove.
- **Comandos em inglês** (pedido do Bruno): `/rs_login`, `/rs_logout`, `/rs_code`, `/rs_passwd`, `/rs_admin <ação>`, `/rs_report`, `/rs_ignore`, `/rs_menu server`. Na janela do servidor, `rs_admin` vale igual.
- **Ações**: moderador `list say warn kick mute unmute freeze unfreeze noduel duelok endduel spec team dim slap bans reports pardon`; admin `ban goto bring god vanish map mode restart next addbot kickbots votes info`; dono `set preset invite code accounts level revoke remove reset`. Ninguém age sobre quem tem o mesmo nível ou mais.
- **Proibir alguém de duelar** (`noduel`, pedido do Bruno): não desafia, não aceita e não é desafiado.
- **Punições** em `rs_penalties.txt`, pelo identificador do jogo e, por `rs_banIpHours` horas, pelo IP. Sair, trocar de nome ou de mapa não tira.
- **Regras do servidor só para quem administra** (pedido do Bruno): elas saíram da configuração pública do motor e vão num pacote sem nomes (`CS_RS_RULES`), só as que o cliente precisa para prever o combate. `/rs_info` do jogador mostra as opções dele; `rs_infoPublic` 1 mostra as regras a todos. Editar, só o dono, pelo F7 ou por `/rs_admin set`. Quem abre o código do cliente ainda consegue achar o que ele precisa saber (a janela do perfeito, por exemplo): é escondido, e não cifrado.
- **Invencível e invisível** (`/rs_admin god`, `/rs_admin vanish`, pedido do Bruno; admin e dono): invencível não leva dano nem enche a Postura, menos em duelo. Invisível só aparece, como um vulto, para quem administra: é o servidor que não manda a pessoa, os tiros, os sons e os efeitos dela aos outros. Fica numa camada própria: atravessa todos, não acerta nem é acertada, os bots a ignoram, não recolhe itens nem duela, e quem assistia por ela é solto. O nome continua no placar. Os dois continuam no mapa seguinte e saem com a conta. Lembrete no pé da tela.
- **Códigos** (relato do Bruno): o código do primeiro dono não muda mais quando o servidor reabre, e `rs_admin code owner` na janela do servidor gera outro a qualquer hora. `rs_codeDays` diz quantos dias um convite vale (7; 0 = até o uso), também nos Ajustes.
- **Menu Servidor** (`ui_rs_server.c`, `server.menu`), no Esc e no F7: Minha conta, Jogadores, Punições, Denúncias, Partida, Contas e Ajustes. Cada nível vê o que pode fazer.
- **Jogadores**: `/rs_report` e `/rs_ignore` (chat e desafios de alguém, só para si).
- **Antispam** (`rs_chatSpam`, 5 mensagens em 8 s; a espera dobra), **boas-vindas** (`rs_welcome`), **ausentes** (`rs_idleSpec`), **sem o mod ou com outra versão** (`rs_needMod` 2, regra do Bruno: outra versão só assiste, sem o Resolve não entra; 0 todos jogam, 1 todos assistem, 3 ninguém entra) e **denúncias** (`rs_reports`).
- **Rotação de mapas** (`rs_rotation.txt`, `rs_rotation`): por número de pessoas e com modo opcional; linha sem modo volta ao modo do servidor. No kit do servidor, `d_noIntermissionWait 1` (do próprio jogo): o próximo mapa entra sozinho uns 5 s depois do placar final, sem ninguém clicar.
- **Kit do servidor** (pasta `server` do zip): `install_server.sh` (Ubuntu e Debian: usuário próprio, OpenJK, serviço do sistema, firewall, código de dono no fim), `start_server.sh` e `start_server.bat` (reabrem depois de uma queda, cópia do dia, 14 guardadas), `update_server.sh`, `server.cfg` comentado e guias nos dois idiomas. `rs_restartHour` fecha o servidor vazio uma vez por dia, e o script o reabre.
- **Telas de conexão e carregamento com fotos do Photo mode** (pedido do Bruno): a arte desenhada "Duelo" saiu do mod. As fotos ficam em `resolve-assets/art/load`, com acabamento de `gen_load_photos.py` (sem a marca do canto, ampliadas, sombras no tom da interface, brancos contidos), e cada conexão mostra uma, sem repetir a última. São 19 (as 6 primeiras e mais 13 que ele mandou); faixas de cinema são recortadas. Só a foto sorteada vai para a memória, e ela segue até o fim do carregamento (`ui_rsLoadPhoto` guarda "número hora"). Sombra em cima da tela para a marca e o nome do servidor. Quem carrega um mapa com foto própria continua vendo a foto do mapa.
- **Carregamento em dois idiomas:** o primeiro quadro saía com "Points", "Force" e "of players" em inglês com o jogo em português (o idioma era lido depois).
- **Fila de comandos** (`rsq`, `cg_resolve_admin.c`): com `sv_floodProtect 1`, o padrão, o motor descarta sem avisar o comando que chega menos de 1 s depois de outro, e o login são dois seguidos. Cada comando vai numerado, o servidor confirma, e o que se perdeu vai de novo, sem rodar duas vezes. Por isso, vários cliques seguidos no menu valem um por segundo.
- **"POSTURA QUEBRADA" e "DESARMADO" sobre os outros não atravessam mais paredes** (relato do Bruno): o evento vai para o mapa inteiro e o aviso não conferia nada. Agora ele e a barra seguem a mesma regra (`RS_OverHead`): cabeça à vista e até 700 unidades. O "+N" do próprio golpe ou tiro vale a qualquer distância, mas também não passa por parede. Numa demo de bots, o aviso aparecia em 560 quadros; 522 eram atrás de parede ou longe demais.
- **Linux mais antigo**: os `.so` da 1.3.3 pediam glibc 2.38 (`fmod` e `fmodf`) e não abriam no Debian 12 nem no Ubuntu 22.04. Agora pedem 2.27 (`rs_glibc.h`), e o `package.sh` recusa um pacote que passe de 2.31.
- Servidor da 1.3.4 com jogador da 1.3.3, ou o contrário: ninguém trava; o de versão diferente fica como espectador, com o motivo na tela. Um cliente sem o mod não consegue entrar no jogo e sai em 10 s, com o endereço para baixar.
- Testes: `rs_admin_test` (contas, códigos, cada ação por nível, punições, antispam, rotação, comandos escondidos em nomes e textos), também com verificação de memória. No motor: servidor dedicado com um jogador no OpenJK e outro no EternalJK; o instalador e o OpenJK oficial de 01/12/2026, com um gerenciador de serviços simulado; o `.bat` no Wine.

## 1.3.3 — 28/12/2026
HUD e interface refinadas, com a prévia aprovada pelo Bruno em 28/12 como alvo, e `resolve.cfg`.

- **Desenho próprio** (`codemp/ui/rs_draw.c/.h`, no cgame e no ui): medidas de 1920x1080, bordas lisas (texturas de `gen_hud_art.py`), linhas retas presas ao pixel, letra por letra com o avanço exato. Cada tamanho de letra é uma imagem (`gen_fonts.py`, 12 a 180 px); a menor que serve é a usada, e o texto nunca é ampliado nem esticado. Acabaram as versões de fonte por proporção de tela e a escolha do motor (`rs_fontpick.h`).
- **HUD a pé** (`cg_resolve_hud.c`, `cg_resolve_screen.c`): anel com as três faixas, Postura com a zona crítica e o fio da espera, números de vida, escudo e Força, 10 guardas por forma (cheia, metade, riscada) com sequência e média, sombra atrás do que fica sobre clarão, espera do chute, cristal do estilo, recargas, mochila, binóculo, luneta, placares curtos, avisos, chat e nomes.
- **Veículos** (`cg_resolve_vehicle.c`): o modelo do próprio jogo desenhado ao vivo (`rs_hudVehicle`), dano por lado, turbo, casco, escudo, armas, radar redondo, trava em 8 gomos, ponto de antecipação (`rs_hudLead`) e míssil com direção e distância. No motor, com veículos de teste: speeder, nave, andador e montaria. Os modelos de verdade, só no jogo do Bruno.
- **Placar, carregamento, conexão e download** (`cg_resolve_load.c`, `ui_rs_paint.c`) no mesmo desenho. O placar original, o do Siege e o do Power Duel não existem mais no código.
- **Menus** (`gen_ui.py`, `ui_rs_paint.c`): 38, todos refeitos para 1920x1080; a página inteira cabe em qualquer proporção. Nenhum menu original é carregado; Siege e comandos de voz refeitos. F7 em quatro grupos, com a prévia da HUD no painel da direita.
- Linhas que dependem do modo de jogo ou de outra opção não deixam buraco: a coluna se fecha (`rsFlow`, `RS_UI_Flow`).
- Dentro do jogo, a partida continua à vista atrás do menu e a HUD some enquanto ele está aberto. Esc volta um passo (o JKA fechava tudo). Q e E trocam de aba, clique na seta da esquerda volta uma opção.
- Fundo do menu principal: a foto do mapa tem 512 pontos de lado e, em 4K, mostrava os pontos; agora é desfocada em 16 amostras em espiral.
- Servidores: losango em quem roda o Resolve e as regras dele no cartão (`rs_public`, feita pelo servidor; servidores antigos só mostram o resto).
- Janela de desafio de duelo (`rsd challenge`).
- Antes da primeira partida, o menu mostrava 0 ou Não em opções do cgame original (tamanho da mira, radar, campo de visão): o ui agora as registra com o mesmo padrão.
- **Truque mental e camuflagem** (relato e regra do Bruno): a barra de Postura, o nome, o QUEBRADA e os números que sobem entregavam quem estava invisível. `CG_RsUnseen` usa a mesma regra que esconde o corpo (`CG_IsMindTricked` e `PW_CLOAKED`): com o Sentir da Força, ou quando a camuflagem sai, aparecem. Vale também para o nome que ficava 1 s na mira, a trava do foguete e a corda do gancho. Conferido no motor com um bot com o truque, e depois a camuflagem, ligados e desligados a cada 4 s.
- O aviso que sobe de quem quebra a Postura saía cortado em português ("POSTURA QUEBRAD"): cabiam 15 letras.
- **Menu do sabre** (relato do Bruno): os sabres em 3D subiram, para não ficarem atrás das barras da cor livre. A lista de cabos marcava "em uso" sempre no primeiro ao abrir; agora marca o de verdade e abre nele (`UI_RsSyncHilts`).
- Saíram: `rs_hudStyle` 0, `rs_hudSelect`, a interface clássica, 17 imagens e os geradores dos menus antigos.
- Testes: os 38 menus nos 2 idiomas e em 9 telas, de 640x480 a 3840x2160, acusando letra ampliada; grade de imagens com o mouse; HUD, placar e carregamento desenhados fora do jogo (`draw_view.py`).

### Regras (testes do Bruno em 28/12)

- **Duelo privado começa com a vida cheia** (`rs_duelHeal` 1; relato e ideia do Bruno): na contagem, a vida dos dois sobe até o máximo, cheia 300 ms antes do fim e conferida no começo. O JKA começava com a vida que cada um tinha, e quem apanhava no instante do aceite entrava quase morto. O bot desafiado também para de golpear nos 0,7 s até aceitar (`RS_DuelBotWaits`). Duelo cancelado devolve a vida de antes.
- **Recuperação da Postura: 5 pontos por segundo** (era 3; `rs_postureDecay`; o Bruno achou lenta demais). Quem tinha o 3 salvo por ser o padrão passa sozinho. Depois de uma quebra seguem os 15. No F7 vai de 1 a 10. Hardcore continua em 1 e Treino em 5.
- **Bloqueio ruim deixa passar 25% do dano** (era 50%; `rs_blockPoorDamage`). Na guarda pesada, 12,5% (era 25%; `rs_heavyPoorDamage`). As duas cvars aceitam décimos e vão em décimos em `rsParams` (`RS_ParamValue`).

### Contato das lâminas

- **No bloqueio e no choque, as lâminas se encostam** (`cg_resolve_contact.c`, `cg_resolve_bones.h`; versão 4 do protótipo, aprovada pelo Bruno em vídeo em 28/12): um ponto que os dois braços alcançam, giro repartido entre tronco, ombro, cotovelo e pegada dentro do limite de cada junta, golpe parado por 110, 80, 55 ou 100 ms (`rs_contactStop`) e tranco do corpo inteiro (`rs_contactBody`). Só no cgame: servidor, tempo da guarda, dano e Postura não mudam. Não vale para tiro, chute, soco nem sabre arremessado.
- **Sons próprios** (`gen_contact_sounds.py`, mistura "B1, equilibrado", escolhida pelo Bruno): perfeito, normal, ruim e choque, três variações de cada, sem repetir a última. Saem no quadro do toque. O `saberblock` metálico que o JKA sorteia em todo choque não toca mais: entre duas lâminas, só o B1, também com `rs_contact` 0, na guarda quebrada e no sabre no ar (pedido do Bruno). Tiro, chute e soco na guarda seguem com o som deles. Em 22050 Hz e já filtrados, porque o motor reduz 44100 sem filtro.
- Quem está invisível ou camuflado fica de fora: o braço de quem defende não denuncia a lâmina.
- No motor, a mesma demo com e sem: um sabre, 16 defesas, de 4 para 16 com as lâminas a menos de 4 unidades (EternalJK: 16); bastão, de 0 para 14 (JoF: 15).

### `resolve.cfg`

- **`resolve.cfg`** (`launcher/resolve_cfg.h`, `resolve_launcher.c`): o motor lê e grava só o arquivo dele, antes de qualquer módulo existir, então quem junta é o Resolve.exe. Ao abrir, `resolve.cfg` por cima do arquivo do motor; ao fechar (ele espera), o do motor volta para o `resolve.cfg`. Vale o de data mais nova: serve para jogo aberto direto, PC desligado no meio e arquivo editado à mão.
- Fica em `GameData\resolve`. O EternalJK já guarda o dele ali (`fs_portable` 1); o OpenJK, em `Documentos\My Games\OpenJK\resolve`.
- Opções do mod (`rs_*`, `ui_rs*`): só as do `resolve.cfg`, porque o que está no padrão não é salvo; se o motor mantivesse as dele, uma opção de volta ao padrão num motor ressuscitaria pelo outro. As outras: a que só o motor tem fica.
- Ficam em cada motor as de mesmo nome e outro sentido ou padrão (`cl_renderer`, `r_DynamicGlowWidth`, `sv_snaps*`...; lista `rsOwn`) e as senhas.
- Arquivo do motor cortado no meio não vale; gravação num temporário e troca de uma vez; se a pasta não deixa gravar, tudo segue como antes.
- Com `fs_homepath`, `fs_game` e parecidos na linha de comando, não mexe em nada.
- Testes: `rs_cfg_test` (regras) e `launcher_wine.sh` (o Resolve.exe de verdade no Wine, com motores de mentira). No OpenJK de Windows, no Wine: a janela já abre na resolução escrita só no `resolve.cfg`.

## 1.3.2 — 27/12/2026
Combate com teto de habilidade mais alto. Tudo em game, cgame e ui, sem mexer no motor. Cada regra tem a sua cvar e lugar na aba nova Combate do F7.

- **Memória de rede em pedaços** (`RS_MemoGet`, `RS_MemoSet`): as regras novas precisam do mesmo número no servidor e na previsão do cliente, e os slots estavam no fim. Agora 28 bits são divididos em campos: o último slot de `stats` (`STAT_RS_MEMO`) e 12 campos de 1 bit do `playerState` feitos para mods, que o motor já envia. Horas são marcas do relógio do jogador, em unidades tiradas da própria cvar. Conferido com servidor OpenJK e cliente EternalJK. Usa 26 bits; sobram 2.
- **Reaperto** (`rs_guardResume`, `rs_guardFree`): menos de 400 ms depois de uma guarda vazia, o tempo continua de onde parou, sem perfeito. Quem defendeu golpe de sabre no perfeito ou no normal reaperta livre. Ruim, tiro e chute segurado não liberam. Golpear zera o tempo antigo, para o swingblock não nascer ruim.
- **Guarda pesada só com a tecla de andar** (`rs_heavyStill` 0). Parado mantém só a recuperação x1,5. Vale também para tiros.
- **Finta** (`rs_feintLimit` 85, no lugar de `rs_feintWindow`; era 60 nos dois primeiros pacotes de teste e o Bruno achou curto): até 85% do tempo até a lâmina chegar. Os tempos eram palpite; agora vêm das animações reais, conferidos no motor (inteiro / encadeado, ms): Rápido 435 / 115, Médio 405 / 155, Forte 895 / 225, Desann 625 / 205, Tavion 255 / 155, dois sabres 485 / 180, bastão 475 / 175. Limites: 369 / 97, 344 / 131, 760 / 191, 531 / 174, 216 / 131, 412 / 153, 403 / 148. Na transição entre golpes encadeados, sempre. Custa 4, 8, 12... e pode quebrar a Postura de quem finta.
- **Golpe depois da finta** até 1 s, se defendido: +5 (`rs_feintBonus`).
- **Direção repetida**: 15, 12, 9, 6; pesada 7, 6, 4, 3; ruim 40, 32, 24, 16. O perfeito não muda. Golpe no vazio também conta.
- **Chute** (`+rs_kick`, botão 15, o último; `RS_KickHit`): tabela no LEIAME. O dano continua 2 a 3. `rs_kickStep` 110: um passo enquanto a perna sobe, porque o pé do JKA alcança menos que o sabre e quem leva o perfeito continua andando. No motor, depois do perfeito: 6 de 6 em quem ficou parado a 60 unidades (de 20 para 35 de Postura) e, com bots lutando, 17 de 22 (com o passo 80, 8 de 19). O golpe de quem se levanta rolando para a frente ou para trás, que no JKA também é um chute, não soma Postura nem gasta a espera.
- **Rolar aos 400 ms** (350 no primeiro teste; o Bruno achou rápido) só para quem caiu por chute, com diagonais (`RS_KickRollReady`). No motor, rolando de lado, os cinco estilos de um sabre erraram o golpe emendado no chute, medido com 350. `rs_rulesSaved` passou a aceitar 132.1, para trocar o 350 salvo pelo primeiro pacote de teste.
- **Golpe em quem está caído** (`LS_STABDOWN`): sem +20 nem abertura. Segurar frente e ataque durante o chute agora o solta (antes a direção se perdia no quadro em que o chute acabava e saía um golpe comum).
- **Arremesso do bastão** (`rs_throwOneBlade`): só a lâmina 0 causa dano no voo. No motor, somando seis distâncias, de 163 a 328 unidades: bastão 229, sabre comum 239, bastão com as duas 354; parado a 220, 59 a 75 contra 54 do sabre e 85 a 137 com as duas.
- **Recuperação**: espera 3 s (era 2) e cai 3 por segundo, como antes (os primeiros pacotes de teste usavam 2). Hardcore 3,5 s e 1. Valores antigos salvos trocados uma vez, com o par do Hardcore antigo.
- **A quebra não zera mais a barra** (`rs_breakPosture` 100; 0 = zera, a regra do Sekiro usada desde a 0.3.0, mantida no Treino). `rs_breakDelay` 1 s depois do fim da quebra ela começa a cair, `rs_breakDecay` 15 por segundo até esvaziar, sempre: com `rs_breakDecayFull`, vida baixa e corrida não a atrasam (a 34 de vida e correndo, 8 viravam 2). Golpear deixa pela metade (`rs_breakDecaySwing`), e ter o golpe defendido trava a barra como ser atacado (`rs_breakBlocked`): atacar logo depois da quebra é um risco (regra do Bruno). Ser atacado nessa fase (`RS_NoteAttacked`: golpe defendido ou no corpo, tiro, chute, Força) ou ganhar Postura trava a barra no valor em que está por `rs_postureDelay`; depois a queda rápida continua. Como com a barra cheia qualquer ganho quebra de novo, o perfeito, em golpe ou tiro, não quebra mais quem o faz (`rs_pbSafe`). Bots recuam com a Postura alta por 6 s, lutam 6 s e recuam de novo, em vez de só fugir.
- **Quebra de 1,5 s** (`rs_breakTime`, era 3 s): é o tempo que o Bruno testou e aprovou.
- **Regras salvas pela 0.3.x**: o `openjk.cfg` do Bruno ainda tinha os padrões de 17/12 (arco 180, queda 10 depois de 1 s, guarda 200%, corte 50%, quebra 1,5 s, `rs_botSkill` 2, que deixava todo bot como Cavaleiro). Quem tem arco 180 e guarda 200% juntos passa uma vez para os padrões de hoje. `RS_Init` agora lista no console as regras fora do padrão.
- **Só o que a pessoa mudou é salvo** (`rs_saved.h`): regras e opções usam `CVAR_NODEFAULT`, que o OpenJK e o EternalJK já têm. Um padrão novo chega a todos sem tabela nem troca manual. Configurações de antes, com tudo salvo, são limpas uma vez (`rs_old_defaults.h` é a foto dos padrões daquele momento e não se atualiza). O ui registra as regras, para o F7 no menu principal ter os valores.
- **Regras de outro servidor**: ao entrar, o motor grava as regras dele por cima das nossas, e elas ficavam salvas. As nossas ficam em `rs_mine1..3` e voltam na saída.
- **De qual pacote são os arquivos**: o `build.sh` grava o commit nos módulos e no pk3; aparece ao lado da versão no menu, com aviso se forem de pacotes diferentes.
- **Bots**: variam a direção (50 / 85 / 100%), limitam fintas pela Postura, fintam de isca, reapertam livre depois de defender e, do Cavaleiro em diante, escolhem entre golpe e chute. Na guarda contra tiros, soltam a tecla os 400 ms da trava para renovar. Rolam de lado ou para trás.
- **Relâmpago na guarda** (`RS_GuardStopsLightning`, `rs_lightningBlock` 3, `rs_lightningForce` 10; pedido do Bruno, como no MB2): de frente, com a guarda erguida ou no swingblock e Defesa de sabre 3, sem dano nem choque, e sem mexer na Postura. Gasta 10 de Força por segundo e segura a recuperação dela; sem Força, passa. Quem usa Absorver não paga. Conta como ser atacado (trava a queda rápida depois da quebra). No motor, 2,2 s de Relâmpago 3: sem guarda 64 de dano, com Defesa 3 nenhum, com Defesa 2 ou de costas o mesmo de sem guarda. Bots com Defesa 3 erguem a guarda; os outros saem da frente.
- **Câmera girando** nos presets Ombro e Cinemática (relato do Dixxxie): o JKA somava o deslocamento do ombro na posição que a suavização usa no quadro seguinte. A 125 fps, com a câmera suave, a vista desviava até 157 graus; agora até 35, só o atraso da suavização, e volta. Padrão e Duelo não mudaram.
- **Bots presos na parede** (relato do Dixxxie; `RS_AIBackOff`): recuando, olham o espaço atrás e contornam (45 ou 90 graus); sem saída, desistem de recuar e lutam. No motor, 6 bots por 4,5 min: andando contra a parede em 25% do tempo de recuo antes, 2,4% agora.
- **FPS com muitos bots** (relato do Dixxxie): medido na mesma demo de 20 bots, 122 para 136 fps. Corpos já parados não são mais calculados (cada um custava dezenas de colisões por quadro) e, a mais de 1500 unidades, fica a animação de morte do JKA; a previsão nem testa quem está fora do caminho (2427 para 35 testes por quadro); só os 8 sabres mais próximos iluminam o cenário (`rs_saberLights`, em Efeitos). O resto da queda é do jogo original: sem mortes, ele custa quase o mesmo que o mod com 20 bots.
- Menu: aba Combate, linha Chute em Teclas (sugestão: X), aviso único para quem não tem a tecla. "Usar teclas recomendadas" só usa o X se ele estiver livre. `/rs_menu feel` e `/rs_menu arena` abrem direto na aba.
- Testes: rede, tempos, reaperto, custo da finta, direção, tabela do chute, rolamento e bots.

## 1.3.1 — 26/12/2026
Peso da guarda, tiros para a mira, Arena e Perfil. Tudo em game, cgame e ui, sem mexer no motor.

- **Tiro no perfeito vai para a mira** (`RS_ShotReturned`, `rs_gunPerfectAim` 1; regra do Bruno): Defesa 3, todos; Defesa 1 e 2, um por guarda (`rs.shotAimed` guarda a hora em que a guarda subiu). Na Defesa 1, esse tiro volta em vez de sumir. Continua +50% de dano. O alvo é o ponto da mira, do olho pelo `viewangles`. Bots e NPCs erram 7 / 4 / 2 / 0,8 graus do Aprendiz ao Grão-Mestre. Fora da janela, igual ao JKA.
- No motor, 32 tiros de E-11 na guarda: Defesa 1, 1 devolvido e na mira; Defesa 2, 32 devolvidos e 1 na mira; Defesa 3, os 32 na mira e acertando a cabeça do atirador.
- **Quebra empurra para o lado do golpe** (`RS_BreakPush`, `rs_breakPush` 200): da esquerda joga para a direita; de cima, para trás; cerca de 45 unidades, sem derrubar de beirada. O lado vem do desenho do golpe (`RS_SwingSide`), não da lâmina no contato: medido no motor, no começo do corte ela ainda desce para o lado de onde vai sair, e o empurrão saía ao contrário.
- **Fuga** (`RS_BreakCanMove`): 600 ms depois da quebra (`rs_breakMove`) dá para andar a 70% (`rs_breakMoveSpeed`), com os braços ainda abertos, sem pular, atacar, bloquear ou usar a Força. Bots do Cavaleiro em diante fogem.
- **Peso da guarda** (`cg_resolve_feel.c`, `rs_shake` 1): a câmera treme a cada defesa, mais com a Postura, com um salto depois de 80; maior no perfeito e na quebra. Só o desenho: a mira não sai do lugar.
- **Postura crítica** (80+): zumbido instável e batida grave que acelera (`rs_critSound`), barra tremendo (`rs_critBar`).
- **Perfeito**: anel que se fecha nos 0,6 s do contra-ataque (`rs_perfectRing`), lâmina branca (`rs_perfectBlade`), tom que sobe a cada um seguido (`rs_perfectTone`). Sons feitos por `gen_sounds.py`.
- **Arena** (`rs_dim.c`, `/rs_dim [arena|principal] [bots]`): segunda camada do mapa para quem quiser, em FFA e Team FFA. Usa o filtro dos duelos, e a busca de quem está por perto (`EntitiesInBox`: Força, explosões) também passa a respeitar a dimensão de quem age. Quem está nela vai na configstring 33, e o cliente filtra a foto do mundo. 5 s sem lutar com pessoa (`rs_arenaCalm`), 3 s entre trocas. Os bots só trocam quando alguém os leva (`rs_arenaBots` 1) e já chegam atrás da pessoa mais perto; os que ficam largam quem saiu. O primeiro teste do Bruno mostrou que segui-lo sozinhos (hoje, `rs_arenaBots` 2) fazia a Arena parecer igual à Principal para quem joga só com bots. Duelo começado na Arena volta para ela. NPCs ficam na Principal.
- **Perfil** (`cg_resolve_profile.c`, `ui_resolve.c`): 4ª aba em Personagem, no menu e no jogo, com filtro Tudo / Pessoas / Bots (com NPCs) e Zerar números com confirmação. Kills e Duelos vencidos no menu principal, ao lado do cartão do jogador, que abre o Perfil. Tudo na cvar `rs_profile`, só no computador do jogador. Os perfeitos contam golpes de sabre, não tiros: uma rajada valeria dezenas.
- **F7**: abas Guarda e Postura e Arena. Tecla própria para `rs_dim`.
- Menus grandes: o atraso de entrada dos itens parava só no último (até 2 s na aba Tela do F7); agora para no 30º.
- **Letras borradas e esticadas** (relato de Dixxxie no JKHub, em 1600x900): o OpenJK escolhe o tamanho da letra com `vidHeight / 480` em inteiros (900/480 = 1), então abaixo de 960 linhas usava a letra de 480 e esticava 1,9x; em 1080p, 1,12x. O EternalJK nem tem essa escolha: esticava em qualquer tela. Agora o mod registra cada tamanho como fonte e escolhe (`ui/rs_fontpick.h`), igual nos três motores. O motor falso dos testes fazia a conta certa e escondia o defeito: agora faz a do OpenJK, e `run_tests` acusa letra esticada em qualquer menu em 1600x900, 1366x768, 1280x720 e 2560x1440.
- **JoF, primeira abertura com letras estreitas**: o cliente dele limpa o aviso de mudança de `cl_ratioFix` antes do renderizador ver. O Resolve.exe passa `cl_ratioFix 0`; aberto sem ele, o ui reinicia o vídeo uma vez.
- **Screenshot com menu aberto** (mesmo relato): o motor entrega a tecla ao menu e não roda o que está ligado a ela. `UI_RsScreenshotKey` roda, menos ao digitar num campo. Linha própria em Teclas.
- **Tela cheia sem borda** em Configurações > Tela (`ui_rsDisplay`), com resoluções atuais (`ui_rsRes`, por `r_mode -1`). A opção 1280 x 720 usava `r_mode 13`, que não existe, e caía em 800x600.
- Enter e setas mudam a opção com foco sem o mouse por cima.
- **Saber & Blaster Pistol, alternativo é só a mira** (`RS_PistolCmd`; achado pelo Bruno): atacar e segurar o alternativo com o ataque ainda apertado soltava o especial do Tavion ou do Desann, e a pistola não subia. Agora o alternativo nunca chega ao sabre neste estilo. O golpe em curso acaba, a pistola sobe e o ataque seguro atira. No estilo, o especial dos dois botões só sai em duelo privado, onde a pistola fica guardada (decisão do Bruno); em Desann + 1 e Tavion + 1 vale sempre.
- **Pistola do estilo 30% mais rápida que a comum** (era 20%; pedido do Bruno): `rs_pistolRate` 130 (um tiro a cada 615 ms) e `rs_pistolSpeed` 130 (2080 unidades/s). Quem tem o 120 antigo salvo passa para 130 uma vez só (`RS_UpdateSavedRules`, `rs_rulesSaved`); outro valor fica.
- **Pose do gancho** (`RS_GrappleFly`, `RS_FLAG2_HOOKFLY`): o JKA só escolhe a pose de ar quando o personagem sai do chão pulando; puxado pelo gancho, as pernas ficavam como estavam ou encolhidas. Agora é a pose de voo (`BOTH_FORCEINAIR1`) puxado e depois de solto, até pousar, mesmo raspando no chão no caminho. Golpe, guarda e mira no ar ficam com o tronco.
- **Travamento com screenshot no Perfil e Alt+Tab** (uma vez, com o Bruno): não reproduzido. Motor, renderizador e módulos com AddressSanitizer, no menu e em partida: Perfil aberto, screenshot, minimizar e voltar várias vezes, 42 trocas de personagem e `vid_restart`, sem nenhum erro de memória.
- Testes: `rs_dim_test`, `rs_dim_cg_test`, `rs_hit_test`, `rs_pmove_test` e `rs_hud_test` ampliados. No motor: Arena com bot (OpenJK) e com duas pessoas (OpenJK e EternalJK).

## 1.3.0 — 24/12/2026
Duelos privados isolados, em dimensão própria. Tudo em game, cgame e ui, sem mexer no motor.

- **Dimensões** (`rs_dim.c`, `rs_duelIsolate` 1): cada dupla numa camada do mesmo mapa; vários duelos ao mesmo tempo. O `trap->Trace` do jogo passa por um filtro: roda o traço do motor e, só se há duelo e ele bateu em alguém de outra camada, refaz com essa entidade sem conteúdo. Sem duelo, custo zero. Portas e elevadores continuam de todos. Dano entre camadas barrado no `G_Damage`; aparada automática e bots ignoram quem está em outra.
- **Etiqueta de dono** em tiros, sons, efeitos e corpos: 6 bits nos campos user* do entityState, que a rede já manda.
- **Cliente** (`cg_resolve_duel.c`): um filtro só, na foto do mundo que chega do servidor. No duelo, some o que não é da dupla nem do mapa. De fora, os duelistas ficam sem corpo sólido (a previsão também atravessa).
- **`rs_duelView`**: 0 aparecem (sem o escuro e a bolha azul do JKA), 1 translúcidos (`gfx/rs/ghost`), 2 escondidos com os sons. Espectador sempre vê.
- **5 s sem lutar** (`rs_duelCalm`) para desafiar ou aceitar; conta golpe, bloqueio e clash. Aviso com o tempo que falta.
- **Fim**: vencedor com vida cheia (JKA), Força cheia, Postura zerada e o escudo de antes; cancelado devolve vida e escudo. Quem volta em cima de alguém o atravessa até se separar. A luta do duelo não conta para os 5 s.
- **Bots aceitam** o desafio 0,7 s depois (`rs_duelBots` 1). Os 5 s não valem para desafiar o bot com quem você está lutando; lutando com outra pessoa, valem.
- **Avisos** de troca de dimensão com a explicação, placar por adversário (enquanto os dois estão no servidor). O resultado aparece no meio da tela só para a dupla; para os outros, uma linha no console.
- **Mensagens automáticas**: `/rs_msg entrar|duelo|vencer|perder <texto>` ou F7 > Duelos; `{nome}` ou `{name}`; `rs_msgDuelTo` 1 manda só ao adversário. Não saem ao assistir demos.
- **Corrigido** (do JKA): duelista que virava espectador podia deixar o outro preso no duelo.
- **Brilho dos duelistas** opcional para quem está no duelo: `rs_duelGlow` 1/0, F7 > Duelos (pedido do Bruno).
- **Preparação do duelo** (`RS_DuelPrepare`): um golpe começado antes de aceitar podia acertar na contagem. Agora os dois largam o que faziam (golpe, guarda, quebra, Postura), a contagem é de 2 s para ambos, o pmove ignora ataque, bloqueio, Força e gancho, e `G_Damage`, `RS_SaberHit` e os chutes não contam até ela acabar.
- **Contra-ataque depois do perfeito** (`RS_OffBalance`, `rs_pbOpen` 1): quem levava o perfeito podia apertar o bloqueio com o braço ainda jogado para trás e defender. Agora a guarda não sobe nessa hora. O aperto segurado vale quando o braço volta, sem direito a perfeito. O primeiro golpe que entra encerra a abertura em 300 ms. Bots seguem a mesma regra.
- **Gancho** (`rs_grapple.c`, `bg_grapple.c`, `cg_resolve_grapple.c`; ideia do EternalJK, código próprio): `+rs_grapple` (botão 14, G nas teclas recomendadas) lança na mira, prende em parede ou jogador e puxa a 1100 u/s, freando no fim. Soltar mantém o embalo; pular dá um impulso; atacar, bloquear ou apanhar solta. Preso em jogador, solta a 110 unidades, devagar. Só 3 s depois de lutar (`rs_grappleCalm`), fora de duelos (`rs_grapple` 2 libera) e sem a bandeira. Pousar depois dele não machuca. Bots não usam.
- **Bloqueio que não custava Postura** (achado pelo Bruno). Causas, todas corrigidas:
  - um golpe que encostava mais tarde que o anterior era tomado pelo mesmo golpe e saía de graça (`blockedSwing` comparava só o tempo de golpe). Agora cada golpe é reconhecido pela hora em que começou (`rsContact`, `RS_FindContact`) e conta uma vez;
  - o JKA fatia o golpe em pedaços, e os que valiam 1 de dano eram tratados como toque parado. Agora vale ser um golpe, não o dano;
  - a espera de 300 ms depois de um bloqueio ou choque valia também para o golpe seguinte;
  - a caixa de colisão do sabre de quem defende, bem maior que a lâmina, engolia o golpe que ia no corpo; e a lâmina que entrava na caixa de quem está na guarda sem tocar o modelo não contava;
  - com a lâmina parada dentro da guarda num quadro do servidor, o dano do JKA dá 0 e o golpe sumia;
  - um golpe rápido que passava rente à guarda entre dois quadros do servidor não era visto (`RS_GuardSweep` mede o caminho da lâmina);
  - a lâmina voltando de um golpe mostrava uma aparada que não existiu.
- Contagem no motor, guarda segura contra golpes seguidos: antes 3 de 26 (golpes soltos) e 6 de 75 (combo); agora todos, no Rápido, Médio, Forte, Desann, dois sabres e bastão, a 20 e 40 quadros de servidor (`tests/resolve/engine/dueld.sh`).
- **A guarda segue o golpe de verdade** (`RS_AutoParry`): lia o comprimento da lâmina que só o cliente preenche, sempre 0 no servidor, e nunca funcionou. Agora apara antes do contato, e só se o golpe alcança.
- **Golpe inteiro**: contra-ataque +25%, decisivo +50% e a parte que passa no bloqueio ruim valiam só para o primeiro pedaço do golpe; agora valem até ele acabar, sem perder frações. Um golpe que já entrou não vira perfeito se a guarda subir no meio dele.
- **Sabre arremessado** segue o tempo de guarda e custa Postura (`RS_ThrownHit`). Segurar o ataque na guarda não deixa mais os tiros passarem. O perfeito custa 3 também na guarda pesada (era arredondado para 1).
- **Abertura do perfeito igual para todos** (`rs_pbOpenTime` 1200; notado pelo Bruno com dois sabres). O tempo vinha da animação BOTH_V* mais `rs_pbStagger`: com um sabre, de 600 a 1500 ms conforme a direção do golpe; com dois, sempre 850 ms; com bastão, 900 a 1000 ms. Medido no motor: antes 1200 (um) e 850 (dois), agora 1200 nos três. No cgame (`CG_RsOpenAnimFrame`), a pose aberta (primeiros 15% da animação) é segurada e a volta termina junto com o tempo; esticada por igual, a pessoa parecia pronta em ~0,5 s (visto no vídeo do Bruno, 22:08). 0 = como antes.
- A defesa em si é igual: 26 golpes na guarda, 26 defendidos com um e com dois sabres; sem guarda, 24 e 26 entraram.
- **Defender tiros custa Postura** (`RS_ShotBlocked`, `rs_shotPosture` 20; pedido do Bruno): 20% do dano no bloqueio normal (E-11 4, pistola 2, Repeater 3; um golpe custa 15). No ruim ×40/15 (E-11 11), na guarda pesada metade, no perfeito 1. Os tiros de 1 segundo, somados, nunca passam de um golpe defendido do mesmo jeito (15 no normal, 40 no ruim). Vale para projéteis e para o Disruptor. Sem guarda, a lâmina que rebate um tiro no meio do golpe não paga. Conta como luta para os 5 s do duelo e os 3 s do gancho.
- No motor, parado na guarda contra o E-11 sem soltar: quebra em ~8 s.
- **Bots e NPCs com sabre defendem tiros** (`RS_AIShots` em rs_bot.c, `rs_botShots`; pedido do Bruno). Limites de Postura para parar / voltar: Cavaleiro 75% / 55%, Mestre 60% / 35%, Grão-Mestre 50% / 20%; o Aprendiz não controla e quebra. Do Cavaleiro em diante nunca defende o tiro que quebraria. Cavaleiro renova a guarda 0,4 s depois do vermelho; Mestre e Grão-Mestre, antes, num intervalo entre tiros. Em descanso, sai da linha do tiro (40 / 75 / 95%). Perfeito de propósito nos tiros espaçados (10 / 45 / 75%). Golpe de sabre vem primeiro; colado no atirador, ataca. Contra o Disruptor na mira, só Mestre+ com Defesa de sabre 3. Não aparam foguete, granada, mina, DEMP2.
- Simulação de 60 s de E-11 (169 tiros): quebras 7 / 0 / 0 / 0, Postura máxima 100 / 79 / 61 / 51, tiros levados 73 / 63 / 20 / 3 (Aprendiz a Grão-Mestre). No motor (OpenJK), 20 s por nível: quebras 1 / 0 / 0 / 0, acertos 8 / 8 / 5 / 3.
- **Saber & Blaster Pistol 20% mais rápido** (pedido do Bruno): `rs_pistolRate` 120 (um tiro a cada 667 ms, eram 800) e `rs_pistolSpeed` 120 (1920 unidades/s, eram 1600). Só neste estilo; dano igual.
- `/rs_menu duel` e `/rs_menu pistol` abrem direto nessas abas.
- Testes: `rs_grapple_test` (novo), preparação e desequilíbrio no `rs_pmove_test`, `rs_hit_test` e `rs_dim_test`; `rs_dim_test` (55) e `rs_dim_cg_test` (17). No motor: 3 jogadores (OpenJK, EternalJK e JoF) na mesma partida, um deles dentro dos duelistas.

## 1.2.2 — 24/12/2026
Estilo novo, Saber & Blaster Pistol: sabre na mão direita e pistola na esquerda, com os golpes do Tavion ou do Desann. Tudo em game, cgame e ui, sem mexer no motor.

- **Regra** (`RS_PistolCmd` e `RS_PistolWeapon`, `rs_pistolRule` 1): alternativo seguro puxa a pistola (150 ms) e mira; ataque atira no `fireTime` da pistola. O bloqueio desfaz a mira no mesmo quadro, com a janela do perfeito inteira. No meio do golpe a pistola espera. Soltar a mira com o ataque apertado não vira golpe até soltar. Ataque e alternativo juntos (até 60 ms) ainda são o especial do estilo. Nesta forma o sabre não é arremessado. Fora: duelo privado, Siege, Jedi Master e bots.
- **Tiro** (`RS_FirePistol`): sai do servidor, à esquerda dos olhos (12 para a frente, 8 à esquerda, 10 abaixo), pela mesma função da pistola do JKA; dispersão da 1.2.0 no ar ou correndo. A mira na tela é desenhada onde a linha do tiro bate.
- **Braço alinhado ao tiro** (`cg_resolve_pistol.c`): a pose do jogo é congelada, e o antebraço e o ombro esquerdos são calculados a cada quadro para o cano ficar em cima da linha do tiro, no ângulo do olhar. O pulso dobra só 8 graus; a pegada é a da pistola do jogo. No motor: 0,00 unidade de erro parado e agachado, de -88 a +88 graus. Andando e olhando quase reto para baixo o braço não alcança (1 a 4 unidades).
- **Poses** (`rs_pistolPose`): 1 = `BOTH_FORCELIGHTNING_HOLD`, sabre recolhido; 2 = `BOTH_ENGAGETAUNT`, sabre ao lado. Todos veem a escolhida.
- **Câmera** (`rs_pistolCam`): ombro esquerdo (0) ou direito (1) enquanto mira com a pistola.
- **Coldre** na coxa esquerda; o cabo do sabre passa para o lado direito nesta forma.
- **HUD**: mira da pistola e o nome "DL-44" ao mirar; "Saber & Blaster Pistol" no nome do estilo.
- **Estilo próprio** (`rs_styleMain` 6 e `rs_pistolStyle` 4/5; pedido do Bruno): quarta opção dos estilos de luta em Personagem > Sabre. Conjunto de um estilo só: a tecla de estilo não troca. Desann + 1 e Tavion + 1 continuam arremessando o sabre. Com `rs_pistolRule 0` ou em Jedi Master, vale como o mesmo estilo e mais um.
- **Menu**: aba Saber & Blaster Pistol no F7, com a pose e a câmera.
- **Corrigido**: em quadros longos ou com `pmove_fixed`, o motor divide o comando em partes, e as regras do mod liam na segunda parte os botões que já tinham tirado na primeira. Agora cada parte recebe o comando original.
- `rs_pistolDebug` 1 mostra a distância do cano à linha do tiro; 2 desenha você como os outros veem.
- Testes novos no `rs_pmove_test`.

## 1.2.1 — 24/12/2026
Correção das grades de imagens dos menus (miras, personagens, cores e partes do corpo). Só o módulo ui muda.

- **Mouse e desenho em desacordo** (achado pelo Bruno na aba Mira): o desenho contava as colunas pela largura toda, e o mouse (código do jogo base) descontava 16 unidades da barra de rolagem. Com uma coluna de diferença, a partir da segunda linha acendia e era escolhida a imagem errada. Agora desenho, mouse, teclado e rolagem usam a mesma função (`RS_Grid`, ui_rs.c).
- **Espaço vazio** depois da última imagem escolhia um item; agora não escolhe nada. **Cantos da direita** valiam como "página" mesmo sem barra; agora só a faixa da barra, quando ela existe.
- **Rolagem** por linha inteira; setas nos quatro sentidos; barra horizontal embaixo nas partes do corpo (antes era desenhada à direita).
- **Teste** (`RS_GRID` no rs_ui_preview, dentro do run_tests): varre as listas com o mouse em 5 telas e compara a imagem sob o cursor com a que acende e com a que o clique escolhe. O código da 1.2.0 falha nele.

## 1.2.0 — 23/12/2026
Armas de fogo com mira, soco e chute, tiro devolvido mais forte, coldre automático e HUD de armas. Tudo em game, cgame e ui, sem mexer no motor.

- **Mira** (`RS_GunCmd`, `rs_gunAim` 1): bloqueio seguro com arma de fogo = mira. Ataque atira, alternativo é o tiro especial. Sem mirar, os dois saem do comando antes do tiro e viram soco (`EV_RS_BASH`, o mesmo dano e ritmo das mãos livres) e chute (o do bastão, `PM_RsKick`, agora uma função só). Soltar a mira com o gatilho apertado não vira soco até soltar. Tiro carregado mantém a mira até sair. A luneta do Disruptor fecha com a mira. Fora da regra: granadas, minas, bastão elétrico, armas fixas, veículos e NPCs. Bots apertam a mira sozinhos ao atirar.
- **Mirar freia** (`rs_gunWalk` 1, decisão do Bruno depois da primeira entrega): correndo no chão, o movimento cai para o de andar, na mesma função da guarda do sabre (`RS_WalkCmd`). No ar não. 0 = pode correr mirando.
- **Pose**: sem mirar, a arma fica baixa (`TORSO_WEAPONIDLE2/3`); mirando, a pose de pronto do JKA.
- **Dispersão** (`rs_gunRunSpread` 3 graus): só correndo ou no ar, espalhada por igual no círculo. Parado ou andando (menos de 150 de velocidade), o tiro do JKA.
- **Tiro devolvido no perfeito** (`rs_gunPerfectMult` 150, `rs_gunPerfectMax` 300): guarda na janela do perfeito, sem anti-spam. Vale para o dano direto e o da explosão. Etiqueta PERFEITO, som e flash. Devolver e a direção continuam só da Defesa de sabre.
- **Zoom** (`rs_gunZoom` 0.8), com a sensibilidade e o céu acompanhando. **Câmera no ombro** (`rs_aimCam`): perto e à direita (à esquerda para quem usa `cg_thirdPersonHorzOffset` positivo). Aplicada depois da suavização: o deslocamento do JKA entra nela e vira a vista.
- **Mira por arma** (`rs_aimReticle`): oito desenhos, com o tamanho real da dispersão e o arco da carga (pistola, balestra, DEMP 2). O ponto fica a 35% com a arma baixa (`rs_aimDim`).
- **Coldre automático** (`rs_gunHolster` 8 s, só desenho, para todos os jogadores): pistola na coxa direita (atrás da cintura com dois sabres), as outras nas costas, por cima do bastão. Mirar traz de volta no mesmo quadro. Soco e chute saem de mãos livres. Em primeira pessoa a arma sai da tela, e o soco é uma coronhada.
- **HUD**: nome da arma, contagem, barra em 10 segmentos, aviso em vermelho e "sem carga para o especial". Tira de troca de armas, poderes e itens (`rs_hudSelect`; 0 = a do JKA).
- **Menu**: aba Armas de fogo no F7 (`/rs_menu guns`).
- Segurar a guarda ou a mira não deixa mais a animação de espera começar.
- **Mira no ponto do tiro** (teste do Bruno: com `cg_dynamicCrosshair 0` e a câmera no ombro, a mira ficava fora do tiro): mirando, a mira é desenhada onde a linha do tiro bate (`CG_RsGunPath`, a conta do `CalcMuzzlePoint` do servidor), fixa ou não. A câmera desliza em 0,3 s, desce para perto da linha do tiro e aponta para ela (`CG_RsAimView`), com o ponto no centro a 700 unidades. No motor: erro de ~1 unidade, de 75 a 1128 de distância.
- **Photo mode, pausa de verdade** (`cg_resolve_clock.c`): o `cl_freezeDemo` só segurava a imagem; o relógio do motor corria e a demo saltava ao sair. Agora o relógio também para (`timescale 0` com `fixedtime` +1/-1; dívida descontada na volta). No EternalJK e no JoF, onde o `cl_freezeDemo` não existe, a pausa é `cl_paused`. P toca e pausa, "." anda um quadro do vídeo (Shift dez), Z e X de 1/8 a 4x.
- **Photo mode, voltar quadro a quadro** (`cg_resolve_rewind.c`, pedido do Bruno): "," volta um quadro (Shift dez) e o painel volta 5 s, na hora. O cgame guarda os snapshots da demo (160 MB, alguns minutos) e, para voltar, recomeça de um pouco antes e corre até o instante sem desenhar nem tocar som (~2 ms). O motor fica parado no ponto mais avançado; tocar, gravar e sair do Photo mode funcionam no passado. Antes do que está na memória, a demo recomeça e corre até lá. Quadros de mais de 8 ms andam em passos curtos, para os golpes começarem na hora certa no vídeo.
- **Queda ao parar o vídeo no Windows** (teste do Bruno): o motor atende cada captura só no desenho do quadro seguinte, e o `stopvideo` apagava a memória dela antes. Agora o gravador para de pedir quadros (`cl_aviFrameRate .1e4`: 0 como inteiro, 1000 para o som), espera um quadro e só então fecha. Reproduzido e conferido no OpenJK de Windows do Bruno, pelo Wine.
- **Queda alguns segundos depois do vídeo pronto** (teste do Bruno): gravando, o relógio do som do motor anda pelos quadros do vídeo; ao fechar, volta de uma vez para o da placa. Os sons começados no vídeo ficavam com o início no futuro, e o motor lia a memória de antes deles (até ~470 KB) até alcançá-los. Agora cada trecho fecha com `stopvideo` e `soundstop`, e a música recomeça quatro quadros depois. Reproduzido no OpenJK de Windows do Bruno, pelo Wine, com sons de teste; corrigido, não cai mais.
- **Menu Demos vazio**: a tela refeita na 0.7.0 não rodava o `uiScript LoadDemos` do original. O `ui_check.py` agora compara o que cada menu original prepara ao abrir.
- **Photo mode, vídeo** (`cg_resolve_avi.c`): V grava do quadro na tela, P pausa e continua, V ou Esc termina. O gravador do motor não pausa: cada trecho é um arquivo, e no fim viram um AVI só, com som; contra bots, os quadros JPG também viram AVI. Câmera livre com `rs_photoSmooth` ou caminho. Defeito corrigido: cada letra chega como tecla e como caractere, e o "v" digitado parava a gravação que a tecla V começava (os AVIs vazios de 334 bytes).
- **/rs_demo** e o menu Demos guardam o nome da demo para o "," (o OpenJK perde o nome).
- Testes novos no `rs_pmove_test`, `rs_hit_test` e `rs_holster_test`; partidas nos três motores com armas de teste (os modelos do jogo não cabem na transferência).

## 1.1.1 — 23/12/2026
Chute com as mãos livres, escolha de mira, flash do perfeito em três modos e todo personagem instalado na lista.

- **Chute** (`RS_FistsKick`, `rs_fistsKick` 1): com o sabre guardado, o ataque comum é soco e o alternativo é chute, para o lado em que o jogador anda (parado, para a frente) e também no ar. É o chute do bastão do JKA: 10 a 15 de dano e empurrão; a guarda e o swingblock seguram, e só derruba quem está exposto. Agachado, rolando, no Siege e em veículo não sai. 0 = soco nos dois, como no JKA.
- **Lista de personagens** (`ui_rs_models.c`): o motor só lista uma pasta de pk3 que tenha entrada própria no zip, e o `zz_serath.pk3` (como muitos outros) não tem. O menu agora acha também as pastas pelo `model.glm` ("/model.glm" como extensão no FS_GetFileList); essas vêm primeiro. A lista passou de 2048 para 65536 letras. Personagem sem ícone ganha silhueta e nome (só esqueleto `_humanoid`, fora as criaturas e NPCs do jogo). Variações com ícone entram, red e blue só nas equipes. O escolhido é achado pela cvar `model`, não pela posição guardada em `ui_selectedModelIndex`, que trocava o personagem quando a lista mudava. "Personagem próprio" usa a mesma busca de pastas.
- **Mira** (`ui_rs_crosshair.c`, `cg_resolve_crosshair.c`, F7 > Mira, `/rs_menu crosshair`): grade com as do jogo (`cg_drawCrosshair` 1 a 9), `gfx/2d/crosshair` com letras a mais (MB2 e outros), 16 do Resolve e tudo que estiver em `gfx/crosshairs`. `rs_crosshair`, `rs_crosshairColor` (0 alvo, 1 minha, 2 minha + alvo), `rs_crosshairR/G/B`, `rs_crosshairAlpha`, `rs_crosshairAttack`. Sem esticar em tela larga. Imagem que não carrega avisa no console.
- **Flash do perfeito** (`rs_hudFlash`): 0 desligado, 1 borda da tela (padrão), 2 anel que abre a partir da mira. Vale também, em vermelho, para a postura quebrada.
- Testes novos: `rs_models_test`, `rs_crosshair_test`, chute no `rs_pmove_test` e o flash na mira no `rs_hud_test`.

## 1.1.0 — 23/12/2026
Desann e Tavion para todos, combos com limite, sabre guardado à mostra e o mesmo mod no OpenJK e no EternalJK. Tudo em game, cgame, ui e no lançador, sem mexer no motor.

- **OpenJK e EternalJK** (`ui_rs_engine.c`, `cg_resolve_engine.c`): o EternalJK do Jedi of Freedom (JoF) tem funções novas no meio da tabela que o motor entrega ao menu, e a 1.0.4 caía nele ao abrir. O mod agora descobre a tabela na hora (chama a posição de `Key_GetCatcher` com os argumentos de `Key_GetBindingBuf` e vê se o texto muda), sem depender de nome ou versão do motor, e monta uma cópia na ordem certa. No cgame, `GetRadialMenuState` e o texto com fração. As funções a mais que os EternalJK chamam sem conferir existem (`CvarHelp` mostra a descrição das `rs_*` no console; `LastWhisperer`). A previsão usa `cl_commandsize` quando o motor guarda mais de 64 comandos. `cl_ratioFix` desligado no mod, para as letras não saírem estreitas.
- **Resolve.exe** abre o OpenJK ou o EternalJK (64 bits). Com os dois na pasta, pergunta uma vez e guarda em `resolve\resolve_motor.txt`; Shift ao abrir pergunta de novo; `-openjk` e `-eternaljk` escolhem direto. No EternalJK passa `+set fs_globalcfg 0`, sem o que ele ignora a pasta do mod.
- **Estilos** (`rs_styles.c`, `rs_allStyles` 1): com um sabre, cada jogador escolhe em Personagem > Sabre o conjunto clássico (Rápido, Médio, Forte), Desann + 1 ou Tavion + 1. A tecla de estilo passa só pelo conjunto. A escolha vai no userinfo (`rs_styleMain`, `rs_stylePair`), vale na hora e não depende do nível de Ataque de sabre. `/rs_style <nome>` vai direto a um estilo do conjunto. Tavion ganhou a investida abaixada do Rápido e Desann o golpe com salto do Forte; golpear correndo com o Desann freia a 70%. Cores próprias na HUD. Cabos com `saberStyleForbidden` e o Siege continuam mandando. Bots Mestre e Grão-Mestre também usam.
- **Limite de combo** (`RS_ComboDone`): no JKA, Desann, Tavion, dois sabres e bastão encadeavam sem fim, e o Rápido quase. Agora 5 golpes no Rápido, Tavion, dois sabres e bastão, 4 no Desann (`rs_comboFast`, `rs_comboTavion`, `rs_comboDual`, `rs_comboStaff`, `rs_comboDesann`; 0 = como no JKA). Médio e Forte já tinham limite e não mudaram. Vale também para bots e NPCs.
- **Coldre** (`cg_resolve_holster.c`, `rs_holster`, `rs_holsterStaff`): com outra arma na mão, o cabo aparece no cinto, um de cada lado com dois sabres, e nas costas ou atrás da cintura com o bastão. Preso ao quadril, à coxa e aos ombros do esqueleto, e virado pela marca da lâmina do cabo. Continua no ragdoll e no corpo no chão, e some se aquela parte for cortada. Não aparece com camuflagem, em primeira pessoa nem com o sabre arremessado. Ideia do EternalJK do JoF (lumaya, JoFKypdurron).
- **Guardar o sabre, três jeitos**: com outra arma; sozinho (`rs_holsterAuto`, 3 s com a lâmina apagada, só desenho, com o gesto da troca de arma; atacar ou acender responde como antes); e segurando a tecla do sabre (`rs_holsterHold`, 400 ms; `/rs_stow` para uma tecla própria), que deixa as mãos livres de verdade (`WP_MELEE`, regra `rs_fists`): socos no ataque, toque na tecla ou bloqueio saca. Não vale em duelo, Siege e Jedi Master, nem com o sabre arremessado, arrancado ou travado.
- **A tecla do sabre e a finta**: a finta é decidida antes de tudo e um aperto no meio do golpe nunca guarda. O toque com a lâmina acesa apaga no aperto, como sempre; com ela apagada, acende ao soltar. Atacar ou bloquear cancela o guardar. A repetição do teclado com a tecla segura não liga e apaga mais o sabre.
- Trocar de arma com a lâmina já apagada não toca mais o som de apagar.
- `rs_debug 2` mostra o número do golpe no combo e o estilo.
- Testes novos: `rs_engine_test` (tabelas dos três motores), `rs_launcher_test` (Windows simulado), `rs_style_test`, `rs_holster_test` e a conferência de símbolos dos módulos. Pela primeira vez o mod também rodou fora do computador do Bruno em partidas de verdade: OpenJK, EternalJK e EternalJK do JoF compilados no Linux, com modelos livres do jaPRO e cabos de teste, inclusive os três na mesma partida.

## 1.0.4 — 22/12/2026
Visual novo do sabre com cor livre em RGB, ragdoll, desmembramento, câmera ajustável e Photo mode. Tudo em game, cgame e ui, sem mexer no motor.

- **Lâmina e rastro** (`cg_resolve_trail.c`, na linha da família SFX Sabers; código e texturas próprios): núcleo branco (`gfx/rs/saber_core`), halo na cor (`saber_glow`, cor nos vértices) e, no golpe, leque branco com a borda acesa (`saber_fan`, `saber_edge`) entre a lâmina de agora e a de instantes atrás. Duração fixa em ms (`rs_trailTime` 18; metade fora do golpe, com transição), não por quadro; o caminho entre quadros é uma curva (Hermite); posições guardadas em relação ao dono (e à rotação, para o próprio jogador), então andar e virar a câmera não riscam. Recomeça em teleporte, sabre lançado, buraco de 250 ms e demo que volta. No máximo 300 dos 600 polígonos por quadro do motor, com menos gomos de longe ou com muita gente. Núcleo com pelo menos 1 pixel de longe. Fica parado no Photo mode congelado. `rs_trail` 0/1/2, `rs_bladeGlow`, `rs_bladeCore`. Sabre de metal (trailStyle 1) segue no desenho do JKA.
- **Rastro Preciso** (`rs_trail 3`, `RsSweep`; pedido do Bruno depois do teste, ao lado do atual): a própria lâmina esticada pelo golpe, como no SFX Sabers e no Fallen Order. Exposição curta (`rs_trailTimeSharp` 10 ms), corpo todo branco, núcleo na grossura exata da lâmina nas quatro bordas (a de trás tão nítida quanto a da frente), base andando metade do caminho para abrir da mão para a ponta, sem limiar de velocidade, e halo menor quando a lâmina aponta para a câmera. Igual em qualquer taxa de quadros e com arco curvo, o que o SFX original não tem.
- **Cor livre (RGB)**: `rs_rgb1`/`rs_rgb2` (userinfo, "RRGGBB"), conferidas no servidor (`RS_ValidRGB`) e repassadas em CS_PLAYERS como `rg1`/`rg2`; valem no brilho, no rastro e na luz, também no desenho clássico. `color1`/`color2` ficam com a cor comum mais parecida. Equipes e classes do Siege com cor obrigatória continuam mandando.
- **Tela do sabre**: cristal kyber na cor de cada lâmina no lugar dos retângulos (`gfx/rs/kyber*`), sétimo cristal para a cor livre com barras R, G, B (duas colunas com dois sabres), prévia 3D com a lâmina nova e a cor escolhida, e as opções de rastro.
- **Ragdoll** (`cg_resolve_death.c`, `rs_ragdoll`): o do motor (`broadsword`, que fica ligada junto), solto 220 ms depois da morte (120 no golpe decisivo) e empurrado (`rs_ragdollPush`) na direção da lâmina que matou, ou da velocidade do corpo em explosões e na Força. Só no esqueleto humano e só em quem morreu. O cálculo do motor anda um passo por chamada; limitado a 100 por segundo, a queda é igual em qualquer taxa de quadros e para com o jogo congelado. Até 8 corpos começam a cair ao mesmo tempo.
- **Desmembramento** (`rs_dismember` 0/1/2, `rs_dismemberChance`, visão do cliente `rs_dismemberView`, no lugar de `g_dismember`/`cg_dismember`): o golpe decisivo sempre corta; o pedaço sai na direção e na força da lâmina, gira e termina na posição de repouso; os dois lados do corte brilham e esfriam em 4 s; modelo sem a tampa do corte não é cortado.
- **Empurrão no servidor** (`rs_deathPush` 160, +50% no decisivo): quem morre por sabre desliza na direção do golpe. Muda onde o corpo para; não muda dano, pontos nem tempo de renascer.
- Correção: no menu principal, antes da primeira partida, as opções do Resolve (HUD etc.) apareciam com o valor errado, porque as cvars do cgame ainda não existiam. A ui agora registra a mesma lista.
- Aba **Efeitos** no menu do Resolve (F7). Presets de regras não mexem nas opções de morte.
- Testes novos: `rs_trail_test` (rastro igual de 30 a 1000 fps, andar, virar, teleporte, limite de polígonos, RGB) com prévia desenhada pelo código do jogo (`trail_preview.py`), `rs_death_test` (espera, direção e soma do empurrão, limite de corpos, congelado, corte), morte por sabre no servidor e cor livre no menu.
- **Photo mode** (`cg_resolve_photo.c`, `/rs_photo`, F8): câmera livre que não atravessa parede (WASD, Espaço/C, Shift rápido, Ctrl devagar, mouse com a sensibilidade do jogador), órbita em volta de qualquer personagem (F, T troca o alvo), lente em mm pela rodinha (6° a 110°), inclinação (Q/E), 3 enquadramentos guardados (Ctrl+1-3), painel com filtros de cor (quente, frio, sépia, noir, Sith, Jedi, vívido: misturas multiplicar/somar/2x do próprio Q3), vinheta, grão de filme, faixas de cinema (2.39:1 a 9:16), guias de composição (só na tela), até 3 luzes de estúdio (`R_AddLightToScene`), brilho das lâminas (`r_DynamicGlowIntensity`, volta ao sair), esconder você ou os outros personagens, marca RESOLVE e foto em JPG (qualidade 95, com a correção de brilho da tela) ou PNG, sem a interface, com nome `resolve_<mapa>_<data>`.
- **Caminho de câmera e vídeo:** pontos com K (até 16), prévia com L, gravação com V, Catmull-Rom com começo e fim suaves, duração `rs_photoVideoTime` (6 s; 2 a 20), `rs_photoVideoFps` 30, um quadro por desenho em intervalo exato. Em demo, AVI pelo `video` do motor (o `CL_Video_f` só grava tocando demo), com o tempo parado ou andando ("Tempo no vídeo"). Contra bots, com a cena congelada, um JPG por quadro em `screenshots/resolve_<mapa>_<data>/`. Em servidor de outra pessoa não grava. Os 3 quadros seguintes ao fim também saem sem a interface.
- **Congelar de verdade:** demo com `cl_freezeDemo` (o "." avança dois quadros); no próprio jogo, `cl_paused` (o `SV_CheckPaused` do motor pausa o servidor local com um humano só; com outro humano conectado não pausa e o painel avisa). Em servidor de outra pessoa não congela: câmera até `rs_photoMaxRange` (160) do jogador e o servidor pode desligar o modo (`rs_photoOnline 0`).
- **Câmera em 3ª pessoa:** `cg_thirdPersonHorzOffset` deixou de ser cheat (câmera de ombro); o servidor limita distância e ombro (`rs_camMaxRange` 300, `rs_camMaxSide` 64); o ombro não atravessa mais parede; com o tempo parado a câmera vai direto ao ajuste (`CG_RsCamFrozen`), para o menu mostrar a mudança na hora.
- **Menu de câmera no jogo** (Esc > Câmera, `ingame_camera`): painel à esquerda com o jogo à vista, presets (Padrão, Ombro, Cinemática, Duelo: `resolve_cam_*.cfg`, `/rs_cam`), linhas com "Restaurar" e o botão do Photo mode. Aba Câmera no F7. Tecla do Photo mode nas abas de teclas (nova e clássica) e no "Usar teclas recomendadas".
- Testes novos: `rs_photo_test` (entrar e sair, pausa, demo, servidor de outra pessoa, movimento, mouse, parede, limite, lente, foto JPG e PNG, esconder, luzes, órbita, caminho e vídeo a 30 quadros) e prévia do painel por cima de uma cena do jogo (`photo_preview.py`).

## 1.0.3 — 20/12/2026
Swingblock, guarda que anda e IA dos bots refeita para o combate do Resolve.

- **Swingblock** (`rs_swingBlock`, como no MB2): segurar o bloqueio durante o próprio golpe, no chão, ergue a guarda assim que o golpe acaba, sem apertar de novo (antes a guarda só subia num aperto novo). Nesse tempo, chutes e socos pela frente não entram (como na guarda, abaixo). Com o bloqueio seguro o golpe não encadeia o próximo (para emendar, solta o bloqueio um instante; segurando o ataque também, sai o ataque rápido). Não vale pulando nem no ar, e no desequilíbrio de quem levou um perfeito a guarda só sobe quando ele acaba. Slot novo `STAT_RS_FLAGS2` (índice 14), bit `RS_FLAG2_SWINGBLOCK`.
- **A guarda segura chutes e socos** (`RS_GuardStopsMelee`, que também cobre o swingblock): de frente, sem dano nem empurrão; custa `rs_meleeBlockPosture` (5) de postura, metade na guarda pesada, e pode quebrar a postura.
- **Correr na guarda** (`rs_guardWalk`): com a guarda erguida, correr vira andar (movimento até 64, animação de andar). Não dá a guarda pesada, que continua pedindo a tecla de andar ou ficar parado.
- Bots e NPCs usam o swingblock: no meio do próprio golpe, se não fintam, seguram o bloqueio e a guarda sobe no fim (no ar, esperam). Na investida, o último golpe vem com swingblock (Cavaleiro metade das vezes, Mestre 90%, Grão-Mestre sempre).
- Correção da IA: o bot "andando devagar" mandava o movimento inteiro com a tecla de andar, e o pmove apagava a tecla (sem guarda pesada). Agora o movimento de andar vai até 64.
- Dica nova na tela de carregamento sobre o swingblock.
- **Chat legível e `rs_hudChatScale`:** com as fontes do Resolve (1.0.2) o chat ficou minúsculo, porque o jogo usa um tamanho fixo (0,65) pensado para a ocr_a. Agora o tamanho vem de `CG_RsChatScale` (cg_resolve_load.c): 1,5x maior com a interface nova, vezes `rs_hudChatScale` (padrão 1.0, de 0.5 a 3), também na quebra de linha. Linha "Tamanho do chat" na aba HUD do menu do Resolve.
- **HUD em inglês ou português**, conforme o idioma do menu (`ui_rsLang`): antes os textos da HUD (PERFEITO, BLOQUEIO, POSTURA QUEBRADA, estilos, placar) eram sempre em português.
- **Repositório do GitHub:** README (inglês e português) com imagens geradas por `resolve-assets/github/gen_readme_images.py`, referência das cvars gerada do código (`docs/CVARS.md`, `gen_cvar_docs.py`), guia de compilação, `resolve-assets/build.sh` (configura, compila, testa e empacota), compilação automática no GitHub Actions e modelos de issue. Os documentos do OpenJK foram para `docs/openjk/`. O patch do pacote parte do commit do OpenJK em `resolve-assets/OPENJK_BASE`.

- **Defesa corrigida:** (1) no meio do próprio golpe o bot segurava a tecla de bloqueio e a guarda nunca subia (ela só começa num aperto novo, fora do golpe); agora ele finta o próprio golpe para defender (Cavaleiro às vezes, Mestre e Grão-Mestre quase sempre) ou espera o golpe acabar com a tecla solta. O Mestre e o Grão-Mestre não fintam quando o golpe deles chega antes (a interrupção é deles). (2) Golpes encadeados e ataques rápidos chegam bem antes que um golpe com preparação: a estimativa agora separa os dois tipos, e o bot erguia a guarda tarde. (3) O bot aprende o tempo dos golpes também quando é atingido, não só quando defende. (4) Se a tecla está apertada e a guarda não subiu, solta e aperta de novo.
- **Nível novo, Grão-Mestre** (`/addbot` 5, ou `rs_botSkill 4`; erro `rs_botErrMean4`/`rs_botErrVar4`). O `/addbot` 4 continua Mestre. O "cedo de propósito" agora diminui com o nível (Aprendiz 1 em N, Cavaleiro 2N, Mestre 3N, Grão-Mestre nunca).
- **Bots lutam como duelistas** (`rs_botDuel`, só bots; NPCs mantêm a IA de Jedi deles): guardam distância fora do alcance (`rs_botSpacing`, 112), circulam andando devagar (guarda pesada, do Cavaleiro para cima), entram para golpear só ao alcance e saem depois da investida. Investem nas aberturas (postura quebrada, abertura de especial, golpe que passou, guarda segurada além do perfeito, anti-spam, postura alta), com um tempo de reação por nível, ou depois de uma espera.
- **Fintas** (`rs_botFeint`): finta de leitura (se o adversário ergue a guarda a tempo de um perfeito, o bot cancela o golpe e espera a guarda envelhecer) e finta para defender. Os níveis altos também percebem a finta do adversário e não erguem a guarda à toa.
- Saem da frente de especiais imbloqueáveis, às vezes recuam para o golpe passar no vazio, não arremessam o sabre de perto, e com a postura alta recuam na guarda pesada.
- Menus: Grão-Mestre na escolha da dificuldade dos bots.
- Testes novos: duelo simulado quadro a quadro (distância, investidas, finta de leitura, finta para defender, golpe encadeado, especial, finta do adversário, postura alta, `rs_botDuel 0`, NPC).

## 1.0.2 — 20/12/2026
- **Força: Luz e Lado Sombrio sobrepostos.** No jogo original, quem mostra só os poderes do lado escolhido é a função que desenha o valor "Lado" (UI_DrawForceSide). O desenho novo não passa por ela; agora `UI_RsOwnerDrawInfo(UI_FORCE_SIDE)` faz a mesma troca dos grupos `lightpowers`/`darkpowers` (e os de equipe).
- **Fontes antigas fora:** com a interface nova, todos os textos do cgame que usavam as fontes do jogo (FPS, nome e placar do duelo, chat, avisos no centro, HUD de menus) passam para as fontes do Resolve (`CG_RsTextFont`, mesmos tamanhos que os menus usam). A grade de letras de largura fixa (`gfx/2d/charsgrid_med`, usada pelo console do motor, pelo FPS e pelos textos de caracteres fixos) foi refeita em JetBrains Mono, na mesma disposição da original (.png e .tga RLE de 32 bits).
- Saíram as cópias `gfx/rs/console_logo.*`, que só serviam à gravação de abertura retirada na 0.7.2.

## 1.0.1 — 18/12/2026
- **Placar (TAB) no desenho do Resolve.** Ele nunca tinha entrado na reforma da interface: o `cg_scoreboard.c` desenhava o do JKA. Agora `CG_RsDrawScoreboard` (cg_resolve_load.c, junto com a tela de carregamento) desenha modo e mapa, a sua colocação ou o placar das equipes, quem te derrotou, e a tabela com a sua linha em destaque, bots, quem está pronto no fim da partida, bandeiras, sinais do duelo de poder e da classe do Siege, e os espectadores à parte. Mesmas regras do original para aparecer (TAB, morte, fim da partida) e para esmaecer; todos os jogadores cabem (a altura das linhas se ajusta). Com a interface clássica (`ui_rsTheme 0`), volta o placar do JKA. Textos RS_SC_* em inglês e português.
- Teste novo: o placar é desenhado pelo código de verdade com jogadores falsos (todos contra todos e equipes, nos dois idiomas).

## 1.0.0 — 18/12/2026
Lançamento (Fase 6). Todos os menus que o jogador usa no desenho do Resolve, abertura só com a marca, documentação em português e inglês.

- **Telas refeitas:** Força (posto, pontos, lado, montagens salvas e os 18 poderes com três marcadores de posto; clique sobe, botão direito desce; os do outro lado ficam apagados), Adicionar bot (painel ao lado do menu lateral), Avançado de Criar partida, Jogo rápido (modo, mapa e as 16 vagas numa tela só, no lugar de quickgame/quickgame2/quickbots) e as janelas de senha, senha pedida pelo servidor, favorito novo, informações do servidor, achar jogador e erro. Mesmos nomes de menu, cvars, feeders, ownerdraws e uiScripts dos originais; os ownerdraws de bot e Força ganharam valores em `UI_RsOwnerDrawInfo`.
- **Abertura:** só a marca do Resolve no centro (`art/gen_splash_logo.py`); a arte com personagens saiu.
- **Menu principal:** a caixa "Novidades desta versão" virou "Como funciona".
- **Textos de cvar** no estilo de texto do Resolve (mensagem de erro, jogadores achados).
- **Documentos:** LEIAME.txt e README.txt reescritos para o lançamento; texto de anúncio para o JKHub.
- Continuam no desenho original (com o tema): telas do Siege e avisos de vídeo.

## 0.7.2-jogo — 18/12/2026
Correções do vídeo da 0.7.1: a marca do Resolve na abertura, Personagem dentro do jogo no desenho novo e telas que "engasgavam" umas nas outras.

- **Marca de abertura:** a primeira imagem do jogo não é o fundo do console: é `menu/splash`, que o renderizador desenha logo ao iniciar (`R_Splash`, rd-vanilla/tr_init.cpp), antes de qualquer módulo do mod. Sem extensão, o motor tenta `.jpg` primeiro, e a pasta do mod vem antes do jogo base: o pk3 agora traz `menu/splash.jpg` (arte do duelo escurecida, RESOLVE em destaque; desenhada em 1920x1080 e gravada em 2048x1024). Vale já na primeira abertura. A gravação de imagem na pasta do usuário (0.7.0) foi retirada: nunca gravou nada (a imagem do console já era a do pk3) e não era a abertura. Gerador: `resolve-assets/art/gen_splash.py`.
- **Marca nos menus:** RESOLVE em letras grandes; "Star Wars · Jedi Academy" pequeno em cima; frase "Combate de sabre por tempo". Também na imagem que substitui o logotipo nos menus antigos.
- **Personagem dentro do jogo** (`ui/rs/ingame_char.menu`): mesmas abas do menu principal (Modelo, Personalizar com o boneco 3D, Sabre com as lâminas em 3D) e a aba Força, que abre a tela de poderes do jogo. Mesmos nomes do original (`ingame_player`, `ingame_player2`, `ingame_saber`), então o motor e a tela da Força acham. Aplicar e Entrar no jogo com os mesmos grupos do original (`playerapply`/`playerforcejoin`, que o jogo alterna). Nas abas Personalizar e Sabre, Pronto guarda e volta para Modelo.
- **Telas que se misturavam:** Personagem, Teclas e Configurações dentro do jogo fecham o menu lateral ao abrir (o Esc volta para ele). As telas antigas que restam capturam o mouse (WINDOW_POPUP com o tema): o mouse não escolhe mais itens do menu de baixo.
- **Jogo rápido e Regras:** o Voltar ia para o menu antigo do Jedi Academy (PLAY / PROFILE / SETUP); com o tema, `open multiplayermenu` abre o menu principal novo. O menu antigo saiu da lista.

## 0.7.1-correcoes — 18/12/2026
Correções do teste da 0.7.0: erros vermelhos no console, marca dos menus antigos, telas antigas por cima do menu novo e os quadradinhos no meio da tela.

- Erros "unknown menu item keyword" (main, servers, character, resolve): o leitor de menus do jogo junta duas strings seguidas numa só (`"ui_rsLang" "en"` vira `"ui_rsLangen"`), e o `rsSel` usava duas. Agora é um texto só, `rsSel "cvar=valor"`. Com isso voltam a funcionar: idioma marcado no menu principal, coluna de ordenação marcada nos servidores, abas e cores de lâmina marcadas no Personagem, regra e nível de bot marcados no menu Resolve. A lista de idiomas das Configurações tinha o mesmo defeito ("English" "en") e foi corrigida.
- Aviso `could not find 'gfx/rs/wordmark.png'`: o leitor de PNG do motor recusa lados que não são potência de dois, e a marca tinha 1024x268. O gerador de arte agora estica toda PNG para a potência de dois mais próxima (a marca ficou 1024x256; o desenho na tela não muda).
- Telas antigas do jogo (Personagem, Personalizar, Sabre, Força, Adicionar bot...) abertas por cima de uma tela nova: os textos se misturavam com o menu lateral. Agora as telas novas são desenhadas primeiro, depois um véu escuro, depois a tela antiga.
- Os 10 quadradinhos no meio da tela eram o histórico de bloqueios do modo treino, vazio. Ele só aparece a partir do primeiro bloqueio e some `rs_hudTimingHold` segundos depois do último (padrão 8; 0 = sempre).
- Testes: o simulador do leitor de menus junta strings seguidas como o jogo (pegou estes erros), há um teste de PNG em potência de dois e uma prévia de tela antiga por cima do menu lateral.

## 0.7.0-etapa2 — 18/12/2026
Interface, etapa 2: personagem, criar partida, votação, equipe e demos; a marca do Resolve na abertura.

- Marca de abertura: a 0.6.1 só trocava a imagem com o nome `console_jediacademy.jpg`; o jogo pedia outra forma do nome, e o logotipo do Jedi Academy continuava. Agora o pk3 traz a marca em `.jpg`, `.tga` e `.png`, e o módulo de menus lê o shader `console` que o jogo está usando, acha as imagens dele (menos o céu de estrelas) e grava a marca do Resolve com o mesmo nome na pasta do mod (`Documentos/My Games/OpenJK/resolve`). Arquivo solto na pasta do mod vence os pk3 do jogo, então serve para qualquer nome. Vale a partir da segunda abertura; o console avisa quando grava.
- Personagem (menu principal), em três abas: **Modelo** (nome, cores da equipe e a grade de modelos), **Personalizar** (espécie, cor, cabeça, tronco e pernas, com o boneco 3D grande à direita) e **Sabre** (um, dois sabres ou bastão; cabos em lista; cor da lâmina em amostras; as lâminas em 3D à direita).
- Criar partida: regras à esquerda (modo, nome, bots, jogadores, tempo e limites conforme o modo, nível dos bots), lista de mapas com a foto do mapa escolhido no meio, as 16 vagas (humano, bot ou fechada) à direita, Avançado e Começar.
- Dentro do jogo: **Equipe** (automática, vermelha, azul, assistir; duelista sozinho ou dupla no duelo de poder; entrar ou assistir nos outros modos), **Votar** (sim / não) e **Pedir votação** (geral, modo, mapa com foto, expulsar) como painéis ao lado do menu.
- Demos: lista das demos gravadas, Assistir e como gravar.
- Componentes novos no `ui_rs.c`: grade de imagens (vertical e horizontal, com a cor do personagem), amostra de cor de lâmina, cartão de mapa e opção grande de painel. Os valores de modo, nível dos bots, cores da equipe e vagas são escritos pela interface nova (traduzidos).
- Testes: os 8 menus novos entram no carregamento pelo leitor do jogo; prévias novas.
- Ainda com o desenho original (com o tema): o Personagem de dentro do jogo (inclusive os poderes da Força), Avançado de criar partida, jogo rápido, regras, adicionar bot e as janelas de senha/favorito/informações.

## 0.6.1-telas — 18/12/2026
Interface, etapa 2 (começo): servidores, telas de carregamento, arte do Resolve e o Resolve.exe.

- Animação de andar: com o sabre relaxado (fora da guarda e do golpe), o tronco agora segue a caminhada (`BOTH_WALK1`/`BOTH_WALKBACK1`), em vez de ficar na pose parada com os braços travados para baixo. Era o código do JKA que forçava a pose de "parado" no tronco ao andar para frente ou para trás (`bg_saber.c`).
- `Resolve.exe`: lançador próprio do mod para Windows (ícone e versão do Resolve). Fica em GameData, ao lado do `openjk.x86_64.exe`, e abre o OpenJK já com `+set fs_game resolve`, repassando o que receber na linha de comando (ex.: `Resolve.exe +connect 1.2.3.4`). O motor não muda. Fonte em `resolve-assets/launcher/`.
- Tela de servidores nova (`ui/rs/servers.menu`): fonte (internet, rede local, favoritos), jogo, modo, vazios e cheios; lista com colunas que ordenam, linha escolhida em destaque e barra de rolagem fina; cartão do servidor com a foto do mapa, jogadores, modo, ping, senha, só sabre e Força limitada; estado da lista (consultando / quantos / quando); senha, favoritos, informações e achar jogador; Entrar.
- Tela de conexão nova (do "Iniciando" até o mapa começar a carregar): a arte do Resolve com aproximação lenta, servidor e estado da conexão, mensagens de recusa em amarelo, dicas de combate trocando a cada 7 s e uma faixa de progresso.
- Tela de carregamento do mapa nova (cgame): foto do mapa, nome e modo, regras do servidor em etiquetas (tempo, limite, Força, só sabre, trapaças), objetivo do modo, dica do Resolve e a barra de progresso com o item que está carregando.
- Abertura do jogo: o fundo do console de abertura mostra a marca do Resolve no lugar do logotipo do Jedi Academy; depois que a interface carrega, o console (~) usa o fundo escuro do Resolve.
- Arte "Duelo" (`resolve-assets/art/gen_duel_art.py`, 3840x2160): o Jedi do Bruno bloqueando um Sith num templo em névoa, desenhada por código, na linguagem de silhuetas e névoa de ABSOLVER.
- 12 dicas de combate e os textos das telas novas em inglês e português.
- Testes: a tela de servidores, a tela de conexão e a de carregamento entram nas verificações; prévias novas em `tests/resolve/ui_previews.sh`.

## 0.6.0-interface — 18/12/2026
Interface nova dos menus, no estilo da HUD do Resolve, em inglês e português.

- Menus novos: principal, dentro do jogo (Esc), configurações (tela, gráficos, som, mouse, teclas com a aba Resolve, jogo, interface), menu do Resolve (regras, HUD, teclas, tela), sair do jogo e sair da partida. Fundo com fotos dos mapas do jogo em movimento lento; dentro do jogo, o jogo ao vivo atrás de sombras. Painel à direita explica cada opção.
- Sistema de design no módulo ui (`codemp/ui/ui_rs.c`): componentes desenhados pelo código (navegação, abas, linhas de ajuste com tecla, chave liga/desliga, lista, deslizante e campo, botões, cartões, dicas de tecla), linhas alinhadas aos pixels, animação de foco e de entrada. Menus desenhados para 854x480 e convertidos ao carregar, sem esticar em tela larga (`rsWide`, `rsAnchor`).
- Fontes nítidas de 1080p a 4K: Rajdhani, Inter e JetBrains Mono (SIL OFL) geradas no formato do jogo com 8 tamanhos cada (variantes `_sharpN` que o OpenJK já usa) e versões por proporção de tela (`resolve-assets/gen_fonts.py`). A HUD do Resolve também passa a usar essas fontes.
- Idiomas: `ui_rsLang en` / `pt`, troca na hora (no menu principal, canto de cima, e em Configurações > Interface). Textos em `ui/rs/strings.txt`.
- `ui_rsTheme 1` (padrão): menus novos; os menus que ainda são os originais (servidores, criar partida, personagem e outros) ganham as cores, as fontes e as imagens novas. `ui_rsTheme 0` volta aos menus originais do jogo.
- Testes: `tests/resolve/ui_check.py` (textos, scripts, grupos, listas) e cada menu carregado pelo leitor de menus do jogo e desenhado pelo código de verdade; `tests/resolve/ui_previews.sh` faz as prévias em PNG.

## 0.5.1-fase5 — 18/12/2026
Aba RESOLVE no menu de teclas.

- O menu de teclas do jogo (no menu principal e no menu do jogo) ganha a aba RESOLVE, abaixo de OTHER: bloquear, ataque alternativo (chute no estilo bastão), sabre e finta, estilo de luta e menu do Resolve, cada um com explicação. Não depende mais do `exec resolve_teclas`.
- Botão "Usar teclas recomendadas" na aba: bloqueio no botão direito, ataque alternativo na rodinha e menu no F7, já gravado ao fechar o menu.
- Os dois menus são gerados por `resolve-assets/gen_controls.py` a partir dos menus originais do jogo (código-fonte liberado pela Raven em GPL), que só recebem linhas novas; `tests/resolve/controls_check.py` confere isso.

## 0.5.0-fase5 — 17/12/2026
Menu de opções, presets e a postura dos adversários.

- Menu do Resolve (`ui/jamp/resolve.menu` no pk3, carregado pelo módulo de menus): teclas (bloqueio, ataque alternativo, finta e o próprio menu), HUD (estilo, anel, postura, postura dos outros, etiquetas, flash, modo treino, daltônico, tamanho), tela (`/rs_tela`, janela sem borda, imagem nítida), presets de regras e dificuldade dos bots, com uma explicação de cada opção. Abre com `/rs_menu` ou F7 (`resolve_teclas`), no menu principal e no jogo.
- `+rs_block` e `rs_menu` entram na lista de teclas configuráveis dos menus.
- Presets: `resolve_padrao.cfg` (valores padrão), `resolve_treino.cfg` (perfeito em 250 ms, recuperação rápida, bots Aprendiz, modo treino) e `resolve_hardcore.cfg` (perfeito em 100 ms, recuperação lenta, decisivo +75%, bots Mestre).
- Barra de postura pequena sobre a cabeça dos adversários (`rs_hudEnemy`): o servidor manda a postura de cada jogador e NPC em 7 bits dos campos `user*` do entityState; some atrás de paredes e acima de 700 unidades.

## 0.4.0-fase4 — 17/12/2026
Bots e NPCs usam o bloqueio por tempo.

- Bots e NPCs com sabre apertam o bloqueio sozinhos (`rs_bot.c`): acham o inimigo mais perto que golpeia na sua direção (`rs_botReactRange`), estimam o contato por uma tabela por estilo que vão ajustando com o que veem, e apertam no meio da janela do perfeito adiantado pelo erro da dificuldade (`rs_botErrMean1-3`, `rs_botErrVar1-3`). Enquanto vão defender, não atacam.
- Três dificuldades: Aprendiz, Cavaleiro e Mestre. `rs_botSkill 0` (padrão) segue o nível do `/addbot` (1-2, 3, 4-5); NPCs usam o nível de Defesa de sabre.
- Em 1 a cada `rs_botEarlyChance` golpes o bot ergue a guarda cedo e segura uns segundos (bloqueio ruim para punir). Com a postura em `rs_botHighPosture` ou mais, recua e para de atacar. Depois de um perfeito, o Mestre (e às vezes o Cavaleiro) contra-ataca com o ataque rápido.
- Chutes só derrubam quem está exposto (postura quebrada, abertura de especial, desequilibrado ou postura alta); nos outros, só empurram (decisão 5 da pesquisa).
- Ataque rápido sai direto no swing, sem a preparação (`rs_quickAttackCut 0`, padrão); 1 a 100 volta ao corte por porcentagem.
- `/rs_tela janela` (janela sem borda do tamanho da tela), `/rs_tela nitida` (texturas e filtros no máximo, antisserrilhado 4x) e `/rs_tela info` com o tamanho real em que o jogo desenha.

## 0.3.2-fase3 — 17/12/2026
Ajustes depois do segundo teste da Fase 3.

- Guarda sem depender da mira: no JKA com `d_saberSPStyleDamage 1` (o padrão), um golpe que acerta o corpo só era bloqueado se as lâminas se encostassem, por isso alguns golpes passavam conforme a mira. Agora todo golpe que acerta o corpo de quem está na guarda é resolvido pelo tempo de guarda; toques fracos também não passam. O mesmo golpe que continua atravessando quem defendeu segue defendido, sem cobrar postura de novo.
- Recuperação da Postura: 3 pontos por segundo (`rs_postureDecay`).
- `rs_hudStyle 2`: HUD completa do Resolve com a Postura no centro da tela.
- Ataque rápido (como no MB2 e no Serenity): na guarda, segurar o ataque carrega o golpe sem largar a guarda; soltar o bloqueio com o ataque seguro solta o golpe com a preparação cortada pela metade, por 10 de postura (`rs_quickAttack`, `rs_quickAttackPosture`, `rs_quickAttackCut`). Indicador âmbar em cima do anel enquanto carregado.

## 0.3.1-fase3 — 17/12/2026
Ajustes depois do primeiro teste da Fase 3.

- Defesa que segue o golpe: na guarda, o sabre vai sozinho para o lado da lâmina do adversário que está golpeando na sua direção, antes do contato (`rs_autoParry`, `rs_autoParryRange`). Arco da guarda de 180° para 240° (`rs_blockArc`). Soltar o bloqueio no meio de uma aparada libera o ataque na hora.
- Recuperação da Postura mais lenta: começa 2 s depois de subir (`rs_postureDelay`) e cai 5 pontos por segundo (`rs_postureDecay`); guarda pesada 150% (`rs_postureDecayHeavy`).
- Postura quebrada sem queda: o sabre é jogado para cima e o jogador fica 3 s parado e aberto, sem bloquear, atacar, andar nem usar a Força (`rs_breakTime`). `rs_breakMode`: 0 aberto (padrão), 1 desarme + aberto, 2 queda do JKA. A animação do próprio JKA é desacelerada para durar a quebra toda.
- Choque de golpes custa 10 de Postura a cada um (`rs_clashPosture`) e pode quebrar.
- HUD nova (`rs_hudStyle 1`, padrão): substitui a HUD do JKA. Canto esquerdo à moda do Jedi Fallen Order: cristal kyber na cor do estilo, Postura em linha fina sobre a vida (com a marca do ponto da Força), vida com rastro de dano, escudo e Força em gomos. Canto direito: placar e estilo do sabre ou munição. `rs_hudStyle 0` volta à HUD do JKA com a barra de Postura central redesenhada (duas lâminas saindo de um cristal).
- HUD corrigida para telas largas: nada estica em 16:9 ou 21:9.
- `/rs_tela`: usa a resolução da área de trabalho ou qualquer largura e altura (`/rs_tela 1920 1080`), liga a correção de proporção do campo de visão e das letras e reinicia o vídeo. Funciona no menu principal e no jogo.

## 0.3.0-fase3 — 17/12/2026
HUD e feedback, Postura no lugar da stamina e o novo nome.

- Nome novo: **Resolve** (antes CADENCE). Pasta `resolve`, `+set fs_game resolve`, cvars e comandos `rs_*`, `exec resolve_teclas`.
- **Postura** (modelo Sekiro) substitui a stamina: barra de 0 a 100 que começa vazia. Bloqueio normal +15 e ruim +40 para quem defende; perfeito +3 para quem defende e +20 para quem atacou. Golpes comuns são de graça; golpe no corpo só tira vida. Especiais enchem +20 de quem usou e mantêm a abertura de 1 s.
- A barra esvazia sozinha 1 s depois de subir (`rs_postureDecay`, `rs_postureDelay`): mais rápido na guarda pesada, mais devagar correndo ou atacando, e mais devagar com pouca vida (`rs_postureDecayHeavy`, `rs_postureDecayMoving`, `rs_postureDecayLowHP`).
- **Postura quebrada** (barra cheia): queda do JKA por 1,5 s, sem bloquear nem atacar (`rs_breakTime`, `rs_breakAnim`); o primeiro golpe que entrar tira +50% (`rs_breakDamageBonus`). Depois a barra volta a 0.
- Desarme passa a ser: perfeito contra quem está com a postura acima de 80 (`rs_disarmPosture`).
- Força: Empurrão e Puxão derrubam quem está com a postura em 80 ou mais (até 256 unidades, em qualquer nível, e o alvo não consegue resistir); abaixo disso só empurram (`rs_forceKnockPosture`).
- Nenhum poder da Força desliga mais o sabre de ninguém (o Force Grip apagava o sabre de quem era enforcado).
- **HUD**: anel de guarda em volta da mira (branco = janela do perfeito, ciano = normal, vermelho = ruim), barra de Postura embaixo no centro crescendo do meio, etiqueta do resultado abaixo da mira, número âmbar sobre o adversário, flash na borda (perfeito e postura quebrada), modo treino com tempo exato e histórico dos últimos 10 (`rs_hudTiming`), modo daltônico (`rs_hudColorblind`), escala e posição (`rs_hudScale`, `rs_hudX`, `rs_hudY`). Tudo desenhado com a imagem branca do jogo, sem arte nova.
- Sons do próprio JKA para cada resultado (perfeito, bloqueio, ruim, quebra, desarme, choque, golpe decisivo).
- Evento de rede novo `EV_RS_COMBAT` para o cliente saber de cada resultado.
- Removidas as cvars de stamina (`rs_stamina*`, `rs_blockNormalCost`, `rs_blockPoorCost`, `rs_blockEnterCost`, `rs_attackCost`, `rs_specialCost`, `rs_guardBreakTime`, `rs_breakStumble`, `rs_disarmStamina`, `rs_heavyGuardCost`).

## 0.2.2-fase2 — 17/12/2026
Decisões do Bruno sobre a pesquisa MB2/Serenity.

- Contra-ataque: depois de um perfeito, o próximo golpe que acerta em até 600 ms tira +25% (`rs_counterWindow`, `rs_counterBonus`).
- Desarme: perfeito contra atacante com menos de 20 de stamina arranca o sabre (desarme do próprio JKA, 3 s para recuperar) (`rs_disarmStamina`).
- Guarda quebrada por golpe: tropeço curto (animações LS_H1 do JKA) (`rs_breakStumble`).
- Interrupção: golpe que acerta alguém no meio do próprio golpe cancela o golpe dele; dois golpes que se chocam se cancelam, sem trava de sabres (`rs_interrupt`). Especiais não são interrompidos.
- Guarda pesada: andando devagar ou parado, custos do bloqueio pela metade, normal até 3000 ms e ruim passando 25% do dano (`rs_heavyGuardCost`, `rs_heavyNormalMax`, `rs_heavyPoorDamage`). A janela do perfeito não muda.
- Mantidos: desequilíbrio no perfeito; especiais imbloqueáveis com custo 20 e abertura de 1 s, sem dano extra.

## 0.2.1-fase2 — 17/12/2026
Ajustes depois do primeiro teste da Fase 2.

- `rs_debug 1` agora avisa também anti-spam, guarda quebrada (e quando ela acaba), abertura de especial e finta, mesmo sem um golpe acertar. `rs_debug 2` mostra cada aperto do bloqueio e cada golpe com a stamina.
- Finta: janela de 200 ms para 600 ms (`rs_feintWindow`).
- Bloqueio perfeito: o atacante agora entra em desequilíbrio (animação de braço jogado para trás do JKA) antes do atraso de 400 ms. `rs_pbReaction 0` volta ao quique curto.
- Golpes especiais voltam a ser imbloqueáveis (`rs_specialsBlockable 0`), mas custam 20 de stamina (`rs_specialCost`) e deixam 1 s de abertura sem bloquear nem atacar (`rs_specialOpening`). Chutes não contam como especiais.

## 0.2.0-fase2 — 17/12/2026
Núcleo do bloqueio. O feedback ainda é só texto no console (`rs_debug 1`).

- Bloqueio automático do JKA desligado: sem segurar o bloqueio, ninguém bloqueia (jogador, bot ou NPC), nem tiros de blaster.
- Quatro resultados pelo tempo de guarda: perfeito (até 150 ms), normal (até 2000 ms), ruim (acima de 2000 ms, metade do dano) e sem bloqueio.
- Perfeito: defensor +20 de stamina; atacante −20, quica e só ataca de novo 400 ms depois.
- Stamina: regenera 3 a cada 1500 ms; entrar na guarda custa 5; cada golpe custa 3.
- Guarda quebrada: um bloqueio que zera a stamina falha e deixa 600 ms sem poder bloquear. Para voltar a bloquear, é preciso soltar e apertar de novo.
- Anti-spam: soltar e apertar em menos de 400 ms não dá perfeito.
- Só defende pela frente (arco de 180°, `rs_blockArc`).
- Finta: nos primeiros 200 ms de um golpe, a tecla de ligar/desligar o sabre cancela o ataque (`rs_feintWindow`, `rs_feintRecover`).
- Postura: parado e andando, o sabre ligado fica abaixado como desarmado; a pose de luta só aparece no ataque e na guarda, e segue 300 ms depois do golpe (`rs_idleStance`, `rs_idleMove`, `rs_readyHold`).
- Golpes especiais (estocada, kata, salto) podem ser bloqueados (`rs_specialsBlockable 1`).
- Novos testes fora do jogo: regra de bloqueio, pmove do mod quadro a quadro e efeitos no servidor.

## 0.1.0-fase1 — 16/12/2026
Fundação. O combate ainda é o do JKA original.

- Todas as cvars `rs_*` da especificação registradas, com valor padrão e descrição em português.
- Stamina guardada no jogador (`STAT_RS_STAMINA`), cheia ao nascer. Ainda não é gasta nem aparece na tela.
- Botão de bloqueio `+rs_block` (envia o botão 12 do cliente). Ainda não bloqueia nada.
- Comando `/rs_info`: mostra a versão do cliente e do servidor e os valores atuais.
  `/rs_info tudo` mostra as descrições; `/rs_info <cvar>` mostra uma só.
- Arquivo `resolve_teclas.cfg` no pk3: `exec resolve_teclas` põe o bloqueio no botão direito.
- Testes fora do jogo para as listas de cvars, os limites de rede e o `/rs_info`.

## 0.0.0 — Fase 0
Build limpo do OpenJK (módulos game, cgame e ui) para Windows 64 bits e Linux 64 bits.
