/*
===========================================================================
RESOLVE 1.1.0 — coldre: o sabre guardado à mostra

Com outra arma na mão, o cabo fica no corpo: um sabre do lado esquerdo do
cinto, dois sabres um de cada lado, bastão atravessado nas costas ou atrás
da cintura. Só desenho: não muda regra nenhuma.

A ideia veio do EternalJK do Jedi of Freedom (CG_DrawHolsteredSaber, de
lumaya e JoFKypdurron, GPLv2). O que muda aqui:

  - a posição sai do esqueleto (quadril, joelho, coluna e ombros), e não de
    números fixos: serve em personagens largos, finos, altos e baixos, e
    balança com a perna ao andar;
  - o cabo é virado pela marca da lâmina (*blade1), então qualquer cabo fica
    com a boca para cima, seja qual for o jeito que foi modelado;
  - cada cabo tem um modelo só, dividido por todos os jogadores que o usam e
    liberado no fim do mapa: nada para vazar (o JoF criava um por jogador);
  - na morte o cabo continua no cinto, no ragdoll e no corpo que fica no
    chão, e some se aquela parte do corpo for cortada.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"
#include "game/bg_saga.h"

typedef struct rsHolster_s {
	void		*g2;			// ghoul2 a que os ossos abaixo pertencem
	int			hipL, hipR, kneeL, kneeR, spine, chest, armL, armR, back;
	qboolean	worn;			// estava com o sabre guardado no último quadro vivo
	qboolean	wornDead;		// o mesmo, na última morte (o corpo no chão é criado depois de renascer)
	int			owner;			// corpo no chão: de quem é
} rsHolster_t;

static rsHolster_t rsHolster[MAX_GENTITIES];

/*
Modelos dos cabos. Os que o cgame já carrega (ghoul2Weapons) não servem: são
marcados como presos à mão, e o motor não os desenha sozinhos.
*/
#define RS_MAXHILTS	64

typedef struct rsHilt_s {
	char		model[MAX_QPATH];
	qhandle_t	skin;
	void		*g2;
} rsHilt_t;

static rsHilt_t	rsHilts[RS_MAXHILTS];
static int		rsNumHilts;

static void *RsHiltModel( const saberInfo_t *saber ) {
	rsHilt_t	*h;
	int			i;

	if ( !saber->model[0] )
		return NULL;
	for ( i = 0; i < rsNumHilts; i++ ) {
		if ( rsHilts[i].skin == saber->skin && !Q_stricmp( rsHilts[i].model, saber->model ) )
			return rsHilts[i].g2;
	}
	if ( rsNumHilts >= RS_MAXHILTS )
		return NULL;	// cabos demais no mesmo mapa: os que sobram ficam sem coldre

	h = &rsHilts[rsNumHilts++];
	memset( h, 0, sizeof( *h ) );
	Q_strncpyz( h->model, saber->model, sizeof( h->model ) );
	h->skin = saber->skin;
	trap->G2API_InitGhoul2Model( &h->g2, h->model, 0, h->skin, 0, 0, 0 );
	if ( h->g2 && !trap->G2_HaveWeGhoul2Models( h->g2 ) )
		h->g2 = NULL;
	if ( h->g2 && h->skin )
		trap->G2API_SetSkin( h->g2, 0, h->skin, h->skin );
	return h->g2;
}

void CG_RsHolsterShutdown( void ) {
	int i;

	for ( i = 0; i < rsNumHilts; i++ ) {
		if ( rsHilts[i].g2 && trap->G2_HaveWeGhoul2Models( rsHilts[i].g2 ) )
			trap->G2API_CleanGhoul2Models( &rsHilts[i].g2 );
	}
	rsNumHilts = 0;
	memset( rsHolster, 0, sizeof( rsHolster ) );
}

typedef struct rsPose_s {
	void	*g2;
	vec3_t	angles, origin, scale;
} rsPose_t;

static qboolean RsBone( const rsPose_t *p, int bolt, vec3_t out ) {
	mdxaBone_t m;
	vec3_t scale;

	if ( bolt < 0 )
		return qfalse;
	VectorCopy( p->scale, scale );
	if ( !trap->G2API_GetBoltMatrix( p->g2, 0, bolt, &m, p->angles, p->origin, cg.time, cgs.gameModels, scale ) )
		return qfalse;
	BG_GiveMeVectorFromMatrix( &m, ORIGIN, out );
	return qtrue;
}

