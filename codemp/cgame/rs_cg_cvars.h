/*
===========================================================================
RESOLVE — lista de cvars do cliente (HUD e efeitos visuais)

Formato: RS_CVAR( nome, valor padrão, flags, descrição em português )

Expandida em cg_xcvar.h (registro) e em cg_resolve.c (tabela do /rs_info).
Todas são opções pessoais de cada jogador e ficam salvas no config.
===========================================================================
*/

// RESOLVE: sem include guard de propósito — este arquivo é expandido várias vezes.

#ifndef RS_CVAR
	#error "defina RS_CVAR antes de incluir rs_cg_cvars.h"
#endif

RS_CVAR( rs_hudStyle,			"1",	CVAR_ARCHIVE,	"Postura na HUD: 1 = no canto, em cima da vida; 2 = no centro, embaixo" )
RS_CVAR( rs_kickHint,			"0",	CVAR_ARCHIVE,	"De uso interno: 1 = já avisou uma vez que o chute tem tecla própria" )
RS_CVAR( rs_hudRing,			"1",	CVAR_ARCHIVE,	"Anel de guarda em volta da mira enquanto o bloqueio está pressionado (1 = ligado)" )
RS_CVAR( rs_hudPosture,		"1",	CVAR_ARCHIVE,	"Barra de Postura (1 = ligada)" )
RS_CVAR( rs_hudX,				"0",	CVAR_ARCHIVE,	"Desloca o canto esquerdo da HUD (vida, escudo e Força) na horizontal, em pixels da tela virtual 640x480" )
RS_CVAR( rs_hudY,				"0",	CVAR_ARCHIVE,	"Desloca a HUD de baixo (os cantos e a Postura) na vertical, em pixels da tela virtual 640x480" )
RS_CVAR( rs_hudEnemy,			"1",	CVAR_ARCHIVE,	"Barra de Postura pequena sobre a cabeça dos adversários (1 = ligada)" )
RS_CVAR( rs_hudText,			"1",	CVAR_ARCHIVE,	"Etiqueta de resultado abaixo da mira (PERFEITO, BLOQUEIO, RUIM) (1 = ligada)" )
RS_CVAR( rs_hudTextTime,		"600",	CVAR_ARCHIVE,	"Tempo, em ms, que a etiqueta de resultado fica na tela" )
RS_CVAR( rs_hudFlash,			"1",	CVAR_ARCHIVE,	"Flash no bloqueio perfeito e na postura quebrada: 0 = desligado, 1 = na borda da tela, 2 = na mira" )
RS_CVAR( rs_crosshair,			"",		CVAR_ARCHIVE,	"Mira: nome de uma imagem de gfx/crosshairs ou caminho sem extensão. Vazio = a do Resolve (cg_drawCrosshair 1) ou uma do jogo (2 a 9). Escolha no F7, Mira" )
RS_CVAR( rs_crosshairColor,		"0",	CVAR_ARCHIVE,	"Cor da mira: 0 = pelo alvo, 1 = a sua, 2 = a sua, e pelo alvo quando há alguém na mira" )
RS_CVAR( rs_crosshairR,			"63",	CVAR_ARCHIVE,	"Vermelho da sua cor de mira (0 a 255)" )
RS_CVAR( rs_crosshairG,			"224",	CVAR_ARCHIVE,	"Verde da sua cor de mira (0 a 255)" )
RS_CVAR( rs_crosshairB,			"255",	CVAR_ARCHIVE,	"Azul da sua cor de mira (0 a 255)" )
RS_CVAR( rs_crosshairAlpha,		"1",	CVAR_ARCHIVE,	"Opacidade da mira (0.05 a 1)" )
RS_CVAR( rs_crosshairAttack,	"1",	CVAR_ARCHIVE,	"Mostra a mira durante o golpe de sabre (0 = esconde)" )
RS_CVAR( rs_hudVehicle,		"1",	CVAR_ARCHIVE,	"Veículo na HUD: 1 = o modelo 3D do próprio jogo, ao vivo; 2 = desenho do Resolve (speeder e nave); 0 = só as barras" )
RS_CVAR( rs_hudLead,		"1",	CVAR_ARCHIVE,	"Num veículo com arma: losango à frente do alvo em movimento, onde o tiro acerta (0 desliga)" )
RS_CVAR( rs_hudTiming,		"0",	CVAR_ARCHIVE,	"Modo treino: mostra o tempo exato de cada bloqueio e o histórico dos últimos 10 (1 = ligado)" )
RS_CVAR( rs_hudTimingHold,	"8",	CVAR_ARCHIVE,	"Modo treino: segundos que o histórico de bloqueios fica na tela depois do último (0 = sempre)" )
RS_CVAR( rs_hudColorblind,	"0",	CVAR_ARCHIVE,	"Modo daltônico: troca cores por padrões (tracejado, cheio, duplo) (1 = ligado)" )
RS_CVAR( rs_hudChatScale,		"1.0",	CVAR_ARCHIVE,	"Tamanho do texto do chat (1.0 = normal; 1.5 = 50% maior)" )
RS_CVAR( rs_hudScale,			"1.0",	CVAR_ARCHIVE,	"Tamanho de todos os elementos da HUD do Resolve (1.0 = normal)" )

