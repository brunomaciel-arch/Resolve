/*
===========================================================================
RESOLVE — bots e NPCs no combate do Resolve (Fase 4; refeito na 1.0.3)

Os bots do JKA nunca apertam o bloqueio: dependiam do automático, que o
Resolve desliga. Aqui eles "apertam" BUTTON_RS_BLOCK sozinhos, quadro a
quadro, com erro de propósito, e (só os bots) lutam como duelistas.

DEFESA (bots e NPCs)
  1. A cada quadro, procura o inimigo mais perto (até rs_botReactRange)
     que começou um golpe na sua direção.
  2. Estima quando o golpe vai acertar: tabela por estilo de sabre e por
     tipo de golpe (com a preparação inteira, ou encadeado/ataque rápido,
     que chega bem antes). O bot vai acertando a tabela com o que vê, tanto
     nos golpes que defende quanto nos que levam.
  3. Sorteia quando apertar: o meio da janela do perfeito, adiantado pelo
     erro da dificuldade (média + variação).
  4. Aperta no quadro certo e solta logo depois do golpe. Se o bot estiver
     golpeando, finta o próprio golpe para defender (Cavaleiro às vezes,
     Mestre quase sempre); senão segura o bloqueio durante o golpe
     (swingblock, rs_swingBlock): a guarda sobe sozinha quando o golpe
     acaba. No ar o swingblock não vale: espera o golpe acabar e aperta.
     O Mestre e o Grão-Mestre não fintam quando o golpe deles chega antes.
  5. Com a postura alta (rs_botHighPosture), recua e para de atacar.
  6. Às vezes ergue a guarda cedo de propósito e a segura uns segundos,
     para o jogador punir o bloqueio ruim: Aprendiz em 1 a cada
     rs_botEarlyChance golpes, Cavaleiro em 1 a cada 2x, Mestre 3x;
     o Grão-Mestre nunca.
  7. Depois de um perfeito, o Mestre (e às vezes o Cavaleiro) contra-ataca
     com o ataque rápido.
  8. Se o golpe que vinha some antes de chegar (finta), o Mestre e o
     Grão-Mestre muitas vezes percebem e não erguem a guarda à toa.

TIROS (bots e NPCs com sabre, rs_botShots; 1.3.0)
  Vê o tiro que vem na sua direção e decide, um por um: guarda, perfeito,
  desvio ou nada. Cada nível cuida da Postura de um jeito:
  - Aprendiz: demora a reagir, ergue a guarda e a esquece erguida. Vai para
    o vermelho e deixa a Postura quebrar.
  - Cavaleiro: para de defender com a Postura em 75%, e renova a guarda
    só depois de ver o vermelho.
  - Mestre: renova a guarda antes do vermelho, num intervalo entre tiros;
    para em 60% e passa a desviar. Tenta o perfeito em tiros espaçados.
  - Grão-Mestre: o mesmo, melhor; para em 50%.
  Quem parou só volta a defender depois de a Postura baixar. Do Cavaleiro em
  diante ninguém defende o tiro que quebraria a Postura, e quem já alcança o
  atirador ataca em vez de se defender. Golpe de sabre tem prioridade.

DUELO (só bots, com rs_botDuel; NPCs têm a IA de Jedi deles)
  - Distância: fica fora do alcance (rs_botSpacing), circulando, andando
    devagar perto do adversário (guarda pesada) a partir do Cavaleiro.
    Só entra no alcance para atacar e sai depois da investida.
  - Ataque pensado: investe numa abertura (postura quebrada, abertura de
    especial, golpe que acabou de passar, guarda segurada há tempo demais,
    anti-spam do adversário, postura dele alta) ou depois de um tempo de
    espera. Não golpeia de longe.
  - Swingblock no último golpe da investida (Cavaleiro às vezes, Mestre e
    Grão-Mestre quase sempre): volta para a guarda assim que o golpe acaba.
  - Finta de leitura: se o adversário ergue a guarda a tempo de um
    perfeito contra o golpe do bot, o bot cancela o golpe e espera a
    guarda dele envelhecer.
  - Sai da frente dos especiais imbloqueáveis e recua às vezes quando o
    golpe vem, para ele passar no vazio e punir.
  - Não arremessa o sabre de perto.
  - 1.3.2: varia a direção dos golpes (repetir pressiona menos), conta o custo
    das fintas, solta e reaperta livre depois de defender, e do Cavaleiro em
    diante escolhe entre golpear e chutar: depois do próprio perfeito, na
    abertura de um especial ou com a Postura do outro no limite. Quem ele
    derruba, ataca no chão.

Dificuldade: rs_botSkill 1 (Aprendiz), 2 (Cavaleiro), 3 (Mestre),
4 (Grão-Mestre) ou 0 (segue o nível do /addbot: 1-2 Aprendiz, 3 Cavaleiro,
4 Mestre, 5 Grão-Mestre; NPCs pelo nível de Defesa de sabre, até Mestre).

Chamado em ClientThink_real, antes do movimento, só para bots e NPCs.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "g_local.h"
#include "rs_main.h"

qboolean InFront( vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold );
float RS_BotSkillOf( int clientNum );			// ai_main.c
gentity_t *RS_BotEnemyOf( int clientNum );		// ai_main.c
qboolean BG_SabersOff( playerState_t *ps );
qboolean PM_SaberInStart( int move );
qboolean PM_InKnockDown( playerState_t *ps );

#define RS_AI_LEVELS			4		// Aprendiz, Cavaleiro, Mestre, Grão-Mestre

#define RS_AI_RELEASE_AFTER	300		// ms segurando depois do golpe chegar
#define RS_AI_EARLY_HOLD		2600	// ms segurando no "cedo de propósito" (passa de 2 s: bloqueio ruim)
#define RS_AI_MIN_IMPACT		80		// golpe mais rápido que isso do início ao contato não existe
#define RS_AI_MAX_IMPACT		1500
#define RS_AI_CHAIN_SEEN		100		// golpe visto já no ataque com até estes ms: veio encadeado

#define RS_AI_DUEL_RANGE		384		// até esta distância do inimigo o bot luta como duelista
#define RS_AI_MAX_DZ			56		// diferença de altura máxima para o duelo
#define RS_AI_STRIKE			76		// distância em que o golpe do bot alcança
#define RS_AI_KICK_RANGE		66		// 1.3.2: distância em que o chute alcança, com o passo (rs_kickStep)
#define RS_AI_KICK_IMPACT		250		// ms do começo do chute até o pé chegar
#define RS_AI_BACK_MS			200		// 1.3.2: de quanto em quanto tempo escolhe por onde recuar
#define RS_AI_BACK_RANGE		144.0f	//   e até onde olha
#define RS_AI_RETREAT_MS		6000	// 1.3.2: quanto recua de uma vez com a Postura alta
#define RS_AI_TOO_CLOSE		48		// mais perto que isso: dá um passo para trás
#define RS_AI_EVADE_RANGE		220		// especial imbloqueável vindo de até esta distância: sai da frente
#define RS_AI_PRESS_TIMEOUT	2500	// investida que não chega a golpear em tanto tempo desiste
#define RS_AI_RECOVER_MAX		900		// recuo depois da investida dura no máximo isto
#define RS_AI_LEDGE_PROBE		40		// distância do teste de chão antes de recuar ou circular
#define RS_AI_SWINGGUARD_HOLD	1100	// swingblock no último golpe: segura o bloqueio por até isto desde o começo do golpe
#define RS_AI_WALK_MOVE		64		// o pmove só deixa a tecla de andar valer com o movimento até 64

// tipo de golpe para a estimativa do contato
#define RS_AI_FULL			0		// com a preparação inteira (LS_S_*)
#define RS_AI_CHAIN			1		// encadeado ou ataque rápido: já começa no golpe

// fase do duelo
#define RS_DUEL_SPACE			0		// na distância, circulando
#define RS_DUEL_PRESS			1		// investindo para golpear
#define RS_DUEL_RECOVER		2		// saindo do alcance depois da investida

// abertura do adversário
#define RS_OPEN_NONE			0
#define RS_OPEN_EXPOSED		1		// postura quebrada ou abertura de especial
#define RS_OPEN_WHIFF			2		// o golpe dele acabou e a guarda não subiu
#define RS_OPEN_OLDGUARD		3		// guarda segurada além da janela do perfeito
#define RS_OPEN_LOCKED		4		// soltou a guarda agora: o próximo aperto cai no anti-spam
#define RS_OPEN_PRESSURE		5		// postura dele alta: pressionar para quebrar

typedef struct rsAIProfile_s {
	int			reactMs;		// demora para notar uma abertura do adversário
	int			patienceMin;	// espera, em ms, entre uma investida e outra sem abertura
	int			patienceMax;
	int			comboMin;		// golpes por investida
	int			comboMax;
	int			feintRead;		// % de fintar quando o adversário ergue a guarda a tempo de um perfeito
	int			feintSave;		// % de fintar o próprio golpe para conseguir defender
	int			feintSee;		// % de perceber a finta do adversário e não erguer a guarda
	int			evadeSpecial;	// % de sair da frente de um especial imbloqueável
	int			stepBack;		// % de recuar quando o golpe vem (passa no vazio)
	qboolean	exploit;		// ataca a guarda velha e o anti-spam do adversário
	qboolean	heavyGuard;		// anda devagar perto do adversário (guarda pesada)
	qboolean	tradeAware;		// não finta quando o próprio golpe chega antes (interrupção)
	int			swingGuard;		// % de segurar o bloqueio no último golpe da investida (swingblock)
	// tiros (1.3.0)
	int			shotBlock;		// % de defender um tiro
	int			shotPerfect;	// % de tentar o perfeito num tiro espaçado
	int			shotDodge;		// % de desviar do tiro que não vai defender
	int			shotLimit;		// Postura, em % do máximo, em que para de defender (acima de 100 = nunca)
	int			shotResume;		// quanto ela precisa baixar, em %, para voltar a defender
	int			shotKeep;		// ms com a guarda erguida depois do último tiro
	// 1.3.2
	int			feintMax;		// fintas seguidas, no máximo (cada uma custa mais Postura)
	int			varySwing;		// % de não repetir a direção do golpe anterior
	int			kick;			// % de preferir o chute quando ele derruba
} rsAIProfile_t;

static const rsAIProfile_t rsAIProfile[RS_AI_LEVELS + 1] = {
	{ 0 },
	//  reação  espera       golpes  leitura salvar  ver  desvio recuo  explora pesada troca  swingblock | tiros: defende perfeito desvia limite volta segura | fintas varia chute
	{   450,   250,  900,   1, 3,    0,     15,     0,    25,    0,   qfalse, qfalse, qfalse,   0,   55,  0,  0, 101,  0, 900,   1,  0,  0 },	// Aprendiz
	{   280,   450, 1300,   1, 2,   30,     50,    15,    55,   10,   qfalse, qtrue,  qfalse,  50,   75, 10, 40,  75, 20, 600,   1, 50, 30 },	// Cavaleiro
	{   160,   550, 1500,   1, 3,   70,     85,    50,    85,   25,   qtrue,  qtrue,  qtrue,   90,   90, 45, 75,  60, 25, 400,   2, 85, 45 },	// Mestre
	{    90,   450, 1200,   2, 3,   90,    100,    80,   100,   35,   qtrue,  qtrue,  qtrue,  100,  100, 75, 95,  50, 30, 300,   3, 100, 55 },	// Grão-Mestre
};

typedef struct rsAIState_s {
	// defesa
	int			threat;				// inimigo que está golpeando (número da entidade, -1 nenhum)
	int			lastSwing;			// STAT_RS_SWING dele no quadro anterior (para achar golpe novo)
	int			threatKind;			// RS_AI_FULL ou RS_AI_CHAIN
	int			aimUntil;			// 1.2.0: segue na mira com a arma de fogo até aqui
	int			impactAt;			// level.time estimado do contato do golpe dele
	int			pressAt;			// level.time de apertar (0 = nada marcado)
	int			releaseAt;			// level.time de soltar
	qboolean	holding;
	int			holdSince;
	qboolean	feintTried;			// já decidiu se finta o próprio golpe para defender este
	int			stepBackUntil;		// recuando para o golpe passar no vazio
	int			retreatUntil;		// recuando por postura alta
	int			retreatSince;		// 1.3.2: desde quando (depois de um tempo volta à luta, e recua de novo)
	int			counterStage;		// ataque rápido depois do perfeito: 1 carrega, 2 solta
	int			counterUntil;
	int			swings;				// golpes vistos (para o "cedo de propósito")
	int			learned[SS_NUM_SABER_STYLES][2];	// ms do início ao contato, por estilo e tipo (0 = tabela)

	// tiros (1.3.0)
	int			shotId;				// último tiro sobre o qual já decidiu
	int			shotSince;			// level.time do primeiro tiro desta rajada
	int			shotLast;			// level.time em que viu um tiro vindo pela última vez
	int			shotArrive;			// quando chega (ou chegou) o último tiro visto
	int			shotGap;			// ms entre os dois últimos: o ritmo de quem atira
	qboolean	shotHold;			// a guarda de agora é contra tiros
	int			backAt;				// 1.3.2: quando escolheu por onde recuar
	float		backAngle;			//   ângulo a partir de "direto para trás" (positivo = para a esquerda do adversário)
	qboolean	backStuck;			//   encurralado: nenhuma direção tem espaço
	int			boltSince;			// 1.3.2: desde quando apanha do Relâmpago
	int			boltLast;			//   e a última vez que o viu
	qboolean	boltBlock;			//   decidiu defender este
	qboolean	shotRest;			// Postura alta demais: não defende tiros até baixar
	int			dodgeUntil;			// saindo da linha do tiro
	int			dodgeDir;
	vec3_t		shotDir;			// de onde vem (horizontal, do bot para o atirador)

	// duelo
	int			phase;				// RS_DUEL_*
	int			phaseSince;
	int			comboLeft;
	int			nextAttack;			// level.time da próxima investida sem abertura (0 = ainda não marcou)
	int			openSince;
	int			strafeDir;
	int			strafeUntil;
	int			swingDir;			// lado do golpe da investida (-1, 0, 1)
	int			ownSwingPrev;
	int			ownKind;
	qboolean	baitRolled;			// 1.3.2: já decidiu a finta de isca neste golpe
	qboolean	readRolled;			// já decidiu a finta de leitura neste golpe
	int			waitUntil;			// depois de fintar, espera a guarda dele envelhecer
	int			lastPosture;
	int			kickUntil;			// 1.3.2: tentando o chute até aqui
	int			counterSeen;		// perfeito para o qual já escolheu entre golpe e chute (counterUntil)
	int			kickSeen;			// abertura para a qual já decidiu (Postura dele + 1)
	int			evadeMove;			// especial de que já decidiu desviar (0 = nenhum)
	qboolean	evading;
	qboolean	feintNow;			// toca a finta neste quadro
} rsAIState_t;

static rsAIState_t rsAI[MAX_GENTITIES];

void RS_AIReset( int entityNum ) {
	if ( entityNum < 0 || entityNum >= MAX_GENTITIES )
		return;
	memset( &rsAI[entityNum], 0, sizeof( rsAI[entityNum] ) );
	rsAI[entityNum].threat = -1;
}

static int RS_AISkill( gentity_t *ent ) {
	int s = rsParams.rs_botSkill;

	if ( s >= 1 && s <= RS_AI_LEVELS )
		return s;

	if ( ent->s.number < MAX_CLIENTS && ( ent->r.svFlags & SVF_BOT ) ) {
		float k = RS_BotSkillOf( ent->s.number );
		if ( k < 2.5f )
			return 1;
		if ( k < 3.5f )
			return 2;
		if ( k < 4.5f )
			return 3;
		return 4;
	}

	// NPC: o nível de Defesa de sabre dele (até Mestre)
	s = ent->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE];
	if ( s < 1 )
		return 1;
	if ( s > 3 )
		return 3;
	return s;
}

// nível 1 a 4 (Aprendiz a Grão-Mestre), para quem está fora deste arquivo
int RS_BotSkillLevel( int entityNum ) {
	return RS_AISkill( &g_entities[entityNum] );
}

static void RS_AIError( int skill, int *mean, int *var ) {
	switch ( skill ) {
	case 1:		*mean = rsParams.rs_botErrMean1; *var = rsParams.rs_botErrVar1; break;
	case 3:		*mean = rsParams.rs_botErrMean3; *var = rsParams.rs_botErrVar3; break;
	case 4:		*mean = rsParams.rs_botErrMean4; *var = rsParams.rs_botErrVar4; break;
	default:	*mean = rsParams.rs_botErrMean2; *var = rsParams.rs_botErrVar2; break;
	}
	if ( *var < 0 )
		*var = 0;
}

static int RS_AIImpactMs( rsAIState_t *st, int style, int kind ) {
	if ( style < 0 || style >= SS_NUM_SABER_STYLES )
		style = SS_MEDIUM;
	if ( kind != RS_AI_CHAIN )
		kind = RS_AI_FULL;
	return st->learned[style][kind] > 0 ? st->learned[style][kind] : RS_ImpactMs( style, kind == RS_AI_CHAIN ? qtrue : qfalse );
}

// Golpe com a preparação inteira ou encadeado? (visto pela primeira vez agora)
static int RS_AISwingKind( const playerState_t *ps ) {
	if ( PM_SaberInStart( ps->saberMove ) )
		return RS_AI_FULL;
	if ( ps->stats[STAT_RS_SWING] - 1 <= RS_AI_CHAIN_SEEN )
		return RS_AI_CHAIN;
	return RS_AI_FULL;
}

/*
O bot apanhou (ou defendeu) um golpe: guarda quanto tempo ele levou do
começo ao contato, para acertar a próxima estimativa (média móvel).
Vale também para o golpe que acertou: é quando a estimativa mais errou.
*/
void RS_AILearnImpact( gentity_t *defender, gentity_t *attacker ) {
	rsAIState_t	*st;
	int			swing, style, actual, kind;

	if ( !defender || !attacker || !defender->client || !attacker->client )
		return;
	if ( defender->s.number >= MAX_GENTITIES )
		return;
	if ( defender->s.number < MAX_CLIENTS && !( defender->r.svFlags & SVF_BOT ) )
		return;	// humano não precisa
	if ( RS_IsSpecialMove( attacker->client->ps.saberMove ) )
		return;	// especiais têm tempo próprio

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
	kind = ( st->threat == attacker->s.number ) ? st->threatKind : RS_AI_FULL;
	st->learned[style][kind] = st->learned[style][kind] > 0 ? ( st->learned[style][kind] * 3 + actual ) / 4 : actual;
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
		if ( OnSameTeam( ent, e ) || !RS_SameDim( ent, e ) )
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

// A guarda pode subir num aperto agora? (as mesmas condições do RS_PmoveFrame)
static qboolean RS_AICanStartGuard( const playerState_t *ps ) {
	if ( ps->stats[STAT_RS_SWING] > 0 || ps->stats[STAT_RS_BREAK] > 0 || RS_OffBalance( ps ) )
		return qfalse;
	if ( BG_SaberInAttack( ps->saberMove ) )
		return qfalse;
	return qtrue;
}

/*
===========================================================================
Duelo (só bots)
===========================================================================
*/

static int RS_AISpacing( void ) {
	int s = rsParams.rs_botSpacing;

	if ( s < RS_AI_STRIKE + 16 )
		s = RS_AI_STRIKE + 16;
	if ( s > 256 )
		s = 256;
	return s;
}

/*
1.3.2: dá para pagar mais uma finta? Cada nível tem um limite de fintas seguidas
e não finta com a Postura perto de quebrar. "must" = para conseguir defender:
aí vale gastar mais.
*/
static qboolean RS_AICanFeint( const playerState_t *ps, const rsAIProfile_t *pr, qboolean must ) {
	if ( !rsParams.rs_botFeint || !RS_CanFeint( ps ) || RS_MemoGet( ps, RS_MEMO_FEINTS ) >= pr->feintMax )
		return qfalse;
	return ( ( ps->stats[STAT_RS_POSTURE] + RS_FeintCost( ps ) ) * 100 < RS_PostureMax() * ( must ? 85 : 55 ) ) ? qtrue : qfalse;
}

// lado do próximo golpe: repetir a direção pressiona menos (rs_repeatDrop)
static int RS_AINextSwingDir( const rsAIProfile_t *pr, int last ) {
	if ( rsParams.rs_repeatDrop > 0 && Q_irand( 1, 100 ) <= pr->varySwing )
		return ( last + 1 + Q_irand( 1, 2 ) ) % 3 - 1;
	return Q_irand( -1, 1 );
}

// ms que a guarda precisa ficar solta para o próximo aperto valer de novo
static int RS_AIPressLock( const playerState_t *ps ) {
	return ( rsParams.rs_guardFree && RS_MemoGet( ps, RS_MEMO_DEFENDED ) ) ? 30 : rsParams.rs_pbMashLock + 20;
}

static qboolean RS_AICanKick( const playerState_t *ps ) {
	return ( RS_KickRule( ps ) && !RS_KickWaitMs( ps, level.time ) && ps->groundEntityNum != ENTITYNUM_NONE
		&& ps->stats[STAT_RS_BREAK] <= 0 && ps->forceHandExtend == HANDEXTEND_NONE && !RS_OffBalance( ps ) ) ? qtrue : qfalse;
}

static qboolean RS_AIPostureHigh( const playerState_t *ps ) {
	return ( ps->stats[STAT_RS_POSTURE] * 100 >= RS_PostureMax() * 60 ) ? qtrue : qfalse;
}

static int RS_AIPatience( const rsAIProfile_t *pr, const playerState_t *fps ) {
	int t = Q_irand( pr->patienceMin, pr->patienceMax );

	if ( RS_AIPostureHigh( fps ) )
		t /= 2;	// postura dele alta: pressiona mais
	return t;
}

// O inimigo que a IA do JKA escolheu, se der para lutar de sabre com ele aqui.
static qboolean RS_AIDuelTarget( gentity_t *ent, gentity_t *foe, float *dist, vec3_t dir ) {
	playerState_t *ps = &ent->client->ps, *fps;

	if ( !foe || !foe->inuse || !foe->client || foe->health <= 0 )
		return qfalse;
	fps = &foe->client->ps;
	if ( fps->stats[STAT_HEALTH] <= 0 )
		return qfalse;
	if ( fps->weapon != WP_SABER || fps->saberInFlight || BG_SabersOff( fps ) )
		return qfalse;
	if ( fps->m_iVehicleNum || ps->m_iVehicleNum )
		return qfalse;
	if ( ps->groundEntityNum == ENTITYNUM_NONE )
		return qfalse;	// no ar: o pulo é da IA do JKA
	if ( ps->saberLockTime > level.time || fps->saberLockTime > level.time )
		return qfalse;	// travamento de sabres: a IA do JKA aperta o ataque
	if ( fabs( fps->origin[2] - ps->origin[2] ) > RS_AI_MAX_DZ )
		return qfalse;

	VectorSubtract( fps->origin, ps->origin, dir );
	dir[2] = 0.0f;
	*dist = VectorNormalize( dir );
	return ( *dist <= RS_AI_DUEL_RANGE ) ? qtrue : qfalse;
}

// Tem chão nessa direção? (para não recuar nem circular para fora de uma borda)
static qboolean RS_AIGroundAt( gentity_t *ent, const vec3_t moveDir ) {
	trace_t	tr;
	vec3_t	start, end;

	if ( !trap || !trap->Trace )
		return qtrue;
	VectorMA( ent->client->ps.origin, RS_AI_LEDGE_PROBE, moveDir, start );
	VectorCopy( start, end );
	end[2] -= 96.0f;
	trap->Trace( &tr, start, NULL, NULL, end, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0 );
	if ( tr.startsolid || tr.allsolid )
		return qtrue;	// parede: o movimento para nela, não cai
	return ( tr.fraction < 1.0f ) ? qtrue : qfalse;
}

// Quanto dá para andar nessa direção antes de uma parede (ou de outra pessoa), até "range"
static float RS_AIFreeDist( gentity_t *ent, const vec3_t dir, float range ) {
	trace_t	tr;
	vec3_t	mins, maxs, end;

	if ( !trap || !trap->Trace )
		return range;
	VectorSet( mins, -15.0f, -15.0f, DEFAULT_MINS_2 + STEPSIZE );	// degrau não é parede
	VectorSet( maxs, 15.0f, 15.0f, DEFAULT_MAXS_2 );
	VectorMA( ent->client->ps.origin, range, dir, end );
	trap->Trace( &tr, ent->client->ps.origin, mins, maxs, end, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0 );
	if ( tr.startsolid || tr.allsolid )
		return range;	// colado em alguém: não dá para saber, segue como antes
	return range * tr.fraction;
}

/*
1.3.2 (relato do Dixxxie): com a Postura alta o bot só andava para trás, até ficar preso na
parede, de costas para nada e sem atacar. Agora ele olha o espaço para trás, nas diagonais e
dos lados, e recua contornando. Encurralado, devolve qfalse: melhor lutar.
Escolhe a cada RS_AI_BACK_MS, preferindo manter o lado, para não tremer.
*/
static qboolean RS_AIBackOff( gentity_t *ent, rsAIState_t *st, const vec3_t dir, float *approach, float *strafe ) {
	static const float	angles[] = { 0.0f, 45.0f, -45.0f, 90.0f, -90.0f };
	static const float	weight[] = { 1.0f, 0.85f, 0.85f, 0.6f, 0.6f };
	float				a;
	int					i;

	if ( level.time - st->backAt >= RS_AI_BACK_MS || level.time < st->backAt ) {
		float	best = 0.0f, bestAngle = 0.0f, bestFree = 0.0f;

		for ( i = 0; i < (int)ARRAY_LEN( angles ); i++ ) {
			vec3_t	d;
			float	r = DEG2RAD( angles[i] ), free, score;

			VectorSet( d, -dir[0] * cosf( r ) - dir[1] * sinf( r ), -dir[1] * cosf( r ) + dir[0] * sinf( r ), 0.0f );
			free = RS_AIGroundAt( ent, d ) ? RS_AIFreeDist( ent, d, RS_AI_BACK_RANGE ) : 0.0f;
			score = free * weight[i];
			if ( angles[i] * st->backAngle > 0.0f )
				score *= 1.25f;
			if ( score > best ) {
				best = score;
				bestAngle = angles[i];
				bestFree = free;
			}
			if ( !i && free >= RS_AI_BACK_RANGE * 0.98f )
				break;		// atrás está livre: nem precisa olhar o resto
		}
		st->backAt = level.time;
		st->backAngle = bestAngle;
		st->backStuck = ( bestFree < 40.0f ) ? qtrue : qfalse;
	}
	if ( st->backStuck )
		return qfalse;
	a = DEG2RAD( st->backAngle );
	if ( st->backAngle != 0.0f ) {
		*approach = -cosf( a );
		*strafe = sinf( a );
	}
	return qtrue;
}

/*
Troca o movimento do comando: approach > 0 vai na direção do adversário,
< 0 se afasta; strafe > 0 circula para a esquerda dele. Os números do
comando são relativos ao lado para onde o bot olha.
*/
static void RS_AIMove( gentity_t *ent, usercmd_t *ucmd, const vec3_t dir, float approach, float strafe, qboolean walk ) {
	vec3_t	perp, want, side, back, ang, fwd, right;
	float	len;

	VectorSet( perp, -dir[1], dir[0], 0.0f );

	if ( approach < 0.0f ) {
		rsAIState_t *st = &rsAI[ent->s.number];

		if ( RS_AIBackOff( ent, st, dir, &approach, &strafe ) ) {
			VectorScale( dir, -1.0f, back );
			if ( st->backAngle == 0.0f && !RS_AIGroundAt( ent, back ) )
				approach = 0.0f;
		}
		else {
			approach = 0.0f;
			if ( st->retreatUntil > level.time ) {	// encurralado: larga o recuo e volta à luta
				st->retreatUntil = 0;
				st->retreatSince = level.time - RS_AI_RETREAT_MS;
			}
		}
	}
	if ( strafe != 0.0f ) {
		VectorScale( perp, strafe > 0.0f ? 1.0f : -1.0f, side );
		if ( !RS_AIGroundAt( ent, side ) )
			strafe = 0.0f;
	}

	VectorScale( dir, approach, want );
	VectorMA( want, strafe, perp, want );
	len = VectorLength( want );
	if ( len > 1.0f )
		VectorScale( want, 1.0f / len, want );

	VectorSet( ang, 0.0f, ent->client->ps.viewangles[YAW], 0.0f );
	AngleVectors( ang, fwd, right, NULL );
	{	// andando: até 64, senão o pmove ignora a tecla de andar (e não há guarda pesada)
		float top = walk ? (float)RS_AI_WALK_MOVE : 127.0f;
		ucmd->forwardmove = ClampChar( (int)( DotProduct( want, fwd ) * top ) );
		ucmd->rightmove = ClampChar( (int)( DotProduct( want, right ) * top ) );
	}
	ucmd->upmove = 0;

	if ( walk )
		ucmd->buttons |= BUTTON_WALKING;
	else
		ucmd->buttons &= ~BUTTON_WALKING;
}

static int RS_AIOpening( int skill, const rsAIProfile_t *pr, const playerState_t *fps, float dist, int spacing ) {
	int g;

	if ( dist > spacing + 64 )
		return RS_OPEN_NONE;	// longe demais para aproveitar
	if ( fps->stats[STAT_RS_BREAK] > 0 || PM_InKnockDown( (playerState_t *)fps ) )	// 1.3.2: caído também
		return RS_OPEN_EXPOSED;
	if ( skill >= 2 && fps->stats[STAT_RS_SWING] < 0 && !RS_IsGuarding( fps ) )
		return RS_OPEN_WHIFF;
	if ( pr->exploit ) {
		g = RS_GuardMs( fps );
		if ( g > rsParams.rs_pbWindow )
			return RS_OPEN_OLDGUARD;
		if ( g < 0 && RS_MsSinceRelease( fps ) < rsParams.rs_pbMashLock / 2 && RS_AIPressLock( fps ) > 30 )
			return RS_OPEN_LOCKED;
	}
	if ( skill >= 2 && RS_AIPostureHigh( fps ) )
		return RS_OPEN_PRESSURE;
	return RS_OPEN_NONE;
}

static void RS_AISetPhase( rsAIState_t *st, int phase ) {
	st->phase = phase;
	st->phaseSince = level.time;
}

static const char *rsOpenName[] = { "", "postura quebrada/abertura", "golpe passou", "guarda velha", "anti-spam", "postura alta" };

static void RS_AIDuel( gentity_t *ent, usercmd_t *ucmd, rsAIState_t *st, int skill, gentity_t *foe, float dist, vec3_t dir ) {
	const rsAIProfile_t	*pr = &rsAIProfile[skill];
	playerState_t		*ps = &ent->client->ps, *fps = &foe->client->ps;
	int					now = level.time, spacing = RS_AISpacing(), swing = ps->stats[STAT_RS_SWING], open;
	float				approach = 0.0f, strafe = 0.0f;
	qboolean			attack = qfalse, walk = qfalse, actOpen, retreat, defending;

	ucmd->buttons &= ~BUTTON_ALT_ATTACK;	// arremessar o sabre de perto é entregar a luta

	if ( !st->nextAttack )
		st->nextAttack = now + RS_AIPatience( pr, fps ) / 2;

	// lado para circular
	if ( now >= st->strafeUntil ) {
		st->strafeDir = Q_irand( 0, 1 ) ? 1 : -1;
		st->strafeUntil = now + Q_irand( 600, 1600 );
	}

	// golpe novo do próprio bot: conta a investida
	if ( swing > 0 && ( st->ownSwingPrev <= 0 || swing < st->ownSwingPrev ) ) {
		st->comboLeft--;
		st->readRolled = st->baitRolled = qfalse;
		st->ownKind = RS_AISwingKind( ps );
		st->swingDir = RS_AINextSwingDir( pr, st->swingDir );
		// último golpe da investida: swingblock, a guarda volta assim que ele acaba
		if ( st->phase == RS_DUEL_PRESS && st->comboLeft <= 0 && rsParams.rs_swingBlock && !st->holding
			&& pr->swingGuard > 0 && Q_irand( 1, 100 ) <= pr->swingGuard )
		{
			st->holding = qtrue;
			st->holdSince = now;
			if ( st->releaseAt < now + RS_AI_SWINGGUARD_HOLD )
				st->releaseAt = now + RS_AI_SWINGGUARD_HOLD;
		}
	}
	st->ownSwingPrev = swing;

	// especial imbloqueável vindo: sai da frente
	if ( RS_IsSpecialMove( fps->saberMove ) && !rsParams.rs_specialsBlockable && dist < RS_AI_EVADE_RANGE
		&& InFront( ps->origin, fps->origin, fps->viewangles, 0.0f ) )
	{
		if ( st->evadeMove != fps->saberMove ) {
			st->evadeMove = fps->saberMove;
			st->evading = ( Q_irand( 1, 100 ) <= pr->evadeSpecial ) ? qtrue : qfalse;
		}
		if ( st->evading ) {
			RS_AIMove( ent, ucmd, dir, -1.0f, (float)st->strafeDir, qfalse );
			ucmd->buttons &= ~BUTTON_ATTACK;
			if ( st->phase == RS_DUEL_PRESS )
				RS_AISetPhase( st, RS_DUEL_SPACE );
			return;
		}
	}
	else
		st->evadeMove = 0;

	// 1.3.2: chute em quem vai cair: a abertura de um especial, ou a Postura no limite sem guarda
	if ( skill >= 2 && !st->kickUntil && swing <= 0 && !st->holding && dist < RS_AI_KICK_RANGE + 30 && RS_AICanKick( ps )
		&& !RS_PostureBroken( fps ) && !PM_InKnockDown( fps ) && !RS_IsGuarding( fps )
		&& ( ( fps->stats[STAT_RS_FLAGS] & RS_FLAG_EXPOSED )
			|| ( rsParams.rs_forceKnockPosture > 0 && fps->stats[STAT_RS_POSTURE] >= rsParams.rs_forceKnockPosture ) )
		&& st->kickSeen != fps->stats[STAT_RS_POSTURE] + 1 )
	{
		st->kickSeen = fps->stats[STAT_RS_POSTURE] + 1;	// decide uma vez por abertura
		if ( Q_irand( 1, 100 ) <= pr->kick )
			st->kickUntil = now + 500;
	}

	// abertura do adversário (o bot demora um pouco para notar)
	open = RS_AIOpening( skill, pr, fps, dist, spacing );
	if ( open ) {
		if ( !st->openSince )
			st->openSince = now;
	}
	else
		st->openSince = 0;
	actOpen = ( open && now - st->openSince >= pr->reactMs ) ? qtrue : qfalse;

	retreat = ( st->retreatUntil > now && open != RS_OPEN_EXPOSED ) ? qtrue : qfalse;
	defending = ( st->holding || st->pressAt ) ? qtrue : qfalse;

	switch ( st->phase ) {
	case RS_DUEL_PRESS:
		if ( retreat || now - st->phaseSince > RS_AI_PRESS_TIMEOUT
			|| ps->stats[STAT_RS_POSTURE] >= st->lastPosture + 5
			|| ( st->comboLeft <= 0 && swing <= 0 ) )
		{	// postura alta, demorou, levou um perfeito ou a investida acabou: sai
			RS_AISetPhase( st, RS_DUEL_RECOVER );
			break;
		}

		// finta de leitura: ele ergueu a guarda a tempo de um perfeito contra este golpe
		if ( swing > 0 && !st->readRolled && pr->feintRead > 0 && RS_AICanFeint( ps, pr, qfalse ) ) {
			int g = RS_GuardMs( fps );

			const int impact = RS_AIImpactMs( st, ps->fd.saberAnimLevel, st->ownKind );

			// 1.3.2: a finta só cabe em parte do golpe, antes da hora de o outro apertar. Além de ler
			// a guarda, o bot às vezes finta de isca: o outro gasta a guarda no vazio.
			if ( g < 0 && !st->baitRolled && ( swing - 1 ) * 100 >= impact * 40 ) {
				st->baitRolled = qtrue;
				if ( Q_irand( 1, 100 ) <= pr->feintRead / 4 ) {
					st->readRolled = qtrue;
					st->feintNow = qtrue;
					st->comboLeft++;
					st->waitUntil = now + Q_irand( 100, 250 );
					if ( rs_debug.integer >= 2 )
						RS_DebugPrint( ent, foe, "^3RESOLVE^7 bot %s ^7fintou de isca", RS_Name( ent ) );
				}
			}
			else if ( g >= 0 && !( fps->stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ) ) {
				int left = impact - ( swing - 1 );

				if ( g + left <= rsParams.rs_pbWindow + 60 ) {
					st->readRolled = qtrue;
					if ( Q_irand( 1, 100 ) <= pr->feintRead ) {
						st->feintNow = qtrue;
						st->comboLeft++;	// o golpe fintado não conta
						st->waitUntil = now + Q_irand( 250, 450 );
						if ( rs_debug.integer >= 2 )
							RS_DebugPrint( ent, foe, "^3RESOLVE^7 bot %s ^7fintou: %s ^7ergueu a guarda cedo (%d ms antes do contato)",
								RS_Name( ent ), RS_Name( foe ), left );
					}
				}
			}
		}

		if ( PM_InKnockDown( fps ) )
			approach = 1.0f;	// 1.3.2: caído: para a frente e ataque, o golpe próprio do JKA
		else if ( dist > RS_AI_STRIKE ) {
			approach = 1.0f;
			if ( dist < RS_AI_STRIKE + 50 )
				strafe = 0.5f * (float)st->swingDir;	// o primeiro golpe também varia
		}
		else if ( dist < RS_AI_TOO_CLOSE )
			approach = -0.6f;
		else {
			approach = 0.3f;
			strafe = 0.6f * (float)st->swingDir;
		}
		if ( dist <= RS_AI_STRIKE + 8 && st->comboLeft > 0 && st->waitUntil <= now && !st->feintNow )
			attack = qtrue;
		break;

	case RS_DUEL_RECOVER:
		approach = -1.0f;
		if ( dist >= spacing - 10 || now - st->phaseSince > RS_AI_RECOVER_MAX ) {
			RS_AISetPhase( st, RS_DUEL_SPACE );
			st->nextAttack = now + RS_AIPatience( pr, fps );
		}
		break;

	default:	// RS_DUEL_SPACE
		if ( !retreat && !defending && ( actOpen || now >= st->nextAttack ) ) {
			RS_AISetPhase( st, RS_DUEL_PRESS );
			st->comboLeft = ( open == RS_OPEN_EXPOSED ) ? 4 : Q_irand( pr->comboMin, pr->comboMax );
			st->lastPosture = ps->stats[STAT_RS_POSTURE];
			st->waitUntil = 0;
			st->swingDir = RS_AINextSwingDir( pr, st->swingDir );
			if ( actOpen && rs_debug.integer >= 2 )
				RS_DebugPrint( ent, foe, "^3RESOLVE^7 bot %s ^7investe: abertura de %s ^7(%s)", RS_Name( ent ), RS_Name( foe ), rsOpenName[open] );
			approach = 1.0f;
			break;
		}
		if ( dist > spacing + 24 )
			approach = 1.0f;
		else if ( dist < spacing - 24 )
			approach = -1.0f;
		strafe = 0.8f * (float)st->strafeDir;
		walk = ( pr->heavyGuard && dist < spacing + 48 ) ? qtrue : qfalse;
		break;
	}

	// colado demais fora da investida: dá um passo para trás
	if ( st->phase != RS_DUEL_PRESS && dist < RS_AI_TOO_CLOSE )
		approach = -1.0f;

	// postura alta: recua devagar (guarda pesada, a postura cai mais rápido)
	if ( retreat ) {
		approach = -1.0f;
		walk = pr->heavyGuard;
		attack = qfalse;
	}

	// vai defender: não entra no golpe dele; na guarda pesada se souber
	if ( defending ) {
		if ( approach > 0.0f )
			approach = 0.0f;
		if ( pr->heavyGuard )
			walk = qtrue;
		attack = qfalse;
	}

	// recuar para o golpe dele passar no vazio
	if ( st->stepBackUntil > now ) {
		approach = -1.0f;
		strafe = 0.0f;
		walk = qfalse;
	}

	RS_AIMove( ent, ucmd, dir, approach, strafe, walk );
	if ( attack )
		ucmd->buttons |= BUTTON_ATTACK;
	else
		ucmd->buttons &= ~BUTTON_ATTACK;
}

// chega perto e chuta; devolve qfalse quando desistiu ou o chute já saiu
static qboolean RS_AIDoKick( gentity_t *ent, usercmd_t *ucmd, rsAIState_t *st, gentity_t *foe ) {
	vec3_t	dir;
	float	dist;

	if ( !foe || !foe->client || foe->health <= 0 || level.time > st->kickUntil || !RS_AICanKick( &ent->client->ps ) )
		return qfalse;
	VectorSubtract( foe->client->ps.origin, ent->client->ps.origin, dir );
	dir[2] = 0.0f;
	dist = VectorNormalize( dir );
	RS_AIMove( ent, ucmd, dir, 1.0f, 0.0f, qfalse );
	ucmd->buttons &= ~( BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_RS_BLOCK | BUTTON_RS_FEINT );
	if ( dist <= RS_AI_KICK_RANGE ) {	// o chute vai para onde ele olha: tira o passo de lado
		ucmd->rightmove = 0;
		ucmd->forwardmove = 127;
		ucmd->buttons |= BUTTON_RS_KICK;
	}
	st->holding = qfalse;
	st->pressAt = 0;
	return qtrue;
}

/*
===========================================================================
Tiros (1.3.0)
===========================================================================
*/

#define RS_AI_SHOT_ETA		1000	// só se preocupa com tiros que chegam em até estes ms
#define RS_AI_SHOT_RADIUS	44.0f	// passa a até esta distância do corpo: vem em mim
#define RS_AI_SHOT_MEMORY	1500	// tanto tempo sem tiro: a próxima rajada é outra (reage de novo)

// os mesmos tiros que o sabre consegue aparar (g_missile.c)
static qboolean RS_AIShotBlockable( const gentity_t *m ) {
	switch ( m->s.weapon ) {
	case WP_ROCKET_LAUNCHER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_DEMP2:
		return qfalse;
	default:
		break;
	}
	return ( m->methodOfDeath != MOD_REPEATER_ALT && m->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH
		&& m->methodOfDeath != MOD_CONC && m->methodOfDeath != MOD_CONC_ALT ) ? qtrue : qfalse;
}

// O tiro que chega primeiro em mim. eta = ms até chegar; side = lado para sair da linha dele.
static gentity_t *RS_AIFindShot( gentity_t *ent, int *eta, int *side ) {
	gentity_t	*best = NULL;
	vec3_t		me;
	int			i;

	VectorCopy( ent->client->ps.origin, me );
	me[2] += 8.0f;
	*eta = RS_AI_SHOT_ETA + 1;
	for ( i = MAX_CLIENTS; i < level.num_entities; i++ ) {
		gentity_t	*m = &g_entities[i], *owner;
		vec3_t		rel, off;
		float		v2, t, cross;
		const float	*vel = m->s.pos.trDelta;

		if ( !m->inuse || m->s.eType != ET_MISSILE || m->s.weapon == WP_SABER || m->s.pos.trType == TR_STATIONARY )
			continue;
		if ( m->r.ownerNum == ent->s.number || !RS_SameDim( m, ent ) )
			continue;
		owner = ( m->r.ownerNum >= 0 && m->r.ownerNum < ENTITYNUM_WORLD ) ? &g_entities[m->r.ownerNum] : NULL;
		if ( owner && owner->client && OnSameTeam( ent, owner ) )
			continue;
		v2 = DotProduct( vel, vel );
		if ( v2 < 100.0f * 100.0f )
			continue;
		VectorSubtract( me, m->r.currentOrigin, rel );
		t = DotProduct( rel, vel ) / v2;
		if ( t <= 0.0f || t * 1000.0f >= *eta )
			continue;
		VectorMA( rel, -t, vel, off );	// de onde ele passa até mim
		if ( VectorLength( off ) > RS_AI_SHOT_RADIUS )
			continue;
		best = m;
		*eta = (int)( t * 1000.0f );
		// perpendicular ao tiro, para o lado em que já estou (ver RS_AIMove: > 0 = esquerda de quem olha para o atirador)
		cross = ( vel[0] * off[1] - vel[1] * off[0] ) / sqrtf( v2 );
		*side = fabsf( cross ) < 4.0f ? ( ( m->s.number & 1 ) ? 1 : -1 ) : cross > 0.0f ? -1 : 1;	// bem no meio: qualquer lado
	}
	if ( best && trap && trap->Trace ) {	// atrás de uma parede não preocupa
		trace_t tr;

		trap->Trace( &tr, best->r.currentOrigin, NULL, NULL, me, best->s.number, MASK_SOLID, qfalse, 0, 0 );
		if ( tr.fraction < 1.0f && !tr.startsolid )
			return NULL;
	}
	return best;
}

// Rifle Disruptor na mira, apontado para mim: o tiro é instantâneo, então a guarda tem de vir antes.
static gentity_t *RS_AIFindSniper( gentity_t *ent ) {
	const playerState_t	*ps = &ent->client->ps;
	int					i;

	if ( ps->fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_3 )
		return NULL;	// abaixo disso o sabre não segura o Disruptor
	for ( i = 0; i < level.num_entities; i++ ) {
		gentity_t	*e = &g_entities[i];
		vec3_t		dir, fwd;
		trace_t		tr;

		if ( e == ent || !e->inuse || !e->client || e->health <= 0 || e->client->ps.weapon != WP_DISRUPTOR )
			continue;
		if ( !e->client->ps.zoomMode && !RS_GunAiming( &e->client->ps ) )
			continue;
		if ( OnSameTeam( ent, e ) || !RS_SameDim( ent, e ) )
			continue;
		VectorSubtract( ps->origin, e->client->ps.origin, dir );
		if ( VectorNormalize( dir ) > 4096.0f )
			continue;
		AngleVectors( e->client->ps.viewangles, fwd, NULL, NULL );
		if ( DotProduct( dir, fwd ) < 0.998f )	// ~3,5 graus
			continue;
		if ( trap && trap->Trace ) {
			trap->Trace( &tr, e->client->ps.origin, NULL, NULL, ps->origin, e->s.number, MASK_SOLID, qfalse, 0, 0 );
			if ( tr.fraction < 1.0f )
				continue;
		}
		return e;
	}
	return NULL;
}

// quanto este tiro custaria de Postura agora (a conta de RS_ShotBlocked, sem o limite por segundo)
static int RS_AIShotCost( const playerState_t *ps, int damage, int redAt ) {
	float cost = (float)damage * rsParams.rs_shotPosture / 100.0f;

	if ( RS_GuardMs( ps ) > redAt && rsParams.rs_blockNormalPosture > 0 )
		cost = cost * rsParams.rs_blockPoorPosture / rsParams.rs_blockNormalPosture;
	return (int)( cost + 1.0f );
}

// Alguém me acertando (ou quase) com o Relâmpago da Força. Nível 3 é um cone de 300; os outros, uma linha.
static gentity_t *RS_AIFindLightning( gentity_t *ent ) {
	const playerState_t	*ps = &ent->client->ps;
	int					i;

	for ( i = 0; i < level.num_entities; i++ ) {
		gentity_t	*e = &g_entities[i];
		qboolean	wide;
		vec3_t		dir, fwd;
		float		dist;

		if ( e == ent || !e->inuse || !e->client || e->health <= 0 || !( e->client->ps.fd.forcePowersActive & ( 1 << FP_LIGHTNING ) ) )
			continue;
		if ( ( OnSameTeam( ent, e ) && !g_friendlyFire.integer ) || !RS_SameDim( ent, e ) )
			continue;
		wide = ( e->client->ps.fd.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_2 ) ? qtrue : qfalse;
		VectorSubtract( ps->origin, e->client->ps.origin, dir );
		dist = VectorNormalize( dir );
		if ( dist > ( wide ? 340.0f : 2048.0f ) )
			continue;
		AngleVectors( e->client->ps.viewangles, fwd, NULL, NULL );
		if ( DotProduct( dir, fwd ) < ( wide ? 0.45f : 0.97f ) )
			continue;
		return e;
	}
	return NULL;
}

/*
Relâmpago (1.3.2): quem pode segurar ergue a guarda, depois do tempo de reação do nível
e com a mesma chance de um tiro, e fica nela enquanto o raio durar. Quem não pode
(Defesa baixa, sem Força) sai de lado. Devolve qtrue se cuidou da guarda.
*/
static qboolean RS_AILightning( gentity_t *ent, rsAIState_t *st, int skill ) {
	const rsAIProfile_t	*pr = &rsAIProfile[skill];
	const playerState_t	*ps = &ent->client->ps;
	gentity_t			*e = RS_AIFindLightning( ent );
	int					now = level.time;

	if ( !e )
		return qfalse;
	if ( now - st->boltLast > 600 || now < st->boltLast ) {	// começou agora
		st->boltSince = now;
		st->boltBlock = ( Q_irand( 1, 100 ) <= pr->shotBlock ) ? qtrue : qfalse;
	}
	st->boltLast = now;
	if ( now - st->boltSince < pr->reactMs )
		return qfalse;
	// ao alcance do sabre, golpear quem está com a mão ocupada resolve melhor
	if ( skill >= 2 && !st->holding && Distance( e->client->ps.origin, ps->origin ) <= RS_AI_STRIKE )
		return qfalse;
	if ( !st->boltBlock || !RS_CanBlockLightning( e, ent ) ) {
		if ( skill >= 2 && now >= st->dodgeUntil && Q_irand( 1, 100 ) <= pr->shotDodge ) {
			st->dodgeUntil = now + 400;
			st->dodgeDir = Q_irand( 0, 1 ) ? 1 : -1;
		}
		return qfalse;
	}
	if ( !st->holding && !st->pressAt ) {
		st->shotHold = qtrue;
		st->pressAt = now;
		if ( rs_debug.integer >= 2 )
			RS_DebugPrint( ent, e, "^3RESOLVE^7 bot %s ^7(nivel %d) ergue a guarda contra o relampago", RS_Name( ent ), skill );
	}
	if ( st->releaseAt < now + 250 )
		st->releaseAt = now + 250;
	return qtrue;
}

/*
Decide o que fazer com os tiros. Usa a mesma guarda dos golpes (holding,
pressAt, releaseAt): aqui só se marca quando apertar e quando soltar.
*/
static void RS_AIShots( gentity_t *ent, rsAIState_t *st, int skill, qboolean swordThreat ) {
	const rsAIProfile_t	*pr = &rsAIProfile[skill];
	playerState_t		*ps = &ent->client->ps;
	gentity_t			*shot, *shooter;
	int					now = level.time, eta = 0, side = 1, id = 0, damage = 0, posture, max = RS_PostureMax(), redAt, guardMs;
	qboolean			block = qfalse, sniper = qfalse;
	int					keep = pr->shotKeep;

	if ( !st->holding && !st->pressAt )
		st->shotHold = qfalse;
	if ( !rsParams.rs_botShots || RS_PostureBroken( ps ) )
		return;

	// --- Postura: para de defender antes de quebrar, e só volta depois de baixar
	posture = max > 0 ? ps->stats[STAT_RS_POSTURE] * 100 / max : 0;
	if ( posture >= pr->shotLimit )
		st->shotRest = qtrue;
	else if ( posture <= pr->shotLimit - pr->shotResume )
		st->shotRest = qfalse;

	redAt = rsParams.rs_blockNormalMax;
	if ( ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ) && rsParams.rs_heavyNormalMax > redAt )
		redAt = rsParams.rs_heavyNormalMax;
	guardMs = RS_GuardMs( ps );

	if ( swordThreat ) {	// golpe de sabre vindo: é ele que manda na guarda
		st->shotHold = qfalse;
		return;
	}
	if ( RS_AILightning( ent, st, skill ) )
		return;

	shot = RS_AIFindShot( ent, &eta, &side );
	if ( shot ) {
		shooter = ( shot->r.ownerNum >= 0 && shot->r.ownerNum < ENTITYNUM_WORLD ) ? &g_entities[shot->r.ownerNum] : NULL;
		block = RS_AIShotBlockable( shot );
		damage = shot->damage;
		id = shot->s.pos.trTime * 64 + ( shot->s.number & 63 );
	}
	else if ( skill >= 3 && ( shooter = RS_AIFindSniper( ent ) ) != NULL ) {
		sniper = block = qtrue;
		damage = 30;
		id = -1 - shooter->s.number - ( now / 1500 ) * 64;	// decide de novo de tempos em tempos
		eta = 0;
	}
	else
		shooter = NULL;

	if ( shot || sniper ) {
		vec3_t from;

		if ( now - st->shotLast > RS_AI_SHOT_MEMORY )
			st->shotSince = now;	// começou a rajada: demora para reagir
		st->shotLast = now;
		VectorSubtract( shot ? shot->r.currentOrigin : shooter->client->ps.origin, ps->origin, from );
		from[2] = 0.0f;
		if ( VectorNormalize( from ) > 1.0f )
			VectorCopy( from, st->shotDir );
	}

	// --- a guarda que já está erguida contra tiros
	if ( st->holding && st->shotHold ) {
		// 1.3.2: guarda que só defendeu tiros não fica livre: para o tempo recomeçar do zero,
		// ela precisa ficar solta o tempo da trava inteiro
		const int		off = rsParams.rs_guardResume ? RS_AIPressLock( ps ) : 50;
		const qboolean	gap = ( !shot || eta > off + 110 ) ? qtrue : qfalse;
		qboolean		renew = qfalse;

		if ( skill >= 2 && ( st->shotRest || ( shot && block && ps->stats[STAT_RS_POSTURE] + RS_AIShotCost( ps, damage, redAt ) >= max ) ) ) {
			// mais um tiro quebra (ou chegou ao limite dele): larga a guarda e sai da frente
			st->holding = qfalse;
			st->pressAt = 0;
			st->shotHold = qfalse;
			st->shotRest = qtrue;
			st->dodgeUntil = now + 500;
			st->dodgeDir = side;
			if ( rs_debug.integer >= 2 )
				RS_DebugPrint( ent, shooter ? shooter : ent, "^3RESOLVE^7 bot %s ^7(nivel %d) parou de defender tiros: postura %d", RS_Name( ent ), skill, ps->stats[STAT_RS_POSTURE] );
			return;
		}
		if ( skill == 2 )
			renew = ( guardMs > redAt + 400 ) ? qtrue : qfalse;	// só percebe depois de entrar no vermelho
		else if ( skill >= 3 )
			renew = ( ( guardMs > redAt - 400 - off * 2 && gap ) || guardMs > redAt - 60 ) ? qtrue : qfalse;
		if ( renew ) {
			st->holding = qfalse;
			st->pressAt = now + off;	// solta e ergue de novo; se vier tiro no meio, sai da linha
			if ( !gap && skill >= 3 ) {
				st->dodgeUntil = st->pressAt;
				st->dodgeDir = side;
			}
			if ( st->releaseAt < st->pressAt + 250 )
				st->releaseAt = st->pressAt + 250;
			return;
		}
	}

	if ( !shot && !sniper )
		return;
	if ( now - st->shotSince < pr->reactMs )
		return;		// ainda não reagiu

	// já alcança o atirador: atacar resolve melhor que se defender
	if ( skill >= 2 && shooter && shooter->client && shooter->health > 0
		&& Distance( shooter->client->ps.origin, ps->origin ) <= RS_AI_STRIKE + 20 )
		return;

	// tiros espaçados: dá para baixar a guarda entre um e outro e buscar o perfeito no próximo
	if ( id != st->shotId && !sniper ) {
		st->shotGap = now + eta - st->shotArrive;
		st->shotArrive = now + eta;
	}
	if ( !sniper && pr->shotPerfect > 0 && st->shotGap >= rsParams.rs_pbMashLock + rsParams.rs_pbWindow + 50
		&& st->shotGap <= RS_AI_SHOT_MEMORY && Q_irand( 1, 100 ) <= pr->shotPerfect )
		keep = 80;

	if ( id == st->shotId ) {
		if ( sniper && st->holding && st->shotHold )
			st->releaseAt = now + pr->shotKeep;
		return;		// já decidiu sobre este
	}
	st->shotId = id;

	if ( block && !InFront( shot ? shot->r.currentOrigin : shooter->client->ps.origin, ps->origin, ps->viewangles, RS_BlockArcDot() ) )
		block = qfalse;		// vem de fora do arco da guarda
	if ( block && skill >= 2 && ( st->shotRest || ps->stats[STAT_RS_POSTURE] + RS_AIShotCost( ps, damage, redAt ) >= max ) )
		block = qfalse;
	if ( block && !( st->holding && st->shotHold ) && Q_irand( 1, 100 ) > pr->shotBlock )
		block = qfalse;		// este passou batido

	if ( !block ) {
		if ( Q_irand( 1, 100 ) <= pr->shotDodge ) {
			st->dodgeUntil = now + ( eta > 250 ? eta + 50 : 300 );
			st->dodgeDir = side;
		}
		return;
	}

	if ( st->holding || st->pressAt ) {	// já na guarda (ou quase): segura por mais este
		if ( st->releaseAt < now + eta + keep )
			st->releaseAt = now + eta + keep;
		return;
	}

	st->shotHold = qtrue;
	if ( !sniper && Q_irand( 1, 100 ) <= pr->shotPerfect && RS_MsSinceRelease( ps ) + eta >= rsParams.rs_pbMashLock + rsParams.rs_pbWindow ) {
		// perfeito: aperta para a janela pegar o tiro, com o erro do nível, e solta logo (dá tempo de repetir no próximo)
		int mean, var, before;

		RS_AIError( skill, &mean, &var );
		before = rsParams.rs_pbWindow / 2 + mean + Q_irand( -var, var );
		if ( before < 10 )
			before = 10;
		st->pressAt = now + eta - before;
		if ( st->pressAt < now )
			st->pressAt = now;
		st->releaseAt = now + eta + 80;
	}
	else {
		st->pressAt = now;
		st->releaseAt = now + eta + keep;
	}
	if ( rs_debug.integer >= 2 )
		RS_DebugPrint( ent, shooter ? shooter : ent, "^3RESOLVE^7 bot %s ^7(nivel %d) vai defender um tiro: chega em %d ms, aperta em %d ms, postura %d",
			RS_Name( ent ), skill, eta, st->pressAt - now, ps->stats[STAT_RS_POSTURE] );
}