static void RsFindBones( rsHolster_t *h, void *g2 ) {
	h->g2 = g2;
	h->hipL = trap->G2API_AddBolt( g2, 0, "lfemurYZ" );
	h->hipR = trap->G2API_AddBolt( g2, 0, "rfemurYZ" );
	h->kneeL = trap->G2API_AddBolt( g2, 0, "ltibia" );
	h->kneeR = trap->G2API_AddBolt( g2, 0, "rtibia" );
	h->spine = trap->G2API_AddBolt( g2, 0, "lower_lumbar" );
	h->chest = trap->G2API_AddBolt( g2, 0, "thoracic" );
	h->armL = trap->G2API_AddBolt( g2, 0, "lhumerus" );
	h->armR = trap->G2API_AddBolt( g2, 0, "rhumerus" );
	h->back = trap->G2API_AddBolt( g2, 0, "*back" );
}

/*
Desenha um cabo: "at" é o ponto do corpo, "up" para onde a boca da lâmina
aponta, "out" o lado de fora do corpo. "hang" é quanto do cabo fica acima do
ponto (0 = o ponto é o meio do cabo).
*/
static void RsDrawHilt( clientInfo_t *ci, int num, const vec3_t at, const vec3_t up, const vec3_t out, float hang, float scale, const refEntity_t *parent ) {
	void		*g2 = RsHiltModel( &ci->saber[num] );
	refEntity_t	re;
	mdxaBone_t	m;
	vec3_t		model[3], world[3], mouth, tail, mid, one = { 1.0f, 1.0f, 1.0f };
	int			i, k, bolt;

	if ( !g2 )
		return;

	// no modelo: boca da lâmina, direção dela e um segundo eixo
	VectorSet( mouth, 0.0f, 0.0f, 5.0f );
	VectorSet( model[0], 0.0f, 0.0f, 1.0f );
	VectorSet( model[1], 1.0f, 0.0f, 0.0f );
	bolt = trap->G2API_AddBolt( g2, 0, "*blade1" );
	if ( bolt < 0 )
		bolt = trap->G2API_AddBolt( g2, 0, "*flash" );	// cabos no formato antigo
	if ( bolt >= 0 && trap->G2API_GetBoltMatrix( g2, 0, bolt, &m, vec3_origin, vec3_origin, cg.time, cgs.gameModels, one ) ) {
		BG_GiveMeVectorFromMatrix( &m, ORIGIN, mouth );
		BG_GiveMeVectorFromMatrix( &m, NEGATIVE_Y, model[0] );
		BG_GiveMeVectorFromMatrix( &m, POSITIVE_X, model[1] );
	}
	VectorNormalize( model[0] );
	VectorMA( model[1], -DotProduct( model[1], model[0] ), model[0], model[1] );
	VectorNormalize( model[1] );
	CrossProduct( model[0], model[1], model[2] );

	// meio do cabo: entre as duas bocas do bastão, ou logo abaixo da única
	VectorMA( mouth, -5.0f, model[0], mid );
	if ( ci->saber[num].numBlades > 1 && ( bolt = trap->G2API_AddBolt( g2, 0, "*blade2" ) ) >= 0
		&& trap->G2API_GetBoltMatrix( g2, 0, bolt, &m, vec3_origin, vec3_origin, cg.time, cgs.gameModels, one ) ) {
		BG_GiveMeVectorFromMatrix( &m, ORIGIN, tail );
		VectorAdd( mouth, tail, mid );
		VectorScale( mid, 0.5f, mid );
	}
	if ( hang > 0.0f )
		VectorMA( mouth, -hang, model[0], mid );

	// no mundo
	VectorCopy( up, world[0] );
	VectorNormalize( world[0] );
	VectorMA( out, -DotProduct( out, world[0] ), world[0], world[1] );
	if ( VectorNormalize( world[1] ) < 0.01f )
		return;
	CrossProduct( world[0], world[1], world[2] );

	memset( &re, 0, sizeof( re ) );
	for ( i = 0; i < 3; i++ )
		for ( k = 0; k < 3; k++ )
			re.axis[i][k] = model[0][i] * world[0][k] + model[1][i] * world[1][k] + model[2][i] * world[2][k];
	for ( k = 0; k < 3; k++ )
		re.origin[k] = at[k] - scale * ( mid[0] * re.axis[0][k] + mid[1] * re.axis[1][k] + mid[2] * re.axis[2][k] );

	re.reType = RT_MODEL;
	re.ghoul2 = g2;
	re.radius = 30.0f;
	re.renderfx = parent->renderfx;
	re.customShader = parent->customShader;
	memcpy( re.shaderRGBA, parent->shaderRGBA, sizeof( re.shaderRGBA ) );
	VectorCopy( parent->lightingOrigin, re.lightingOrigin );
	if ( scale != 1.0f ) {
		VectorSet( re.modelScale, scale, scale, scale );
		ScaleModelAxis( &re );
		VectorClear( re.modelScale );	// só pelos eixos: o modelo é dividido, e a escala do Ghoul2 valeria para todos
	}
	trap->R_AddRefEntityToScene( &re );
}

