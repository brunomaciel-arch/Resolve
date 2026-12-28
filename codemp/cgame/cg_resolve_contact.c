/*
===========================================================================
RESOLVE — contato das lâminas (1.3.3)

Quem decide o bloqueio é o servidor, pelo tempo da guarda. O desenho não sabia
disso: a lâmina de quem ataca seguia andando, atravessava o sabre de quem
defendia e a faísca nascia no corpo. Aqui, quando chega o aviso do bloqueio
(EV_RS_COMBAT), só o DESENHO muda:

  1. as lâminas têm um ponto de encontro no espaço que os DOIS braços alcançam,
     escolhido para tirar cada um o mínimo da pose; os dois vão até ele;
  2. quem defende começa a ir antes: a lâmina que vem chegando é prevista pelo
     movimento dela. Só o braço se antecipa; a parada espera o servidor;
  3. o golpe para por um instante (hit-stop), só na animação de quem atacou;
  4. a faísca, o clarão e a luz nascem no cruzamento, com força conforme o resultado;
  5. o ponto de encontro anda: no perfeito quem defende empurra a outra lâmina, no
     normal ele cede um pouco, no ruim a lâmina passa arrastando;
  6. a segunda mão acompanha o cabo, e os braços voltam sozinhos para a animação.

Nada disto vai para o servidor: relógio da guarda, dano, Postura, janela do
perfeito e contra-ataque são os mesmos com rs_contact 0 ou 1.

Limites conhecidos: com ping alto, o próprio golpe já passou quando o aviso
chega; golpes que chegam longe demais do braço ficam sem encostar (a faísca
continua onde o servidor mandou); com dois sabres só um braço de cada se mexe.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"
#include "ghoul2/G2.h"
#include "cg_resolve_bones.h"

extern void CG_CalcEntityLerpPositions( centity_t *cent );
extern qboolean PM_SaberInStart( int move );
extern qboolean PM_SaberInParry( int move );
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];
extern qboolean PM_SaberInTransition( int move );

#define RC_MAX			16
#define RC_IN			25		// ms até as lâminas se encostarem
#define RC_OUT			150		// ms para o braço voltar à animação
#define RC_OUT_FAST		70		// o mesmo, quando a pessoa já começou um golpe, ou foi jogada pelo perfeito
#define RC_AHEAD		90		// ms: até onde o golpe que vem chegando é previsto
#define RC_LATE			140		// ms sem aviso do servidor depois da hora prevista: não houve bloqueio
#define RC_BODY			15.0f	// a esta distância do eixo do corpo, a lâmina chegou
#define RC_SLOW			0.03f	// velocidade da animação "parada": 0 não serve, o motor divide por ela
#define RC_DEF_MAX		DEG2RAD( 60.0f )	// medida do esforço de cada um: pesa na escolha do ponto
#define RC_ATK_MAX		DEG2RAD( 45.0f )
#define RC_DEF_REACH	DEG2RAD( 72.0f )	// o limite de verdade, somando tronco, ombro, cotovelo e pegada
#define RC_ATK_REACH	DEG2RAD( 60.0f )
#define RC_DEF_FAR		DEG2RAD( 100.0f )	// segunda busca, quando nada serve: as juntas seguram o resto
#define RC_ATK_FAR		DEG2RAD( 85.0f )
#define RC_SHOULDER_MAX	DEG2RAD( 36.0f )	// quanto cada junta pode sair da pose do jogo
#define RC_ELBOW_MAX	DEG2RAD( 36.0f )
#define RC_WRIST_MAX	DEG2RAD( 14.0f )	// o cabo gira pouco dentro da mão
#define RC_WRIST_EASY	DEG2RAD( 9.0f )
#define RC_LEAN			0.26f				// parte do giro que o tronco faz
#define RC_KICK_MS		95.0f				// o tronco chega ao máximo do tranco neste tempo, e leva uns 400 ms para voltar
#define RC_KEEP_MS		85.0f				// a aparada entra neste tempo depois do toque, em vez de num pulo
#define RC_BACK_MAX		120		// ms: até onde o golpe pode voltar na própria animação
#define RC_BACK_STEP	15
#define RC_NEAR			10.0f	// mais longe que isto, as lâminas não se encontraram
#define RC_PENDING		16
#define RC_SIDES		2
#define RC_BLADES		2		// as de um bastão
#define RC_STEPS		( RC_BACK_MAX / RC_BACK_STEP + 1 )

typedef struct {
	vec3_t	base, dir;
	float	len;
} rsBlade_t;

typedef struct {
	qboolean	used;
	int			def, atk;
	int			kind;			// RS_EV_NONE enquanto só previsto
	int			born;			// quando apareceu (previsto ou não)
	int			expect;			// quando a lâmina deve chegar, se só previsto
	int			start, hold;	// do aviso do servidor
	int			defSaber, defBlade, atkSaber, atkBlade;
	qboolean	ready;			// RcPrepare já rodou
	qboolean	settled;
	int			back;			// ms que o golpe voltou para sair de dentro do corpo
	float		td, ta;			// ponto da lâmina de cada um, da base (0) à ponta (1)
	float		giveDef, giveAtk;	// giro de cada um, em graus (para testes)
	float		most[2][4];			// o máximo de tronco, ombro, cotovelo e pulso (para testes)
	vec3_t		meet, meetOld;	// o encontro, em relação aos dois: na linha entre eles, de lado, altura
	vec3_t		point, pointWas;	// o mesmo, no mundo, neste quadro e no anterior
	vec3_t		swing;			// direção do golpe
	qboolean	sparked, reported, dragged;
	qboolean	waiting;		// a faísca do servidor espera as lâminas se encostarem
	int			fx;
	qboolean	flare;
	vec3_t		org, normal;	// onde e para onde o servidor mandou
	int			flags;
	qboolean	told;			// som e tremor já saíram
} rsContact_t;

typedef struct {	// uma lâmina e o ombro que a leva, no espaço do corpo de quem defende
	rsBlade_t	blade;
	vec3_t		shoulder;
	int			saber, num, back;
} rsReach_t;

typedef struct {
	qboolean	on;
	float		frame, speed;
	int			first, last, flags;
} rsHeld_t;

typedef struct {
	void		*g2;
	int			boneArm[2], boneFore[2], boneHand[2];	// 0 = direito, 1 = esquerdo
	int			boneSpine[3], boneRoot;
	qboolean	leaning;					// tronco com giro posto neste quadro
	vec3_t		kick, sway;					// tranco do tronco e do corpo inteiro: eixo x radianos, no espaço do corpo
	qboolean	swaying;
	int			kickStart;
	rsMat_t		keep[3];					// o braço de quem defende como estava no toque: a aparada entra devagar por cima
	int			keepStart, keepSide;
	float		joint[4], roll, flex;		// tronco, ombro, cotovelo, pulso, em graus (para testes)
	int			bent;						// braços com giros postos no esqueleto: 1 direito, 2 esquerdo
	int			contact;					// 1 + índice; 0 = nenhum
	float		weight;						// 0 a 1, anda com o tempo
	int			weightTime;
	rsMat_t		arm, fore, hand;			// a pose do jogo neste quadro, endireitada (RcNeutral)
	vec3_t		shoulder, elbow, wrist;
	rsHeld_t	held[3];					// pernas, tronco, "Motion"
	rsBlade_t	seen[RC_SIDES][RC_BLADES], before[RC_SIDES][RC_BLADES];	// para prever: em relação à pessoa
	int			seenTime, beforeTime;
} rsFighter_t;

typedef struct {	// faísca do servidor esperando o fim do quadro
	int			atk;
	vec3_t		org, dir;
	int			fx;
	qboolean	flare;
} rsSpark_t;

static rsContact_t	rcList[RC_MAX];
static rsFighter_t	rcFighter[MAX_GENTITIES];
static rsSpark_t	rcSpark[RC_PENDING];
static int			rcSparks;
static int			rcSounded[MAX_GENTITIES];	// quando o choque desta pessoa ganhou o som das lâminas
static fxHandle_t	rcFx[RS_EV_NUM];
static int			rcFalse;			// previsões sem aviso (para testes)

static const char	*rcArm[2] = { "rhumerus", "lhumerus" };
static const char	*rcFore[2] = { "rradius", "lradius" };
static const char	*rcHand[2] = { "rhang_tag_bone", "lhang_tag_bone" };	// o cabo na mão: os dedos são filhos do antebraço, dobrar "rhand" deformaria a mão
static const char	*rcSpine[3] = { "upper_lumbar", "thoracic", "cervical" };
static const char	*rcRoot = "pelvis";
static const char	*rcHeldBone[3] = { "model_root", "lower_lumbar", "Motion" };

extern int			cg_saberFlashTime;
extern vec3_t		cg_saberFlashPos;
extern float		cg_saberFlashScale;

/*
===========================================================================
Contas
===========================================================================
*/

static float RcSmooth( float f ) {
	f = Com_Clamp( 0.0f, 1.0f, f );
	return f * f * ( 3.0f - 2.0f * f );
}

// o mesmo giro que RsArc, mas só "f" dele
static void RcArcPart( const vec3_t from, const vec3_t to, float f, rsMat_t out ) {
	const float	c = Com_Clamp( -1.0f, 1.0f, DotProduct( from, to ) );
	const float	angle = acosf( c ), s = sinf( angle );
	vec3_t		mid;
	float		a, b;
	int			i;

	if ( s < 0.0005f || f >= 1.0f ) {
		RsArc( from, to, out );
		return;
	}
	a = sinf( ( 1.0f - f ) * angle ) / s;
	b = sinf( f * angle ) / s;
	for ( i = 0; i < 3; i++ )
		mid[i] = a * from[i] + b * to[i];
	VectorNormalize( mid );
	RsArc( from, mid, out );
}

static void RcTurnAbout( const rsMat_t m, const vec3_t pivot, const vec3_t in, vec3_t out ) {
	vec3_t v;

	VectorSubtract( in, pivot, v );
	RsTurn( m, v, out );
	VectorAdd( out, pivot, out );
}

// menor distância entre duas lâminas, e o meio do caminho entre elas
float CG_RsBladeGap( const vec3_t aBase, const vec3_t aDir, float aLen, const vec3_t bBase, const vec3_t bDir, float bLen, vec3_t mid ) {
	vec3_t	r, p, q;
	float	b = DotProduct( aDir, bDir ), c, f, d, s, t;

	VectorSubtract( aBase, bBase, r );
	c = DotProduct( aDir, r );
	f = DotProduct( bDir, r );
	d = 1.0f - b * b;
	s = d > 0.0001f ? Com_Clamp( 0.0f, aLen, ( b * f - c ) / d ) : 0.0f;
	t = b * s + f;
	if ( t < 0.0f || t > bLen ) {
		t = Com_Clamp( 0.0f, bLen, t );
		s = Com_Clamp( 0.0f, aLen, b * t - c );
	}
	VectorMA( aBase, s, aDir, p );
	VectorMA( bBase, t, bDir, q );
	VectorAdd( p, q, mid );
	VectorScale( mid, 0.5f, mid );
	return Distance( p, q );
}

/*
Girar uma lâmina em volta de "pivot" até ela passar por "at".

Cada ponto da lâmina anda numa esfera em volta do pivô, então quem pode chegar lá é
o ponto que já está à mesma distância. Fica o mais perto de *t; se nenhum serve,
devolve -1. Senão, o giro em radianos.
*/
float CG_RsBladeReach( const vec3_t pivot, const vec3_t base, const vec3_t dir, float len, const vec3_t at, float *t, vec3_t from, vec3_t to ) {
	vec3_t	w, d;
	float	r, along, h, best = -1.0f, bestT = 0.0f;
	int		k;

	VectorSubtract( at, pivot, d );
	r = VectorNormalize( d );
	VectorSubtract( pivot, base, w );
	along = DotProduct( w, dir );
	h = r * r - ( DotProduct( w, w ) - along * along );
	if ( len < 4.0f || r < 1.0f || h < 0.0f )
		return -1.0f;
	h = sqrtf( h );
	for ( k = -1; k <= 1; k += 2 ) {
		const float u = ( along + k * h ) / len;

		if ( u < 0.02f || u > 1.0f || ( best >= 0.0f && fabsf( u - *t ) >= best ) )
			continue;
		best = fabsf( u - *t );
		bestT = u;
	}
	if ( best < 0.0f )
		return -1.0f;
	*t = bestT;
	VectorMA( base, bestT * len, dir, from );
	VectorSubtract( from, pivot, from );
	VectorNormalize( from );
	VectorCopy( d, to );
	return acosf( Com_Clamp( -1.0f, 1.0f, DotProduct( from, to ) ) );
}