// RESOLVE 1.3.1: peso da guarda, Postura crítica e perfeito (cg_resolve_feel.c)
RS_CVAR( rs_shake,			"1",	CVAR_ARCHIVE,	"Tremor da câmera ao defender: cresce com a Postura e é maior no perfeito e na quebra (0 = desligado, 0.5 = leve, 1 = normal, 1.5 = forte)" )
RS_CVAR( rs_critSound,		"1",	CVAR_ARCHIVE,	"Postura crítica (a partir de 80): zumbido instável do sabre e uma batida grave que acelera (1 = ligado)" )
RS_CVAR( rs_critBar,			"1",	CVAR_ARCHIVE,	"Postura crítica (a partir de 80): a barra de Postura treme (1 = ligado)" )
RS_CVAR( rs_perfectRing,		"1",	CVAR_ARCHIVE,	"Depois de um perfeito, um anel se fecha na mira enquanto vale o dano a mais do contra-ataque (1 = ligado)" )
RS_CVAR( rs_perfectBlade,		"1",	CVAR_ARCHIVE,	"A lâmina de quem fez o perfeito fica branca por um instante (1 = ligado; não vale na lâmina do JKA, rs_trail 1)" )
RS_CVAR( rs_perfectTone,		"1",	CVAR_ARCHIVE,	"Um tom que sobe a cada perfeito seguido (1 = ligado)" )

// 1.3.3: contato das lâminas (cg_resolve_contact.c)
RS_CVAR( rs_contact,			"1",	CVAR_ARCHIVE,	"Ao defender, as lâminas se encostam, o golpe para por um instante e a faísca sai do cruzamento (1 = ligado, 0 = como antes). O tempo da guarda não muda" )
RS_CVAR( rs_contactStop,		"1",	CVAR_ARCHIVE,	"Quanto o golpe defendido para na tela (0 = não para, 1 = normal, 2 = o dobro). Só a animação; o tempo da guarda é o mesmo" )
RS_CVAR( rs_contactBody,		"1",	CVAR_ARCHIVE,	"Tranco do corpo quando as lâminas se chocam (0 = nenhum, 1 = normal, 2 = o dobro)" )
RS_CVAR( rs_contactDebug,		"0",	0,	"Para testes: 1 = distância entre as lâminas no console; 2 = e foto de lado; 3 = o mesmo sem corrigir; 4 = só a câmera de lado" )

