/*
===========================================================================
RESOLVE — código do servidor que não pertence a uma função do jogo base:
inicialização do jogador e o comando /rs_info.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "g_local.h"
#include "rs_main.h"
#include "rs_block.h"
#include "w_saber.h"

void WP_SaberBlockNonRandom( gentity_t *self, vec3_t hitloc, qboolean missileBlock );
float RS_BlockArcDot( void );
qboolean BG_SabersOff( playerState_t *ps );
qboolean PM_InKnockDown( playerState_t *ps );
int BG_BrokenParryForAttack( int move );
int BG_BrokenParryForParry( int move );
qboolean saberKnockOutOfHand( gentity_t *saberent, gentity_t *saberOwner, vec3_t velocity );

// RESOLVE: conferências em tempo de compilação. Se alguma falhar, o build
// para com erro em vez de gerar um mod que quebra a rede.
typedef char rs_assert_stat_weapons[ ( STAT_WEAPONS == 4 ) ? 1 : -1 ];
typedef char rs_assert_stats_fit[ ( STAT_RS_SWING < MAX_STATS ) ? 1 : -1 ];
typedef char rs_assert_button_fits[ ( RS_FEINT_BUTTON_INDEX < 16 ) ? 1 : -1 ];

/*
===========================================================================
Tabela das cvars (nome, padrão e descrição), gerada a partir de rs_cvars.h
===========================================================================
*/

typedef struct rsCvarInfo_s {
	vmCvar_t	*cv;
	const char	*name;
	const char	*defVal;
	const char	*desc;
} rsCvarInfo_t;