static qboolean RsPartOn( void *g2, const char *surface ) {
	return ( trap->G2API_GetSurfaceRenderStatus( g2, 0, surface ) & 0x2 ) ? qfalse : qtrue;	// G2SURFACEFLAG_OFF
}

static void RsWear( rsHolster_t *h, const rsPose_t *p, clientInfo_t *ci, const refEntity_t *parent ) {
	vec3_t		hip[2], knee[2], spine, side, up, fwd, mid, at, dir, out;
	float		width, scale = p->scale[0] ? p->scale[0] : 1.0f;
	qboolean	two = ci->saber[1].model[0] ? qtrue : qfalse;
	qboolean	staff = ( !two && ( ci->saber[0].type == SABER_STAFF || ( ci->saber[0].numBlades > 1 && ( ci->saber[0].saberFlags & SFL_TWO_HANDED ) ) ) ) ? qtrue : qfalse;
	int			i;

	if ( h->g2 != p->g2 )
		RsFindBones( h, p->g2 );

	// 0 = direita, 1 = esquerda
	if ( !RsBone( p, h->hipR, hip[0] ) || !RsBone( p, h->hipL, hip[1] ) || !RsBone( p, h->spine, spine ) )
		return;	// não é um esqueleto humano

	if ( staff && !rs_holsterStaff.integer ) {
		vec3_t	chest, arm[2], back;

		if ( !RsPartOn( p->g2, "torso" ) )
			return;
		if ( RsBone( p, h->chest, chest ) && RsBone( p, h->armR, arm[0] ) && RsBone( p, h->armL, arm[1] ) ) {
			VectorSubtract( arm[1], arm[0], side );
			width = VectorNormalize( side );
			VectorSubtract( chest, spine, up );
			VectorMA( up, -DotProduct( up, side ), side, up );
			VectorNormalize( up );
			CrossProduct( side, up, fwd );
			// rente às costas: a marca *back do modelo diz onde a roupa termina
			VectorMA( chest, -0.22f * width, fwd, at );
			if ( RsBone( p, h->back, back ) ) {
				float d;
				VectorSubtract( back, chest, dir );
				d = -DotProduct( dir, fwd );
				if ( d > 0.0f && d < width )
					VectorMA( chest, -d - 1.2f * scale, fwd, at );
			}
			// na diagonal, com a ponta de cima no ombro direito, à mão para sacar
			VectorScale( up, 0.80f, dir );
			VectorMA( dir, -0.60f, side, dir );
			VectorScale( fwd, -1.0f, out );
			RsDrawHilt( ci, 0, at, dir, out, 0.0f, scale, parent );
			return;
		}
	}

	if ( !RsPartOn( p->g2, "hips" ) )
		return;

	VectorSubtract( hip[1], hip[0], side );
	width = VectorNormalize( side );
	VectorAdd( hip[0], hip[1], mid );
	VectorScale( mid, 0.5f, mid );
	VectorSubtract( spine, mid, up );
	VectorMA( up, -DotProduct( up, side ), side, up );
	if ( width < 0.5f || VectorNormalize( up ) < 0.01f )
		return;
	CrossProduct( side, up, fwd );

	if ( staff ) {	// atravessado atrás da cintura
		VectorMA( mid, 0.55f * width, up, at );
		VectorMA( at, -0.62f * width, fwd, at );
		VectorMA( side, 0.18f, up, dir );
		VectorScale( fwd, -1.0f, out );
		RsDrawHilt( ci, 0, at, dir, out, 0.0f, scale, parent );
		return;
	}

	for ( i = 0; i < 2; i++ ) {
		// um sabre: à esquerda; dois: o da mão direita à direita, o outro à esquerda
		int saber = two ? i : ( i == 1 ? 0 : -1 );
		if ( saber < 0 )
			continue;
		VectorScale( side, i ? 1.0f : -1.0f, out );
		VectorMA( hip[i], 0.40f * width, out, at );
		VectorMA( at, 0.50f * width, up, at );
		VectorMA( at, 0.10f * width, fwd, at );
		// pendurado no cinto: cai com o quadril e balança um pouco com a coxa
		VectorScale( up, 1.0f, dir );
		if ( RsBone( p, i ? h->kneeL : h->kneeR, knee[i] ) ) {
			vec3_t thigh;
			VectorSubtract( hip[i], knee[i], thigh );
			if ( VectorNormalize( thigh ) > 0.01f )
				VectorMA( dir, 0.6f, thigh, dir );
		}
		VectorMA( dir, -0.12f, out, dir );		// a ponta de baixo abre um pouco, para não entrar na perna
		RsDrawHilt( ci, saber, at, dir, out, 2.0f, scale, parent );
	}
}

