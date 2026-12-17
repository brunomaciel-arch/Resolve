/*
===========================================================================
CADENCE — código do servidor que não pertence a uma função do jogo base:
inicialização do jogador e o comando /cad_info.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: arquivo novo do mod

#include "g_local.h"
#include "cad_main.h"
#include "cad_block.h"
#include "w_saber.h"

void WP_SaberBlockNonRandom( gentity_t *self, vec3_t hitloc, qboolean missileBlock );
float CAD_BlockArcDot( void );
qboolean BG_SabersOff( playerState_t *ps );
qboolean PM_InKnockDown( playerState_t *ps );
int BG_BrokenParryForAttack( int move );
int BG_BrokenParryForParry( int move );
qboolean saberKnockOutOfHand( gentity_t *saberent, gentity_t *saberOwner, vec3_t velocity );

// CADENCE: conferências em tempo de compilação. Se alguma falhar, o build
// para com erro em vez de gerar um mod que quebra a rede.
typedef char cad_assert_stat_weapons[ ( STAT_WEAPONS == 4 ) ? 1 : -1 ];
typedef char cad_assert_stats_fit[ ( STAT_CAD_SWING < MAX_STATS ) ? 1 : -1 ];
typedef char cad_assert_button_fits[ ( CAD_FEINT_BUTTON_INDEX < 16 ) ? 1 : -1 ];

/*
===========================================================================
Tabela das cvars (nome, padrão e descrição), gerada a partir de cad_cvars.h
===========================================================================
*/

typedef struct cadCvarInfo_s {
	vmCvar_t	*cv;
	const char	*name;
	const char	*defVal;
	const char	*desc;
} cadCvarInfo_t;

static const cadCvarInfo_t cadCvars[] = {
	#define CAD_CVAR( name, defVal, flags, desc ) { & name, #name, defVal, desc },
		#include "cad_cvars.h"
	#undef CAD_CVAR
};
static const size_t cadNumCvars = ARRAY_LEN( cadCvars );

/*
===========================================================================
Saída de texto: junta as linhas em blocos para não estourar a fila de
comandos do cliente (um "print" por linha poderia derrubar a conexão).
===========================================================================
*/

#define CAD_OUT_CHUNK 900

typedef struct cadOut_s {
	int		clientNum;		// -1 = console do servidor
	char	buf[CAD_OUT_CHUNK + 256];
	size_t	len;
} cadOut_t;

static void CAD_OutFlush( cadOut_t *out ) {
	if ( !out->len )
		return;

	if ( out->clientNum < 0 )
		trap->Print( "%s", out->buf );
	else
		trap->SendServerCommand( out->clientNum, va( "print \"%s\"", out->buf ) );

	out->buf[0] = '\0';
	out->len = 0;
}

static void QDECL CAD_OutLine( cadOut_t *out, const char *fmt, ... ) {
	char	line[256];
	va_list	ap;
	size_t	n;
	char	*p;

	va_start( ap, fmt );
	Q_vsnprintf( line, sizeof( line ), fmt, ap );
	va_end( ap );

	CAD_ToAscii( line );

	// aspas quebrariam o comando "print" enviado ao cliente
	for ( p = line; *p; p++ ) {
		if ( *p == '"' )
			*p = '\'';
	}

	n = strlen( line );
	if ( out->len + n >= CAD_OUT_CHUNK )
		CAD_OutFlush( out );

	Q_strcat( out->buf, sizeof( out->buf ), line );
	out->len = strlen( out->buf );
}

static const cadCvarInfo_t *CAD_FindCvar( const char *name ) {
	size_t i;

	for ( i = 0; i < cadNumCvars; i++ ) {
		if ( !Q_stricmp( cadCvars[i].name, name ) )
			return &cadCvars[i];
	}
	return NULL;
}

/*
===========================================================================
/cad_info              versão e valores atuais de todas as cvars
/cad_info <cvar>       valor, padrão e descrição de uma cvar
/cad_info tudo         todas as cvars com descrição
===========================================================================
*/

