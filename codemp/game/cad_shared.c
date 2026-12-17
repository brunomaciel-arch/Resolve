/*
===========================================================================
CADENCE — utilidades compiladas tanto no servidor (game) quanto no
cliente (cgame).

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: arquivo novo do mod

#include "qcommon/q_shared.h"
#include "bg_public.h"

// funções do jogo base usadas aqui (bg_panimate.c / bg_pmove.c)
qboolean PM_SaberInStart( int move );
qboolean PM_SaberInTransition( int move );
qboolean BG_SabersOff( playerState_t *ps );

// Parâmetros de combate deste módulo (servidor ou cliente).
cadParams_t cadParams;

/*
CAD_ToAscii

O console do JKA não desenha UTF-8: "ç" ou "ã" viram lixo na tela.
As descrições do mod são escritas em português correto no código e
convertidas aqui, no momento de imprimir, para letras sem acento.
Funciona no próprio buffer (o texto só diminui).
*/
void CAD_ToAscii( char *s ) {
	const unsigned char	*in = (const unsigned char *)s;
	char				*out = s;

	while ( *in ) {
		unsigned char c = *in;

		if ( c < 0x80 ) {
			*out++ = (char)c;
			in++;
			continue;
		}

		// Latin-1 em UTF-8: 0xC3 seguido de um byte
		if ( c == 0xC3 && in[1] ) {
			unsigned char d = in[1];
			char r = '?';

			if      ( d >= 0xA0 && d <= 0xA5 ) r = 'a';
			else if ( d == 0xA7 )              r = 'c';
			else if ( d >= 0xA8 && d <= 0xAB ) r = 'e';
			else if ( d >= 0xAC && d <= 0xAF ) r = 'i';
			else if ( d == 0xB1 )              r = 'n';
			else if ( d >= 0xB2 && d <= 0xB6 ) r = 'o';
			else if ( d >= 0xB9 && d <= 0xBC ) r = 'u';
			else if ( d >= 0x80 && d <= 0x85 ) r = 'A';
			else if ( d == 0x87 )              r = 'C';
			else if ( d >= 0x88 && d <= 0x8B ) r = 'E';
			else if ( d >= 0x8C && d <= 0x8F ) r = 'I';
			else if ( d == 0x91 )              r = 'N';
			else if ( d >= 0x92 && d <= 0x96 ) r = 'O';
			else if ( d >= 0x99 && d <= 0x9C ) r = 'U';

			*out++ = r;
			in += 2;
			continue;
		}

		// travessão e sinal de menos tipográfico (E2 80 93/94, E2 88 92) viram '-'
		if ( c == 0xE2 && in[1] && in[2] ) {
			if ( ( in[1] == 0x80 && ( in[2] == 0x93 || in[2] == 0x94 ) ) || ( in[1] == 0x88 && in[2] == 0x92 ) )
				*out++ = '-';
			else
				*out++ = '?';
			in += 3;
			continue;
		}

		// qualquer outro caractere multibyte: pula o caractere inteiro
		in++;
		while ( ( *in & 0xC0 ) == 0x80 )
			in++;
		*out++ = '?';
	}

	*out = '\0';
}

/*
===========================================================================
Parâmetros
===========================================================================
*/

// Valores padrão de cad_cvars.h.
void CAD_ParamsDefault( cadParams_t *p ) {
	#define CAD_CVAR( name, defVal, flags, desc ) p->name = atoi( defVal );
		#include "cad_cvars.h"
	#undef CAD_CVAR
}

