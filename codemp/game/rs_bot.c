/*
===========================================================================
RESOLVE — bots e NPCs que usam o bloqueio por tempo (Fase 4)

Os bots do JKA nunca apertam o bloqueio: dependiam do automático, que o
Resolve desliga. Aqui eles "apertam" BUTTON_RS_BLOCK sozinhos, quadro a
quadro, com erro de propósito:

  1. A cada quadro, procura o inimigo mais perto (até rs_botReactRange)
     que começou um golpe na sua direção.
  2. Estima quando o golpe vai acertar: tabela por estilo de sabre, que
     o bot vai acertando com o que vê (média dos golpes que já levou).
  3. Sorteia quando apertar: o meio da janela do perfeito, adiantado pelo
     erro da dificuldade (média + variação). Erro maior = guarda segura
     há mais tempo quando o golpe chega = bloqueio normal em vez de perfeito.
  4. Aperta no quadro certo e solta logo depois do golpe.
  5. Com a postura alta (rs_botHighPosture), recua e para de atacar.
  6. Em 1 a cada rs_botEarlyChance golpes, ergue a guarda cedo e a segura
     por uns segundos, para o jogador ver e punir o bloqueio ruim.
  7. Depois de um perfeito, o Mestre (e às vezes o Cavaleiro) contra-ataca
     com o ataque rápido.

Dificuldade: rs_botSkill 1 (Aprendiz), 2 (Cavaleiro), 3 (Mestre) ou 0
(segue o nível do /addbot: 1-2 Aprendiz, 3 Cavaleiro, 4-5 Mestre; NPCs
pelo nível de Defesa de sabre).

Vale para bots (SVF_BOT) e NPCs com sabre. Chamado em ClientThink_real,
antes do movimento, só para eles.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "g_local.h"
#include "rs_main.h"

qboolean InFront( vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold );
float RS_BotSkillOf( int clientNum );	// ai_main.c
qboolean BG_SabersOff( playerState_t *ps );

#define RS_AI_RELEASE_AFTER	300		// ms segurando depois do golpe chegar
#define RS_AI_EARLY_HOLD		2600	// ms segurando no "cedo de propósito" (passa de 2 s: bloqueio ruim)
#define RS_AI_MIN_IMPACT		120		// golpe mais rápido que isso do início ao contato não existe
#define RS_AI_MAX_IMPACT		1500

typedef struct rsAIState_s {
	int		threat;				// inimigo que está golpeando (número da entidade, -1 nenhum)
	int		lastSwing;			// STAT_RS_SWING dele no quadro anterior (para achar golpe novo)
	int		pressAt;			// level.time de apertar (0 = nada marcado)
	int		releaseAt;			// level.time de soltar
	qboolean holding;
	int		retreatUntil;		// recuando por postura alta
	int		counterStage;		// ataque rápido depois do perfeito: 1 carrega, 2 solta
	int		counterUntil;
	int		swings;				// golpes vistos (para o "cedo de propósito")
	int		learned[SS_NUM_SABER_STYLES];	// ms do início do golpe ao contato, por estilo (0 = tabela)
} rsAIState_t;

static rsAIState_t rsAI[MAX_GENTITIES];

// ms do início do golpe (LS_S_*) até a lâmina chegar, por estilo: ponto de partida
static const int rsImpactTable[SS_NUM_SABER_STYLES] = {
	450,	// SS_NONE
	350,	// SS_FAST
	450,	// SS_MEDIUM
	600,	// SS_STRONG
	600,	// SS_DESANN
	350,	// SS_TAVION
	400,	// SS_DUAL
	400,	// SS_STAFF
};

void RS_AIReset( int entityNum ) {
	if ( entityNum < 0 || entityNum >= MAX_GENTITIES )
		return;
	memset( &rsAI[entityNum], 0, sizeof( rsAI[entityNum] ) );
	rsAI[entityNum].threat = -1;
}

static int RS_AISkill( gentity_t *ent ) {
	int s = rsParams.rs_botSkill;

	if ( s >= 1 && s <= 3 )
		return s;

	if ( ent->s.number < MAX_CLIENTS && ( ent->r.svFlags & SVF_BOT ) ) {
		float k = RS_BotSkillOf( ent->s.number );
		if ( k < 2.5f )
			return 1;
		if ( k < 3.5f )
			return 2;
		return 3;
	}

	// NPC: o nível de Defesa de sabre dele
	s = ent->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE];
	if ( s < 1 )
		return 1;
	if ( s > 3 )
		return 3;
	return s;
}

static void RS_AIError( int skill, int *mean, int *var ) {
	switch ( skill ) {
	case 1:		*mean = rsParams.rs_botErrMean1; *var = rsParams.rs_botErrVar1; break;
	case 3:		*mean = rsParams.rs_botErrMean3; *var = rsParams.rs_botErrVar3; break;
	default:	*mean = rsParams.rs_botErrMean2; *var = rsParams.rs_botErrVar2; break;
	}
	if ( *var < 0 )
		*var = 0;
}

static int RS_AIImpactMs( rsAIState_t *st, int style ) {
	if ( style < 0 || style >= SS_NUM_SABER_STYLES )
		style = SS_MEDIUM;
	return st->learned[style] > 0 ? st->learned[style] : rsImpactTable[style];
}

/*
O bot apanhou (ou defendeu) um golpe: guarda quanto tempo ele levou do
começo ao contato, para acertar a próxima estimativa (média móvel).
*/
void RS_AILearnImpact( gentity_t *defender, gentity_t *attacker ) {
	rsAIState_t	*st;
	int			swing, style, actual;

	if ( !defender || !attacker || !defender->client || !attacker->client )
		return;
	if ( defender->s.number >= MAX_GENTITIES )
		return;
	if ( defender->s.number < MAX_CLIENTS && !( defender->r.svFlags & SVF_BOT ) )
		return;	// humano não precisa

	swing = attacker->client->ps.stats[STAT_RS_SWING];
	if ( swing <= 0 )
		return;
	actual = swing - 1;
	if ( actual < RS_AI_MIN_IMPACT || actual > RS_AI_MAX_IMPACT )
		return;

	style = attacker->client->ps.fd.saberAnimLevel;
	if ( style < 0 || style >= SS_NUM_SABER_STYLES )
		return;

	st = &rsAI[defender->s.number];
	st->learned[style] = st->learned[style] > 0 ? ( st->learned[style] * 3 + actual ) / 4 : actual;
}