static void CAD_PrintInfo( int clientNum, const char *arg ) {
	cadOut_t			out;
	size_t				i;
	const cadCvarInfo_t	*c;
	qboolean			verbose = qfalse;

	memset( &out, 0, sizeof( out ) );
	out.clientNum = clientNum;

	if ( arg && arg[0] ) {
		if ( !Q_stricmp( arg, "tudo" ) || !Q_stricmp( arg, "all" ) ) {
			verbose = qtrue;
		}
		else {
			c = CAD_FindCvar( arg );
			if ( !c ) {
				CAD_OutLine( &out, "^1CADENCE:^7 cvar '%s' não existe no servidor. Use /cad_info para ver a lista.\n", arg );
			}
			else {
				CAD_OutLine( &out, "^3%s^7 = ^5%s^7  (padrão %s)\n", c->name, c->cv->string, c->defVal );
				CAD_OutLine( &out, "  %s\n", c->desc );
			}
			CAD_OutFlush( &out );
			return;
		}
	}

	CAD_OutLine( &out, "^3%s^7 %s ^7- servidor\n", CAD_NAME, CAD_VERSION );
	CAD_OutLine( &out, "Combate do mod: %s\n", cad_enable.integer ? "^2LIGADO^7" : "^1DESLIGADO^7 (bloqueio automático do JKA)" );

	for ( i = 0; i < cadNumCvars; i++ ) {
		c = &cadCvars[i];
		if ( c->cv == &cad_version )
			continue;

		// asterisco amarelo = valor diferente do padrão
		CAD_OutLine( &out, "  %-26s %8s%s\n", c->name, c->cv->string,
			Q_stricmp( c->cv->string, c->defVal ) ? va( " ^3*^7 (padrão %s)", c->defVal ) : "" );
		if ( verbose )
			CAD_OutLine( &out, "      ^7%s\n", c->desc );
	}

	CAD_OutLine( &out, "^3*^7 = alterado. Detalhes: /cad_info <cvar>  |  descrições: /cad_info tudo\n" );
	CAD_OutFlush( &out );
}

void Cmd_CadInfo_f( gentity_t *ent ) {
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if ( trap->Argc() > 1 )
		trap->Argv( 1, arg, sizeof( arg ) );

	CAD_PrintInfo( ent - g_entities, arg );
}

void Svcmd_CadInfo_f( void ) {
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if ( trap->Argc() > 1 )
		trap->Argv( 1, arg, sizeof( arg ) );

	CAD_PrintInfo( -1, arg );
}

/*
===========================================================================
Inicialização
===========================================================================
*/

int CAD_StaminaMax( void ) {
	int max = cad_staminaMax.integer;

	if ( max < 1 )
		max = 1;
	if ( max > CAD_STAT_MAXVALUE )
		max = CAD_STAT_MAXVALUE;
	return max;
}

// Chamado em ClientSpawn: o jogador nasce com stamina cheia, guarda solta e sem golpe.
void CAD_ClientSpawn( gentity_t *ent ) {
	playerState_t *ps;

	if ( !ent || !ent->client )
		return;

	ps = &ent->client->ps;
	ps->stats[STAT_CAD_STAMINA] = CAD_StaminaMax();
	ps->stats[STAT_CAD_GUARD] = -CAD_STAT_MAXVALUE;	// "soltou há muito tempo": o primeiro aperto pode dar perfeito
	ps->stats[STAT_CAD_BREAK] = 0;
	ps->stats[STAT_CAD_FLAGS] = 0;
	ps->stats[STAT_CAD_SWING] = 0;
	ent->client->cad.nextRegen = level.time + ( cadParams.cad_staminaRegenInterval > 0 ? cadParams.cad_staminaRegenInterval : 0 );
	ent->client->cad.prevGuard = ps->stats[STAT_CAD_GUARD];
	ent->client->cad.prevBreak = 0;
	ent->client->cad.prevSwing = 0;
}

// Copia as cvars para cadParams. Chamado na inicialização e a cada quadro.
void CAD_UpdateParams( void ) {
	#define CAD_CVAR( name, defVal, flags, desc ) cadParams.name = name.integer;
		#include "cad_cvars.h"
	#undef CAD_CVAR
}

// Chamado em G_InitGame, depois do registro das cvars.
void CAD_Init( void ) {
	CAD_UpdateParams();
	trap->Print( "^3%s^7 %s carregado (combate %s). Digite /cad_info para ver os valores.\n",
		CAD_NAME, CAD_VERSION, cad_enable.integer ? "ligado" : "desligado" );
}