/*
Lê os parâmetros da configstring de sistema (CS_SYSTEMINFO) que o servidor
envia. Só as cvars marcadas com CVAR_SYSTEMINFO viajam; as outras ficam
no padrão. Se o servidor não roda o CADENCE, o combate fica desligado
no cliente, para a previsão bater com o JKA original.
*/
void CAD_ParamsFromInfo( cadParams_t *p, const char *systemInfo ) {
	const char *v;

	CAD_ParamsDefault( p );

	#define CAD_CVAR( name, defVal, flags, desc ) \
		if ( (flags) & CVAR_SYSTEMINFO ) { \
			v = Info_ValueForKey( systemInfo, #name ); \
			if ( v[0] ) \
				p->name = atoi( v ); \
		}
		#include "cad_cvars.h"
	#undef CAD_CVAR

	if ( !Info_ValueForKey( systemInfo, "cad_enable" )[0] )
		p->cad_enable = 0;
}

const char *CAD_ResultName( cadBlockResult_t result ) {
	switch ( result ) {
	case CAD_BLOCK_PERFECT:	return "PERFEITO";
	case CAD_BLOCK_NORMAL:	return "BLOQUEIO";
	case CAD_BLOCK_POOR:	return "RUIM";
	case CAD_BLOCK_BROKEN:	return "GUARDA QUEBRADA";
	case CAD_BLOCK_NONE:
	default:				return "SEM BLOQUEIO";
	}
}

/*
===========================================================================
Estado do jogador (ver o significado dos stats em cad_public.h)
===========================================================================
*/

int CAD_GuardMs( const playerState_t *ps ) {
	if ( ps->stats[STAT_CAD_GUARD] > 0 )
		return ps->stats[STAT_CAD_GUARD] - 1;
	return -1;
}

int CAD_MsSinceRelease( const playerState_t *ps ) {
	if ( ps->stats[STAT_CAD_GUARD] > 0 )
		return 0;
	if ( ps->stats[STAT_CAD_GUARD] == 0 )	// nunca apertou
		return CAD_STAT_MAXVALUE;
	return -ps->stats[STAT_CAD_GUARD] - 1;
}

qboolean CAD_IsGuarding( const playerState_t *ps ) {
	return ( cadParams.cad_enable
		&& ps->stats[STAT_CAD_GUARD] > 0
		&& ps->stats[STAT_CAD_BREAK] <= 0 ) ? qtrue : qfalse;
}

qboolean CAD_InSwingMove( int saberMove ) {
	return ( PM_SaberInStart( saberMove )
		|| PM_SaberInTransition( saberMove )
		|| BG_SaberInAttack( saberMove )
		|| BG_SaberInSpecial( saberMove ) ) ? qtrue : qfalse;
}

// Golpe especial de sabre: estocada, kata, salto... Chutes ficam de fora.
qboolean CAD_IsSpecialMove( int saberMove ) {
	return ( BG_SaberInSpecial( saberMove ) && !BG_KickMove( saberMove ) ) ? qtrue : qfalse;
}

/*
Sabre relaxado: ligado, mas abaixado na pose de desarmado. Vale quando o
jogador não ataca, não está na guarda e não está reagindo a outro sabre.
*/
qboolean CAD_SaberRelaxed( const playerState_t *ps ) {
	if ( !cadParams.cad_enable )
		return qfalse;
	if ( ps->weapon != WP_SABER )
		return qfalse;
	if ( CAD_IsGuarding( ps ) )
		return qfalse;
	if ( ps->stats[STAT_CAD_SWING] != 0 )
		return qfalse;
	if ( ps->saberBlocked )
		return qfalse;
	if ( ps->saberMove != LS_READY && ps->saberMove != LS_NONE )
		return qfalse;
	return qtrue;
}

/*
Finta: só no começo do golpe (cad_feintWindow) e nunca em golpe especial.
*/
qboolean CAD_CanFeint( const playerState_t *ps ) {
	int swing = ps->stats[STAT_CAD_SWING];
	int move = ps->saberMove;

	if ( !cadParams.cad_enable || cadParams.cad_feintWindow <= 0 )
		return qfalse;
	if ( ps->weapon != WP_SABER || ps->saberInFlight )
		return qfalse;
	if ( BG_SabersOff( (playerState_t *)ps ) )
		return qfalse;
	if ( swing <= 0 || swing - 1 > cadParams.cad_feintWindow )
		return qfalse;
	if ( BG_SaberInSpecial( move ) )
		return qfalse;
	if ( !PM_SaberInStart( move ) && !PM_SaberInTransition( move ) && !BG_SaberInAttack( move ) )
		return qfalse;
	return qtrue;
}

int CAD_ScaleCost( int cost, qboolean heavy ) {
	int pct = cadParams.cad_heavyGuardCost;

	if ( !heavy || cost <= 0 )
		return cost;
	if ( pct < 0 )
		pct = 0;
	if ( pct > 100 )
		pct = 100;
	return ( cost * pct ) / 100;
}

// Guarda pesada: custos menores, normal por mais tempo, ruim deixa passar menos dano.
void CAD_HeavyParams( cadParams_t *p ) {
	int pct = p->cad_heavyGuardCost;

	if ( pct < 0 )
		pct = 0;
	if ( pct > 100 )
		pct = 100;
	p->cad_blockNormalCost = ( p->cad_blockNormalCost * pct ) / 100;
	p->cad_blockPoorCost = ( p->cad_blockPoorCost * pct ) / 100;
	if ( p->cad_heavyNormalMax > p->cad_blockNormalMax )
		p->cad_blockNormalMax = p->cad_heavyNormalMax;
	if ( p->cad_heavyPoorDamage < p->cad_blockPoorDamage )
		p->cad_blockPoorDamage = p->cad_heavyPoorDamage;
}

/*
Soma (ou tira) stamina, sem passar dos limites. Se a stamina chega a zero
agora, começa a guarda quebrada.
*/
void CAD_AddStamina( playerState_t *ps, int delta ) {
	int max = cadParams.cad_staminaMax;
	int old = ps->stats[STAT_CAD_STAMINA];
	int val = old + delta;

	if ( max < 1 )
		max = 1;
	if ( max > CAD_STAT_MAXVALUE )
		max = CAD_STAT_MAXVALUE;

	if ( val < 0 )
		val = 0;
	if ( val > max )
		val = max;

	ps->stats[STAT_CAD_STAMINA] = val;

	if ( old > 0 && val == 0 && cadParams.cad_guardBreakTime > 0 ) {
		ps->stats[STAT_CAD_BREAK] = cadParams.cad_guardBreakTime > CAD_STAT_MAXVALUE ? CAD_STAT_MAXVALUE : cadParams.cad_guardBreakTime;
	}
}