/*
O custo de levar uma lâmina a um ponto, para a busca: só contas baratas. Devolve o
giro em radianos (ou -1) e para onde a lâmina aponta depois dele.
*/
static qboolean rcFar;		// a busca atual é a segunda, mais larga

static float RcCost( const rsReach_t *a, const vec3_t at, float limitCos, float *t, vec3_t turned ) {
	vec3_t	from, to, axis;
	float	c, k, dot;

	*t = 0.6f;
	if ( CG_RsBladeReach( a->shoulder, a->blade.base, a->blade.dir, a->blade.len, at, t, from, to ) < 0.0f || *t < ( rcFar ? 0.12f : 0.20f ) || *t > ( rcFar ? 0.97f : 0.93f ) )
		return -1.0f;
	c = DotProduct( from, to );
	if ( c < limitCos )
		return -1.0f;
	CrossProduct( from, to, axis );		// o giro de "from" a "to" na direção da lâmina (Rodrigues)
	k = 1.0f / ( 1.0f + c );
	dot = DotProduct( axis, a->blade.dir );
	CrossProduct( axis, a->blade.dir, turned );
	turned[0] += c * a->blade.dir[0] + k * dot * axis[0];
	turned[1] += c * a->blade.dir[1] + k * dot * axis[1];
	turned[2] += c * a->blade.dir[2] + k * dot * axis[2];
	return acosf( Com_Clamp( -1.0f, 1.0f, c ) );
}

/*
===========================================================================
Quem está em contato
===========================================================================
*/

static void RcScene( const rsContact_t *c );

static clientInfo_t *RcInfo( const centity_t *cent ) {
	if ( cent->currentState.eType == ET_NPC )
		return cent->npcClient;
	return ( cent->currentState.number < MAX_CLIENTS ) ? &cgs.clientinfo[cent->currentState.number] : NULL;
}

// pode mexer nos braços e na animação desta pessoa?
static qboolean RcFit( const centity_t *cent ) {
	const entityState_t *es = &cent->currentState;

	return ( cent->ghoul2 && ( es->eType == ET_PLAYER || es->eType == ET_NPC ) && RcInfo( cent ) && es->NPC_class != CLASS_VEHICLE
		&& !( es->eFlags & EF_DEAD ) && !cent->isRagging && !cent->ikStatus && cent->localAnimIndex <= 1
		&& es->weapon == WP_SABER && !es->saberInFlight && es->saberHolstered < 2
		&& !CG_RsUnseen( es->number ) ) ? qtrue : qfalse;	// invisível para mim: o braço do outro não pode denunciar a lâmina
}

// o esqueleto trocou (renasceu, mudou de personagem): nada do que foi posto no antigo vale
static void RcBind( rsFighter_t *f, const centity_t *cent ) {
	int i;

	if ( !cent->ghoul2 || f->g2 == cent->ghoul2 )
		return;
	f->g2 = cent->ghoul2;
	f->bent = 0;
	f->weight = 0.0f;
	f->seenTime = f->beforeTime = 0;
	memset( f->held, 0, sizeof( f->held ) );
	for ( i = 0; i < 2; i++ ) {
		f->boneArm[i] = trap->G2API_AddBolt( cent->ghoul2, 0, rcArm[i] );
		f->boneFore[i] = trap->G2API_AddBolt( cent->ghoul2, 0, rcFore[i] );
		f->boneHand[i] = trap->G2API_AddBolt( cent->ghoul2, 0, rcHand[i] );
	}
	for ( i = 0; i < 3; i++ )
		f->boneSpine[i] = trap->G2API_AddBolt( cent->ghoul2, 0, rcSpine[i] );
	f->boneRoot = trap->G2API_AddBolt( cent->ghoul2, 0, rcRoot );
	f->leaning = f->swaying = qfalse;
	f->kickStart = f->keepStart = 0;
}

static rsContact_t *RcOf( int entNum ) {
	const int i = rcFighter[entNum].contact;

	return ( i > 0 && rcList[i - 1].used ) ? &rcList[i - 1] : NULL;
}

// som e tremor, uma vez por bloqueio: no toque, ou já, se não vai haver toque
static void RcTell( rsContact_t *c, const vec3_t at ) {
	if ( c->told || c->kind == RS_EV_NONE )
		return;
	c->told = qtrue;
	CG_RsCombatStrike( c->kind, c->def, c->atk, c->flags, at );
}

static void RcDrop( rsContact_t *c ) {
	const int i = 1 + (int)( c - rcList );

	RcTell( c, cg_entities[c->def].lerpOrigin );

	if ( rcFighter[c->def].contact == i )
		rcFighter[c->def].contact = 0;
	if ( rcFighter[c->atk].contact == i )
		rcFighter[c->atk].contact = 0;
	c->used = qfalse;
}

static rsContact_t *RcNew( int def, int atk ) {
	rsContact_t	*c = &rcList[0], *old;
	int			i;

	if ( ( old = RcOf( def ) ) != NULL )
		RcDrop( old );
	if ( ( old = RcOf( atk ) ) != NULL )
		RcDrop( old );
	for ( i = 0; i < RC_MAX; i++ ) {
		if ( !rcList[i].used ) {
			c = &rcList[i];
			break;
		}
		if ( rcList[i].born < c->born )
			c = &rcList[i];
	}
	if ( c->used )
		RcDrop( c );
	memset( c, 0, sizeof( *c ) );
	c->used = qtrue;
	c->def = def;
	c->atk = atk;
	c->kind = RS_EV_NONE;
	c->born = c->start = cg.time;
	rcFighter[def].contact = rcFighter[atk].contact = 1 + (int)( c - rcList );
	return c;
}

// ms do golpe parado, conforme o resultado
int CG_RsContactHold( int kind ) {
	const float scale = Com_Clamp( 0.0f, 2.0f, rs_contactStop.value );

	switch ( kind ) {
	case RS_EV_PERFECT:	return (int)( 110 * scale );
	case RS_EV_CLASH:	return (int)( 100 * scale );
	case RS_EV_NORMAL:	return (int)( 80 * scale );
	case RS_EV_POOR:	return (int)( 55 * scale );
	default:			return 0;
	}
}

// devolve qtrue quando o som e o tremor vão esperar as lâminas se encostarem
qboolean CG_RsContactEvent( int kind, int subject, int other, int flags ) {
	rsContact_t	*c;
	centity_t	*def, *atk;
	vec3_t		tip;

	if ( !rs_contact.integer || !rsParams.rs_enable || ( flags & RS_EVF_SHOT ) || CG_RsSimulating() )
		return qfalse;
	if ( kind != RS_EV_PERFECT && kind != RS_EV_NORMAL && kind != RS_EV_POOR && kind != RS_EV_CLASH )
		return qfalse;
	if ( subject < 0 || subject >= ENTITYNUM_WORLD || other < 0 || other >= ENTITYNUM_WORLD || subject == other )
		return qfalse;
	if ( rs_contactDebug.integer == 6 && kind == RS_EV_NORMAL )
		kind = RS_EV_POOR;	// só para testes: o bloqueio ruim é raro nas demos
	def = &cg_entities[subject];
	atk = &cg_entities[other];
	if ( !RcFit( def ) || !RcFit( atk ) )
		return qfalse;
	if ( BG_KickMove( atk->currentState.saberMove ) || BG_KickingAnim( atk->currentState.legsAnim ) || BG_KickingAnim( atk->currentState.torsoAnim ) )
		return qfalse;		// a guarda segurou um chute: não há lâmina no golpe

	c = RcOf( subject );
	if ( !c || c->kind != RS_EV_NONE || c->def != subject || c->atk != other )
		c = RcNew( subject, other );
	c->ready = qfalse;
	c->kind = kind;
	c->flags = flags;
	c->told = qfalse;
	c->start = cg.time;
	c->hold = CG_RsContactHold( kind );
	CG_RsContactSounded( subject, other );
	if ( !CG_RsBladeMotion( other, tip, c->swing ) || VectorNormalize( c->swing ) < 60.0f )
		VectorClear( c->swing );
	if ( rs_contactDebug.integer == 4 || rs_contactDebug.integer == 6 || rs_contactDebug.integer == 7 )
		trap->Print( "contato: quadro %d resultado %d\n", cg.clientFrame, kind );
	return qtrue;
}

/*
===========================================================================
O golpe para um instante
===========================================================================
*/

static void RcHold( void *g2, int which, rsHeld_t *h ) {
	float	frame = 0.0f, speed = 1.0f;
	int		first = 0, last = 0, flags = 0;

	h->on = qfalse;
	if ( !trap->G2API_GetBoneAnim( g2, rcHeldBone[which], cg.time, &frame, &first, &last, &flags, &speed, NULL, 0 ) || last <= first || speed == 0.0f )
		return;
	h->on = qtrue;
	h->frame = frame;
	h->first = first;
	h->last = last;
	h->flags = flags & ~BONE_ANIM_BLEND;
	h->speed = speed;
	trap->G2API_SetBoneAnim( g2, 0, rcHeldBone[which], first, last, h->flags, speed * RC_SLOW, cg.time, frame, 0 );
}

static void RcLetGo( void *g2, int which, rsHeld_t *h ) {
	if ( h->on && g2 )
		trap->G2API_SetBoneAnim( g2, 0, rcHeldBone[which], h->first, h->last, h->flags, h->speed, cg.time, h->frame, 0 );
	h->on = qfalse;
}

/*
Chamado por CG_RunLerpFrame antes de trocar de animação. Devolve qtrue enquanto o
golpe está parado: a troca (o quique, o desequilíbrio) espera e entra em seguida.
*/
qboolean CG_RsContactFreeze( centity_t *cent, lerpFrame_t *lf, int newAnimation, qboolean torsoOnly ) {
	const int	num = cent->currentState.number, move = cent->currentState.saberMove;
	const int	which = torsoOnly ? 1 : 0;
	rsFighter_t	*f;
	rsContact_t	*c;
	qboolean	stop;

	if ( num < 0 || num >= MAX_GENTITIES )
		return qfalse;
	f = &rcFighter[num];
	c = RcOf( num );
	stop = ( c && c->ready && c->kind != RS_EV_NONE && rs_contactDebug.integer != 3 && ( c->atk == num || c->kind == RS_EV_CLASH ) && cg.time >= c->start && cg.time < c->start + c->hold && RcFit( cent ) ) ? qtrue : qfalse;
	if ( c || f->held[which].on )
		RcBind( f, cent );
	if ( stop && !torsoOnly && !f->held[0].on && lf->animationNumber != cent->pe.torso.animationNumber )
		stop = qfalse;		// golpeando enquanto anda: as pernas continuam
	// ele já emendou outro golpe: quem defende precisa ver o começo na hora certa
	if ( stop && newAnimation != lf->animationNumber && ( BG_SaberInAttack( move ) || PM_SaberInStart( move ) || PM_SaberInTransition( move ) ) )
		stop = qfalse;

	if ( !stop ) {
		if ( f->held[which].on ) {
			RcLetGo( cent->ghoul2, which, &f->held[which] );
			if ( torsoOnly )
				RcLetGo( cent->ghoul2, 2, &f->held[2] );
		}
		return qfalse;
	}
	if ( !f->held[which].on ) {
		RcHold( cent->ghoul2, which, &f->held[which] );
		if ( torsoOnly )
			RcHold( cent->ghoul2, 2, &f->held[2] );
	}
	return f->held[which].on;
}

/*
===========================================================================
Os braços
===========================================================================
*/