// RESOLVE 1.3.1: números do perfil (cg_resolve_profile.c); o menu lê daqui
RS_CVAR( rs_profile,			"",		CVAR_ARCHIVE,	"Números do seu perfil, guardados neste computador (kills, duelos, perfeitos...). Veja em Personagem, Perfil; não edite à mão" )

// RESOLVE 1.3.0: duelos isolados e mensagens automáticas (cg_resolve_duel.c)
RS_CVAR( rs_duelView,			"0",	CVAR_ARCHIVE,	"Duelos dos outros: 0 = aparecem, 1 = translúcidos, 2 = escondidos (com os sons). Você sempre os atravessa, sem atrapalhar" )
RS_CVAR( rs_duelGlow,			"1",	CVAR_ARCHIVE,	"Brilho em volta de você e do adversário no seu duelo privado (1 = como no JKA; 0 = sem brilho)" )
RS_CVAR( rs_hudDuel,			"1",	CVAR_ARCHIVE,	"Aviso de troca de dimensão, placar do duelo e tempo que falta para desafiar (1 = ligado)" )
RS_CVAR( rs_msgEnter,			"",		CVAR_ARCHIVE,	"Mensagem que você manda no chat ao entrar no servidor (vazio = nenhuma)" )
RS_CVAR( rs_msgDuelStart,		"",		CVAR_ARCHIVE,	"Mensagem que você manda no chat ao começar um duelo; {nome} vira o nome do adversário (vazio = nenhuma)" )
RS_CVAR( rs_msgDuelWin,		"",		CVAR_ARCHIVE,	"Mensagem que você manda no chat ao vencer um duelo; {nome} vira o nome do adversário (vazio = nenhuma)" )
RS_CVAR( rs_msgDuelLose,		"",		CVAR_ARCHIVE,	"Mensagem que você manda no chat ao perder um duelo; {nome} vira o nome do adversário (vazio = nenhuma)" )
RS_CVAR( rs_msgDuelTo,		"0",	CVAR_ARCHIVE,	"Quem lê as suas mensagens de duelo: 0 = todos, 1 = só o adversário" )

// RESOLVE 1.0.4: Photo mode (as opções do painel ficam salvas no config)
RS_CVAR( rs_photoFormat,		"0",	CVAR_ARCHIVE,	"Photo mode: formato das fotos (0 = JPG qualidade 95, com a correção de brilho da tela; 1 = PNG sem perda)" )
RS_CVAR( rs_photoRange,		"2000",	CVAR_ARCHIVE,	"Photo mode no próprio jogo e em demos: distância máxima da câmera até o jogador, em unidades (0 = sem limite)" )
RS_CVAR( rs_photoSpeed,		"220",	CVAR_ARCHIVE,	"Photo mode: velocidade da câmera livre, em unidades por segundo (Shift = 3x, Ctrl = 1/4)" )
RS_CVAR( rs_photoFilter,		"0",	CVAR_ARCHIVE,	"Photo mode: filtro de cor (0 nenhum, 1 quente, 2 frio, 3 sépia, 4 noir, 5 Sith, 6 Jedi, 7 vívido)" )
RS_CVAR( rs_photoVignette,	"0",	CVAR_ARCHIVE,	"Photo mode: força da vinheta, de 0 a 100" )
RS_CVAR( rs_photoGrain,		"0",	CVAR_ARCHIVE,	"Photo mode: grão de filme (0 desligado, 1 leve, 2 forte)" )
RS_CVAR( rs_photoBars,		"0",	CVAR_ARCHIVE,	"Photo mode: faixas de cinema (0 nenhuma, 1 2.39:1, 2 1.85:1, 3 4:3, 4 1:1, 5 vertical 9:16)" )
RS_CVAR( rs_photoGuide,		"0",	CVAR_ARCHIVE,	"Photo mode: guia de composição, só na tela (0 nenhum, 1 terços, 2 proporção áurea, 3 centro)" )
RS_CVAR( rs_photoMark,		"0",	CVAR_ARCHIVE,	"Photo mode: marca RESOLVE no canto da foto e do vídeo (1 = ligada)" )
RS_CVAR( rs_photoVideoTime,	"6",	CVAR_ARCHIVE,	"Photo mode: duração do vídeo que segue o caminho de câmera, em segundos (2 a 60)" )
RS_CVAR( rs_photoVideoFps,	"30",	CVAR_ARCHIVE,	"Photo mode: quadros por segundo do vídeo gravado (10 a 60); avançar um quadro na demo anda um destes" )
RS_CVAR( rs_photoSmooth,		"50",	CVAR_ARCHIVE,	"Photo mode: suavização da câmera livre em vídeo e com a cena tocando, de 0 a 100 (0 = segue o mouse na hora)" )

