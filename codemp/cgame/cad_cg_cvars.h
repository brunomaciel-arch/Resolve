/*
===========================================================================
CADENCE — lista de cvars do cliente (HUD e efeitos visuais)

Formato: CAD_CVAR( nome, valor padrão, flags, descrição em português )

Expandida em cg_xcvar.h (registro) e em cg_cadence.c (tabela do /cad_info).
Todas são opções pessoais de cada jogador e ficam salvas no config.
===========================================================================
*/

// CADENCE: sem include guard de propósito — este arquivo é expandido várias vezes.

#ifndef CAD_CVAR
	#error "defina CAD_CVAR antes de incluir cad_cg_cvars.h"
#endif

CAD_CVAR( cad_hudRing,			"1",	CVAR_ARCHIVE,	"Anel de guarda em volta da mira enquanto o bloqueio está pressionado (1 = ligado)" )
CAD_CVAR( cad_hudStamina,		"1",	CVAR_ARCHIVE,	"Barra de stamina no canto inferior direito (1 = ligada)" )
CAD_CVAR( cad_hudX,				"0",	CVAR_ARCHIVE,	"Desloca a barra de stamina na horizontal, em pixels da tela virtual 640x480" )
CAD_CVAR( cad_hudY,				"0",	CVAR_ARCHIVE,	"Desloca a barra de stamina na vertical, em pixels da tela virtual 640x480" )
CAD_CVAR( cad_hudText,			"1",	CVAR_ARCHIVE,	"Etiqueta de resultado abaixo da mira (PERFEITO, BLOQUEIO, RUIM) (1 = ligada)" )
CAD_CVAR( cad_hudTextTime,		"600",	CVAR_ARCHIVE,	"Tempo, em ms, que a etiqueta de resultado fica na tela" )
CAD_CVAR( cad_hudFlash,			"1",	CVAR_ARCHIVE,	"Flash na borda da tela no bloqueio perfeito e na guarda quebrada (1 = ligado)" )
CAD_CVAR( cad_hudTiming,		"0",	CVAR_ARCHIVE,	"Modo treino: mostra o tempo exato de cada bloqueio e o histórico dos últimos 10 (1 = ligado)" )
CAD_CVAR( cad_hudColorblind,	"0",	CVAR_ARCHIVE,	"Modo daltônico: troca cores por padrões (tracejado, cheio, duplo) (1 = ligado)" )
CAD_CVAR( cad_hudScale,			"1.0",	CVAR_ARCHIVE,	"Tamanho de todos os elementos da HUD do CADENCE (1.0 = normal)" )