static gentity_t *RS_AIFoe( gentity_t *ent ) {
	return ( ent->s.number < MAX_CLIENTS && ( ent->r.svFlags & SVF_BOT ) ) ? RS_BotEnemyOf( ent->s.number ) : NULL;
}

/*
===========================================================================
RS_AIUserCmd

Ajusta o comando de um bot ou NPC antes do movimento: aperta e solta o
bloqueio, finta, segura o ataque enquanto se defende, recua com a postura
alta, faz o contra-ataque rápido e (bots) luta como duelista.
===========================================================================
*/
void RS_AIUserCmd( gentity_t *ent, usercmd_t *ucmd ) {
	const rsAIProfile_t	*pr;
	rsAIState_t			*st;
	playerState_t		*ps;
	gentity_t			*threat, *foe = NULL;
	int					now = level.time, skill;
	float				foeDist = 0.0f;
	vec3_t				foeDir;
	qboolean			duel = qfalse;

	if ( !rsParams.rs_enable || !ent || !ent->client || !ucmd )
		return;
	if ( ent->s.number >= MAX_GENTITIES )
		return;

	st = &rsAI[ent->s.number];
	ps = &ent->client->ps;

	// 1.2.0: bot com arma de fogo mira para atirar, e segue na mira entre um tiro e outro
	if ( RS_GunRule( ps ) ) {
		if ( ( ucmd->buttons & ( BUTTON_ATTACK | BUTTON_ALT_ATTACK ) ) || ps->zoomMode )
			st->aimUntil = now + 1500;
		if ( st->aimUntil > now && st->aimUntil <= now + 1500 )
			ucmd->buttons |= BUTTON_RS_BLOCK;
	}

	if ( ps->stats[STAT_HEALTH] <= 0 || ps->weapon != WP_SABER || BG_SabersOff( ps ) || ps->saberInFlight ) {
		st->holding = qfalse;
		st->pressAt = 0;
		st->counterStage = 0;
		st->threat = -1;
		st->phase = RS_DUEL_SPACE;
		st->nextAttack = 0;
		return;
	}

	skill = RS_AISkill( ent );
	pr = &rsAIProfile[skill];
	st->feintNow = qfalse;
	ucmd->buttons &= ~BUTTON_RS_KICK;

	// --- 1 e 2: golpe novo de um inimigo? estima o contato e marca a hora de apertar
	threat = RS_AIFindThreat( ent );
	if ( threat ) {
		int swing = threat->client->ps.stats[STAT_RS_SWING];

		if ( threat->s.number != st->threat || swing < st->lastSwing ) {
			int kind = RS_AISwingKind( &threat->client->ps );
			int impact = ( BG_KickMove( threat->client->ps.saberMove ) ? RS_AI_KICK_IMPACT : RS_AIImpactMs( st, threat->client->ps.fd.saberAnimLevel, kind ) ) - ( swing - 1 );
			int mean, var, early = 0, press, chance;

			if ( impact < 0 )
				impact = 0;
			st->threatKind = kind;
			st->impactAt = now + impact;
			st->feintTried = qfalse;
			st->swings++;
			RS_AIError( skill, &mean, &var );
			chance = rsParams.rs_botEarlyChance * skill;	// Aprendiz N, Cavaleiro 2N, Mestre 3N
			if ( rsParams.rs_botEarlyChance > 0 && skill < RS_AI_LEVELS )
				early = ( Q_irand( 1, chance ) == 1 );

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
					if ( skill >= 2 && press - now >= RS_AIPressLock( ps ) ) {
						st->holding = qfalse;	// 1.3.2: se esta guarda defendeu algo, dá tempo quase sempre
						st->pressAt = press;
					}
					if ( st->releaseAt < now + impact + RS_AI_RELEASE_AFTER )
						st->releaseAt = now + impact + RS_AI_RELEASE_AFTER;
				}
				else {
					st->pressAt = press;
					st->releaseAt = now + impact + RS_AI_RELEASE_AFTER;
				}

				// às vezes recua para o golpe passar no vazio (a guarda continua marcada)
				if ( pr->stepBack > 0 && Q_irand( 1, 100 ) <= pr->stepBack )
					st->stepBackUntil = now + impact + 100;
			}

			if ( rs_debug.integer >= 2 )
				RS_DebugPrint( threat, ent, "^3RESOLVE^7 bot %s ^7(nivel %d) viu o golpe de %s^7: contato em ~%d ms, aperta em %d ms%s%s",
					RS_Name( ent ), skill, RS_Name( threat ), impact, press - now,
					kind == RS_AI_CHAIN ? " (encadeado)" : "", early ? " (cedo de proposito)" : "" );
		}
		st->threat = threat->s.number;
		st->lastSwing = swing;
	}
	else {
		// 8: o golpe que vinha sumiu antes de chegar (finta): perceber e não erguer a guarda à toa
		if ( st->threat >= 0 && st->threat < MAX_GENTITIES && st->pressAt && !st->holding && pr->feintSee > 0 ) {
			gentity_t *old = &g_entities[st->threat];

			if ( old->client && old->client->ps.stats[STAT_RS_SWING] <= 0 && Q_irand( 1, 100 ) <= pr->feintSee ) {
				st->pressAt = 0;
				st->releaseAt = 0;
				st->stepBackUntil = 0;
			}
		}
		st->threat = -1;
		st->lastSwing = 0;
	}

	// --- tiros (1.3.0)
	RS_AIShots( ent, st, skill, ( threat || ( !st->shotHold && ( st->pressAt || st->holding ) ) ) ? qtrue : qfalse );

	// --- 4: aperta e solta na hora marcada. No meio do próprio golpe: finta
	// ou swingblock (a guarda sobe quando o golpe acaba; no ar não vale).
	if ( st->pressAt && now >= st->pressAt ) {
		if ( RS_AICanStartGuard( ps ) ) {
			st->holding = qtrue;
			st->holdSince = now;
			st->pressAt = 0;
		}
		else if ( !st->feintTried && RS_AICanFeint( ps, pr, qtrue ) ) {
			qboolean mineFirst = qfalse;

			st->feintTried = qtrue;
			if ( pr->tradeAware ) {	// o golpe do bot chega antes? então ele interrompe o outro
				int left = RS_AIImpactMs( st, ps->fd.saberAnimLevel, st->ownKind ) - ( ps->stats[STAT_RS_SWING] - 1 );
				mineFirst = ( rsParams.rs_interrupt && now + left + 30 < st->impactAt ) ? qtrue : qfalse;
			}
			if ( !mineFirst && Q_irand( 1, 100 ) <= pr->feintSave ) {
				st->feintNow = qtrue;
				if ( rs_debug.integer >= 2 )
					RS_DebugPrint( ent, ent, "^3RESOLVE^7 bot %s ^7fintou o proprio golpe para defender", RS_Name( ent ) );
			}
		}
		// sem fintar: swingblock (segura durante o golpe e a guarda sobe no fim);
		// no ar não vale, então espera o golpe acabar com a tecla solta
		if ( !st->feintNow && st->pressAt && rsParams.rs_swingBlock && ps->stats[STAT_RS_SWING] > 0
			&& ps->groundEntityNum != ENTITYNUM_NONE )
		{
			st->holding = qtrue;
			st->holdSince = now;
			st->pressAt = 0;
		}
	}
	if ( st->holding ) {
		if ( now >= st->releaseAt )
			st->holding = qfalse;
		else if ( ps->stats[STAT_RS_GUARD] <= 0 && now - st->holdSince >= 100 && RS_AICanStartGuard( ps )
			&& st->counterStage == 0 )
		{	// a tecla está apertada mas a guarda não subiu: solta e aperta de novo
			st->holding = qfalse;
			st->pressAt = now + 1;
		}
	}

	// --- 1.3.2: depois do próprio perfeito, golpear (mais dano) ou chutar (mais Postura, e derruba)?
	if ( st->kickUntil && !RS_AIDoKick( ent, ucmd, st, RS_AIFoe( ent ) ) )
		st->kickUntil = 0;
	else if ( !st->kickUntil && st->counterStage == 0 && st->holding && skill >= 2 && ent->client->rs.counterUntil > now
		&& st->counterSeen != ent->client->rs.counterUntil && RS_AICanKick( ps ) )
	{
		foe = RS_AIFoe( ent );
		st->counterSeen = ent->client->rs.counterUntil;	// decide uma vez por perfeito
		if ( foe && foe->client && RS_OffBalance( &foe->client->ps )
			&& Distance( foe->client->ps.origin, ps->origin ) < RS_AI_KICK_RANGE + 30
			&& Q_irand( 1, 100 ) <= ( ( skill >= 3 && foe->client->ps.stats[STAT_RS_POSTURE] + rsParams.rs_kickPerfect >= RS_PostureMax() ) ? 95 : pr->kick ) )
		{	// com a Postura dele no limite, o chute quebra
			st->kickUntil = now + 450;
			if ( rs_debug.integer >= 2 )
				RS_DebugPrint( ent, foe, "^3RESOLVE^7 bot %s ^7escolheu o chute depois do perfeito", RS_Name( ent ) );
			if ( !RS_AIDoKick( ent, ucmd, st, foe ) )
				st->kickUntil = 0;
		}
	}
	if ( st->kickUntil )
		return;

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
	// 1.3.2: a barra não zera mais na quebra. Para o bot não passar meio minuto só fugindo, ele se
	// recompõe por RS_AI_RETREAT_MS, luta por outro tanto e recua de novo se ainda precisar.
	if ( rsParams.rs_botHighPosture > 0 && ps->stats[STAT_RS_POSTURE] >= rsParams.rs_botHighPosture ) {
		if ( !st->retreatSince || now - st->retreatSince >= RS_AI_RETREAT_MS * 2 || now < st->retreatSince )
			st->retreatSince = now;
		if ( now - st->retreatSince < RS_AI_RETREAT_MS )
			st->retreatUntil = now + 1500;
	}
	else
		st->retreatSince = 0;

	// --- 1.3.1: a própria postura quebrou: passado o empurrão, foge do golpe decisivo (o Aprendiz se perde)
	if ( RS_PostureBroken( ps ) && skill >= 2 && rsParams.rs_breakMove > 0 && ent->s.number < MAX_CLIENTS && ( ent->r.svFlags & SVF_BOT )
		&& ps->groundEntityNum != ENTITYNUM_NONE && !ps->m_iVehicleNum ) {
		vec3_t	to;

		foe = RS_BotEnemyOf( ent->s.number );
		if ( foe && foe->client && foe->health > 0 ) {
			VectorSubtract( foe->client->ps.origin, ps->origin, to );
			to[2] = 0.0f;
			if ( VectorNormalize( to ) > 1.0f )
				RS_AIMove( ent, ucmd, to, -1.0f, skill >= 3 ? ( ( ent->s.number & 1 ) ? 0.45f : -0.45f ) : 0.0f, qfalse );
		}
		ucmd->buttons &= ~( BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_RS_BLOCK );
	}

	// --- duelo (bots): distância, investidas pensadas, finta de leitura
	if ( rsParams.rs_botDuel && ent->s.number < MAX_CLIENTS && ( ent->r.svFlags & SVF_BOT ) && !RS_PostureBroken( ps ) ) {
		foe = RS_BotEnemyOf( ent->s.number );
		duel = RS_AIDuelTarget( ent, foe, &foeDist, foeDir );
	}
	if ( duel )
		RS_AIDuel( ent, ucmd, st, skill, foe, foeDist, foeDir );
	else {
		st->phase = RS_DUEL_SPACE;
		st->nextAttack = 0;
		if ( st->retreatUntil > now && !RS_PostureBroken( ps ) ) {
			if ( ps->groundEntityNum != ENTITYNUM_NONE && !ps->m_iVehicleNum ) {	// 1.3.2: contorna a parede
				vec3_t	ang, look;

				VectorSet( ang, 0.0f, ps->viewangles[YAW], 0.0f );
				AngleVectors( ang, look, NULL, NULL );
				RS_AIMove( ent, ucmd, look, -1.0f, 0.0f, qfalse );
			}
			else if ( ucmd->forwardmove > -100 )
				ucmd->forwardmove = -100;
			if ( st->retreatUntil > now )	// encurralado, RS_AIMove desiste do recuo
				ucmd->buttons &= ~BUTTON_ATTACK;
		}
		// tiros (1.3.0): sai da linha, ou anda devagar na guarda (pesada: custa metade)
		if ( ent->s.number < MAX_CLIENTS && !RS_PostureBroken( ps ) && ps->groundEntityNum != ENTITYNUM_NONE && !ps->m_iVehicleNum ) {
			if ( st->dodgeUntil > now && !st->holding )
				RS_AIMove( ent, ucmd, st->shotDir, skill >= 3 ? 0.5f : 0.0f, (float)st->dodgeDir, qfalse );
			else if ( st->holding && st->shotHold && pr->heavyGuard ) {
				if ( ucmd->forwardmove > RS_AI_WALK_MOVE )
					ucmd->forwardmove = RS_AI_WALK_MOVE;
				else if ( ucmd->forwardmove < -RS_AI_WALK_MOVE )
					ucmd->forwardmove = -RS_AI_WALK_MOVE;
				if ( ucmd->rightmove > RS_AI_WALK_MOVE )
					ucmd->rightmove = RS_AI_WALK_MOVE;
				else if ( ucmd->rightmove < -RS_AI_WALK_MOVE )
					ucmd->rightmove = -RS_AI_WALK_MOVE;
				if ( ucmd->upmove > 0 )
					ucmd->upmove = 0;
				ucmd->buttons |= BUTTON_WALKING;
			}
		}
	}

	// --- finta neste quadro: só a finta (a guarda sobe no próximo, num aperto novo)
	if ( st->feintNow ) {
		ucmd->buttons |= BUTTON_RS_FEINT;
		ucmd->buttons &= ~( BUTTON_ATTACK | BUTTON_RS_BLOCK );
		return;
	}
	ucmd->buttons &= ~BUTTON_RS_FEINT;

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