// RESOLVE 1.0.4: lâmina, rastro, ragdoll e desmembramento (só o que você vê)
RS_CVAR( rs_trail,			"2",	CVAR_ARCHIVE,	"Sabre: 3 = rastro preciso, curto e nítido (como SFX Sabers); 2 = rastro do Resolve; 1 = lâmina e rastro originais do JKA; 0 = lâmina do Resolve sem rastro" )
RS_CVAR( rs_trailTime,		"18",	CVAR_ARCHIVE,	"Duração do rastro do Resolve, em ms (8 a 60; igual em qualquer taxa de quadros)" )
RS_CVAR( rs_trailTimeSharp,	"10",	CVAR_ARCHIVE,	"Duração do rastro preciso (rs_trail 3), em ms (3 a 40; igual em qualquer taxa de quadros)" )
RS_CVAR( rs_bladeGlow,		"1.0",	CVAR_ARCHIVE,	"Tamanho do brilho em volta da lâmina do Resolve (0.2 a 3.0)" )
RS_CVAR( rs_bladeCore,		"1.0",	CVAR_ARCHIVE,	"Grossura do núcleo branco da lâmina do Resolve (0.3 a 3.0)" )
RS_CVAR( rs_saberLights,		"8",	CVAR_ARCHIVE,	"Quantos sabres, os mais próximos, iluminam o cenário ao mesmo tempo: com muitos, é o que mais pesa no FPS (0 = todos)" )
RS_CVAR( rs_ragdoll,			"1",	CVAR_ARCHIVE,	"Corpo solto (ragdoll) na morte de personagens humanos, empurrado pelo golpe (1 = ligado)" )
RS_CVAR( rs_ragdollPush,		"1.0",	CVAR_ARCHIVE,	"Força do empurrão do golpe no corpo solto (0 = nenhuma, 1.0 = normal, até 3.0)" )
RS_CVAR( rs_dismemberView,	"2",	CVAR_ARCHIVE,	"Desmembramento que você vê: 0 = nada, 1 = só braços, mãos e pernas, 2 = tudo; o servidor decide se há corte (rs_dismember)" )

// RESOLVE 1.0.4: cor livre das lâminas ("RRGGBB"; vazio = cor normal). Vai ao servidor e aos outros jogadores.
RS_CVAR( rs_rgb1,				"",		CVAR_ARCHIVE|CVAR_USERINFO,	"Cor livre da lâmina do sabre 1, em RRGGBB (exemplo: 00FFC8); vazio = cor normal" )
RS_CVAR( rs_rgb2,				"",		CVAR_ARCHIVE|CVAR_USERINFO,	"Cor livre da lâmina do sabre 2, em RRGGBB; vazio = cor normal" )

// RESOLVE 1.3.4: o servidor sabe quem tem o mod, em que versão, e em que idioma responder
RS_CVAR( rs_client,			RS_NET_VERSION,	CVAR_ROM|CVAR_USERINFO,	"Versão das regras de rede deste jogador, para o servidor (somente leitura)" )
RS_CVAR( rs_clang,			"en",	CVAR_ROM|CVAR_USERINFO,	"Idioma do menu, para o servidor responder nele (somente leitura)" )