// Está vivo, com outra arma, e tem sabre?
static qboolean RsHolstered( const centity_t *cent, const clientInfo_t *ci ) {
	const entityState_t *s = &cent->currentState;

	if ( s->weapon == WP_SABER || s->weapon <= WP_NONE || s->weapon >= WP_NUM_WEAPONS )
		return qfalse;
	if ( s->saberInFlight || s->m_iVehicleNum || !ci->saber[0].model[0] )
		return qfalse;
	if ( s->eType == ET_NPC ) {
		switch ( s->NPC_class ) {
		case CLASS_JEDI: case CLASS_KYLE: case CLASS_LUKE: case CLASS_DESANN: case CLASS_TAVION: case CLASS_REBORN: case CLASS_SHADOWTROOPER:
			return qtrue;
		default:
			return qfalse;
		}
	}
	if ( s->number == cg.predictedPlayerState.clientNum )
		return ( cg.predictedPlayerState.stats[STAT_WEAPONS] & ( 1 << WP_SABER ) ) ? qtrue : qfalse;
	if ( cgs.gametype == GT_JEDIMASTER )
		return s->isJediMaster ? qtrue : qfalse;	// só ele tem sabre
	if ( cgs.gametype == GT_SIEGE )
		return ( ci->siegeIndex >= 0 && ( bgSiegeClasses[ci->siegeIndex].weapons & ( 1 << WP_SABER ) ) ) ? qtrue : qfalse;
	return qtrue;
}

// Jogador ou NPC, depois de desenhar o corpo
void CG_RsHolster( centity_t *cent, clientInfo_t *ci, const refEntity_t *body ) {
	rsHolster_t	*h = &rsHolster[cent->currentState.number];
	rsPose_t	p;

	if ( !( cent->currentState.eFlags & EF_DEAD ) )
		h->worn = RsHolstered( cent, ci );
	else
		h->wornDead = h->worn;	// morto fica como estava: a arma da mão vai a zero na morte
	if ( !rs_holster.integer || !h->worn || !cent->ghoul2 || ( body->renderfx & RF_THIRD_PERSON ) )
		return;

	p.g2 = cent->ghoul2;
	VectorCopy( cent->turAngles, p.angles );
	VectorCopy( cent->lerpOrigin, p.origin );
	VectorCopy( cent->modelScale, p.scale );
	RsWear( h, &p, ci, body );
}

// O corpo que fica no chão herda o coldre de quem morreu (CG_BodyQueueCopy)
void CG_RsHolsterBody( centity_t *body, int clientNum ) {
	rsHolster_t *h = &rsHolster[body - cg_entities];	// currentState.number ainda não chegou no primeiro uso

	memset( h, 0, sizeof( *h ) );
	h->owner = clientNum;
	h->worn = ( clientNum >= 0 && clientNum < MAX_CLIENTS ) ? rsHolster[clientNum].wornDead : qfalse;
}

void CG_RsHolsterBodyDraw( centity_t *body, const refEntity_t *ent ) {
	rsHolster_t	*h = &rsHolster[body->currentState.number];
	rsPose_t	p;

	if ( !rs_holster.integer || !h->worn || !body->ghoul2 || h->owner < 0 || h->owner >= MAX_CLIENTS || !cgs.clientinfo[h->owner].infoValid )
		return;

	p.g2 = body->ghoul2;
	VectorCopy( body->lerpAngles, p.angles );
	VectorCopy( body->lerpOrigin, p.origin );
	VectorCopy( body->modelScale, p.scale );
	RsWear( h, &p, &cgs.clientinfo[h->owner], ent );
}