// O inimigo mais perto que está golpeando na minha direção.
static gentity_t *RS_AIFindThreat( gentity_t *ent ) {
	gentity_t	*best = NULL;
	float		bestDist = 0.0f, range = (float)rsParams.rs_botReactRange;
	int			i;

	if ( range <= 0.0f )
		return NULL;

	for ( i = 0; i < level.num_entities; i++ ) {
		gentity_t		*e = &g_entities[i];
		playerState_t	*eps;
		float			d;

		if ( e == ent || !e->inuse || !e->client || e->health <= 0 )
			continue;
		eps = &e->client->ps;
		if ( eps->weapon != WP_SABER || eps->saberInFlight || BG_SabersOff( eps ) )
			continue;
		if ( eps->stats[STAT_RS_SWING] <= 0 || !RS_InSwingMove( eps->saberMove ) )
			continue;
		if ( RS_IsSpecialMove( eps->saberMove ) && !rsParams.rs_specialsBlockable )
			continue;
		if ( OnSameTeam( ent, e ) )
			continue;
		d = Distance( eps->origin, ent->client->ps.origin );
		if ( d > range )
			continue;
		if ( !InFront( ent->client->ps.origin, eps->origin, eps->viewangles, 0.0f ) )
			continue;	// não está golpeando para o meu lado
		if ( !best || d < bestDist ) {
			best = e;
			bestDist = d;
		}
	}
	return best;
}

