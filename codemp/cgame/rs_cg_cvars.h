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

RS_CVAR( rs_hudStyle,			"1",	CVAR_ARCHIVE,	"1 = HUD completa do Resolve (Postura em cima da vida); 2 = HUD completa e a Postura no centro; 0 = HUD do JKA e a Postura no centro" )
RS_CVAR( rs_hudRing,			"1",	CVAR_ARCHIVE,	"Anel de guarda em volta da mira enquanto o bloqueio está pressionado (1 = ligado)" )
RS_CVAR( rs_hudPosture,		"1",	CVAR_ARCHIVE,	"Barra de Postura (1 = ligada)" )
RS_CVAR( rs_hudX,				"0",	CVAR_ARCHIVE,	"Desloca a barra de Postura (ou o canto da vida, na HUD completa) na horizontal, em pixels da tela virtual 640x480" )
RS_CVAR( rs_hudY,				"0",	CVAR_ARCHIVE,	"Desloca a barra de Postura (ou os cantos de baixo, na HUD completa) na vertical, em pixels da tela virtual 640x480" )
RS_CVAR( rs_hudEnemy,			"1",	CVAR_ARCHIVE,	"Barra de Postura pequena sobre a cabeça dos adversários (1 = ligada)" )
RS_CVAR( rs_hudText,			"1",	CVAR_ARCHIVE,	"Etiqueta de resultado abaixo da mira (PERFEITO, BLOQUEIO, RUIM) (1 = ligada)" )
RS_CVAR( rs_hudTextTime,		"600",	CVAR_ARCHIVE,	"Tempo, em ms, que a etiqueta de resultado fica na tela" )
RS_CVAR( rs_hudFlash,			"1",	CVAR_ARCHIVE,	"Flash na borda da tela no bloqueio perfeito e na postura quebrada (1 = ligado)" )
RS_CVAR( rs_hudTiming,		"0",	CVAR_ARCHIVE,	"Modo treino: mostra o tempo exato de cada bloqueio e o histórico dos últimos 10 (1 = ligado)" )
RS_CVAR( rs_hudTimingHold,	"8",	CVAR_ARCHIVE,	"Modo treino: segundos que o histórico de bloqueios fica na tela depois do último (0 = sempre)" )
RS_CVAR( rs_hudColorblind,	"0",	CVAR_ARCHIVE,	"Modo daltônico: troca cores por padrões (tracejado, cheio, duplo) (1 = ligado)" )
RS_CVAR( rs_hudChatScale,		"1.0",	CVAR_ARCHIVE,	"Tamanho do texto do chat (1.0 = normal; 1.5 = 50% maior; vale também na interface clássica)" )
RS_CVAR( rs_hudScale,			"1.0",	CVAR_ARCHIVE,	"Tamanho de todos os elementos da HUD do Resolve (1.0 = normal)" )