/*
===========================================================================
Combate
===========================================================================
*/

#define CAD_IDLE_DAMAGE		1	// dano de toque com o sabre parado (SABER_NONATTACK_DAMAGE)
#define CAD_HIT_DEBOUNCE	300	// ms em que o mesmo golpe não é resolvido de novo depois de um bloqueio

static qboolean CAD_IsHuman( gentity_t *ent ) {
	return ( ent && ent->client && ent->s.number < MAX_CLIENTS && !( ent->r.svFlags & SVF_BOT ) ) ? qtrue : qfalse;
}

// Mensagem do cad_debug para os jogadores humanos envolvidos (ou para o console do servidor).
static void QDECL CAD_DebugPrint( gentity_t *a, gentity_t *b, const char *fmt, ... ) {
	char	text[700];
	char	*p;
	va_list	ap;
	qboolean sent = qfalse;

	if ( !cad_debug.integer )
		return;

	va_start( ap, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );

	CAD_ToAscii( text );
	for ( p = text; *p; p++ ) {
		if ( *p == '"' )
			*p = '\'';
	}

	if ( CAD_IsHuman( a ) ) {
		trap->SendServerCommand( a->s.number, va( "print \"%s\n\"", text ) );
		sent = qtrue;
	}
	if ( b != a && CAD_IsHuman( b ) ) {
		trap->SendServerCommand( b->s.number, va( "print \"%s\n\"", text ) );
		sent = qtrue;
	}
	if ( !sent )
		trap->Print( "%s\n", text );
}

/*
Mensagem do cad_debug sobre o próprio jogador (aperto, quebra, golpe).
Só vai para jogadores humanos: os bots não enchem o console.
Nível 1 = eventos importantes; nível 2 = também cada aperto e cada golpe.
*/
static void QDECL CAD_DebugSelf( gentity_t *ent, int level, const char *fmt, ... ) {
	char	text[512];
	char	*p;
	va_list	ap;

	if ( cad_debug.integer < level || !CAD_IsHuman( ent ) )
		return;

	va_start( ap, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );

	CAD_ToAscii( text );
	for ( p = text; *p; p++ ) {
		if ( *p == '"' )
			*p = '\'';
	}
	trap->SendServerCommand( ent->s.number, va( "print \"%s\n\"", text ) );
}

/*
Compara os valores do mod com os do quadro anterior e avisa no cad_debug
o que começou ou terminou: guarda erguida, anti-spam, guarda quebrada,
abertura de especial e golpes (com a stamina, já que ainda não há HUD).
*/
static void CAD_DebugEvents( gentity_t *ent ) {
	gclient_t	*client = ent->client;
	int			guard = client->ps.stats[STAT_CAD_GUARD];
	int			brk = client->ps.stats[STAT_CAD_BREAK];
	int			swing = client->ps.stats[STAT_CAD_SWING];
	int			flags = client->ps.stats[STAT_CAD_FLAGS];
	int			stamina = client->ps.stats[STAT_CAD_STAMINA];

	if ( cad_debug.integer ) {
		// guarda erguida agora
		if ( guard > 0 && client->cad.prevGuard <= 0 ) {
			if ( flags & CAD_FLAG_MASHLOCK )
				CAD_DebugSelf( ent, 1, "^3CADENCE^7 ANTI-SPAM | soltou e apertou em menos de %d ms: este bloqueio não pode ser perfeito | stamina %d",
					cadParams.cad_pbMashLock, stamina );
			else
				CAD_DebugSelf( ent, 2, "^3CADENCE^7 guarda erguida (-%d) | stamina %d", cadParams.cad_blockEnterCost, stamina );
		}

		// guarda quebrada ou abertura começou
		if ( brk > 0 && client->cad.prevBreak <= 0 ) {
			if ( flags & CAD_FLAG_EXPOSED )
				CAD_DebugSelf( ent, 1, "^3CADENCE^7 ABERTURA | golpe especial: %d ms sem bloquear nem atacar | stamina %d", brk, stamina );
			else
				CAD_DebugSelf( ent, 1, "^3CADENCE^7 GUARDA QUEBRADA | stamina zerou: %d ms sem bloquear", brk );
		}

		// acabou
		if ( brk <= 0 && client->cad.prevBreak > 0 )
			CAD_DebugSelf( ent, 1, "^3CADENCE^7 guarda livre de novo (solte e aperte o bloqueio) | stamina %d", stamina );

		// golpe novo
		if ( swing > 0 && ( client->cad.prevSwing <= 0 || swing < client->cad.prevSwing ) )
			CAD_DebugSelf( ent, 2, "^3CADENCE^7 golpe%s | stamina %d", CAD_IsSpecialMove( client->ps.saberMove ) ? " especial" : "", stamina );
	}

	client->cad.prevGuard = guard;
	client->cad.prevBreak = brk;
	client->cad.prevSwing = swing;
}

