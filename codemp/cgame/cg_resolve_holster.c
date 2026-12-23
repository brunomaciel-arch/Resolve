/*
===========================================================================
RESOLVE 1.1.0 — coldre: o sabre guardado à mostra

O cabo fica no corpo: um sabre do lado esquerdo do cinto, dois sabres um de
cada lado, bastão atravessado nas costas ou atrás da cintura. Três jeitos:

  1. com outra arma na mão;
  2. sozinho, com a lâmina apagada há rs_holsterAuto segundos. Só desenho: a
     arma continua sendo o sabre, e atacar ou acender responde como sempre;
  3. segurando a tecla do sabre (rs_holsterHold): guarda de verdade. A arma
     vira "mãos vazias" (WP_MELEE, regra rs_fists no pmove): socos no ataque;
     tocar a tecla ou bloquear saca o sabre já aceso.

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

extern qboolean BG_InSlopeAnim( int anim );	// bg_panimate.c

typedef struct rsHolster_s {
	void		*g2;			// ghoul2 a que os ossos abaixo pertencem
	int			hipL, hipR, kneeL, kneeR, spine, chest, armL, armR, back;
	qboolean	worn;			// estava com o sabre guardado no último quadro vivo
	qboolean	wornDead;		// o mesmo, na última morte (o corpo no chão é criado depois de renascer)
	int			owner;			// corpo no chão: de quem é
	// guardar sozinho (rs_holsterAuto)
	int			seenTime;		// último quadro em que apareceu
	int			offTime;		// quando a lâmina apagou (0 = acesa ou com outra arma)
	int			gestureTime;	// quando o braço começou a guardar (0 = não começou)
	qboolean	stowed;			// o cabo saiu da mão, ainda com o sabre escolhido
	qboolean	bladeOff;		// no último quadro o sabre estava na mão e apagado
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

static qboolean RsIsJediNPC( const entityState_t *s ) {
	switch ( s->NPC_class ) {
	case CLASS_JEDI: case CLASS_KYLE: case CLASS_LUKE: case CLASS_DESANN: case CLASS_TAVION: case CLASS_REBORN: case CLASS_SHADOWTROOPER:
		return qtrue;
	default:
		return qfalse;
	}
}

// Está vivo, com o sabre fora da mão, e tem sabre?
static qboolean RsHolstered( const centity_t *cent, const clientInfo_t *ci ) {
	const entityState_t *s = &cent->currentState;

	if ( s->weapon == WP_SABER )
		return rsHolster[s->number].stowed;
	if ( s->weapon <= WP_NONE || s->weapon >= WP_NUM_WEAPONS )
		return qfalse;
	if ( s->saberInFlight || s->m_iVehicleNum || !ci->saber[0].model[0] )
		return qfalse;
	if ( s->eType == ET_NPC ) {
		return RsIsJediNPC( s );
	}
	if ( s->number == cg.predictedPlayerState.clientNum )
		return ( cg.predictedPlayerState.stats[STAT_WEAPONS] & ( 1 << WP_SABER ) ) ? qtrue : qfalse;
	if ( cgs.gametype == GT_JEDIMASTER )
		return s->isJediMaster ? qtrue : qfalse;	// só ele tem sabre
	if ( cgs.gametype == GT_SIEGE )
		return ( ci->siegeIndex >= 0 && ( bgSiegeClasses[ci->siegeIndex].weapons & ( 1 << WP_SABER ) ) ) ? qtrue : qfalse;
	return qtrue;
}

/*
===========================================================================
Guardar sozinho (rs_holsterAuto)

Lâmina apagada, parado ou andando sem fazer nada com os braços: depois de
rs_holsterAuto segundos o braço faz o gesto de guardar (o mesmo da troca de
arma) e o cabo passa da mão para o coldre. É desenho deste cliente: nada
muda no servidor, então vale também para os outros jogadores e em qualquer
servidor. Quando a lâmina acende, o cabo está na mão no mesmo quadro.
===========================================================================
*/

#define RS_STOW_GESTURE	200		// TORSO_DROPWEAP1: 4 quadros a 20 por segundo

static qboolean RsBladeOff( const entityState_t *s ) {
	return ( s->weapon == WP_SABER && s->saberHolstered == 2 && !s->saberInFlight && s->saberEntityNum
		&& !s->m_iVehicleNum && !( s->eFlags & EF_DEAD ) ) ? qtrue : qfalse;
}

