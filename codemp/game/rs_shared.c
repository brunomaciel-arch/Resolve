/*
===========================================================================
RESOLVE — utilidades compiladas tanto no servidor (game) quanto no
cliente (cgame).

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "qcommon/q_shared.h"
#include "bg_public.h"

// funções do jogo base usadas aqui (bg_panimate.c / bg_pmove.c)
qboolean PM_SaberInStart( int move );
qboolean PM_SaberInTransition( int move );
qboolean BG_SabersOff( playerState_t *ps );

// Parâmetros de combate deste módulo (servidor ou cliente).
rsParams_t rsParams;

// RESOLVE 1.0.4: cor livre de lâmina, exatamente "RRGGBB" em hexadecimal
qboolean RS_ValidRGB( const char *hex ) {
	int i;
	if ( !hex )
		return qfalse;
	for ( i = 0; i < 6; i++ )
		if ( !( ( hex[i] >= '0' && hex[i] <= '9' ) || ( hex[i] >= 'a' && hex[i] <= 'f' ) || ( hex[i] >= 'A' && hex[i] <= 'F' ) ) )
			return qfalse;
	return hex[6] ? qfalse : qtrue;
}

/*
RS_ToAscii

O console do JKA não desenha UTF-8: "ç" ou "ã" viram lixo na tela.
As descrições do mod são escritas em português correto no código e
convertidas aqui, no momento de imprimir, para letras sem acento.
Funciona no próprio buffer (o texto só diminui).
*/
void RS_ToAscii( char *s ) {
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

// Valores padrão de rs_cvars.h.
void RS_ParamsDefault( rsParams_t *p ) {
	#define RS_CVAR( name, defVal, flags, desc ) p->name = atoi( defVal );
		#include "rs_cvars.h"
	#undef RS_CVAR
}

/*
Lê os parâmetros da configstring de sistema (CS_SYSTEMINFO) que o servidor
envia. Só as cvars marcadas com CVAR_SYSTEMINFO viajam; as outras ficam
no padrão. Se o servidor não roda o RESOLVE, o combate fica desligado
no cliente, para a previsão bater com o JKA original.
*/
void RS_ParamsFromInfo( rsParams_t *p, const char *systemInfo ) {
	const char *v;

	RS_ParamsDefault( p );

	#define RS_CVAR( name, defVal, flags, desc ) \
		if ( (flags) & CVAR_SYSTEMINFO ) { \
			v = Info_ValueForKey( systemInfo, #name ); \
			if ( v[0] ) \
				p->name = atoi( v ); \
		}
		#include "rs_cvars.h"
	#undef RS_CVAR

	if ( !Info_ValueForKey( systemInfo, "rs_enable" )[0] )
		p->rs_enable = 0;
}

const char *RS_ResultName( rsBlockResult_t result ) {
	switch ( result ) {
	case RS_BLOCK_PERFECT:	return "PERFEITO";
	case RS_BLOCK_NORMAL:	return "BLOQUEIO";
	case RS_BLOCK_POOR:		return "RUIM";
	case RS_BLOCK_NONE:
	default:				return "SEM BLOQUEIO";
	}
}

/*
===========================================================================
Estado do jogador (ver o significado dos stats em rs_public.h)
===========================================================================
*/

int RS_GuardMs( const playerState_t *ps ) {
	if ( ps->stats[STAT_RS_GUARD] > 0 )
		return ps->stats[STAT_RS_GUARD] - 1;
	return -1;
}

int RS_MsSinceRelease( const playerState_t *ps ) {
	if ( ps->stats[STAT_RS_GUARD] > 0 )
		return 0;
	if ( ps->stats[STAT_RS_GUARD] == 0 )	// nunca apertou
		return RS_STAT_MAXVALUE;
	return -ps->stats[STAT_RS_GUARD] - 1;
}

qboolean RS_IsGuarding( const playerState_t *ps ) {
	return ( rsParams.rs_enable
		&& ps->stats[STAT_RS_GUARD] > 0
		&& ps->stats[STAT_RS_BREAK] <= 0 ) ? qtrue : qfalse;
}

qboolean RS_InSwingMove( int saberMove ) {
	return ( PM_SaberInStart( saberMove )
		|| PM_SaberInTransition( saberMove )
		|| BG_SaberInAttack( saberMove )
		|| BG_SaberInSpecial( saberMove ) ) ? qtrue : qfalse;
}

// Golpe especial de sabre: estocada, kata, salto... Chutes ficam de fora.
qboolean RS_IsSpecialMove( int saberMove ) {
	return ( BG_SaberInSpecial( saberMove ) && !BG_KickMove( saberMove ) ) ? qtrue : qfalse;
}

/*
Sabre relaxado: ligado, mas abaixado na pose de desarmado. Vale quando o
jogador não ataca, não está na guarda e não está reagindo a outro sabre.
*/
qboolean RS_SaberRelaxed( const playerState_t *ps ) {
	if ( !rsParams.rs_enable )
		return qfalse;
	if ( ps->weapon != WP_SABER )
		return qfalse;
	if ( RS_IsGuarding( ps ) )
		return qfalse;
	if ( ps->stats[STAT_RS_SWING] != 0 )
		return qfalse;
	if ( ps->saberBlocked )
		return qfalse;
	if ( ps->saberMove != LS_READY && ps->saberMove != LS_NONE )
		return qfalse;
	return qtrue;
}

/*
Finta: só no começo do golpe (rs_feintWindow) e nunca em golpe especial.
*/
qboolean RS_CanFeint( const playerState_t *ps ) {
	int swing = ps->stats[STAT_RS_SWING];
	int move = ps->saberMove;

	if ( !rsParams.rs_enable || rsParams.rs_feintWindow <= 0 )
		return qfalse;
	if ( ps->weapon != WP_SABER || ps->saberInFlight )
		return qfalse;
	if ( BG_SabersOff( (playerState_t *)ps ) )
		return qfalse;
	if ( swing <= 0 || swing - 1 > rsParams.rs_feintWindow )
		return qfalse;
	if ( BG_SaberInSpecial( move ) )
		return qfalse;
	if ( !PM_SaberInStart( move ) && !PM_SaberInTransition( move ) && !BG_SaberInAttack( move ) )
		return qfalse;
	return qtrue;
}

int RS_ScaleCost( int cost, qboolean heavy ) {
	int pct = rsParams.rs_heavyGuardPosture;

	if ( !heavy || cost <= 0 )
		return cost;
	if ( pct < 0 )
		pct = 0;
	if ( pct > 100 )
		pct = 100;
	return ( cost * pct ) / 100;
}

// Guarda pesada: os bloqueios enchem menos a postura, o normal vai até mais tarde e o ruim deixa passar menos dano.
void RS_HeavyParams( rsParams_t *p ) {
	int pct = p->rs_heavyGuardPosture;

	if ( pct < 0 )
		pct = 0;
	if ( pct > 100 )
		pct = 100;
	p->rs_blockNormalPosture = ( p->rs_blockNormalPosture * pct ) / 100;
	p->rs_blockPoorPosture = ( p->rs_blockPoorPosture * pct ) / 100;
	p->rs_pbSelf = ( p->rs_pbSelf * pct ) / 100;
	if ( p->rs_heavyNormalMax > p->rs_blockNormalMax )
		p->rs_blockNormalMax = p->rs_heavyNormalMax;
	if ( p->rs_heavyPoorDamage < p->rs_blockPoorDamage )
		p->rs_blockPoorDamage = p->rs_heavyPoorDamage;
}

/*
Postura de outro jogador para a HUD (barra sobre a cabeça do adversário).
O cliente só recebe o playerState dele mesmo; dos outros, só o
entityState. Os campos user* do entityState existem para mods, mas a rede
manda 1 bit de cada. São usados 7 deles para a postura em 0..127
(proporção da barra, não o valor cru):
  userInt2, userInt3, userFloat1, userFloat2, userFloat3, userVec1[0], userVec1[1]
Os floats vão como bits inteiros (a rede copia o bit mais baixo da memória
do campo), por isso o memcpy. userInt1 é o bit de postura quebrada.
*/
static void RS_PutBit( void *field, int bit ) {
	int v = bit ? 1 : 0;
	memcpy( field, &v, sizeof( v ) );
}

static int RS_GetBit( const void *field ) {
	int v;
	memcpy( &v, field, sizeof( v ) );
	return v & 1;
}

void RS_PackPosture( entityState_t *s, const playerState_t *ps ) {
	int max = RS_PostureMax(), v;

	v = max > 0 ? ( ps->stats[STAT_RS_POSTURE] * 127 + max / 2 ) / max : 0;
	if ( v < 0 )
		v = 0;
	if ( v > 127 )
		v = 127;
	if ( !rsParams.rs_enable )
		v = 0;

	RS_PutBit( &s->userInt2, v & 1 );
	RS_PutBit( &s->userInt3, v & 2 );
	RS_PutBit( &s->userFloat1, v & 4 );
	RS_PutBit( &s->userFloat2, v & 8 );
	RS_PutBit( &s->userFloat3, v & 16 );
	RS_PutBit( &s->userVec1[0], v & 32 );
	RS_PutBit( &s->userVec1[1], v & 64 );
}

// Postura do entityState em 0..1 (fração da barra).
float RS_UnpackPosture( const entityState_t *s ) {
	int v = RS_GetBit( &s->userInt2 )
		| ( RS_GetBit( &s->userInt3 ) << 1 )
		| ( RS_GetBit( &s->userFloat1 ) << 2 )
		| ( RS_GetBit( &s->userFloat2 ) << 3 )
		| ( RS_GetBit( &s->userFloat3 ) << 4 )
		| ( RS_GetBit( &s->userVec1[0] ) << 5 )
		| ( RS_GetBit( &s->userVec1[1] ) << 6 );
	return v / 127.0f;
}

int RS_PostureMax( void ) {
	int max = rsParams.rs_postureMax;

	if ( max < 1 )
		max = 1;
	if ( max > RS_STAT_MAXVALUE )
		max = RS_STAT_MAXVALUE;
	return max;
}

qboolean RS_PostureBroken( const playerState_t *ps ) {
	return ( ps->stats[STAT_RS_BREAK] > 0 && ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_BROKEN ) ) ? qtrue : qfalse;
}

/*
Soma postura, sem passar dos limites. Se ela chega ao máximo agora, a
postura quebra: rs_breakTime ms sem guarda e sem ataque. O servidor vê
RS_FLAG_BREAKNEW e aplica a queda e o aviso. Devolve qtrue se quebrou agora.
*/
qboolean RS_AddPosture( playerState_t *ps, int delta ) {
	int max = RS_PostureMax();
	int val = ps->stats[STAT_RS_POSTURE] + delta;
	int breakTime;

	if ( val < 0 )
		val = 0;
	if ( val > max )
		val = max;
	ps->stats[STAT_RS_POSTURE] = val;

	if ( delta <= 0 || val < max || RS_PostureBroken( ps ) )
		return qfalse;

	breakTime = rsParams.rs_breakTime;
	if ( breakTime < 1 )
		breakTime = 1;
	if ( breakTime > RS_STAT_MAXVALUE )
		breakTime = RS_STAT_MAXVALUE;

	ps->stats[STAT_RS_BREAK] = breakTime;
	ps->stats[STAT_RS_FLAGS] |= RS_FLAG_BROKEN | RS_FLAG_BREAKNEW;
	ps->stats[STAT_RS_FLAGS] &= ~( RS_FLAG_EXPOSED | RS_FLAG_DECISIVE );
	if ( ps->stats[STAT_RS_GUARD] > 0 )
		ps->stats[STAT_RS_GUARD] = -1;
	if ( ps->weaponTime < breakTime )
		ps->weaponTime = breakTime;
	return qtrue;
}