static const char *CAD_Name( gentity_t *ent ) {
	if ( ent->client && ent->client->pers.netname[0] )
		return ent->client->pers.netname;
	if ( ent->NPC_type && ent->NPC_type[0] )
		return ent->NPC_type;
	return "?";
}

// O defensor está virado para o atacante? (cad_blockArc graus à frente)
static qboolean CAD_InBlockArc( gentity_t *defender, gentity_t *attacker ) {
	float arc = (float)cadParams.cad_blockArc;
	float threshold;

	if ( arc >= 360.0f )
		return qtrue;
	if ( arc <= 0.0f )
		return qfalse;

	threshold = CAD_BlockArcDot();
	return InFront( attacker->client->ps.origin, defender->client->ps.origin, defender->client->ps.viewangles, threshold );
}

// Limite do produto escalar usado por WP_SaberCanBlock (tiros e golpes sem CAD_SaberHit).
float CAD_BlockArcDot( void ) {
	float arc = (float)cadParams.cad_blockArc;
	float dot;

	if ( arc >= 360.0f )
		return -1.01f;
	if ( arc <= 0.0f )
		return 1.01f;
	dot = cosf( DEG2RAD( arc * 0.5f ) );
	if ( fabsf( dot ) < 0.0001f )
		dot = 0.0f;	// 180 graus: exatamente de lado já é "costas", como no JKA
	return dot;
}

/*
CAD_Disarm: arranca o sabre do atacante (o mesmo desarme do JKA: ele só
pode puxar o sabre de volta depois de alguns segundos). Devolve qtrue se
o sabre saiu da mão.
*/
static qboolean CAD_Disarm( gentity_t *attacker, gentity_t *defender ) {
	gentity_t	*saberent;
	vec3_t		dir;

	if ( !attacker->client->ps.saberEntityNum || attacker->client->ps.saberInFlight )
		return qfalse;

	saberent = &g_entities[attacker->client->ps.saberEntityNum];

	// o sabre voa para longe de quem defendeu, um pouco para cima
	VectorSubtract( attacker->client->ps.origin, defender->client->ps.origin, dir );
	dir[2] = 0;
	if ( VectorNormalize( dir ) < 0.1f )
		AngleVectors( defender->client->ps.viewangles, dir, NULL, NULL );
	VectorScale( dir, 300.0f, dir );
	dir[2] = 200.0f;

	return saberKnockOutOfHand( saberent, attacker, dir );
}

/*
CAD_Stumble: tropeço curto de quem teve a guarda quebrada por um golpe.
Usa as animações de "golpe recebido no sabre" do JKA (LS_H1_*), na direção
de onde veio o golpe.
*/
static void CAD_Stumble( gentity_t *defender, vec3_t point ) {
	playerState_t	*ps = &defender->client->ps;
	int				parry;

	if ( ps->weapon != WP_SABER || ps->saberInFlight || BG_SabersOff( ps ) || PM_InKnockDown( ps ) )
		return;

	WP_SaberBlockNonRandom( defender, point, qfalse );	// só para saber o lado do golpe
	switch ( ps->saberBlocked ) {
	case BLOCKED_UPPER_RIGHT:	parry = LS_PARRY_UR; break;
	case BLOCKED_UPPER_LEFT:	parry = LS_PARRY_UL; break;
	case BLOCKED_LOWER_RIGHT:	parry = LS_PARRY_LR; break;
	case BLOCKED_LOWER_LEFT:	parry = LS_PARRY_LL; break;
	case BLOCKED_TOP:			parry = LS_PARRY_UP; break;
	default:					parry = LS_READY; break;
	}

	ps->saberMove = BG_BrokenParryForParry( parry );
	ps->saberBlocked = BLOCKED_PARRY_BROKEN;
}