// Um passo da contagem. Separada do desenho para poder ser testada.
static void RsStowThink( rsHolster_t *h, const entityState_t *s ) {
	const qboolean	first = ( h->seenTime <= 0 || cg.time < h->seenTime || cg.time - h->seenTime > 1000 ) ? qtrue : qfalse;
	const int		wait = (int)( rs_holsterAuto.value * 1000.0f );
	const qboolean	allowed = ( rs_holster.integer && rs_holsterAuto.value > 0.0f && RsBladeOff( s )
		&& ( s->eType != ET_NPC || RsIsJediNPC( s ) ) ) ? qtrue : qfalse;

	h->seenTime = cg.time;
	if ( !allowed ) {
		h->offTime = h->gestureTime = 0;
		h->stowed = qfalse;
		return;
	}
	if ( h->stowed )
		return;
	if ( first ) {	// já estava apagada quando apareceu: não faz o gesto na sua frente
		h->offTime = h->gestureTime = cg.time;
		h->stowed = qtrue;
		return;
	}
	if ( !h->offTime || cg.time < h->offTime )
		h->offTime = cg.time;
	if ( s->torsoAnim != s->legsAnim && !BG_InSlopeAnim( s->legsAnim ) ) {	// braço ocupado (Força, gesto, provocação)
		h->gestureTime = 0;
		return;
	}
	if ( !h->gestureTime ) {
		if ( cg.time - h->offTime >= wait - RS_STOW_GESTURE )
			h->gestureTime = cg.time;
	}
	else if ( cg.time - h->gestureTime >= RS_STOW_GESTURE )
		h->stowed = qtrue;
}

// Antes de montar o corpo: qtrue = o cabo não fica na mão neste quadro
qboolean CG_RsHolsterHand( centity_t *cent, clientInfo_t *ci ) {
	rsHolster_t		*h = &rsHolster[cent->currentState.number];
	const qboolean	was = h->stowed;
	int				i;

	if ( cent->currentState.eFlags & EF_DEAD ) {	// morto fica como estava
		if ( !was )
			return qfalse;
	}
	else {
		RsStowThink( h, &cent->currentState );
		h->bladeOff = RsBladeOff( &cent->currentState );
	}
	if ( !cent->ghoul2 )
		return qfalse;

	if ( h->stowed ) {
		for ( i = MAX_SABERS; i >= 1; i-- ) {
			if ( trap->G2API_HasGhoul2ModelOnIndex( &cent->ghoul2, i ) )
				trap->G2API_RemoveGhoul2Model( &cent->ghoul2, i );
		}
		// conta como já entregue, senão o jogo devolve o cabo à mão a cada quadro
		cent->ghoul2weapon = CG_G2WeaponInstance( cent, WP_SABER );
		cent->weapon = WP_SABER;
		return qtrue;
	}
	if ( was && cent->currentState.weapon == WP_SABER && !cent->currentState.saberInFlight ) {	// volta à mão, sem o som de sacar
		CG_CopyG2WeaponInstance( cent, WP_SABER, cent->ghoul2 );
		cent->ghoul2weapon = CG_G2WeaponInstance( cent, WP_SABER );
		cent->weapon = WP_SABER;
	}
	return qfalse;
}

// Animação do tronco: o gesto de guardar por cima da pose parada ou da corrida
int CG_RsHolsterTorso( const centity_t *cent ) {
	const rsHolster_t *h = &rsHolster[cent->currentState.number];

	if ( h->gestureTime && !h->stowed && !( cent->currentState.eFlags & EF_DEAD ) )
		return TORSO_DROPWEAP1;
	return cent->currentState.torsoAnim;
}

// Trocar de arma com a lâmina já apagada não toca o som de apagar de novo
qboolean CG_RsBladeWasOff( const centity_t *cent ) {
	return rsHolster[cent->currentState.number].bladeOff;
}

/*
===========================================================================
Tecla do sabre ("weapon 1"): toque ou segurar (rs_holsterHold)

A finta vem antes de tudo: quem chama já tentou CG_RsTryFeint, e um aperto
que virou finta nunca chega aqui. Fora de golpe:

  lâmina acesa   apaga no aperto, na hora, como sempre; se a tecla continuar
                 segura, o cabo vai para o coldre
  lâmina apagada acende ao soltar (um toque), ou guarda se ficar segura

Atacar ou bloquear durante a espera cancela o guardar. O comando chega sem
aviso de "soltou", então a tecla é procurada no motor; se não for achada
(duas teclas para o mesmo comando, script), a tecla só liga e apaga.
===========================================================================
*/

typedef struct rsSaberKey_s {
	int			key;		// tecla que está segura (0 = nenhuma)
	qboolean	armed;		// este aperto ainda pode guardar
	qboolean	light;		// soltar acende a lâmina
	int			pressTime;
	int			askTime;	// pedido de mãos vazias esperando o servidor
	int			lastKey;	// última tecla solta, e quando
	int			upTime;
} rsSaberKey_t;

#define RS_KEY_BOUNCE	60	// ms: no Linux a repetição do teclado às vezes chega como "soltou e apertou"

static rsSaberKey_t rsSaberKey;