/*
RS_AIUserCmd

Ajusta o comando de um bot ou NPC antes do movimento: aperta e solta o
bloqueio, segura o ataque enquanto se defende, recua com a postura alta e
faz o contra-ataque rápido.
*/
void RS_AIUserCmd( gentity_t *ent, usercmd_t *ucmd ) {
	rsAIState_t		*st;
	playerState_t	*ps;
	gentity_t		*threat;
	int				now = level.time, skill;

	if ( !rsParams.rs_enable || !ent || !ent->client || !ucmd )
		return;
	if ( ent->s.number >= MAX_GENTITIES )
		return;

	st = &rsAI[ent->s.number];
	ps = &ent->client->ps;

	if ( ps->stats[STAT_HEALTH] <= 0 || ps->weapon != WP_SABER || BG_SabersOff( ps ) || ps->saberInFlight ) {
		st->holding = qfalse;
		st->pressAt = 0;
		st->counterStage = 0;
		st->threat = -1;
		return;
	}

	skill = RS_AISkill( ent );

	// --- 1 e 2: golpe novo de um inimigo? estima o contato e marca a hora de apertar
	threat = RS_AIFindThreat( ent );
	if ( threat ) {
		int swing = threat->client->ps.stats[STAT_RS_SWING];

		if ( threat->s.number != st->threat || swing < st->lastSwing ) {
			int impact = RS_AIImpactMs( st, threat->client->ps.fd.saberAnimLevel ) - ( swing - 1 );
			int mean, var, early, press;

			if ( impact < 0 )
				impact = 0;
			st->swings++;
			RS_AIError( skill, &mean, &var );
			early = rsParams.rs_botEarlyChance > 0 && Q_irand( 1, rsParams.rs_botEarlyChance ) == 1;

			if ( early ) {
				// 6: cedo de propósito: ergue já e segura por uns segundos
				press = now;
				if ( !st->holding )
					st->pressAt = press;
				st->releaseAt = now + RS_AI_EARLY_HOLD;
			}
			else {
				// 3: o meio da janela do perfeito, adiantado pelo erro
				int guardAtImpact = rsParams.rs_pbWindow / 2 + mean + Q_irand( -var, var );

				if ( guardAtImpact < 10 )
					guardAtImpact = 10;
				press = now + impact - guardAtImpact;
				if ( press < now )
					press = now;

				if ( st->holding ) {
					// já está na guarda: solta e aperta de novo só se der tempo sem cair no anti-spam
					if ( skill >= 2 && press - now >= rsParams.rs_pbMashLock + 20 ) {
						st->holding = qfalse;
						st->pressAt = press;
					}
					if ( st->releaseAt < now + impact + RS_AI_RELEASE_AFTER )
						st->releaseAt = now + impact + RS_AI_RELEASE_AFTER;
				}
				else {
					st->pressAt = press;
					st->releaseAt = now + impact + RS_AI_RELEASE_AFTER;
				}
			}

			if ( rs_debug.integer >= 2 )
				RS_DebugPrint( threat, ent, "^3RESOLVE^7 bot %s ^7(nivel %d) viu o golpe de %s^7: contato em ~%d ms, aperta em %d ms%s",
					RS_Name( ent ), skill, RS_Name( threat ), impact, press - now, early ? " (cedo de proposito)" : "" );
		}
		st->threat = threat->s.number;
		st->lastSwing = swing;
	}
	else {
		st->threat = -1;
		st->lastSwing = 0;
	}

	// --- 4: aperta e solta na hora marcada
	if ( st->pressAt && now >= st->pressAt ) {
		st->holding = qtrue;
		st->pressAt = 0;
	}
	if ( st->holding && now >= st->releaseAt )
		st->holding = qfalse;

	// --- 7: depois de um perfeito, contra-ataque rápido (Mestre sempre, Cavaleiro às vezes)
	if ( st->counterStage == 0 && st->holding && ent->client->rs.counterUntil > now
		&& rsParams.rs_quickAttack
		&& ( skill >= 3 || ( skill == 2 && Q_irand( 0, 1 ) ) ) )
	{
		st->counterStage = 1;
		st->counterUntil = ent->client->rs.counterUntil;
	}
	if ( st->counterStage == 1 ) {
		// carrega: bloqueio e ataque juntos
		ucmd->buttons |= BUTTON_RS_BLOCK | BUTTON_ATTACK;
		if ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_QUICKARMED )
			st->counterStage = 2;
		else if ( now > st->counterUntil )
			st->counterStage = 0;
		return;
	}
	if ( st->counterStage == 2 ) {
		// solta o bloqueio com o ataque seguro: o golpe sai
		ucmd->buttons &= ~BUTTON_RS_BLOCK;
		ucmd->buttons |= BUTTON_ATTACK;
		st->holding = qfalse;
		st->pressAt = 0;
		if ( ps->stats[STAT_RS_SWING] > 0 || now > st->counterUntil + 300 )
			st->counterStage = 0;
		return;
	}

	// --- 5: postura alta: recua e não ataca até baixar
	if ( rsParams.rs_botHighPosture > 0 && ps->stats[STAT_RS_POSTURE] >= rsParams.rs_botHighPosture )
		st->retreatUntil = now + 1500;
	if ( st->retreatUntil > now && !RS_PostureBroken( ps ) ) {
		if ( ucmd->forwardmove > -100 )
			ucmd->forwardmove = -100;
		ucmd->buttons &= ~BUTTON_ATTACK;
	}

	// botão: enquanto se defende (ou vai se defender), não ataca
	if ( st->holding ) {
		ucmd->buttons |= BUTTON_RS_BLOCK;
		ucmd->buttons &= ~BUTTON_ATTACK;
	}
	else {
		ucmd->buttons &= ~BUTTON_RS_BLOCK;
		if ( st->pressAt )
			ucmd->buttons &= ~BUTTON_ATTACK;	// segura o próprio golpe para conseguir defender
	}
}
