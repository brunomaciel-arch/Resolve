/*
===========================================================================
CADENCE — mod de combate de sabre para OpenJK (um projeto SDG)

Este arquivo é compartilhado entre o servidor (game) e o cliente (cgame).
Tudo o que os dois lados precisam combinar fica aqui: versão, botões,
parâmetros de combate e o significado dos valores em ps.stats[].

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: cabeçalho público do mod (game + cgame)
#pragma once

#define CAD_NAME				"CADENCE"
#define CAD_VERSION				"0.2.2-fase2"

// CADENCE: botões.
// O cliente do OpenJK envia 16 bits de botões (+button0 a +button15).
// Os bits 0-11 já são usados pelo jogo base.
//  - bit 12: bloqueio. O comando +cad_block (cgame) aperta este botão.
//  - bit 13: finta. O cgame dá um toque neste botão quando o jogador usa
//            a tecla de ligar/desligar o sabre no meio de um golpe.
#define CAD_BLOCK_BUTTON_INDEX	12
#define BUTTON_CAD_BLOCK		(1 << CAD_BLOCK_BUTTON_INDEX)	// 4096
#define CAD_FEINT_BUTTON_INDEX	13
#define BUTTON_CAD_FEINT		(1 << CAD_FEINT_BUTTON_INDEX)	// 8192

// CADENCE: limites de valores guardados em ps.stats[].
// ps.stats[] viaja pela rede como short (16 bits com sinal), então
// nenhum valor pode passar de 32767.
#define CAD_STAT_MAXVALUE		32000

/*
Significado dos slots de ps.stats[] (enum em bg_public.h):

  STAT_CAD_STAMINA  0 a cad_staminaMax.
  STAT_CAD_GUARD    > 0: bloqueio pressionado; valor = 1 + ms de guarda.
                    <= 0: solto; valor = -(1 + ms desde que soltou).
                    Um só número guarda o tempo de guarda e o tempo para o
                    anti-spam, porque os dois nunca valem ao mesmo tempo.
  STAT_CAD_BREAK    ms que faltam da guarda quebrada (0 = guarda livre).
  STAT_CAD_FLAGS    bits CAD_FLAG_* abaixo.
  STAT_CAD_SWING    > 0: golpe em andamento; valor = 1 + ms desde o início.
                    < 0: golpe acabou; faltam -valor ms de postura de prontidão.
                    0: parado, sabre relaxado.
*/
#define CAD_FLAG_MASHLOCK		0x0001	// esta pressão do bloqueio não pode dar perfeito (anti-spam)
#define CAD_FLAG_BTN_BLOCK		0x0002	// botão de bloqueio estava apertado no quadro anterior
#define CAD_FLAG_BTN_FEINT		0x0004	// botão de finta estava apertado no quadro anterior
#define CAD_FLAG_STAGGER		0x0008	// bloqueio perfeito pendente: somar cad_pbStagger ao weaponTime
#define CAD_FLAG_FEINTED		0x0010	// acabou de fintar (o servidor lê e limpa, para o cad_debug)
#define CAD_FLAG_OPENING		0x0020	// golpe especial acabou: aplicar a abertura no próximo quadro
#define CAD_FLAG_EXPOSED		0x0040	// a guarda quebrada atual é a abertura de um especial (não falta de stamina)
#define CAD_FLAG_HEAVY			0x0080	// guarda pesada: na guarda andando devagar ou parado

/*
===========================================================================
Parâmetros de combate

Uma struct com um campo int para cada cvar de cad_cvars.h, com o mesmo
nome. O servidor preenche a partir das cvars; o cliente preenche a partir
da configstring de sistema que o servidor envia. Assim o código bg_*
(previsão de movimento) usa os mesmos números nos dois lados.
===========================================================================
*/

typedef struct cadParams_s {
	#define CAD_CVAR( name, defVal, flags, desc ) int name;
		#include "cad_cvars.h"
	#undef CAD_CVAR
} cadParams_t;

extern cadParams_t cadParams;

// CADENCE: resultado de um golpe contra quem está (ou não) na guarda
typedef enum cadBlockResult_e {
	CAD_BLOCK_NONE,			// sem bloqueio: dano inteiro
	CAD_BLOCK_PERFECT,		// perfeito: sem dano, defensor ganha stamina, atacante perde e atrasa
	CAD_BLOCK_NORMAL,		// normal: sem dano, defensor gasta stamina
	CAD_BLOCK_POOR,			// ruim: parte do dano passa, defensor gasta mais stamina
	CAD_BLOCK_BROKEN,		// guarda quebrada: a stamina acabou, dano inteiro e 600 ms sem bloquear
	CAD_BLOCK_NUM
} cadBlockResult_t;

// CADENCE: utilidades compartilhadas (cad_shared.c)
void		CAD_ToAscii( char *s );
void		CAD_ParamsDefault( cadParams_t *p );
void		CAD_ParamsFromInfo( cadParams_t *p, const char *systemInfo );
const char	*CAD_ResultName( cadBlockResult_t result );

// CADENCE: estado do jogador (cad_shared.c). Funcionam no servidor e na previsão.
int			CAD_GuardMs( const playerState_t *ps );			// ms de guarda, ou -1 se solto
int			CAD_MsSinceRelease( const playerState_t *ps );	// ms desde que soltou o bloqueio
qboolean	CAD_IsGuarding( const playerState_t *ps );		// guarda erguida e não quebrada
qboolean	CAD_InSwingMove( int saberMove );				// início, golpe, transição ou especial
qboolean	CAD_IsSpecialMove( int saberMove );				// golpe especial de sabre (chute não conta)
qboolean	CAD_SaberRelaxed( const playerState_t *ps );	// sabre abaixado (pose de desarmado)
qboolean	CAD_CanFeint( const playerState_t *ps );		// pode cancelar o golpe agora
void		CAD_AddStamina( playerState_t *ps, int delta );	// soma, limita e dispara a guarda quebrada
int			CAD_ScaleCost( int cost, qboolean heavy );		// custo com o desconto da guarda pesada
void		CAD_HeavyParams( cadParams_t *p );				// troca os limites pelos da guarda pesada