/*
CAD_SaberHit

Um golpe de sabre (dmg > dano de toque) acertou o defensor ou o sabre dele.
Decide o resultado pelo tempo de guarda e aplica stamina, desequilíbrio,
desarme, contra-ataque, tropeço, interrupção e a animação de aparar.
Ajusta *dmg para o dano que passa.

Devolve -1 quando o golpe não é do CADENCE resolver (mod desligado, toque
parado, sem cliente); senão devolve o cadBlockResult_t.
*/
int CAD_SaberHit( gentity_t *attacker, gentity_t *defender, vec3_t point, int *dmg, qboolean unblockable ) {
	playerState_t		*dps, *aps;
	cadBlockResult_t	result;
	cadBlockOutcome_t	o;
	cadParams_t			p;
	int					guardMs, staminaBefore, atkStaminaBefore;
	qboolean			mash, heavy = qfalse, disarmed = qfalse, countered = qfalse, interrupted = qfalse;
	const char			*note = "";

	if ( !cadParams.cad_enable )
		return -1;
	if ( !attacker || !attacker->client || !defender || !defender->client || !dmg )
		return -1;
	if ( *dmg <= CAD_IDLE_DAMAGE )
		return -1;

	dps = &defender->client->ps;
	aps = &attacker->client->ps;

	guardMs = CAD_IsGuarding( dps ) ? CAD_GuardMs( dps ) : -1;
	mash = ( dps->stats[STAT_CAD_FLAGS] & CAD_FLAG_MASHLOCK ) ? qtrue : qfalse;

	if ( guardMs >= 0
		&& ( dps->weapon != WP_SABER || dps->saberInFlight || !dps->saberEntityNum
			|| BG_SabersOff( dps ) || PM_InKnockDown( dps ) || dps->forceHandExtend != HANDEXTEND_NONE ) )
	{	// a guarda caiu neste mesmo quadro (o pmove ainda não rodou)
		guardMs = -1;
		note = " (sem condição de bloquear)";
	}
	else if ( guardMs >= 0 && unblockable && !cadParams.cad_specialsBlockable ) {
		guardMs = -1;
		note = " (golpe especial)";
	}
	else if ( guardMs >= 0 && !CAD_InBlockArc( defender, attacker ) ) {
		guardMs = -1;
		note = " (pelas costas)";
	}
	else if ( guardMs < 0 ) {
		note = dps->stats[STAT_CAD_BREAK] > 0 ? " (guarda quebrada)" : " (tecla solta)";
	}

	// guarda pesada: andando devagar ou parado na guarda
	p = cadParams;
	if ( guardMs >= 0 && ( dps->stats[STAT_CAD_FLAGS] & CAD_FLAG_HEAVY ) ) {
		heavy = qtrue;
		CAD_HeavyParams( &p );
	}

	result = CAD_ResolveBlock( guardMs, dps->stats[STAT_CAD_STAMINA], mash, &p );
	o = CAD_BlockOutcome( result, &p );

	if ( result == CAD_BLOCK_NORMAL && mash && guardMs <= p.cad_pbWindow )
		note = " (anti-spam: soltou e apertou rápido demais)";

	// dano que passa
	if ( o.damagePercent < 100 )
		*dmg = ( *dmg * o.damagePercent ) / 100;

	// contra-ataque: golpe que passa logo depois de um perfeito do atacante tira mais dano
	if ( *dmg > 0 && attacker->client->cad.counterUntil > level.time ) {
		int bonus = cadParams.cad_counterBonus > 0 ? cadParams.cad_counterBonus : 0;
		*dmg = ( *dmg * ( 100 + bonus ) ) / 100;
		attacker->client->cad.counterUntil = 0;
		countered = qtrue;
	}

	// stamina
	staminaBefore = dps->stats[STAT_CAD_STAMINA];
	atkStaminaBefore = aps->stats[STAT_CAD_STAMINA];
	if ( o.defenderStamina )
		CAD_AddStamina( dps, o.defenderStamina );
	if ( o.attackerStamina )
		CAD_AddStamina( aps, o.attackerStamina );
	if ( o.guardBreak ) {
		defender->client->cad.prevBreak = 1;	// o cad_debug já conta a quebra aqui; não repetir no próximo quadro
		dps->stats[STAT_CAD_STAMINA] = 0;
		dps->stats[STAT_CAD_BREAK] = cadParams.cad_guardBreakTime > CAD_STAT_MAXVALUE ? CAD_STAT_MAXVALUE : ( cadParams.cad_guardBreakTime > 0 ? cadParams.cad_guardBreakTime : 0 );
		if ( dps->stats[STAT_CAD_GUARD] > 0 )
			dps->stats[STAT_CAD_GUARD] = -1;
		if ( cadParams.cad_breakStumble )
			CAD_Stumble( defender, point );
	}

	// perfeito: abre a janela de contra-ataque de quem defendeu
	if ( result == CAD_BLOCK_PERFECT && cadParams.cad_counterWindow > 0 )
		defender->client->cad.counterUntil = level.time + cadParams.cad_counterWindow;

	// perfeito contra quem está quase sem stamina: desarme
	if ( result == CAD_BLOCK_PERFECT && cadParams.cad_disarmStamina > 0 && atkStaminaBefore < cadParams.cad_disarmStamina )
		disarmed = CAD_Disarm( attacker, defender );

	// atacante: desequilíbrio ou rebote, e atraso (golpes especiais não quicam, só atrasam)
	if ( !disarmed && o.attackerBounce && BG_SaberInAttack( aps->saberMove ) && !BG_SaberInSpecial( aps->saberMove ) ) {
		if ( result == CAD_BLOCK_PERFECT && cadParams.cad_pbReaction == 1 ) {
			// desequilíbrio: o braço do atacante é jogado para trás (animação BOTH_V*)
			aps->saberMove = BG_BrokenParryForAttack( aps->saberMove );
			aps->saberBlocked = BLOCKED_PARRY_BROKEN;
			aps->weaponTime = 0;	// o pmove usa o tempo da animação de desequilíbrio
		}
		else {
			aps->saberBlocked = BLOCKED_ATK_BOUNCE;
		}
	}
	if ( o.attackerStaggerMs > 0 )
		aps->stats[STAT_CAD_FLAGS] |= CAD_FLAG_STAGGER;

	// interrupção: acertado no meio do próprio golpe, o golpe do defensor é cancelado
	if ( *dmg > 0 && cadParams.cad_interrupt
		&& BG_SaberInAttack( dps->saberMove ) && !CAD_IsSpecialMove( dps->saberMove ) )
	{
		dps->saberBlocked = BLOCKED_ATK_BOUNCE;
		interrupted = qtrue;
	}

	// defensor: animação de aparar
	if ( o.defenderParry && dps->weapon == WP_SABER ) {
		WP_SaberBlockNonRandom( defender, point, qfalse );
		dps->saberEventFlags |= SEF_PARRIED;
		aps->saberEventFlags |= SEF_BLOCKED;
	}

	// o mesmo golpe não é resolvido de novo logo em seguida
	if ( result == CAD_BLOCK_PERFECT || result == CAD_BLOCK_NORMAL || result == CAD_BLOCK_POOR )
		aps->saberAttackWound = level.time + CAD_HIT_DEBOUNCE;

	// cad_debug
	if ( cad_debug.integer ) {
		char guardText[48];
		char extraText[160] = "";

		if ( o.attackerStaggerMs > 0 && !disarmed )
			Q_strcat( extraText, sizeof( extraText ), va( ", atraso %d ms", o.attackerStaggerMs ) );
		if ( disarmed )
			Q_strcat( extraText, sizeof( extraText ), " | ^1DESARMADO^7" );
		if ( countered )
			Q_strcat( extraText, sizeof( extraText ), va( " | CONTRA-ATAQUE +%d%%", cadParams.cad_counterBonus ) );
		if ( interrupted )
			Q_strcat( extraText, sizeof( extraText ), " | golpe do defensor interrompido" );
		if ( o.guardBreak && cadParams.cad_breakStumble )
			Q_strcat( extraText, sizeof( extraText ), " | tropeço" );

		if ( guardMs >= 0 )
			Com_sprintf( guardText, sizeof( guardText ), "guarda %d ms%s", guardMs, heavy ? " (pesada)" : "" );
		else
			Q_strncpyz( guardText, "sem guarda", sizeof( guardText ) );

		CAD_DebugPrint( attacker, defender,
			"^3CADENCE^7 %s%s | %s | dano %d%% | %s ^7stamina %d -> %d | %s ^7stamina %d -> %d%s",
			CAD_ResultName( result ), note, guardText, o.damagePercent,
			CAD_Name( defender ), staminaBefore, dps->stats[STAT_CAD_STAMINA],
			CAD_Name( attacker ), atkStaminaBefore, aps->stats[STAT_CAD_STAMINA],
			extraText );
	}

	return (int)result;
}