static void RcFreeArm( rsFighter_t *f, void *g2, int side ) {
	if ( f->bent & ( 1 << side ) ) {
		trap->G2API_SetBoneAngles( g2, 0, rcArm[side], vec3_origin, 0, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
		trap->G2API_SetBoneAngles( g2, 0, rcFore[side], vec3_origin, 0, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
		trap->G2API_SetBoneAngles( g2, 0, rcHand[side], vec3_origin, 0, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
		trap->G2API_RemoveBone( g2, rcArm[side], 0 );
		trap->G2API_RemoveBone( g2, rcFore[side], 0 );
		trap->G2API_RemoveBone( g2, rcHand[side], 0 );
	}
	f->bent &= ~( 1 << side );
}

static void RcUnbend( rsFighter_t *f, void *g2 ) {
	if ( f->bent && g2 && g2 == f->g2 ) {
		RcFreeArm( f, g2, 0 );
		RcFreeArm( f, g2, 1 );
	}
	f->bent = 0;
}

// uma lâmina como está no esqueleto agora, no espaço do corpo
static qboolean RcBlade( const centity_t *cent, int saber, int blade, rsBlade_t *out ) {
	const clientInfo_t	*ci = RcInfo( cent );
	mdxaBone_t			b;
	vec3_t				scale;
	int					i;

	if ( !ci || !ci->saber[saber].model[0] || blade >= ci->saber[saber].numBlades )
		return qfalse;
	out->len = ci->saber[saber].blade[blade].length;
	VectorCopy( cent->modelScale, scale );
	// o motor só refaz o esqueleto quando se lê o corpo (modelo 0); sem isto, o sabre viria da pose anterior
	trap->G2API_GetBoltMatrix( cent->ghoul2, 0, ci->bolt_rhand, &b, vec3_origin, vec3_origin, cg.time, cgs.gameModels, scale );
	if ( out->len < 4.0f || !trap->G2API_HasGhoul2ModelOnIndex( (void *)&( (centity_t *)cent )->ghoul2, saber + 1 )
		|| !trap->G2API_GetBoltMatrix( cent->ghoul2, saber + 1, blade, &b, vec3_origin, vec3_origin, cg.time, cgs.gameModels, scale ) )
		return qfalse;
	for ( i = 0; i < 3; i++ ) {
		out->base[i] = b.matrix[i][3];
		out->dir[i] = -b.matrix[i][1];
	}
	return VectorNormalize( out->dir ) > 0.5f ? qtrue : qfalse;
}

static void RcToWorld( const centity_t *cent, const rsBlade_t *in, rsBlade_t *out ) {
	matrix3_t	body;
	vec3_t		base;

	AnglesToAxis( cent->turAngles, body );
	RsToWorld( body, in->base, base );
	RsToWorld( body, in->dir, out->dir );
	VectorAdd( base, cent->lerpOrigin, out->base );
	out->len = in->len;
}

static void RcToBody( const centity_t *cent, const rsBlade_t *in, rsBlade_t *out ) {
	matrix3_t	body;
	vec3_t		base, dir;

	AnglesToAxis( cent->turAngles, body );
	VectorSubtract( in->base, cent->lerpOrigin, base );
	VectorCopy( in->dir, dir );
	RsToBody( body, base, out->base );
	RsToBody( body, dir, out->dir );
	out->len = in->len;
}

// a lâmina de outra pessoa, no espaço do corpo de "cent"
static qboolean RcOtherBlade( const centity_t *cent, int other, int saber, int blade, rsBlade_t *out ) {
	centity_t	*o = &cg_entities[other];
	rsBlade_t	b, w;

	if ( !RcFit( o ) || !RcBlade( o, saber, blade, &b ) )
		return qfalse;
	if ( other != cg.predictedPlayerState.clientNum )
		CG_CalcEntityLerpPositions( o );	// ele pode ainda não ter sido desenhado neste quadro
	RcToWorld( o, &b, &w );
	RcToBody( cent, &w, out );
	return qtrue;
}

/*
A pose do jogo, sem os giros do quadro anterior. Enquanto mistura duas animações, o
motor faz a média das matrizes, e o osso sai um pouco encolhido e torto; fixar um
osso o endireita, e a mão muda de lugar. Por isso os ossos são fixados primeiro onde
já estão, e a lâmina é lida depois: a conta parte da pose em que o giro será posto.
*/
static qboolean RcNeutral( rsFighter_t *f, const centity_t *cent, int side ) {
	rsMat_t	m;

	RsBoneFree( cent->ghoul2, rcArm[side] );
	RsBoneFree( cent->ghoul2, rcFore[side] );
	RsBoneFree( cent->ghoul2, rcHand[side] );
	f->bent |= 1 << side;
	if ( !RsBoneGet( cent, f->boneArm[side], f->shoulder, m ) )
		return qfalse;
	RsBetween( m, m, 0.0f, f->arm );
	if ( !RsBoneGet( cent, f->boneFore[side], f->elbow, m ) )
		return qfalse;
	RsBetween( m, m, 0.0f, f->fore );
	if ( !RsBoneGet( cent, f->boneHand[side], f->wrist, m ) )
		return qfalse;
	RsBetween( m, m, 0.0f, f->hand );
	if ( f->keepStart && side == f->keepSide ) {
		const float k = ( cg.time - f->keepStart ) / RC_KEEP_MS;

		if ( k >= 1.0f || cg.time < f->keepStart )
			f->keepStart = 0;
		else {
			RsBetween( f->keep[0], f->arm, RcSmooth( k ), f->arm );
			RsBetween( f->keep[1], f->fore, RcSmooth( k ), f->fore );
			RsBetween( f->keep[2], f->hand, RcSmooth( k ), f->hand );
		}
	}
	RsBoneSet( cent->ghoul2, rcArm[side], f->arm );
	RsBoneSet( cent->ghoul2, rcFore[side], f->fore );
	RsBoneSet( cent->ghoul2, rcHand[side], f->hand );
	return RsBoneGet( cent, f->boneArm[side], f->shoulder, m ) && RsBoneGet( cent, f->boneFore[side], f->elbow, m )
		&& RsBoneGet( cent, f->boneHand[side], f->wrist, m ) ? qtrue : qfalse;
}

static void RcAboutAxis( const vec3_t axis, float angle, rsMat_t out ) {	// Rodrigues
	const float	c = cosf( angle ), k = 1.0f - c, x = axis[0], y = axis[1], z = axis[2], n = sinf( angle );

	out[0][0] = c + k * x * x;		out[0][1] = k * x * y - n * z;	out[0][2] = k * x * z + n * y;
	out[1][0] = k * x * y + n * z;	out[1][1] = c + k * y * y;		out[1][2] = k * y * z - n * x;
	out[2][0] = k * x * z - n * y;	out[2][1] = k * y * z + n * x;	out[2][2] = c + k * z * z;
}

static void RcByVector( const vec3_t v, float f, rsMat_t out ) {	// eixo x radianos
	vec3_t	axis;
	float	angle = VectorNormalize2( v, axis );

	if ( angle < 0.0001f )
		VectorSet( axis, 0.0f, 0.0f, 1.0f );
	RcAboutAxis( axis, angle * f, out );
}

typedef struct {	// um braço em tentativa
	vec3_t		elbow, wrist;
	rsBlade_t	blade;
	rsMat_t		turn[3];	// quanto girou, até cada junta
	float		angle[3];
	float		miss;		// quanto a lâmina ainda passa longe do ponto
} rsTry_t;

// uma junta leva parte da lâmina até "at"; devolve o giro que faltava antes dela
static float RcJoint( const vec3_t pivot, const rsBlade_t *in, const vec3_t at, float *t, float share, float most, rsMat_t turn, float *did, rsBlade_t *out ) {
	vec3_t	from, to;
	float	angle = CG_RsBladeReach( pivot, in->base, in->dir, in->len, at, t, from, to ), k;

	if ( angle < 0.0f ) {	// longe ou perto demais para esta lâmina: ao menos na direção certa
		VectorMA( in->base, *t * in->len, in->dir, from );
		VectorSubtract( from, pivot, from );
		VectorSubtract( at, pivot, to );
		VectorNormalize( from );
		VectorNormalize( to );
		angle = acosf( Com_Clamp( -1.0f, 1.0f, DotProduct( from, to ) ) );
	}
	k = share;
	if ( angle * k > most )
		k = most / angle;
	RcArcPart( from, to, k, turn );
	*did = angle * k;
	RcTurnAbout( turn, pivot, in->base, out->base );
	RsTurn( turn, in->dir, out->dir );
	out->len = in->len;
	return angle;
}

static float RcTryShares( const rsFighter_t *f, const rsBlade_t *mine, const vec3_t at, float t, float shoulder, float elbow, rsTry_t *out ) {
	rsBlade_t	b;
	rsMat_t		turn;
	vec3_t		v;
	float		left, along;

	RcJoint( f->shoulder, mine, at, &t, shoulder, RC_SHOULDER_MAX, out->turn[0], &out->angle[0], &b );
	RcTurnAbout( out->turn[0], f->shoulder, f->elbow, out->elbow );
	RcTurnAbout( out->turn[0], f->shoulder, f->wrist, out->wrist );
	RcJoint( out->elbow, &b, at, &t, elbow, RC_ELBOW_MAX, turn, &out->angle[1], &b );
	RcTurnAbout( turn, out->elbow, out->wrist, out->wrist );
	RsMul( turn, out->turn[0], out->turn[1] );
	left = RcJoint( out->wrist, &b, at, &t, 1.0f, RC_WRIST_MAX, turn, &out->angle[2], &out->blade );
	RsMul( turn, out->turn[1], out->turn[2] );
	VectorSubtract( at, out->blade.base, v );
	along = Com_Clamp( 0.0f, out->blade.len, DotProduct( v, out->blade.dir ) );
	VectorMA( v, -along, out->blade.dir, v );
	out->miss = VectorLength( v );
	return left;
}

// ombro e cotovelo fazem quase tudo, a pegada acerta o ponto. "g" (0 a 1): quanto o braço poupa a pegada
static float RcTry( const rsFighter_t *f, const rsBlade_t *mine, const vec3_t at, float t, float g, rsTry_t *out ) {
	return RcTryShares( f, mine, at, t, 0.36f + 0.34f * g, 0.70f + 0.30f * g, out );
}

/*
Visto do cotovelo, o ponto pode ficar além da ponta da lâmina, mesmo estando ao alcance
do ombro. Então vale outra divisão entre os dois.
*/
static void RcTryOthers( const rsFighter_t *f, const rsBlade_t *mine, const vec3_t at, float t, rsTry_t *best ) {
	float	cost = best->miss + 0.02f * RAD2DEG( best->angle[0] + best->angle[1] + best->angle[2] );
	int		s, e;

	for ( s = 0; s <= 6; s++ ) for ( e = 0; e <= 4; e++ ) {
		rsTry_t	p;
		float	c;

		RcTryShares( f, mine, at, t, 0.1f + 0.15f * s, 0.25f * e, &p );
		c = p.miss + 0.02f * RAD2DEG( p.angle[0] + p.angle[1] + p.angle[2] );
		if ( c < cost ) {
			cost = c;
			*best = p;
		}
	}
}

/*
O cotovelo é uma dobradiça: só dobra num plano. Quando o antebraço sai desse plano, quem
gira é o braço, em volta dele mesmo. Devolve esse giro, para o osso do braço.
*/
static float RcHinge( const rsFighter_t *f, const rsTry_t *p, rsMat_t out, float *flex ) {
	vec3_t	u0, l0, u1, l1, n0, n1, x;
	float	s0, s1, angle;

	VectorSubtract( f->elbow, f->shoulder, u0 );
	VectorSubtract( f->wrist, f->elbow, l0 );
	VectorSubtract( p->elbow, f->shoulder, u1 );
	VectorSubtract( p->wrist, p->elbow, l1 );
	VectorNormalize( u0 );
	VectorNormalize( l0 );
	VectorNormalize( u1 );
	VectorNormalize( l1 );
	*flex = RAD2DEG( acosf( Com_Clamp( -1.0f, 1.0f, DotProduct( u1, l1 ) ) ) );
	CrossProduct( u0, l0, x );
	s0 = VectorNormalize( x );
	RsTurn( p->turn[0], x, n0 );
	CrossProduct( u1, l1, n1 );
	s1 = VectorNormalize( n1 );
	CrossProduct( n0, n1, x );
	angle = atan2f( DotProduct( x, u1 ), DotProduct( n0, n1 ) );
	angle *= RcSmooth( ( ( s0 < s1 ? s0 : s1 ) - 0.15f ) / 0.35f );	// braço quase reto: o plano não quer dizer nada
	angle = Com_Clamp( -DEG2RAD( 55.0f ), DEG2RAD( 55.0f ), angle );
	RcAboutAxis( u1, angle, out );
	return angle;
}

/*
Um braço, um quadro: a lâmina vai passar por "at" (no espaço do corpo). O giro é
repartido entre ombro, cotovelo e pegada, cada um dentro do que uma pessoa faz; a
pegada é quem acerta o ponto exato. Devolve o giro pedido, em radianos.
*/
static float RcReachPose( rsFighter_t *f, const centity_t *cent, int side, const rsBlade_t *mine, const vec3_t at, float t, float weight ) {
	vec3_t		org, from, to;
	rsMat_t		roll, m, m2, set;
	rsTry_t		p;
	float		angle, lo = 0.0f, hi = 1.0f;
	int			i;

	angle = CG_RsBladeReach( f->shoulder, mine->base, mine->dir, mine->len, at, &t, from, to );
	if ( RcTry( f, mine, at, t, 0.0f, &p ) > RC_WRIST_EASY ) {	// a pegada não dá conta com folga: o braço faz mais
		if ( RcTry( f, mine, at, t, 1.0f, &p ) <= RC_WRIST_EASY ) {
			for ( i = 0; i < 6; i++ ) {
				const float g = 0.5f * ( lo + hi );

				if ( RcTry( f, mine, at, t, g, &p ) > RC_WRIST_EASY )
					lo = g;
				else
					hi = g;
			}
			RcTry( f, mine, at, t, hi, &p );
		}
	}
	if ( p.miss > 2.0f )
		RcTryOthers( f, mine, at, t, &p );
	for ( i = 0; i < 3; i++ )
		f->joint[i + 1] = RAD2DEG( p.angle[i] );
	f->roll = RAD2DEG( RcHinge( f, &p, roll, &f->flex ) );
	RsMul( p.turn[0], f->arm, m );
	RsMul( roll, m, m2 );
	RsBetween( f->arm, m2, weight, set );
	RsBoneSet( cent->ghoul2, rcArm[side], set );
	RsMul( p.turn[1], f->fore, m );
	RsBetween( f->fore, m, weight, set );
	RsBoneSet( cent->ghoul2, rcFore[side], set );
	RsMul( p.turn[2], f->hand, m );
	RsBetween( f->hand, m, weight, set );
	RsBoneSet( cent->ghoul2, rcHand[side], set );
	RsBoneGet( cent, f->boneFore[side], org, m );	// refaz o esqueleto já com os giros: a lâmina é lida logo depois
	return angle;
}

/*
O tronco: gira um pouco na direção do encontro (e poupa o braço) e leva o tranco do
choque. Lombar metade, peito inteiro; o pescoço desfaz mais da metade, porque quem
luta não tira os olhos do outro. Os limites são os de uma coluna.
*/
static void RcTorso( rsFighter_t *f, const centity_t *cent, const vec3_t lean ) {
	static const float	part[3] = { 0.55f, 1.0f, 0.4f };
	const float			room = Com_Clamp( 1.0f, 1.25f, rs_contactBody.value );
	rsMat_t	turn, m, now[3];
	vec3_t	total, org;
	float	k = 0.0f, late = 0.0f;
	int		i;

	if ( f->kickStart ) {
		const float t = ( cg.time - f->kickStart ) / RC_KICK_MS;

		if ( t > 9.0f || t < -10.0f )
			f->kickStart = 0;
		else if ( t > 0.0f )
			k = t * expf( 1.0f - t ), late = RcSmooth( t / 1.6f );	// a cabeça vai um pouco depois do peito
	}
	/*
	Só o peito girar quase não se vê: as pernas seguiriam como se nada tivesse havido. O
	corpo todo cede, a partir do quadril, e os pés vão um pouco à frente, como em quem é
	empurrado.
	*/
	if ( f->swaying ) {
		trap->G2API_SetBoneAngles( cent->ghoul2, 0, rcRoot, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
		f->swaying = qfalse;
	}
	if ( k > 0.01f && VectorLength( f->sway ) > 0.001f && RsBoneGet( cent, f->boneRoot, org, m ) ) {
		RsBetween( m, m, 0.0f, now[0] );
		RcByVector( f->sway, k, turn );
		RsMul( turn, now[0], m );
		RsBoneSet( cent->ghoul2, rcRoot, m );
		f->swaying = qtrue;
	}
	VectorMA( lean, k, f->kick, total );
	total[0] = Com_Clamp( -DEG2RAD( 14.0f ) * room, DEG2RAD( 14.0f ) * room, total[0] );		// para o lado
	total[1] = Com_Clamp( -DEG2RAD( 20.0f ) * room, DEG2RAD( 20.0f ) * room, total[1] );	// para a frente e para trás
	total[2] = Com_Clamp( -DEG2RAD( 24.0f ) * room, DEG2RAD( 24.0f ) * room, total[2] );	// torcer
	f->joint[0] = RAD2DEG( VectorLength( total ) );
	if ( f->joint[0] < 0.1f ) {
		if ( f->leaning )
			trap->G2API_SetBoneAngles( cent->ghoul2, 0, rcSpine[2], vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
		f->leaning = qfalse;
		return;		// as outras duas o jogo refaz todo quadro
	}
	if ( f->leaning )
		trap->G2API_SetBoneAngles( cent->ghoul2, 0, rcSpine[2], vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
	for ( i = 0; i < 3; i++ ) {
		if ( !RsBoneGet( cent, f->boneSpine[i], org, m ) )
			return;
		RsBetween( m, m, 0.0f, now[i] );
	}
	for ( i = 0; i < 3; i++ ) {
		RcByVector( total, i == 2 ? part[i] + 0.4f * late * k : part[i], turn );
		RsMul( turn, now[i], m );
		RsBoneSet( cent->ghoul2, rcSpine[i], m );
	}
	f->leaning = qtrue;
}

/*
A outra mão segura o mesmo cabo: ela vai junto. "hand" é onde ela estava, "wasHand" e
"wasWrist" a mão que leva o sabre antes do giro.
*/
static void RcOffHand( rsFighter_t *f, const centity_t *cent, const clientInfo_t *ci, const vec3_t hand, const rsMat_t wasHand, const vec3_t wasWrist ) {
	vec3_t	wrist, target, v, u, p, upper, lower, mine, elbow2, from, to;
	rsMat_t	now, turn, first, second, m, set;
	float	a, b, d, cosA;

	if ( !RsBoneGet( cent, f->boneHand[0], wrist, now ) )
		return;
	RsMulT( now, wasHand, turn );
	VectorSubtract( hand, wasWrist, v );
	RsTurn( turn, v, target );
	VectorAdd( target, wrist, target );

	if ( !RcNeutral( f, cent, 1 ) || !RsBoneGet( cent, ci->bolt_lhand, mine, m ) )
		return;
	VectorSubtract( f->elbow, f->shoulder, upper );
	VectorSubtract( mine, f->elbow, lower );
	a = VectorLength( upper );
	b = VectorLength( lower );
	VectorSubtract( target, f->shoulder, u );
	d = VectorNormalize( u );
	if ( a < 1.0f || b < 1.0f )
		return;
	d = Com_Clamp( fabsf( a - b ) + 0.1f, a + b - 0.1f, d );
	cosA = ( a * a + d * d - b * b ) / ( 2.0f * a * d );
	VectorMA( upper, -DotProduct( upper, u ), u, p );	// o cotovelo dobra para o mesmo lado de antes
	if ( VectorNormalize( p ) < 0.05f )
		return;
	VectorScale( u, a * cosA, elbow2 );
	VectorMA( elbow2, a * sqrtf( Com_Clamp( 0.0f, 1.0f, 1.0f - cosA * cosA ) ), p, elbow2 );
	VectorNormalize2( upper, from );
	VectorNormalize2( elbow2, to );
	RsArc( from, to, first );
	RsMul( first, f->arm, set );
	RsBoneSet( cent->ghoul2, rcArm[1], set );
	VectorNormalize2( lower, from );
	VectorScale( u, d, to );
	VectorSubtract( to, elbow2, to );
	VectorNormalize( to );
	RsArc( from, to, second );
	RsMul( second, f->fore, set );
	RsBoneSet( cent->ghoul2, rcFore[1], set );
	RsMul( turn, f->hand, set );	// a mão gira com o cabo
	RsBoneSet( cent->ghoul2, rcHand[1], set );
	RsBoneGet( cent, f->boneFore[1], elbow2, m );
}

/*
===========================================================================
Onde as lâminas se encontram
===========================================================================
*/

// eixos do par: a linha de quem defende a quem golpeia, o lado e o meio do caminho
static void RcPair( const rsContact_t *c, vec3_t mid, vec3_t line, vec3_t side ) {
	const centity_t	*def = &cg_entities[c->def], *atk = &cg_entities[c->atk];
	const vec3_t	up = { 0.0f, 0.0f, 1.0f };

	VectorAdd( def->lerpOrigin, atk->lerpOrigin, mid );
	VectorScale( mid, 0.5f, mid );
	VectorSubtract( atk->lerpOrigin, def->lerpOrigin, line );
	line[2] = 0.0f;
	if ( VectorNormalize( line ) < 1.0f )
		VectorSet( line, 1.0f, 0.0f, 0.0f );
	CrossProduct( up, line, side );
}

static float RcScore( const rsReach_t *mine, const rsReach_t *other, const vec3_t at, const vec3_t prefer, float *td, float *ta ) {
	static float	defCos, atkCos, defFar, atkFar;
	const float		reach = sqrtf( at[0] * at[0] + at[1] * at[1] );
	vec3_t			nd, na;
	float			d, a, cross, cost;

	if ( !defCos ) {
		defCos = cosf( RC_DEF_REACH );
		atkCos = cosf( RC_ATK_REACH );
		defFar = cosf( RC_DEF_FAR );
		atkFar = cosf( RC_ATK_FAR );
	}
	if ( at[0] < ( rcFar ? -4.0f : 4.0f ) || reach < ( rcFar ? 9.0f : 11.0f ) )	// na frente de quem defende, fora do corpo
		return -1.0f;
	d = RcCost( mine, at, rcFar ? defFar : defCos, td, nd );
	if ( d < 0.0f )
		return -1.0f;
	a = RcCost( other, at, rcFar ? atkFar : atkCos, ta, na );
	if ( a < 0.0f )
		return -1.0f;
	cross = fabsf( DotProduct( nd, na ) );
	if ( cross > ( rcFar ? 0.97f : 0.93f ) )
		return -1.0f;
	d /= RC_DEF_MAX;
	a /= RC_ATK_MAX;
	cost = ( d > a ? d : a ) + 0.3f * ( d + a ) + 0.0035f * other->back + 0.5f * fabsf( *td - 0.55f ) + 0.4f * fabsf( *ta - 0.65f );
	if ( cross > 0.7f )
		cost += ( cross - 0.7f ) * 2.0f;
	if ( reach < 16.0f )
		cost += ( 16.0f - reach ) * 0.04f;
	if ( prefer )
		cost += 0.015f * Distance( prefer, at );
	return cost;
}

/*
O melhor ponto para os dois: uma grade larga no espaço entre os ombros, depois passos
cada vez menores em volta do melhor. Devolve qfalse se nenhum ponto serve.
*/
static qboolean RcSearchIn( rsContact_t *c, const rsReach_t *mine, int numMine, const rsReach_t *other, int numOther, const vec3_t prefer, vec3_t at ) {
	float	best = -1.0f;
	int		i, k, bestMine = 0, bestOther = 0;
	float	step;

	for ( i = 0; i < numMine; i++ ) for ( k = 0; k < numOther; k++ ) {
		vec3_t	mid, q;
		int		x, y, z;

		VectorAdd( mine[i].shoulder, other[k].shoulder, mid );
		VectorScale( mid, 0.5f, mid );
		for ( x = -4; x <= 4; x++ ) for ( y = -4; y <= 4; y++ ) for ( z = -5; z <= 4; z++ ) {
			float td, ta, cost;

			VectorSet( q, mid[0] + 9.0f * x, mid[1] + 9.0f * y, mid[2] + 9.0f * z );
			cost = RcScore( &mine[i], &other[k], q, prefer, &td, &ta );
			if ( cost < 0.0f || ( best >= 0.0f && cost >= best ) )
				continue;
			best = cost;
			bestMine = i;
			bestOther = k;
			c->td = td;
			c->ta = ta;
			VectorCopy( q, at );
		}
	}
	if ( best < 0.0f )
		return qfalse;
	for ( step = 4.5f; step > 0.4f; step *= 0.5f ) {
		vec3_t	from;
		int		x, y, z;

		VectorCopy( at, from );
		for ( x = -1; x <= 1; x++ ) for ( y = -1; y <= 1; y++ ) for ( z = -1; z <= 1; z++ ) {
			for ( k = bestOther - 1; k <= bestOther + 1; k++ ) {
				vec3_t	q;
				float	td, ta, cost;

				if ( k < 0 || k >= numOther || other[k].saber != other[bestOther].saber || other[k].num != other[bestOther].num )
					continue;
				VectorSet( q, from[0] + step * x, from[1] + step * y, from[2] + step * z );
				cost = RcScore( &mine[bestMine], &other[k], q, prefer, &td, &ta );
				if ( cost < 0.0f || cost >= best )
					continue;
				best = cost;
				bestOther = k;
				c->td = td;
				c->ta = ta;
				VectorCopy( q, at );
			}
		}
	}
	c->defSaber = mine[bestMine].saber;
	c->defBlade = mine[bestMine].num;
	c->atkSaber = other[bestOther].saber;
	c->atkBlade = other[bestOther].num;
	c->back = other[bestOther].back;
	return qtrue;
}

// primeiro o que é confortável para os dois; se nada serve, o que der
static qboolean RcSearch( rsContact_t *c, const rsReach_t *mine, int numMine, const rsReach_t *other, int numOther, const vec3_t prefer, vec3_t at, qboolean insist ) {
	qboolean ok;

	rcFar = qfalse;
	if ( RcSearchIn( c, mine, numMine, other, numOther, prefer, at ) )
		return qtrue;
	if ( !insist )
		return qfalse;
	rcFar = qtrue;
	ok = RcSearchIn( c, mine, numMine, other, numOther, prefer, at );
	rcFar = qfalse;
	return ok;
}

// as lâminas acesas de quem defende, no espaço do corpo dele
static int RcMine( const rsFighter_t *f, const centity_t *cent, rsReach_t *out ) {
	const clientInfo_t	*ci = RcInfo( cent );
	rsMat_t				m;
	int					i, b, n = 0;

	for ( i = 0; i < RC_SIDES; i++ ) for ( b = 0; b < ci->saber[i].numBlades && b < RC_BLADES && ci->saber[i].model[0]; b++ ) {
		if ( !RcBlade( cent, i, b, &out[n].blade ) || !RsBoneGet( cent, f->boneArm[i], out[n].shoulder, m ) )
			continue;
		out[n].saber = i;
		out[n].num = b;
		out[n++].back = 0;
	}
	return n;
}

static void RcKeep( rsContact_t *c, const vec3_t atBody ) {	// guarda o ponto em relação aos dois
	const centity_t	*def = &cg_entities[c->def];
	matrix3_t		body;
	vec3_t			mid, line, side, w;

	AnglesToAxis( def->turAngles, body );
	RsToWorld( body, atBody, w );
	VectorAdd( w, def->lerpOrigin, w );
	RcPair( c, mid, line, side );
	VectorSubtract( w, mid, w );
	c->meet[0] = DotProduct( w, line );
	c->meet[1] = DotProduct( w, side );
	c->meet[2] = w[2];
}

static void RcWhere( const rsContact_t *c, const vec3_t meet, vec3_t world ) {
	vec3_t line, side;

	RcPair( c, world, line, side );
	VectorMA( world, meet[0], line, world );
	VectorMA( world, meet[1], side, world );
	world[2] += meet[2];
}

static void RcRewind( void *g2, rsFighter_t *f, float ms ) {
	int i;

	for ( i = 0; i < 3; i++ ) {
		rsHeld_t	*h = &f->held[i];
		float		frame;

		if ( !h->on )
			continue;
		frame = h->frame - ms * h->speed / 50.0f;
		frame = Com_Clamp( h->first, h->last, frame );
		trap->G2API_SetBoneAnim( g2, 0, rcHeldBone[i], h->first, h->last, h->flags, h->speed * RC_SLOW, cg.time, frame, 0 );
	}
}

// as duas lâminas, no mundo, como estão agora; devolve a distância entre elas, ou -1
static float RcGapNow( const rsContact_t *c, vec3_t mid ) {
	const centity_t	*def = &cg_entities[c->def], *atk = &cg_entities[c->atk];
	rsBlade_t		a, b, wa, wb;

	if ( !c->ready || !RcFit( def ) || !RcFit( atk ) || !RcBlade( def, c->defSaber, c->defBlade, &a ) || !RcBlade( atk, c->atkSaber, c->atkBlade, &b ) )
		return -1.0f;
	RcToWorld( def, &a, &wa );
	RcToWorld( atk, &b, &wb );
	return CG_RsBladeGap( wa.base, wa.dir, wa.len, wb.base, wb.dir, wb.len, mid );
}

/*
O servidor avisa quando a lâmina chega ao corpo: tarde demais para um sabre que
devia tê-la parado no caminho. Então o golpe pode voltar alguns ms na própria
animação. Isso roda uma vez, antes de os dois serem desenhados.
*/
static void RcPrepare( rsContact_t *c ) {
	centity_t	*def = &cg_entities[c->def], *atk = &cg_entities[c->atk];
	rsFighter_t	*fd = &rcFighter[c->def], *fa = &rcFighter[c->atk];
	rsReach_t	mine[RC_SIDES * RC_BLADES], other[RC_SIDES * RC_BLADES * RC_STEPS];
	const qboolean	foreseen = c->born < c->start ? qtrue : qfalse;
	matrix3_t	body;
	vec3_t		at, prefer, w;
	int			numMine, numOther = 0, back, i, b;

	c->ready = qtrue;
	if ( !RcFit( def ) || !RcFit( atk ) ) {
		RcDrop( c );
		return;
	}
	RcBind( fd, def );
	RcBind( fa, atk );
	RcUnbend( fd, def->ghoul2 );
	RcUnbend( fa, atk->ghoul2 );
	if ( c->hold > 0 && rs_contactDebug.integer != 3 ) {
		for ( i = 0; i < 3; i++ ) {
			if ( i == 0 && atk->pe.legs.animationNumber != atk->pe.torso.animationNumber )
				continue;	// golpeando enquanto anda: as pernas continuam
			if ( !fa->held[i].on )
				RcHold( atk->ghoul2, i, &fa->held[i] );
		}
	}
	AnglesToAxis( def->turAngles, body );
	numMine = RcMine( fd, def, mine );
	for ( i = 0; i < RC_SIDES; i++ ) for ( b = 0; b < RC_BLADES; b++ ) {	// por lâmina, em ordem de tempo: a busca fina anda entre vizinhos
		const clientInfo_t *ci = RcInfo( atk );

		if ( !ci->saber[i].model[0] || b >= ci->saber[i].numBlades )
			continue;
		for ( back = 0; back <= RC_BACK_MAX; back += RC_BACK_STEP ) {
			rsReach_t	*o = &other[numOther];
			rsBlade_t	arm, armWorld;
			rsMat_t		m;

			if ( back && !fa->held[1].on )
				break;
			if ( fa->held[1].on )
				RcRewind( atk->ghoul2, fa, back );
			if ( !RcOtherBlade( def, c->atk, i, b, &o->blade ) || !RsBoneGet( atk, fa->boneArm[i], arm.base, m ) )
				continue;
			VectorSet( arm.dir, 1.0f, 0.0f, 0.0f );
			arm.len = 1.0f;
			RcToWorld( atk, &arm, &armWorld );
			RcToBody( def, &armWorld, &arm );
			VectorCopy( arm.base, o->shoulder );
			o->saber = i;
			o->num = b;
			o->back = back;
			numOther++;
		}
	}
	if ( foreseen ) {	// o braço já está a caminho de lá: melhor não mudar muito
		RcWhere( c, c->meet, w );
		VectorSubtract( w, def->lerpOrigin, w );
		RsToBody( body, w, prefer );
		VectorCopy( c->meet, c->meetOld );
	}
	if ( !RcSearch( c, mine, numMine, other, numOther, foreseen ? prefer : NULL, at, qtrue ) ) {	// não há encontro possível: tudo como sem o contato
		if ( rs_contactDebug.integer && rs_contactDebug.integer < 4 ) {
			RcScene( c );
			trap->Print( "contato: %d x %d resultado %d, sem encontro\n", c->def, c->atk, c->kind );
		}
		for ( i = 0; i < 3; i++ )
			RcLetGo( atk->ghoul2, i, &fa->held[i] );
		RcTell( c, def->lerpOrigin );
		if ( foreseen ) {	// o braço que já ia volta devagar
			c->kind = RS_EV_NONE;
			c->expect = 0;
		}
		else
			RcDrop( c );
		return;
	}
	RcKeep( c, at );
	if ( !foreseen )
		VectorCopy( c->meet, c->meetOld );
	if ( fa->held[1].on ) {
		for ( i = 0; i < 3; i++ ) {
			rsHeld_t *h = &fa->held[i];
			h->frame -= c->back * h->speed / 50.0f;	// se o golpe continuar (bloqueio ruim), é daqui
			if ( h->frame < h->first )
				h->frame = h->first;
		}
		RcRewind( atk->ghoul2, fa, -c->back );
	}
}

// ms, desde o aviso, em que as lâminas ficam juntas: a parada e o empurrão
static int RcTogether( const rsContact_t *c ) {
	const int stop = c->hold > RC_IN ? c->hold : RC_IN;

	if ( c->hold <= 0 )
		return stop;
	return stop + ( c->kind == RS_EV_PERFECT ? 45 : c->kind == RS_EV_POOR ? 70 : 15 );
}

/*
Durante o contato a aparada de quem defende ainda está entrando, e os corpos andam: o
ponto bom de agora não é o de antes. O encontro desliza até ele, com as duas lâminas.
*/
static void RcFollow( rsContact_t *c ) {
	const centity_t	*def = &cg_entities[c->def], *atk = &cg_entities[c->atk];
	rsFighter_t		*fd = &rcFighter[c->def], *fa = &rcFighter[c->atk];
	rsContact_t		found = *c;
	rsReach_t		mine, other;
	rsBlade_t		mineAtk, world, arm;
	matrix3_t		body;
	vec3_t			w, was, at;
	const float		k = 1.0f - expf( -cg.frametime / ( c->sparked ? 40.0f : 30.0f ) );
	int				i;

	if ( !RcFit( def ) || !RcFit( atk ) || fd->g2 != def->ghoul2 || fa->g2 != atk->ghoul2 )
		return;
	if ( !RcNeutral( fd, def, c->defSaber ) || !RcBlade( def, c->defSaber, c->defBlade, &mine.blade )
		|| !RcNeutral( fa, atk, c->atkSaber ) || !RcBlade( atk, c->atkSaber, c->atkBlade, &mineAtk ) )
		return;
	VectorCopy( fd->shoulder, mine.shoulder );
	mine.saber = c->defSaber;
	mine.num = c->defBlade;
	mine.back = 0;
	RcToWorld( atk, &mineAtk, &world );
	RcToBody( def, &world, &other.blade );
	VectorCopy( fa->shoulder, arm.base );
	VectorSet( arm.dir, 1.0f, 0.0f, 0.0f );
	arm.len = 1.0f;
	RcToWorld( atk, &arm, &world );
	RcToBody( def, &world, &arm );
	VectorCopy( arm.base, other.shoulder );
	other.saber = c->atkSaber;
	other.num = c->atkBlade;
	other.back = 0;

	AnglesToAxis( def->turAngles, body );
	RcWhere( c, c->meet, w );
	VectorSubtract( w, def->lerpOrigin, w );
	RsToBody( body, w, was );
	if ( !RcSearch( &found, &mine, 1, &other, 1, was, at, qtrue ) ) {	// os corpos se afastaram demais: os braços voltam já
		const int age = cg.time - c->start;

		if ( c->hold > age )
			c->hold = age;
		return;
	}
	for ( i = 0; i < 3; i++ )
		at[i] = was[i] + ( at[i] - was[i] ) * k;
	c->td = found.td;
	c->ta = found.ta;
	RcKeep( c, at );
}

/*
===========================================================================
O golpe que vem chegando

O cliente não sabe se o servidor vai aceitar o bloqueio. Mas sabe onde está a lâmina,
como ela vem girando e se a pessoa na frente dela está com a guarda erguida. É o que
basta para o braço de quem defende sair antes. Se o aviso não vem, ele volta.
===========================================================================
*/

static void RcWatch( rsFighter_t *f, const centity_t *cent ) {	// guarda por onde as lâminas passam
	int			i, b;
	matrix3_t	body;

	if ( f->seenTime > cg.time )
		f->seenTime = f->beforeTime = 0;
	if ( f->seenTime == cg.time )
		return;
	if ( !f->beforeTime || cg.time - f->beforeTime > 30 ) {
		memcpy( f->before, f->seen, sizeof( f->before ) );
		f->beforeTime = f->seenTime;
	}
	AnglesToAxis( cent->turAngles, body );
	for ( i = 0; i < RC_SIDES; i++ ) for ( b = 0; b < RC_BLADES; b++ ) {
		rsBlade_t	now, *s = &f->seen[i][b];

		s->len = 0.0f;
		if ( !RcInfo( cent )->saber[i].model[0] || !RcBlade( cent, i, b, &now ) )
			continue;
		RsToWorld( body, now.base, s->base );
		RsToWorld( body, now.dir, s->dir );
		s->len = now.len;
	}
	f->seenTime = cg.time;
}

// a lâmina daqui a "ms", se ela continuar girando como vem (no mundo)
static qboolean RcAhead( const rsFighter_t *f, const centity_t *cent, int saber, int blade, float ms, rsBlade_t *out ) {
	const rsBlade_t	*a = &f->before[saber][blade], *b = &f->seen[saber][blade];
	const int		dt = f->seenTime - f->beforeTime;
	const float		k = ms / dt;
	vec3_t			axis, move, half;
	float			turn;

	if ( !f->beforeTime || dt < 5 || dt > 70 || cg.time - f->seenTime > 50 || a->len < 4.0f || b->len < 4.0f )
		return qfalse;
	VectorSubtract( b->base, a->base, move );
	VectorScale( move, k, move );
	CrossProduct( a->dir, b->dir, axis );
	turn = RAD2DEG( asinf( Com_Clamp( 0.0f, 1.0f, VectorNormalize( axis ) ) ) );
	VectorCopy( b->dir, out->dir );
	VectorCopy( move, half );
	if ( turn > 0.05f ) {
		RotatePointAroundVector( out->dir, axis, b->dir, turn * k );
		RotatePointAroundVector( half, axis, move, turn * k * 0.5f );
	}
	VectorAdd( cent->lerpOrigin, b->base, out->base );
	VectorAdd( out->base, half, out->base );
	out->len = b->len;
	return qtrue;
}

// o que o cliente sabe da guarda de cada um
static qboolean RcGuarding( const centity_t *cent ) {
	if ( cent->currentState.number == cg.predictedPlayerState.clientNum )
		return cg.predictedPlayerState.stats[STAT_RS_GUARD] > 0 ? qtrue : qfalse;
	return PM_SaberInParry( cent->currentState.saberMove );	// a aparada sai até 150 ms antes do contato
}

// ms até a lâmina de "atk" chegar ao corpo de "def", ou -1
static int RcArrives( const centity_t *def, const centity_t *atk ) {
	const vec3_t	up = { 0.0f, 0.0f, 1.0f };
	vec3_t			foot, mid;
	int				ms, i, b;

	VectorCopy( def->lerpOrigin, foot );
	foot[2] -= 20.0f;
	for ( ms = 0; ms <= RC_AHEAD; ms += 15 ) for ( i = 0; i < RC_SIDES; i++ ) for ( b = 0; b < RC_BLADES; b++ ) {
		rsBlade_t blade;

		if ( RcAhead( &rcFighter[atk->currentState.number], atk, i, b, ms, &blade )
			&& CG_RsBladeGap( foot, up, 56.0f, blade.base, blade.dir, blade.len, mid ) < RC_BODY )
			return ms;
	}
	return -1;
}

static qboolean RcSwinging( const centity_t *cent ) {	// golpe comum, que a guarda segura
	const int move = cent->currentState.saberMove;

	return ( move >= LS_A_TL2BR && move <= LS_A_T2B ) ? qtrue : qfalse;
}

// escolhe (ou refaz) o encontro do golpe previsto; "ms" = quando ele chega
static qboolean RcForesee( rsContact_t *c, int ms ) {
	const centity_t	*def = &cg_entities[c->def], *atk = &cg_entities[c->atk];
	rsFighter_t		*fd = &rcFighter[c->def], *fa = &rcFighter[c->atk];
	rsReach_t		mine[RC_SIDES * RC_BLADES], other[RC_SIDES * RC_BLADES * RC_STEPS];
	rsContact_t		found = *c;
	matrix3_t		body;
	vec3_t			at, w, was;
	int				numMine, numOther = 0, i, b, back;

	RcUnbend( fd, def->ghoul2 );
	numMine = RcMine( fd, def, mine );
	AnglesToAxis( def->turAngles, body );
	for ( i = 0; i < RC_SIDES; i++ ) {
		rsBlade_t	arm, armWorld;
		rsMat_t		m;

		if ( !RsBoneGet( atk, fa->boneArm[i], arm.base, m ) )
			continue;
		VectorSet( arm.dir, 1.0f, 0.0f, 0.0f );
		arm.len = 1.0f;
		RcToWorld( atk, &arm, &armWorld );
		RcToBody( def, &armWorld, &arm );
		for ( b = 0; b < RC_BLADES; b++ ) for ( back = 0; back <= RC_BACK_MAX; back += RC_BACK_STEP ) {
			rsReach_t	*o = &other[numOther];
			rsBlade_t	world;

			if ( ms - back < -30 || !RcAhead( fa, atk, i, b, ms - back, &world ) )
				continue;
			RcToBody( def, &world, &o->blade );
			VectorCopy( arm.base, o->shoulder );
			o->saber = i;
			o->num = b;
			o->back = back;
			numOther++;
		}
	}
	if ( c->ready ) {
		RcWhere( c, c->meet, w );
		VectorSubtract( w, def->lerpOrigin, w );
		RsToBody( body, w, was );
	}
	if ( !RcSearch( &found, mine, numMine, other, numOther, c->ready ? was : NULL, at, qfalse ) )
		return c->ready;
	if ( c->ready && ( found.defSaber != c->defSaber || found.defBlade != c->defBlade ) )
		return qtrue;	// trocar de lâmina no caminho seria um tranco
	if ( c->ready ) {
		const float k = 1.0f - expf( -cg.frametime / 25.0f );

		for ( i = 0; i < 3; i++ )
			at[i] = was[i] + ( at[i] - was[i] ) * k;
	}
	*c = found;
	c->ready = qtrue;
	RcKeep( c, at );
	return qtrue;
}

static void RcLookAhead( void ) {
	int d, a, i;

	for ( i = 0; i < RC_MAX; i++ ) {	// os já previstos
		rsContact_t *c = &rcList[i];
		int			ms;

		if ( !c->used || c->kind != RS_EV_NONE || !c->expect )
			continue;
		if ( !RcFit( &cg_entities[c->def] ) || !RcFit( &cg_entities[c->atk] ) || cg.time > c->expect + RC_LATE
			|| ( !RcSwinging( &cg_entities[c->atk] ) && cg.time < c->expect - 20 ) || !RcGuarding( &cg_entities[c->def] ) ) {
			c->expect = 0;		// finta, guarda baixada, erro: o braço volta
			rcFalse++;
			continue;
		}
		ms = RcSwinging( &cg_entities[c->atk] ) ? RcArrives( &cg_entities[c->def], &cg_entities[c->atk] ) : -1;
		if ( ms > 0 ) {
			c->expect = cg.time + ms;
			RcForesee( c, ms );
		}
	}
	for ( a = 0; a < cg.snap->numEntities + 1; a++ ) {
		const int		atkNum = a ? cg.snap->entities[a - 1].number : cg.predictedPlayerState.clientNum;
		const centity_t	*atk = &cg_entities[atkNum];

		if ( !RcFit( atk ) || !RcSwinging( atk ) || RcOf( atkNum ) || rcFighter[atkNum].g2 != atk->ghoul2 )
			continue;
		for ( d = 0; d < cg.snap->numEntities + 1; d++ ) {
			const int		defNum = d ? cg.snap->entities[d - 1].number : cg.predictedPlayerState.clientNum;
			centity_t		*def = &cg_entities[defNum];
			rsContact_t		*c;
			vec3_t			to, fwd;
			int				ms;

			if ( defNum == atkNum || !RcFit( def ) || RcOf( defNum ) || !RcGuarding( def ) || Distance( def->lerpOrigin, atk->lerpOrigin ) > 110.0f )
				continue;
			VectorSubtract( atk->lerpOrigin, def->lerpOrigin, to );
			AngleVectors( def->turAngles, fwd, NULL, NULL );
			if ( DotProduct( to, fwd ) < 0.0f )
				continue;
			ms = RcArrives( def, atk );
			if ( ms < 0 )
				continue;
			RcBind( &rcFighter[defNum], def );
			c = RcNew( defNum, atkNum );
			c->expect = cg.time + ms;
			if ( !RcForesee( c, ms ) )
				RcDrop( c );
			break;
		}
	}
}

/*
Antes de os jogadores serem desenhados: prevê, prepara e diz onde está cada encontro
neste quadro. Os dois braços leem o mesmo ponto, por isso as lâminas se cruzam nele
em qualquer ordem de desenho.
*/
void CG_RsContactBegin( void ) {
	int i, k;

	if ( rs_contact.integer && rsParams.rs_enable && cg.snap && rs_contactDebug.integer != 3 && !CG_RsSimulating() )
		RcLookAhead();
	for ( i = 0; i < RC_MAX; i++ ) {
		rsContact_t	*c = &rcList[i];
		vec3_t		meet;
		float		ease, push = 0.0f;
		const int	age = cg.time - c->start;

		if ( !c->used )
			continue;
		if ( !c->ready )
			RcPrepare( c );
		if ( !c->used || !c->ready )
			continue;
		VectorCopy( c->point, c->pointWas );
		if ( c->kind == RS_EV_NONE ) {
			RcWhere( c, c->meet, c->point );
			continue;
		}
		if ( c->back && !c->settled && rcFighter[c->atk].held[1].on && rcFighter[c->atk].g2 == cg_entities[c->atk].ghoul2 ) {
			const float left = Com_Clamp( 0.0f, 1.0f, 1.0f - (float)age / RC_IN );

			RcRewind( cg_entities[c->atk].ghoul2, &rcFighter[c->atk], -c->back * left );
			if ( left <= 0.0f )
				c->settled = qtrue;
		}
		if ( age > 0 && age <= RcTogether( c ) && c->hold > 0 && rs_contactDebug.integer != 3 )
			RcFollow( c );
		ease = RcSmooth( (float)age / RC_IN );
		for ( k = 0; k < 3; k++ )
			meet[k] = c->meetOld[k] + ( c->meet[k] - c->meetOld[k] ) * ease;
		RcWhere( c, meet, c->point );
		// o encontro anda com o peso do golpe
		if ( c->kind == RS_EV_PERFECT )
			push = -10.0f * RcSmooth( ( age - ( c->hold - 45.0f ) ) / 90.0f );
		else if ( c->kind == RS_EV_NORMAL )
			push = 3.0f * RcSmooth( ( age - RC_IN ) / 50.0f );
		else if ( c->kind == RS_EV_POOR )
			push = 14.0f * RcSmooth( ( age - RC_IN ) / (float)( c->hold + 70 - RC_IN ) );
		if ( rs_contactStop.value <= 0.0f )
			push = 0.0f;
		VectorMA( c->point, push, c->swing, c->point );
	}
}

// parado no contato: a lâmina não deixa rastro (o golpe foi interrompido ali)
qboolean CG_RsContactLive( int entNum ) {
	const rsContact_t *c = ( entNum >= 0 && entNum < MAX_GENTITIES ) ? RcOf( entNum ) : NULL;

	return ( c && c->ready && c->kind != RS_EV_NONE && rs_contactDebug.integer != 3 && cg.time - c->start <= c->hold ) ? qtrue : qfalse;
}

static float RcWeight( const rsContact_t *c, rsFighter_t *f, const centity_t *cent, qboolean def ) {
	const int	dt = cg.time - f->weightTime, move = cent->currentState.saberMove;
	const int	step = ( f->weightTime && dt > 0 && dt < 200 ) ? dt : 0;
	float		ms;

	f->weightTime = cg.time;
	if ( c->kind == RS_EV_NONE && c->expect ) {
		if ( !def )
			return 0.0f;		// quem golpeia só muda com o aviso
		ms = Com_Clamp( RC_IN, RC_AHEAD, c->expect - c->back - cg.time );
		f->weight += step / ms;
	}
	else if ( c->kind != RS_EV_NONE && cg.time - c->start <= RcTogether( c ) )
		f->weight = cg.time - c->start >= RC_IN ? 1.0f : f->weight + (float)step / RC_IN;
	else {
		ms = RC_OUT;
		if ( PM_SaberInStart( move ) || RcSwinging( cent ) || BG_KickMove( move ) || ( !def && c->kind == RS_EV_PERFECT ) )
			ms = RC_OUT_FAST;
		f->weight -= step / ms;
	}
	f->weight = Com_Clamp( 0.0f, 1.0f, f->weight );
	return RcSmooth( f->weight );
}

/*
Em CG_Player, depois das animações e dos ângulos do corpo e antes de as lâminas
serem desenhadas.
*/
void CG_RsContactArm( centity_t *cent, clientInfo_t *ci ) {
	const int	num = cent->currentState.number;
	rsFighter_t	*f;
	rsContact_t	*c;
	rsBlade_t	mine, mine2, world;
	rsMat_t		m, wasHand;
	vec3_t		at, hand, wasWrist, right, from, to, lean;
	qboolean	def, off;
	int			side, age, i;
	float		w, turn, t;

	memset( wasHand, 0, sizeof( wasHand ) );
	VectorClear( wasWrist );
	VectorClear( hand );

	if ( num < 0 || num >= MAX_GENTITIES || !ci )
		return;
	f = &rcFighter[num];
	c = RcOf( num );
	if ( rs_contact.integer && rsParams.rs_enable && RcFit( cent ) && RcSwinging( cent ) && ( !c || c->kind == RS_EV_NONE ) ) {
		RcBind( f, cent );
		if ( !f->bent && !f->leaning )
			RcWatch( f, cent );
	}
	if ( !f->contact && !f->bent && !f->leaning && !f->kickStart )
		return;
	if ( c && !c->ready )
		return;
	RcBind( f, cent );
	age = c ? cg.time - c->born : 0;
	if ( !c || age < 0 || age > 1500 || !RcFit( cent ) || !rs_contact.integer ) {
		RcUnbend( f, cent->ghoul2 );
		f->weight = 0.0f;
		if ( c )
			RcDrop( c );
		if ( !RcFit( cent ) || !rs_contact.integer )
			f->kickStart = 0;
		RcTorso( f, cent, vec3_origin );	// o tranco acaba depois do contato
		return;
	}
	def = ( c->def == num ) ? qtrue : qfalse;
	w = RcWeight( c, f, cent, def );
	if ( w <= 0.0f ) {
		RcUnbend( f, cent->ghoul2 );
		if ( c->kind == RS_EV_NONE ? !c->expect : cg.time - c->start > RcTogether( c ) ) {	// acabou para esta pessoa
			f->contact = 0;
			if ( c->kind == RS_EV_NONE || ( !RcOf( c->def ) && !RcOf( c->atk ) ) )
				RcDrop( c );
		}
		RcTorso( f, cent, vec3_origin );
		return;
	}

	side = def ? c->defSaber : c->atkSaber;
	VectorCopy( c->point, world.base );
	VectorSet( world.dir, 1.0f, 0.0f, 0.0f );
	world.len = 1.0f;
	RcToBody( cent, &world, &mine2 );
	VectorCopy( mine2.base, at );
	if ( rs_contactDebug.integer == 3 )
		w = 0.0f;

	// primeiro o tronco, com uma parte do giro que falta; o braço faz o resto a partir dali
	RcUnbend( f, cent->ghoul2 );
	VectorClear( lean );
	t = def ? c->td : c->ta;
	if ( RcBlade( cent, side, def ? c->defBlade : c->atkBlade, &mine ) && RsBoneGet( cent, f->boneArm[side], f->shoulder, m )
		&& ( turn = CG_RsBladeReach( f->shoulder, mine.base, mine.dir, mine.len, at, &t, from, to ) ) > 0.0f ) {
		CrossProduct( from, to, lean );
		VectorNormalize( lean );
		VectorScale( lean, turn * RC_LEAN * w, lean );
		lean[0] *= 0.6f;		// inclinar de lado é o que menos parece natural
	}
	RcTorso( f, cent, lean );

	if ( !RcNeutral( f, cent, side ) || !RcBlade( cent, side, def ? c->defBlade : c->atkBlade, &mine ) ) {
		RcUnbend( f, cent->ghoul2 );
		return;
	}
	if ( f->keepStart && side == f->keepSide ) {	// a pose guardada já não alcança: vale a do jogo
		t = def ? c->td : c->ta;
		turn = CG_RsBladeReach( f->shoulder, mine.base, mine.dir, mine.len, at, &t, from, to );
		if ( turn < 0.0f || turn > DEG2RAD( 60.0f ) ) {
			f->keepStart = 0;
			if ( !RcNeutral( f, cent, side ) || !RcBlade( cent, side, def ? c->defBlade : c->atkBlade, &mine ) ) {
				RcUnbend( f, cent->ghoul2 );
				return;
			}
		}
	}
	// a outra mão está no cabo?
	off = qfalse;
	if ( side == 0 && !ci->saber[1].model[0] && RsBoneGet( cent, ci->bolt_lhand, hand, m ) && RsBoneGet( cent, ci->bolt_rhand, right, m )
		&& Distance( hand, right ) < 11.0f ) {
		off = qtrue;
		memcpy( wasHand, f->hand, sizeof( rsMat_t ) );
		VectorCopy( f->wrist, wasWrist );
	}
	turn = RAD2DEG( RcReachPose( f, cent, side, &mine, at, def ? c->td : c->ta, w ) );
	if ( def )
		c->giveDef = turn;
	else
		c->giveAtk = turn;
	for ( i = 1; i < 4; i++ )
		if ( f->joint[i] * w > c->most[def ? 0 : 1][i] )
			c->most[def ? 0 : 1][i] = f->joint[i] * w;
	if ( f->joint[0] > c->most[def ? 0 : 1][0] )
		c->most[def ? 0 : 1][0] = f->joint[0];
	if ( off )
		RcOffHand( f, cent, ci, hand, wasHand, wasWrist );
}

/*
O tranco: a força do golpe, na altura em que as lâminas se tocaram, gira o tronco em
volta da coluna. Quem golpeia leva a força de volta; quem defende, a favor do golpe.
*/
static void RcKick( const rsContact_t *c, qboolean def ) {
	static const float	degDef[RS_EV_NUM] = { 0.0f, 7.0f, 13.0f, 19.0f, 0.0f, 0.0f, 17.0f };
	static const float	degAtk[RS_EV_NUM] = { 0.0f, 22.0f, 12.0f, 5.0f, 0.0f, 0.0f, 17.0f };
	static const float	swayDef[RS_EV_NUM] = { 0.0f, 3.0f, 9.0f, 14.0f, 0.0f, 0.0f, 11.0f };
	static const float	swayAtk[RS_EV_NUM] = { 0.0f, 14.0f, 8.0f, 2.0f, 0.0f, 0.0f, 11.0f };
	const centity_t		*cent = &cg_entities[def ? c->def : c->atk];
	rsFighter_t			*f = &rcFighter[def ? c->def : c->atk];
	rsBlade_t			world, body;
	rsMat_t				m;
	vec3_t				spine, arm, axis, away;
	const float			deg = def ? degDef[c->kind] : degAtk[c->kind];
	const vec3_t		up = { 0.0f, 0.0f, 1.0f };

	if ( rs_contactBody.value <= 0.0f || deg <= 0.0f || f->g2 != cent->ghoul2 || !RsBoneGet( cent, f->boneSpine[0], spine, m ) )
		return;
	VectorCopy( c->point, world.base );
	VectorCopy( c->swing, world.dir );
	if ( VectorLength( world.dir ) < 0.5f )	// golpe sem velocidade conhecida: de quem ataca para quem defende
		VectorSubtract( cg_entities[c->def].lerpOrigin, cg_entities[c->atk].lerpOrigin, world.dir );
	VectorNormalize( world.dir );
	if ( !def )
		VectorInverse( world.dir );
	// só a força do golpe torce o tronco, e isso quase não se vê; o corpo também é empurrado para longe do outro
	VectorSubtract( cent->lerpOrigin, cg_entities[def ? c->atk : c->def].lerpOrigin, away );
	away[2] = 0.0f;
	VectorNormalize( away );
	VectorScale( world.dir, 0.45f, world.dir );
	VectorMA( world.dir, 0.9f, away, world.dir );
	if ( VectorNormalize( world.dir ) < 0.1f )
		VectorCopy( away, world.dir );
	world.len = 1.0f;
	RcToBody( cent, &world, &body );
	VectorSubtract( body.base, spine, arm );
	CrossProduct( arm, body.dir, axis );
	if ( VectorNormalize( axis ) < 1.0f )
		return;
	VectorScale( axis, DEG2RAD( deg ) * Com_Clamp( 0.0f, 2.0f, rs_contactBody.value ), f->kick );
	VectorCopy( away, world.dir );
	RcToBody( cent, &world, &body );
	CrossProduct( up, body.dir, axis );
	VectorNormalize( axis );
	VectorScale( axis, DEG2RAD( ( def ? swayDef : swayAtk )[c->kind] ) * Com_Clamp( 0.0f, 1.5f, rs_contactBody.value ), f->sway );
	f->kickStart = cg.time + ( ( !def && c->kind == RS_EV_PERFECT && c->hold > 45 + RC_IN ) ? c->hold - 45 - RC_IN : 0 );
}

/*
===========================================================================
Faísca, clarão e luz
===========================================================================
*/

void CG_RsContactRegister( void ) {
	CG_RsContactReset();
	memset( rcFx, 0, sizeof( rcFx ) );
	rcFx[RS_EV_PERFECT] = trap->FX_RegisterEffect( "rs/contact_perfect.efx" );
	rcFx[RS_EV_NORMAL] = trap->FX_RegisterEffect( "rs/contact_block.efx" );
	rcFx[RS_EV_POOR] = trap->FX_RegisterEffect( "rs/contact_poor.efx" );
	rcFx[RS_EV_CLASH] = trap->FX_RegisterEffect( "rs/contact_clash.efx" );
}

/*
EV_SABER_BLOCK: a faísca do servidor. Ela pode chegar antes do aviso do bloqueio,
então espera o fim do quadro, quando já se sabe onde as lâminas se encontraram.
Devolve qfalse quando é para o JKA desenhar na hora, como sempre.
*/
// o choque destes dois já tem (ou vai ter, no toque) o som das lâminas
void CG_RsContactSounded( int def, int atk ) {
	if ( def >= 0 && def < MAX_GENTITIES )
		rcSounded[def] = cg.time;
	if ( atk >= 0 && atk < MAX_GENTITIES )
		rcSounded[atk] = cg.time;
}

// a faísca e o som saem no fim do quadro, quando já se sabe se houve contato
qboolean CG_RsContactSpark( int attacker, const vec3_t org, const vec3_t dir, int fx, qboolean flare ) {
	rsSpark_t *s;

	if ( !rsParams.rs_enable || rcSparks >= RC_PENDING || CG_RsSimulating() )
		return qfalse;
	s = &rcSpark[rcSparks++];
	s->atk = attacker;
	VectorCopy( org, s->org );
	VectorCopy( dir, s->dir );
	s->fx = fx;
	s->flare = flare;
	return qtrue;
}

static void RcFlare( const vec3_t at, float scale ) {
	cg_saberFlashTime = cg.time - 50;
	VectorCopy( at, cg_saberFlashPos );
	cg_saberFlashScale = scale;
}

// as lâminas se encostaram: a faísca, na direção do golpe
static void RcStrike( rsContact_t *c ) {
	static const float	flare[RS_EV_NUM] = { 0.0f, 1.25f, 0.75f, 0.55f, 0.0f, 0.0f, 1.0f };
	vec3_t				at, dir;
	const float			gap = RcGapNow( c, at );

	c->sparked = qtrue;
	if ( !c->waiting ) {	// o servidor não mandou faísca (ou ela se perdeu): a do jogo
		c->fx = cgs.effects.mSaberBlock;
		c->flare = qtrue;
		VectorCopy( at, c->org );
	}
	c->waiting = qfalse;
	RcTell( c, gap < 0.0f || gap > RC_NEAR ? c->org : at );
	if ( gap >= 0.0f && gap <= RC_NEAR ) {
		RcKick( c, qtrue );
		RcKick( c, qfalse );
	}
	if ( gap < 0.0f || gap > RC_NEAR ) {	// não se encontraram: a faísca onde o servidor mandou, e os braços voltam já
		VectorCopy( c->org, at );
		if ( c->hold > cg.time - c->start )
			c->hold = cg.time - c->start;
	}
	else {	// o efeito só aparece no quadro seguinte: vai para onde o cruzamento estará
		rsFighter_t *f = &rcFighter[c->def];

		if ( Distance( c->point, c->pointWas ) < 12.0f )
			VectorMA( at, 0.8f, c->point, at ), VectorMA( at, -0.8f, c->pointWas, at );
		if ( f->bent & ( 1 << c->defSaber ) ) {
			memcpy( f->keep[0], f->arm, sizeof( rsMat_t ) );
			memcpy( f->keep[1], f->fore, sizeof( rsMat_t ) );
			memcpy( f->keep[2], f->hand, sizeof( rsMat_t ) );
			f->keepStart = cg.time;
			f->keepSide = c->defSaber;
		}
	}
	VectorScale( c->swing, 0.8f, dir );
	VectorMA( dir, 0.45f, c->normal, dir );
	dir[2] += 0.15f;
	if ( VectorNormalize( dir ) < 0.05f )
		VectorSet( dir, 0.0f, 0.0f, 1.0f );
	trap->FX_PlayEffectID( c->fx, at, dir, -1, -1, qfalse );
	if ( rcFx[c->kind] )
		trap->FX_PlayEffectID( rcFx[c->kind], at, dir, -1, -1, qfalse );
	if ( c->flare )
		RcFlare( at, flare[c->kind] );
}

static void RcScene( const rsContact_t *c ) {	// para testes: onde estavam os dois
	const centity_t	*d = &cg_entities[c->def], *a = &cg_entities[c->atk];
	vec3_t			to, fwd;

	VectorSubtract( a->lerpOrigin, d->lerpOrigin, to );
	AngleVectors( d->turAngles, fwd, NULL, NULL );
	trap->Print( "cena: longe %.0f altura %.0f frente %.0f, def mov %d tronco %s%s, atk mov %d tronco %s%s\n", sqrtf( to[0] * to[0] + to[1] * to[1] ), to[2],
		RAD2DEG( acosf( Com_Clamp( -1.0f, 1.0f, DotProduct( to, fwd ) / ( VectorLength( to ) + 0.01f ) ) ) ),
		d->currentState.saberMove, animTable[d->currentState.torsoAnim].name, d->currentState.groundEntityNum == ENTITYNUM_NONE ? " no ar" : "",
		a->currentState.saberMove, animTable[a->currentState.torsoAnim].name, a->currentState.groundEntityNum == ENTITYNUM_NONE ? " no ar" : "" );
}

static void RcReport( const rsContact_t *c ) {
	vec3_t		mid;
	const float	gap = RcGapNow( c, mid );

	RcScene( c );
	if ( gap < 0.0f )
		trap->Print( "contato: %d x %d resultado %d, sem encontro\n", c->def, c->atk, c->kind );
	else
		trap->Print( "contato: %d x %d resultado %d, distancia %.2f, giro %.0f e %.0f, lamina %.2f e %.2f, volta %d ms, antes %d ms, falsas %d, quadro %d ms, def %.0f/%.0f/%.0f/%.0f dobra %.0f rola %.0f, atk %.0f/%.0f/%.0f/%.0f dobra %.0f rola %.0f\n",
			c->def, c->atk, c->kind, gap, c->giveDef, c->giveAtk, c->td, c->ta, c->back, c->start - c->born, rcFalse, cg.frametime,
			c->most[0][0], c->most[0][1], c->most[0][2], c->most[0][3], rcFighter[c->def].flex, rcFighter[c->def].roll,
			c->most[1][0], c->most[1][1], c->most[1][2], c->most[1][3], rcFighter[c->atk].flex, rcFighter[c->atk].roll );
}

// depois de os jogadores serem desenhados, antes dos efeitos
void CG_RsContactFrame( void ) {
	int	i;

	for ( i = 0; i < rcSparks; i++ ) {
		rsSpark_t	*s = &rcSpark[i];
		rsContact_t	*c = ( s->atk >= 0 && s->atk < MAX_GENTITIES ) ? RcOf( s->atk ) : NULL;

		// lâmina contra lâmina sem resultado (guarda quebrada, sabre no ar): o som das lâminas também, nunca o
		// "saberblock" metálico que o JKA sorteava (pedido do Bruno)
		if ( s->atk >= 0 && s->atk < MAX_GENTITIES && ( !rcSounded[s->atk] || cg.time < rcSounded[s->atk] || cg.time - rcSounded[s->atk] > 200 ) ) {
			const sfxHandle_t sound = CG_RsBladeSound( RS_EV_NORMAL, s->atk, 0 );

			if ( sound ) {
				trap->S_StartSound( s->org, ENTITYNUM_WORLD, CHAN_AUTO, sound );
				rcSounded[s->atk] = cg.time;
			}
		}
		if ( c && c->ready && c->kind != RS_EV_NONE && cg.time - c->start <= c->hold ) {
			if ( !c->waiting && !c->sparked ) {	// os dois sabres avisam o mesmo choque: uma faísca só
				c->waiting = qtrue;
				c->fx = s->fx;
				c->flare = s->flare;
				VectorCopy( s->org, c->org );
				VectorCopy( s->dir, c->normal );
			}
			continue;
		}
		trap->FX_PlayEffectID( s->fx, s->org, s->dir, -1, -1, qfalse );
		if ( s->flare )
			RcFlare( s->org, 1.0f );
	}
	rcSparks = 0;

	for ( i = 0; i < RC_MAX; i++ ) {
		rsContact_t	*c = &rcList[i];
		const int	age = cg.time - c->start;

		if ( !c->used )
			continue;
		if ( c->kind == RS_EV_NONE ) {
			if ( cg.time - c->born < 0 || cg.time - c->born > 1500 )
				RcDrop( c );
			continue;
		}
		if ( c->ready && !c->sparked && age >= RC_IN )
			RcStrike( c );
		if ( c->kind == RS_EV_POOR && c->sparked && !c->dragged && age >= c->hold + 15 ) {	// a lâmina passa arrastando
			c->dragged = qtrue;
			trap->FX_PlayEffectID( rcFx[RS_EV_POOR], c->point, c->swing, -1, -1, qfalse );
		}
		if ( age < 0 || age > 1000 ) {	// o tempo voltou (demo), ou alguém saiu de vista
			RcDrop( c );
			continue;
		}
		if ( c->sparked && age < RC_IN + 120 ) {
			const float k = Com_Clamp( 0.0f, 1.0f, 1.0f - ( age - RC_IN ) / 120.0f ) * ( c->kind == RS_EV_PERFECT ? 1.0f : 0.7f );
			trap->R_AddLightToScene( c->point, 90.0f + 130.0f * k, k, 0.92f * k, 0.8f * k );
		}
		if ( rs_contactDebug.integer && rs_contactDebug.integer < 4 && !c->reported && age >= RC_IN + 15 ) {
			c->reported = qtrue;
			RcReport( c );
			if ( rs_contactDebug.integer == 2 || rs_contactDebug.integer == 3 )
				trap->SendConsoleCommand( va( "screenshot contato_%07d_%d\n", cg.time, c->kind ) );
		}
	}
}

/*
Só para testes (rs_contactDebug 2 a 4): a câmera fica de lado para os dois que
lutam, sempre à mesma distância, para comparar fotos e vídeos com e sem o contato.
*/
void CG_RsContactView( void ) {
	static vec3_t		at, look;
	static int			last, side = 1;
	const centity_t		*a = NULL, *b = NULL;
	vec3_t				mid, line, dir, up = { 0.0f, 0.0f, 1.0f }, want;
	trace_t				tr;
	float				f;
	int					i, k;

	if ( rs_contactDebug.integer < 2 || rs_contactDebug.integer == 7 || !cg.snap )
		return;
	for ( i = 0; i < MAX_CLIENTS; i++ ) {	// os dois primeiros com sabre na mão
		const centity_t *e = &cg_entities[i];

		if ( ( i != cg.predictedPlayerState.clientNum && !e->currentValid ) || !RcFit( e ) )
			continue;
		if ( !a )
			a = e;
		else if ( !b )
			b = e;
	}
	if ( !b )
		return;
	VectorAdd( a->lerpOrigin, b->lerpOrigin, mid );
	VectorScale( mid, 0.5f, mid );
	mid[2] += 12.0f;
	VectorSubtract( b->lerpOrigin, a->lerpOrigin, line );
	line[2] = 0.0f;
	k = (int)VectorNormalize( line );
	if ( k > 250 )
		return;
	CrossProduct( up, line, dir );
	for ( i = 0; i < 2; i++ ) {
		VectorMA( mid, side * ( 95.0f + k * 0.3f ), dir, want );
		want[2] += 10.0f;
		CG_Trace( &tr, mid, NULL, NULL, want, ENTITYNUM_NONE, CONTENTS_SOLID );
		if ( tr.fraction > 0.8f )
			break;
		side = -side;
	}
	f = ( cg.time - last < 0 || cg.time - last > 200 || Distance( at, tr.endpos ) > 150.0f ) ? 1.0f : 1.0f - expf( -( cg.time - last ) / 180.0f );
	last = cg.time;
	for ( i = 0; i < 3; i++ ) {
		at[i] += ( tr.endpos[i] - at[i] ) * f;
		look[i] += ( mid[i] - look[i] ) * f;
	}
	VectorCopy( at, cg.refdef.vieworg );
	VectorSubtract( look, at, line );
	vectoangles( line, cg.refdef.viewangles );
	AnglesToAxis( cg.refdef.viewangles, cg.refdef.viewaxis );
}

// quantos contatos estão em andamento
int CG_RsContactCount( void ) {
	int i, n = 0;

	for ( i = 0; i < RC_MAX; i++ )
		n += rcList[i].used ? 1 : 0;
	return n;
}

void CG_RsContactReset( void ) {
	memset( rcList, 0, sizeof( rcList ) );
	memset( rcFighter, 0, sizeof( rcFighter ) );
	rcSparks = 0;
	memset( rcSounded, 0, sizeof( rcSounded ) );
}