// Pode guardar de verdade agora? (as mesmas condições do RS_FistsCmd, no pmove)
static qboolean RsCanStow( void ) {
	const playerState_t *ps = &cg.predictedPlayerState;

	return ( cg.snap && !( cg.snap->ps.pm_flags & PMF_FOLLOW ) && rsParams.rs_enable && rsParams.rs_fists
		&& cgs.gametype != GT_SIEGE && cgs.gametype != GT_JEDIMASTER
		&& ps->weapon == WP_SABER && ps->stats[STAT_HEALTH] > 0 && !ps->saberInFlight && ps->saberEntityNum
		&& !ps->duelInProgress && !ps->m_iVehicleNum && ps->saberLockTime <= cg.time ) ? qtrue : qfalse;
}

static void RsStowNow( void ) {
	cg.weaponSelect = WP_MELEE;
	rsSaberKey.askTime = cg.time;
}

static qboolean RsFistsOut( void ) {
	return ( cg.snap && !( cg.snap->ps.pm_flags & PMF_FOLLOW ) && cgs.gametype != GT_SIEGE
		&& ( cg.snap->ps.weapon == WP_MELEE || cg.weaponSelect == WP_MELEE )
		&& ( cg.snap->ps.stats[STAT_WEAPONS] & ( 1 << WP_SABER ) ) ) ? qtrue : qfalse;
}

// Com o sabre guardado: volta à mão, já aceso
void CG_RsStowDraw( void ) {
	if ( !RsFistsOut() )
		return;
	cg.weaponSelect = WP_SABER;
	rsSaberKey.askTime = 0;
}

// /rs_stow: guarda e saca, para quem quer uma tecla só para isso
void CG_RsStow_f( void ) {
	if ( RsFistsOut() )
		CG_RsStowDraw();
	else if ( RsCanStow() )
		RsStowNow();
}

// Chamado em todo "weapon 1". qtrue = é a repetição do teclado, ignorar.
qboolean CG_RsSaberKeyHeld( void ) {
	int	key, lastKey = rsSaberKey.lastKey, upTime = rsSaberKey.upTime;

	if ( rs_holsterHold.integer <= 0 )
		return qfalse;
	if ( rsSaberKey.key )	// CG_RsSaberKeyFrame zera quando a tecla sobe
		return qtrue;

	memset( &rsSaberKey, 0, sizeof( rsSaberKey ) );
	key = trap->Key_GetKey( "weapon 1" );
	if ( key <= 0 || !trap->Key_IsDown( key ) )
		key = trap->Key_GetKey( "weaponclean 1" );
	if ( key > 0 && trap->Key_IsDown( key ) )
		rsSaberKey.key = key;
	return ( rsSaberKey.key && key == lastKey && cg.time >= upTime && cg.time - upTime < RS_KEY_BOUNCE ) ? qtrue : qfalse;
}

// Aperto fora de golpe, com o sabre na mão
void CG_RsSaberKey( void ) {
	const qboolean lit = ( cg.predictedPlayerState.saberHolstered != 2 ) ? qtrue : qfalse;

	if ( rsSaberKey.key && RsCanStow() ) {
		rsSaberKey.armed = qtrue;
		rsSaberKey.light = !lit;
		rsSaberKey.pressTime = cg.time;
		if ( !lit )
			return;
	}
	trap->SendConsoleCommand( "sv_saberswitch\n" );
}

// Todo quadro, antes de o motor receber a arma escolhida
void CG_RsSaberKeyFrame( void ) {
	rsSaberKey_t	*k = &rsSaberKey;
	usercmd_t		cmd;

	// o servidor não aceitou (duelo, trava de sabres...): esquece o pedido, para não guardar mais tarde de surpresa
	if ( k->askTime && ( cg.weaponSelect != WP_MELEE || cg.predictedPlayerState.weapon == WP_MELEE ) )
		k->askTime = 0;
	else if ( k->askTime && ( cg.time < k->askTime || cg.time - k->askTime > 1500 ) ) {
		k->askTime = 0;
		if ( cg.predictedPlayerState.weapon == WP_SABER )
			cg.weaponSelect = WP_SABER;
	}

	if ( !k->key )
		return;
	if ( !trap->Key_IsDown( k->key ) ) {
		if ( k->armed && k->light && RsCanStow() && !trap->Key_GetCatcher() )
			trap->SendConsoleCommand( "sv_saberswitch\n" );
		k->lastKey = k->key;
		k->upTime = cg.time;
		k->key = 0;
		k->armed = qfalse;
		return;
	}
	if ( !k->armed )
		return;

	memset( &cmd, 0, sizeof( cmd ) );
	trap->GetUserCmd( trap->GetCurrentCmdNumber(), &cmd );
	if ( !RsCanStow() || trap->Key_GetCatcher() || cg.weaponSelect != WP_SABER || cg.time < k->pressTime
		|| ( cmd.buttons & ( BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_RS_BLOCK ) ) ) {
		k->armed = qfalse;
		return;
	}
	if ( cg.time - k->pressTime >= rs_holsterHold.integer ) {
		k->armed = qfalse;
		RsStowNow();
	}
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