/*
CAD_SaberClash

Duas lâminas golpeando se chocaram. Com cad_interrupt, os dois golpes se
cancelam (os dois quicam), sem dano e sem a trava de sabres do JKA.
Golpes especiais ficam com o JKA. Devolve qtrue se o choque foi tratado.
*/
qboolean CAD_SaberClash( gentity_t *a, gentity_t *b ) {
	if ( !cadParams.cad_enable || !cadParams.cad_interrupt )
		return qfalse;
	if ( !a || !a->client || !b || !b->client )
		return qfalse;
	if ( CAD_IsSpecialMove( a->client->ps.saberMove ) || CAD_IsSpecialMove( b->client->ps.saberMove ) )
		return qfalse;

	if ( BG_SaberInAttack( a->client->ps.saberMove ) )
		a->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	if ( BG_SaberInAttack( b->client->ps.saberMove ) )
		b->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	a->client->ps.saberAttackWound = level.time + CAD_HIT_DEBOUNCE;
	b->client->ps.saberAttackWound = level.time + CAD_HIT_DEBOUNCE;

	// o outro sabre detecta o mesmo choque no mesmo quadro, mas já com o dano
	// de toque (saberAttackWound acima), então esta mensagem sai uma vez só
	CAD_DebugPrint( a, b, "^3CADENCE^7 CHOQUE | %s ^7e %s ^7golpearam juntos: os dois golpes se cancelaram",
			CAD_Name( a ), CAD_Name( b ) );

	return qtrue;
}