static const rsCvarInfo_t rsCvars[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { & name, #name, defVal, desc },
		#include "rs_cvars.h"
	#undef RS_CVAR
};
static const size_t rsNumCvars = ARRAY_LEN( rsCvars );

/*
===========================================================================
Saída de texto: junta as linhas em blocos para não estourar a fila de
comandos do cliente (um "print" por linha poderia derrubar a conexão).
===========================================================================
*/

#define RS_OUT_CHUNK 900

typedef struct rsOut_s {
	int		clientNum;		// -1 = console do servidor
	char	buf[RS_OUT_CHUNK + 256];
	size_t	len;
} rsOut_t;

static void RS_OutFlush( rsOut_t *out ) {
	if ( !out->len )
		return;

	if ( out->clientNum < 0 )
		trap->Print( "%s", out->buf );
	else
		trap->SendServerCommand( out->clientNum, va( "print \"%s\"", out->buf ) );

	out->buf[0] = '\0';
	out->len = 0;
}

static void QDECL RS_OutLine( rsOut_t *out, const char *fmt, ... ) {
	char	line[256];
	va_list	ap;
	size_t	n;
	char	*p;

	va_start( ap, fmt );
	Q_vsnprintf( line, sizeof( line ), fmt, ap );
	va_end( ap );

	RS_ToAscii( line );

	// aspas quebrariam o comando "print" enviado ao cliente
	for ( p = line; *p; p++ ) {
		if ( *p == '"' )
			*p = '\'';
	}

	n = strlen( line );
	if ( out->len + n >= RS_OUT_CHUNK )
		RS_OutFlush( out );

	Q_strcat( out->buf, sizeof( out->buf ), line );
	out->len = strlen( out->buf );
}

static const rsCvarInfo_t *RS_FindCvar( const char *name ) {
	size_t i;

	for ( i = 0; i < rsNumCvars; i++ ) {
		if ( !Q_stricmp( rsCvars[i].name, name ) )
			return &rsCvars[i];
	}
	return NULL;
}

/*
===========================================================================
/rs_info              versão e valores atuais de todas as cvars
/rs_info <cvar>       valor, padrão e descrição de uma cvar
/rs_info tudo         todas as cvars com descrição
===========================================================================
*/

static void RS_PrintInfo( int clientNum, const char *arg ) {
	rsOut_t			out;
	size_t				i;
	const rsCvarInfo_t	*c;
	qboolean			verbose = qfalse;

	memset( &out, 0, sizeof( out ) );
	out.clientNum = clientNum;

	if ( arg && arg[0] ) {
		if ( !Q_stricmp( arg, "tudo" ) || !Q_stricmp( arg, "all" ) ) {
			verbose = qtrue;
		}
		else {
			c = RS_FindCvar( arg );
			if ( !c ) {
				RS_OutLine( &out, "^1RESOLVE:^7 cvar '%s' não existe no servidor. Use /rs_info para ver a lista.\n", arg );
			}
			else {
				RS_OutLine( &out, "^3%s^7 = ^5%s^7  (padrão %s)\n", c->name, c->cv->string, c->defVal );
				RS_OutLine( &out, "  %s\n", c->desc );
			}
			RS_OutFlush( &out );
			return;
		}
	}

	RS_OutLine( &out, "^3%s^7 %s ^7- servidor\n", RS_NAME, RS_VERSION );
	RS_OutLine( &out, "Combate do mod: %s\n", rs_enable.integer ? "^2LIGADO^7" : "^1DESLIGADO^7 (bloqueio automático do JKA)" );

	for ( i = 0; i < rsNumCvars; i++ ) {
		c = &rsCvars[i];
		if ( c->cv == &rs_version )
			continue;

		// asterisco amarelo = valor diferente do padrão
		RS_OutLine( &out, "  %-26s %8s%s\n", c->name, c->cv->string,
			Q_stricmp( c->cv->string, c->defVal ) ? va( " ^3*^7 (padrão %s)", c->defVal ) : "" );
		if ( verbose )
			RS_OutLine( &out, "      ^7%s\n", c->desc );
	}

	RS_OutLine( &out, "^3*^7 = alterado. Detalhes: /rs_info <cvar>  |  descrições: /rs_info tudo\n" );
	RS_OutFlush( &out );
}

void Cmd_RsInfo_f( gentity_t *ent ) {
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if ( trap->Argc() > 1 )
		trap->Argv( 1, arg, sizeof( arg ) );

	RS_PrintInfo( ent - g_entities, arg );
}

void Svcmd_RsInfo_f( void ) {
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if ( trap->Argc() > 1 )
		trap->Argv( 1, arg, sizeof( arg ) );

	RS_PrintInfo( -1, arg );
}

/*
===========================================================================
Inicialização
===========================================================================
*/

int RS_StaminaMax( void ) {
	int max = rs_staminaMax.integer;

	if ( max < 1 )
		max = 1;
	if ( max > RS_STAT_MAXVALUE )
		max = RS_STAT_MAXVALUE;
	return max;
}

// Chamado em ClientSpawn: o jogador nasce com stamina cheia, guarda solta e sem golpe.
void RS_ClientSpawn( gentity_t *ent ) {
	playerState_t *ps;

	if ( !ent || !ent->client )
		return;

	ps = &ent->client->ps;
	ps->stats[STAT_RS_STAMINA] = RS_StaminaMax();
	ps->stats[STAT_RS_GUARD] = -RS_STAT_MAXVALUE;	// "soltou há muito tempo": o primeiro aperto pode dar perfeito
	ps->stats[STAT_RS_BREAK] = 0;
	ps->stats[STAT_RS_FLAGS] = 0;
	ps->stats[STAT_RS_SWING] = 0;
	ent->client->rs.nextRegen = level.time + ( rsParams.rs_staminaRegenInterval > 0 ? rsParams.rs_staminaRegenInterval : 0 );
	ent->client->rs.prevGuard = ps->stats[STAT_RS_GUARD];
	ent->client->rs.prevBreak = 0;
	ent->client->rs.prevSwing = 0;
}

// Copia as cvars para rsParams. Chamado na inicialização e a cada quadro.
void RS_UpdateParams( void ) {
	#define RS_CVAR( name, defVal, flags, desc ) rsParams.name = name.integer;
		#include "rs_cvars.h"
	#undef RS_CVAR
}

// Chamado em G_InitGame, depois do registro das cvars.
void RS_Init( void ) {
	RS_UpdateParams();
	trap->Print( "^3%s^7 %s carregado (combate %s). Digite /rs_info para ver os valores.\n",
		RS_NAME, RS_VERSION, rs_enable.integer ? "ligado" : "desligado" );
}

/*
===========================================================================
Combate
===========================================================================
*/

#define RS_IDLE_DAMAGE		1	// dano de toque com o sabre parado (SABER_NONATTACK_DAMAGE)
#define RS_HIT_DEBOUNCE	300	// ms em que o mesmo golpe não é resolvido de novo depois de um bloqueio

static qboolean RS_IsHuman( gentity_t *ent ) {
	return ( ent && ent->client && ent->s.number < MAX_CLIENTS && !( ent->r.svFlags & SVF_BOT ) ) ? qtrue : qfalse;
}

// Mensagem do rs_debug para os jogadores humanos envolvidos (ou para o console do servidor).
static void QDECL RS_DebugPrint( gentity_t *a, gentity_t *b, const char *fmt, ... ) {
	char	text[700];
	char	*p;
	va_list	ap;
	qboolean sent = qfalse;

	if ( !rs_debug.integer )
		return;

	va_start( ap, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );

	RS_ToAscii( text );
	for ( p = text; *p; p++ ) {
		if ( *p == '"' )
			*p = '\'';
	}

	if ( RS_IsHuman( a ) ) {
		trap->SendServerCommand( a->s.number, va( "print \"%s\n\"", text ) );
		sent = qtrue;
	}
	if ( b != a && RS_IsHuman( b ) ) {
		trap->SendServerCommand( b->s.number, va( "print \"%s\n\"", text ) );
		sent = qtrue;
	}
	if ( !sent )
		trap->Print( "%s\n", text );
}

/*
Mensagem do rs_debug sobre o próprio jogador (aperto, quebra, golpe).
Só vai para jogadores humanos: os bots não enchem o console.
Nível 1 = eventos importantes; nível 2 = também cada aperto e cada golpe.
*/
static void QDECL RS_DebugSelf( gentity_t *ent, int level, const char *fmt, ... ) {
	char	text[512];
	char	*p;
	va_list	ap;

	if ( rs_debug.integer < level || !RS_IsHuman( ent ) )
		return;

	va_start( ap, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );

	RS_ToAscii( text );
	for ( p = text; *p; p++ ) {
		if ( *p == '"' )
			*p = '\'';
	}
	trap->SendServerCommand( ent->s.number, va( "print \"%s\n\"", text ) );
}

/*
Compara os valores do mod com os do quadro anterior e avisa no rs_debug
o que começou ou terminou: guarda erguida, anti-spam, guarda quebrada,
abertura de especial e golpes (com a stamina, já que ainda não há HUD).
*/
static void RS_DebugEvents( gentity_t *ent ) {
	gclient_t	*client = ent->client;
	int			guard = client->ps.stats[STAT_RS_GUARD];
	int			brk = client->ps.stats[STAT_RS_BREAK];
	int			swing = client->ps.stats[STAT_RS_SWING];
	int			flags = client->ps.stats[STAT_RS_FLAGS];
	int			stamina = client->ps.stats[STAT_RS_STAMINA];

	if ( rs_debug.integer ) {
		// guarda erguida agora
		if ( guard > 0 && client->rs.prevGuard <= 0 ) {
			if ( flags & RS_FLAG_MASHLOCK )
				RS_DebugSelf( ent, 1, "^3RESOLVE^7 ANTI-SPAM | soltou e apertou em menos de %d ms: este bloqueio não pode ser perfeito | stamina %d",
					rsParams.rs_pbMashLock, stamina );
			else
				RS_DebugSelf( ent, 2, "^3RESOLVE^7 guarda erguida (-%d) | stamina %d", rsParams.rs_blockEnterCost, stamina );
		}

		// guarda quebrada ou abertura começou
		if ( brk > 0 && client->rs.prevBreak <= 0 ) {
			if ( flags & RS_FLAG_EXPOSED )
				RS_DebugSelf( ent, 1, "^3RESOLVE^7 ABERTURA | golpe especial: %d ms sem bloquear nem atacar | stamina %d", brk, stamina );
			else
				RS_DebugSelf( ent, 1, "^3RESOLVE^7 GUARDA QUEBRADA | stamina zerou: %d ms sem bloquear", brk );
		}

		// acabou
		if ( brk <= 0 && client->rs.prevBreak > 0 )
			RS_DebugSelf( ent, 1, "^3RESOLVE^7 guarda livre de novo (solte e aperte o bloqueio) | stamina %d", stamina );

		// golpe novo
		if ( swing > 0 && ( client->rs.prevSwing <= 0 || swing < client->rs.prevSwing ) )
			RS_DebugSelf( ent, 2, "^3RESOLVE^7 golpe%s | stamina %d", RS_IsSpecialMove( client->ps.saberMove ) ? " especial" : "", stamina );
	}

	client->rs.prevGuard = guard;
	client->rs.prevBreak = brk;
	client->rs.prevSwing = swing;
}

static const char *RS_Name( gentity_t *ent ) {
	if ( ent->client && ent->client->pers.netname[0] )
		return ent->client->pers.netname;
	if ( ent->NPC_type && ent->NPC_type[0] )
		return ent->NPC_type;
	return "?";
}

// O defensor está virado para o atacante? (rs_blockArc graus à frente)
static qboolean RS_InBlockArc( gentity_t *defender, gentity_t *attacker ) {
	float arc = (float)rsParams.rs_blockArc;
	float threshold;

	if ( arc >= 360.0f )
		return qtrue;
	if ( arc <= 0.0f )
		return qfalse;

	threshold = RS_BlockArcDot();
	return InFront( attacker->client->ps.origin, defender->client->ps.origin, defender->client->ps.viewangles, threshold );
}

// Limite do produto escalar usado por WP_SaberCanBlock (tiros e golpes sem RS_SaberHit).
float RS_BlockArcDot( void ) {
	float arc = (float)rsParams.rs_blockArc;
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
RS_Disarm: arranca o sabre do atacante (o mesmo desarme do JKA: ele só
pode puxar o sabre de volta depois de alguns segundos). Devolve qtrue se
o sabre saiu da mão.
*/
static qboolean RS_Disarm( gentity_t *attacker, gentity_t *defender ) {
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
RS_Stumble: tropeço curto de quem teve a guarda quebrada por um golpe.
Usa as animações de "golpe recebido no sabre" do JKA (LS_H1_*), na direção
de onde veio o golpe.
*/
static void RS_Stumble( gentity_t *defender, vec3_t point ) {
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
RS_SaberHit

Um golpe de sabre (dmg > dano de toque) acertou o defensor ou o sabre dele.
Decide o resultado pelo tempo de guarda e aplica stamina, desequilíbrio,
desarme, contra-ataque, tropeço, interrupção e a animação de aparar.
Ajusta *dmg para o dano que passa.

Devolve -1 quando o golpe não é do RESOLVE resolver (mod desligado, toque
parado, sem cliente); senão devolve o rsBlockResult_t.
*/
int RS_SaberHit( gentity_t *attacker, gentity_t *defender, vec3_t point, int *dmg, qboolean unblockable ) {
	playerState_t		*dps, *aps;
	rsBlockResult_t	result;
	rsBlockOutcome_t	o;
	rsParams_t			p;
	int					guardMs, staminaBefore, atkStaminaBefore;
	qboolean			mash, heavy = qfalse, disarmed = qfalse, countered = qfalse, interrupted = qfalse;
	const char			*note = "";

	if ( !rsParams.rs_enable )
		return -1;
	if ( !attacker || !attacker->client || !defender || !defender->client || !dmg )
		return -1;
	if ( *dmg <= RS_IDLE_DAMAGE )
		return -1;

	dps = &defender->client->ps;
	aps = &attacker->client->ps;

	guardMs = RS_IsGuarding( dps ) ? RS_GuardMs( dps ) : -1;
	mash = ( dps->stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ) ? qtrue : qfalse;

	if ( guardMs >= 0
		&& ( dps->weapon != WP_SABER || dps->saberInFlight || !dps->saberEntityNum
			|| BG_SabersOff( dps ) || PM_InKnockDown( dps ) || dps->forceHandExtend != HANDEXTEND_NONE ) )
	{	// a guarda caiu neste mesmo quadro (o pmove ainda não rodou)
		guardMs = -1;
		note = " (sem condição de bloquear)";
	}
	else if ( guardMs >= 0 && unblockable && !rsParams.rs_specialsBlockable ) {
		guardMs = -1;
		note = " (golpe especial)";
	}
	else if ( guardMs >= 0 && !RS_InBlockArc( defender, attacker ) ) {
		guardMs = -1;
		note = " (pelas costas)";
	}
	else if ( guardMs < 0 ) {
		note = dps->stats[STAT_RS_BREAK] > 0 ? " (guarda quebrada)" : " (tecla solta)";
	}

	// guarda pesada: andando devagar ou parado na guarda
	p = rsParams;
	if ( guardMs >= 0 && ( dps->stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ) ) {
		heavy = qtrue;
		RS_HeavyParams( &p );
	}

	result = RS_ResolveBlock( guardMs, dps->stats[STAT_RS_STAMINA], mash, &p );
	o = RS_BlockOutcome( result, &p );

	if ( result == RS_BLOCK_NORMAL && mash && guardMs <= p.rs_pbWindow )
		note = " (anti-spam: soltou e apertou rápido demais)";

	// dano que passa
	if ( o.damagePercent < 100 )
		*dmg = ( *dmg * o.damagePercent ) / 100;

	// contra-ataque: golpe que passa logo depois de um perfeito do atacante tira mais dano
	if ( *dmg > 0 && attacker->client->rs.counterUntil > level.time ) {
		int bonus = rsParams.rs_counterBonus > 0 ? rsParams.rs_counterBonus : 0;
		*dmg = ( *dmg * ( 100 + bonus ) ) / 100;
		attacker->client->rs.counterUntil = 0;
		countered = qtrue;
	}

	// stamina
	staminaBefore = dps->stats[STAT_RS_STAMINA];
	atkStaminaBefore = aps->stats[STAT_RS_STAMINA];
	if ( o.defenderStamina )
		RS_AddStamina( dps, o.defenderStamina );
	if ( o.attackerStamina )
		RS_AddStamina( aps, o.attackerStamina );
	if ( o.guardBreak ) {
		defender->client->rs.prevBreak = 1;	// o rs_debug já conta a quebra aqui; não repetir no próximo quadro
		dps->stats[STAT_RS_STAMINA] = 0;
		dps->stats[STAT_RS_BREAK] = rsParams.rs_guardBreakTime > RS_STAT_MAXVALUE ? RS_STAT_MAXVALUE : ( rsParams.rs_guardBreakTime > 0 ? rsParams.rs_guardBreakTime : 0 );
		if ( dps->stats[STAT_RS_GUARD] > 0 )
			dps->stats[STAT_RS_GUARD] = -1;
		if ( rsParams.rs_breakStumble )
			RS_Stumble( defender, point );
	}

	// perfeito: abre a janela de contra-ataque de quem defendeu
	if ( result == RS_BLOCK_PERFECT && rsParams.rs_counterWindow > 0 )
		defender->client->rs.counterUntil = level.time + rsParams.rs_counterWindow;

	// perfeito contra quem está quase sem stamina: desarme
	if ( result == RS_BLOCK_PERFECT && rsParams.rs_disarmStamina > 0 && atkStaminaBefore < rsParams.rs_disarmStamina )
		disarmed = RS_Disarm( attacker, defender );

	// atacante: desequilíbrio ou rebote, e atraso (golpes especiais não quicam, só atrasam)
	if ( !disarmed && o.attackerBounce && BG_SaberInAttack( aps->saberMove ) && !BG_SaberInSpecial( aps->saberMove ) ) {
		if ( result == RS_BLOCK_PERFECT && rsParams.rs_pbReaction == 1 ) {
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
		aps->stats[STAT_RS_FLAGS] |= RS_FLAG_STAGGER;

	// interrupção: acertado no meio do próprio golpe, o golpe do defensor é cancelado
	if ( *dmg > 0 && rsParams.rs_interrupt
		&& BG_SaberInAttack( dps->saberMove ) && !RS_IsSpecialMove( dps->saberMove ) )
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
	if ( result == RS_BLOCK_PERFECT || result == RS_BLOCK_NORMAL || result == RS_BLOCK_POOR )
		aps->saberAttackWound = level.time + RS_HIT_DEBOUNCE;

	// rs_debug
	if ( rs_debug.integer ) {
		char guardText[48];
		char extraText[160] = "";

		if ( o.attackerStaggerMs > 0 && !disarmed )
			Q_strcat( extraText, sizeof( extraText ), va( ", atraso %d ms", o.attackerStaggerMs ) );
		if ( disarmed )
			Q_strcat( extraText, sizeof( extraText ), " | ^1DESARMADO^7" );
		if ( countered )
			Q_strcat( extraText, sizeof( extraText ), va( " | CONTRA-ATAQUE +%d%%", rsParams.rs_counterBonus ) );
		if ( interrupted )
			Q_strcat( extraText, sizeof( extraText ), " | golpe do defensor interrompido" );
		if ( o.guardBreak && rsParams.rs_breakStumble )
			Q_strcat( extraText, sizeof( extraText ), " | tropeço" );

		if ( guardMs >= 0 )
			Com_sprintf( guardText, sizeof( guardText ), "guarda %d ms%s", guardMs, heavy ? " (pesada)" : "" );
		else
			Q_strncpyz( guardText, "sem guarda", sizeof( guardText ) );

		RS_DebugPrint( attacker, defender,
			"^3RESOLVE^7 %s%s | %s | dano %d%% | %s ^7stamina %d -> %d | %s ^7stamina %d -> %d%s",
			RS_ResultName( result ), note, guardText, o.damagePercent,
			RS_Name( defender ), staminaBefore, dps->stats[STAT_RS_STAMINA],
			RS_Name( attacker ), atkStaminaBefore, aps->stats[STAT_RS_STAMINA],
			extraText );
	}

	return (int)result;
}

/*
RS_SaberClash

Duas lâminas golpeando se chocaram. Com rs_interrupt, os dois golpes se
cancelam (os dois quicam), sem dano e sem a trava de sabres do JKA.
Golpes especiais ficam com o JKA. Devolve qtrue se o choque foi tratado.
*/
qboolean RS_SaberClash( gentity_t *a, gentity_t *b ) {
	if ( !rsParams.rs_enable || !rsParams.rs_interrupt )
		return qfalse;
	if ( !a || !a->client || !b || !b->client )
		return qfalse;
	if ( RS_IsSpecialMove( a->client->ps.saberMove ) || RS_IsSpecialMove( b->client->ps.saberMove ) )
		return qfalse;

	if ( BG_SaberInAttack( a->client->ps.saberMove ) )
		a->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	if ( BG_SaberInAttack( b->client->ps.saberMove ) )
		b->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	a->client->ps.saberAttackWound = level.time + RS_HIT_DEBOUNCE;
	b->client->ps.saberAttackWound = level.time + RS_HIT_DEBOUNCE;

	// o outro sabre detecta o mesmo choque no mesmo quadro, mas já com o dano
	// de toque (saberAttackWound acima), então esta mensagem sai uma vez só
	RS_DebugPrint( a, b, "^3RESOLVE^7 CHOQUE | %s ^7e %s ^7golpearam juntos: os dois golpes se cancelaram",
			RS_Name( a ), RS_Name( b ) );

	return qtrue;
}

/*
O sabre na mão só tem corpo sólido (bate em outros sabres) quando o dono
está na guarda ou golpeando. Relaxado, a lâmina de quem ataca passa por
ele e acerta o corpo: sem apertar o bloqueio, ninguém bloqueia nada.
*/
qboolean RS_SaberCollidable( gentity_t *owner ) {
	playerState_t *ps;

	if ( !rsParams.rs_enable || !owner || !owner->client )
		return qtrue;

	ps = &owner->client->ps;
	if ( ps->saberInFlight )
		return qtrue;
	if ( RS_IsGuarding( ps ) )
		return qtrue;
	if ( ps->stats[STAT_RS_SWING] > 0 || RS_InSwingMove( ps->saberMove ) )
		return qtrue;
	if ( ps->saberLockTime > level.time )
		return qtrue;
	return qfalse;
}

/*
RS_ClientThink

Chamado em ClientThink_real depois do movimento. Regenera a stamina e
avisa as fintas no rs_debug. A contagem da guarda quebrada fica no
pmove, para o cliente prever quando pode bloquear de novo.
*/
void RS_ClientThink( gentity_t *ent ) {
	gclient_t	*client;
	int			interval;

	if ( !rsParams.rs_enable || !ent || !ent->client )
		return;

	client = ent->client;
	interval = rsParams.rs_staminaRegenInterval;
	if ( interval < 50 )
		interval = 50;

	if ( client->ps.stats[STAT_HEALTH] <= 0 || client->sess.sessionTeam == TEAM_SPECTATOR ) {
		client->rs.nextRegen = level.time + interval;
	}
	else if ( level.time >= client->rs.nextRegen ) {
		if ( client->ps.stats[STAT_RS_STAMINA] < RS_StaminaMax() && rsParams.rs_staminaRegen > 0 )
			RS_AddStamina( &client->ps, rsParams.rs_staminaRegen );
		client->rs.nextRegen = level.time + interval;
	}

	if ( client->ps.stats[STAT_RS_FLAGS] & RS_FLAG_FEINTED ) {
		client->ps.stats[STAT_RS_FLAGS] &= ~RS_FLAG_FEINTED;
		RS_DebugSelf( ent, 1, "^3RESOLVE^7 FINTA | golpe cancelado | stamina %d", client->ps.stats[STAT_RS_STAMINA] );
	}

	RS_DebugEvents( ent );
}
