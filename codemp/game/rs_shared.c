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
		&& ps->stats[STAT_RS_BREAK] <= 0
		&& !RS_OffBalance( ps ) ) ? qtrue : qfalse;
}

/*
1.3.0: quem leva um bloqueio perfeito fica com o braço do sabre jogado para
trás (golpes LS_V1_* e LS_H1_* do JKA). Enquanto isso não bloqueia: é a hora
do contra-ataque. rs_pbOpen 0 volta a deixar.
*/
qboolean RS_OffBalance( const playerState_t *ps ) {
	if ( !rsParams.rs_enable || !rsParams.rs_pbOpen || ps->weapon != WP_SABER )
		return qfalse;
	if ( ps->saberBlocked == BLOCKED_PARRY_BROKEN )
		return qtrue;	// o golpe acabou de ser rebatido
	return ( ps->weaponTime > 0	// zerado: o braço já voltou
		&& ( ( ps->saberMove >= LS_V1_BR && ps->saberMove <= LS_V1_B_ )
			|| ( ps->saberMove >= LS_H1_T_ && ps->saberMove <= LS_H1_BL ) ) ) ? qtrue : qfalse;
}

// 1.3.0: duelo privado aceito, mas ainda na contagem: ninguém bate
qboolean RS_DuelPreparing( const playerState_t *ps, int time ) {
	return ( rsParams.rs_enable && ps->duelInProgress && ps->duelTime >= time ) ? qtrue : qfalse;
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
	if ( RS_PistolAiming( ps ) )
		return qfalse;	// 1.2.2: mirando, o corpo fica em posição de luta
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
// desconto da guarda pesada; um bloqueio que custa Postura nunca fica de graça
static int RS_ScaleCostPct( int cost, int pct ) {
	int v = ( cost * pct ) / 100;

	return ( v < 1 && cost > 0 && pct > 0 ) ? 1 : v;
}

void RS_HeavyParams( rsParams_t *p ) {
	int pct = p->rs_heavyGuardPosture;

	if ( pct < 0 )
		pct = 0;
	if ( pct > 100 )
		pct = 100;
	p->rs_blockNormalPosture = RS_ScaleCostPct( p->rs_blockNormalPosture, pct );
	p->rs_blockPoorPosture = RS_ScaleCostPct( p->rs_blockPoorPosture, pct );
	// o perfeito já custa quase nada (rs_pbSelf): a guarda pesada não encolhe mais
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

	// 1.2.2: pistola no coldre ou na mão, para os outros jogadores
	RS_PutBit( &s->userVec1[2], RS_PistolForm( ps ) );
	RS_PutBit( &s->userVec2[0], RS_PistolAiming( ps ) );
	RS_PutBit( &s->userVec2[1], ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_PISTOLPOSE2 );
	// 1.3.0: saindo de um duelo, atravessa quem encosta
	RS_PutBit( &s->userVec2[2], ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_GHOST );
}

/*
RESOLVE 1.3.0: de quem é um tiro, som ou efeito (0 = do mapa, 1 a 32 = jogador, RS_DIMTAG_WORLD =
NPC). Usa os mesmos campos de 1 bit da postura, que só valem em jogadores e NPCs.
*/
void RS_PackDimTag( entityState_t *s, int tag ) {
	RS_PutBit( &s->userInt2, tag & 1 );
	RS_PutBit( &s->userInt3, tag & 2 );
	RS_PutBit( &s->userFloat1, tag & 4 );
	RS_PutBit( &s->userFloat2, tag & 8 );
	RS_PutBit( &s->userFloat3, tag & 16 );
	RS_PutBit( &s->userVec1[0], tag & 32 );
}

// outro jogador saindo de um duelo em cima de alguém
qboolean RS_EntityGhost( const entityState_t *s ) {
	return RS_GetBit( &s->userVec2[2] ) ? qtrue : qfalse;
}

int RS_UnpackDimTag( const entityState_t *s ) {
	return ( RS_GetBit( &s->userInt2 ) ? 1 : 0 ) | ( RS_GetBit( &s->userInt3 ) ? 2 : 0 ) | ( RS_GetBit( &s->userFloat1 ) ? 4 : 0 )
		| ( RS_GetBit( &s->userFloat2 ) ? 8 : 0 ) | ( RS_GetBit( &s->userFloat3 ) ? 16 : 0 ) | ( RS_GetBit( &s->userVec1[0] ) ? 32 : 0 );
}

void RS_UnpackPistol( const entityState_t *s, qboolean *form, qboolean *aiming, qboolean *pose2 ) {
	*form = RS_GetBit( &s->userVec1[2] ) ? qtrue : qfalse;
	*aiming = RS_GetBit( &s->userVec2[0] ) ? qtrue : qfalse;
	*pose2 = RS_GetBit( &s->userVec2[1] ) ? qtrue : qfalse;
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

/*
===========================================================================
Armas de fogo (1.2.0)

Com o bloqueio seguro, a arma vai para a mira: o ataque atira e o ataque
alternativo é o tiro especial de cada arma. Sem mirar, a arma fica abaixada:
ataque é soco e alternativo é chute. Granadas, minas, bastão elétrico, armas
fixas e tudo que se usa em veículo seguem o JKA.
===========================================================================
*/

qboolean RS_IsFirearm( int weapon ) {
	switch ( weapon ) {
	case WP_BRYAR_PISTOL: case WP_BLASTER: case WP_DISRUPTOR: case WP_BOWCASTER: case WP_REPEATER: case WP_DEMP2:
	case WP_FLECHETTE: case WP_ROCKET_LAUNCHER: case WP_CONCUSSION: case WP_BRYAR_OLD:
		return qtrue;
	default:
		return qfalse;
	}
}

// NPCs não passam pela regra: eles só atiram mirando, e o JKA já os faz erguer a arma
qboolean RS_GunRule( const playerState_t *ps ) {
	return ( rsParams.rs_enable && rsParams.rs_gunAim && ps->clientNum < MAX_CLIENTS && RS_IsFirearm( ps->weapon )
		&& !ps->m_iVehicleNum && !ps->emplacedIndex
		&& ( ps->pm_type == PM_NORMAL || ps->pm_type == PM_JETPACK || ps->pm_type == PM_FLOAT ) ) ? qtrue : qfalse;
}

qboolean RS_GunAiming( const playerState_t *ps ) {
	return ( RS_GunRule( ps ) && ( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_GUNAIM ) ) ? qtrue : qfalse;
}

#define RS_STEADY_SPEED	150.0f	// andar fica em volta de 125; correr, 250

qboolean RS_GunSteady( const playerState_t *ps ) {
	return ( ps->groundEntityNum != ENTITYNUM_NONE
		&& ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1] < RS_STEADY_SPEED * RS_STEADY_SPEED ) ? qtrue : qfalse;
}

/*
===========================================================================
Sabre e pistola (1.2.2)

Com Tavion ou Desann e um sabre só, o jogador leva também uma pistola. O sabre
continua igual: ataque golpeia, bloqueio é a guarda. O ataque alternativo
seguro puxa a pistola com a mão esquerda e mira; aí o ataque atira. Fora da
mira ela fica no coldre, porque quase todas as aparadas e a maioria dos golpes
do Desann usam as duas mãos no cabo.

O tiro não depende do braço: sai de um ponto fixo ao lado dos olhos, na direção
do olhar, como em toda arma do JKA. O braço é que se ajusta a essa linha, no
cgame (cg_resolve_pistol.c).
===========================================================================
*/

static const vec3_t rsPistolMuzzle = { 12.0f, -8.0f, -10.0f };	// frente, direita (negativo = esquerda), cima

qboolean RS_PistolForm( const playerState_t *ps ) {
	return ( rsParams.rs_enable && rsParams.rs_pistolRule && ( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_PISTOL )
		&& ps->clientNum < MAX_CLIENTS && ( ps->weapon == WP_SABER || ps->weapon == WP_MELEE )
		&& ( ps->fd.saberAnimLevel == SS_TAVION || ps->fd.saberAnimLevel == SS_DESANN )
		&& ps->stats[STAT_HEALTH] > 0 && !ps->m_iVehicleNum && !ps->duelInProgress
		&& ( ps->pm_type == PM_NORMAL || ps->pm_type == PM_JETPACK || ps->pm_type == PM_FLOAT ) ) ? qtrue : qfalse;
}

qboolean RS_PistolAiming( const playerState_t *ps ) {
	return ( ( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_PISTOLAIM ) && ps->weapon == WP_SABER && RS_PistolForm( ps ) ) ? qtrue : qfalse;
}

// A mesma conta no servidor (o tiro), na mira da tela e no braço
void RS_PistolLine( const vec3_t origin, float viewheight, const vec3_t viewangles, vec3_t start, vec3_t dir ) {
	vec3_t right;

	AngleVectors( viewangles, dir, right, NULL );
	VectorCopy( origin, start );
	start[2] += viewheight;
	VectorMA( start, rsPistolMuzzle[0], dir, start );
	VectorMA( start, rsPistolMuzzle[1], right, start );
	start[2] += rsPistolMuzzle[2];
}