/*
O sabre na mão só tem corpo sólido (bate em outros sabres) quando o dono
está na guarda ou golpeando. Relaxado, a lâmina de quem ataca passa por
ele e acerta o corpo: sem apertar o bloqueio, ninguém bloqueia nada.
*/
qboolean CAD_SaberCollidable( gentity_t *owner ) {
	playerState_t *ps;

	if ( !cadParams.cad_enable || !owner || !owner->client )
		return qtrue;

	ps = &owner->client->ps;
	if ( ps->saberInFlight )
		return qtrue;
	if ( CAD_IsGuarding( ps ) )
		return qtrue;
	if ( ps->stats[STAT_CAD_SWING] > 0 || CAD_InSwingMove( ps->saberMove ) )
		return qtrue;
	if ( ps->saberLockTime > level.time )
		return qtrue;
	return qfalse;
}

/*
CAD_ClientThink

Chamado em ClientThink_real depois do movimento. Regenera a stamina e
avisa as fintas no cad_debug. A contagem da guarda quebrada fica no
pmove, para o cliente prever quando pode bloquear de novo.
*/
void CAD_ClientThink( gentity_t *ent ) {
	gclient_t	*client;
	int			interval;

	if ( !cadParams.cad_enable || !ent || !ent->client )
		return;

	client = ent->client;
	interval = cadParams.cad_staminaRegenInterval;
	if ( interval < 50 )
		interval = 50;

	if ( client->ps.stats[STAT_HEALTH] <= 0 || client->sess.sessionTeam == TEAM_SPECTATOR ) {
		client->cad.nextRegen = level.time + interval;
	}
	else if ( level.time >= client->cad.nextRegen ) {
		if ( client->ps.stats[STAT_CAD_STAMINA] < CAD_StaminaMax() && cadParams.cad_staminaRegen > 0 )
			CAD_AddStamina( &client->ps, cadParams.cad_staminaRegen );
		client->cad.nextRegen = level.time + interval;
	}

	if ( client->ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_FEINTED ) {
		client->ps.stats[STAT_CAD_FLAGS] &= ~CAD_FLAG_FEINTED;
		CAD_DebugSelf( ent, 1, "^3CADENCE^7 FINTA | golpe cancelado | stamina %d", client->ps.stats[STAT_CAD_STAMINA] );
	}

	CAD_DebugEvents( ent );
}