// RESOLVE 1.1.0: conjunto de estilos de luta, com um sabre (vai para o servidor no userinfo)
RS_CVAR( rs_styleMain,		"0",	CVAR_ARCHIVE|CVAR_USERINFO,	"Estilos de luta com um sabre: 0 = Rápido, Médio e Forte; 4 = Desann e mais um; 5 = Tavion e mais um; 6 = Saber & Blaster Pistol (alternativo seguro mira, ataque atira)" )
RS_CVAR( rs_stylePair,		"2",	CVAR_ARCHIVE|CVAR_USERINFO,	"O estilo que acompanha Desann ou Tavion: 1 = Rápido, 2 = Médio, 3 = Forte" )

// RESOLVE 1.1.0: coldre (cg_resolve_holster.c)
RS_CVAR( rs_holster,			"1",	CVAR_ARCHIVE,	"Sabre guardado à mostra quando você está com outra arma: cintura, um de cada lado com dois sabres, costas com o bastão (1 = ligado)" )
RS_CVAR( rs_holsterAuto,		"3",	CVAR_ARCHIVE,	"Segundos com a lâmina apagada até o cabo ir sozinho da mão para o coldre. Atacar ou acender traz de volta na hora (0 = fica na mão)" )
RS_CVAR( rs_gunHolster,		"8",	CVAR_ARCHIVE,	"Segundos sem mirar nem atirar até a arma de fogo ir sozinha para o coldre (pistola na perna, as outras nas costas). Mirar traz de volta na hora (0 = fica na mão)" )
RS_CVAR( rs_gunZoom,			"0.8",	CVAR_ARCHIVE,	"Zoom ao mirar com arma de fogo: quanto da vista fica (0.4 = zoom forte, 0.8 = leve, 1 = sem zoom)" )
RS_CVAR( rs_aimCam,			"1",	CVAR_ARCHIVE,	"Mirando em terceira pessoa, a câmera chega perto e vai para o ombro direito (0 = fica onde está)" )
// RESOLVE 1.2.2: sabre e pistola (cg_resolve_pistol.c)
RS_CVAR( rs_pistolStyle,		"5",	CVAR_ARCHIVE|CVAR_USERINFO,	"Golpes do estilo Saber & Blaster Pistol (rs_styleMain 6): 4 = Desann, 5 = Tavion" )
RS_CVAR( rs_pistolPose,		"1",	CVAR_ARCHIVE|CVAR_USERINFO,	"Pose da mira com a pistola, vista por todos: 1 = sabre recolhido atrás (raios da Força), 2 = sabre baixo ao lado (provocação)" )
RS_CVAR( rs_pistolCam,		"0",	CVAR_ARCHIVE,	"Ombro da câmera ao mirar com a pistola na mão esquerda: 0 = esquerdo, 1 = direito" )
RS_CVAR( rs_pistolDebug,		"0",	0,	"Escreve no console a distância do cano da pistola à linha do tiro (para testes)" )
RS_CVAR( rs_aimReticle,		"1",	CVAR_ARCHIVE,	"Mira própria de cada arma de fogo em volta do ponto: abre no ar ou correndo e mostra a carga do tiro especial (0 = só o ponto)" )
RS_CVAR( rs_aimDim,			"0.35",	CVAR_ARCHIVE,	"Opacidade do ponto da mira com a arma baixa, sem mirar (1 = igual à da mira erguida)" )
RS_CVAR( rs_holsterHold,		"400",	CVAR_ARCHIVE,	"Segurar a tecla do sabre por estes ms guarda o cabo de verdade e deixa as mãos livres (0 = desligado, a tecla só liga e apaga)" )
RS_CVAR( rs_holsterStaff,		"0",	CVAR_ARCHIVE,	"Onde fica o bastão guardado: 0 = nas costas, 1 = na cintura" )
