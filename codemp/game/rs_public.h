/*
===========================================================================
RESOLVE — mod de combate de sabre para OpenJK (um projeto SDG)

Este arquivo é compartilhado entre o servidor (game) e o cliente (cgame).
Tudo o que os dois lados precisam combinar fica aqui: versão, botões,
parâmetros de combate e o significado dos valores em ps.stats[].

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: cabeçalho público do mod (game + cgame)
#pragma once

#define RS_NAME				"Resolve"
#define RS_VERSION				"0.2.2-fase2"

// RESOLVE: botões.
// O cliente do OpenJK envia 16 bits de botões (+button0 a +button15).
// Os bits 0-11 já são usados pelo jogo base.
//  - bit 12: bloqueio. O comando +rs_block (cgame) aperta este botão.
//  - bit 13: finta. O cgame dá um toque neste botão quando o jogador usa
//            a tecla de ligar/desligar o sabre no meio de um golpe.
#define RS_BLOCK_BUTTON_INDEX	12
#define BUTTON_RS_BLOCK		(1 << RS_BLOCK_BUTTON_INDEX)	// 4096
#define RS_FEINT_BUTTON_INDEX	13
#define BUTTON_RS_FEINT		(1 << RS_FEINT_BUTTON_INDEX)	// 8192

// RESOLVE: limites de valores guardados em ps.stats[].
// ps.stats[] viaja pela rede como short (16 bits com sinal), então
// nenhum valor pode passar de 32767.
#define RS_STAT_MAXVALUE		32000

/*
Significado dos slots de ps.stats[] (enum em bg_public.h):

  STAT_RS_STAMINA  0 a rs_staminaMax.
  STAT_RS_GUARD    > 0: bloqueio pressionado; valor = 1 + ms de guarda.
                    <= 0: solto; valor = -(1 + ms desde que soltou).
                    Um só número guarda o tempo de guarda e o tempo para o
                    anti-spam, porque os dois nunca valem ao mesmo tempo.
  STAT_RS_BREAK    ms que faltam da guarda quebrada (0 = guarda livre).
  STAT_RS_FLAGS    bits RS_FLAG_* abaixo.
  STAT_RS_SWING    > 0: golpe em andamento; valor = 1 + ms desde o início.
                    < 0: golpe acabou; faltam -valor ms de postura de prontidão.
                    0: parado, sabre relaxado.
*/
#define RS_FLAG_MASHLOCK		0x0001	// esta pressão do bloqueio não pode dar perfeito (anti-spam)
#define RS_FLAG_BTN_BLOCK		0x0002	// botão de bloqueio estava apertado no quadro anterior
#define RS_FLAG_BTN_FEINT		0x0004	// botão de finta estava apertado no quadro anterior
#define RS_FLAG_STAGGER		0x0008	// bloqueio perfeito pendente: somar rs_pbStagger ao weaponTime
#define RS_FLAG_FEINTED		0x0010	// acabou de fintar (o servidor lê e limpa, para o rs_debug)
#define RS_FLAG_OPENING		0x0020	// golpe especial acabou: aplicar a abertura no próximo quadro
#define RS_FLAG_EXPOSED		0x0040	// a guarda quebrada atual é a abertura de um especial (não falta de stamina)
#define RS_FLAG_HEAVY			0x0080	// guarda pesada: na guarda andando devagar ou parado

/*
===========================================================================
Parâmetros de combate

Uma struct com um campo int para cada cvar de rs_cvars.h, com o mesmo
nome. O servidor preenche a partir das cvars; o cliente preenche a partir
da configstring de sistema que o servidor envia. Assim o código bg_*
(previsão de movimento) usa os mesmos números nos dois lados.
===========================================================================
*/

typedef struct rsParams_s {
	#define RS_CVAR( name, defVal, flags, desc ) int name;
		#include "rs_cvars.h"
	#undef RS_CVAR
} rsParams_t;

extern rsParams_t rsParams;

// RESOLVE: resultado de um golpe contra quem está (ou não) na guarda
typedef enum rsBlockResult_e {
	RS_BLOCK_NONE,			// sem bloqueio: dano inteiro
	RS_BLOCK_PERFECT,		// perfeito: sem dano, defensor ganha stamina, atacante perde e atrasa
	RS_BLOCK_NORMAL,		// normal: sem dano, defensor gasta stamina
	RS_BLOCK_POOR,			// ruim: parte do dano passa, defensor gasta mais stamina
	RS_BLOCK_BROKEN,		// guarda quebrada: a stamina acabou, dano inteiro e 600 ms sem bloquear
	RS_BLOCK_NUM
} rsBlockResult_t;

// RESOLVE: utilidades compartilhadas (rs_shared.c)
void		RS_ToAscii( char *s );
void		RS_ParamsDefault( rsParams_t *p );
void		RS_ParamsFromInfo( rsParams_t *p, const char *systemInfo );
const char	*RS_ResultName( rsBlockResult_t result );

// RESOLVE: estado do jogador (rs_shared.c). Funcionam no servidor e na previsão.
int			RS_GuardMs( const playerState_t *ps );			// ms de guarda, ou -1 se solto
int			RS_MsSinceRelease( const playerState_t *ps );	// ms desde que soltou o bloqueio
qboolean	RS_IsGuarding( const playerState_t *ps );		// guarda erguida e não quebrada
qboolean	RS_InSwingMove( int saberMove );				// início, golpe, transição ou especial
qboolean	RS_IsSpecialMove( int saberMove );				// golpe especial de sabre (chute não conta)
qboolean	RS_SaberRelaxed( const playerState_t *ps );	// sabre abaixado (pose de desarmado)
qboolean	RS_CanFeint( const playerState_t *ps );		// pode cancelar o golpe agora
void		RS_AddStamina( playerState_t *ps, int delta );	// soma, limita e dispara a guarda quebrada
int			RS_ScaleCost( int cost, qboolean heavy );		// custo com o desconto da guarda pesada
void		RS_HeavyParams( rsParams_t *p );				// troca os limites pelos da guarda pesada
