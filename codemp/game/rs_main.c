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

void G_ReflectMissile( gentity_t *ent, gentity_t *missile, vec3_t forward );
#include "rs_block.h"
#include "w_saber.h"
#include "rs_saved.h"

qboolean PM_SaberInBrokenParry( int move );
qboolean PM_SaberInKnockaway( int move );
qboolean PM_SaberInStart( int move );
qboolean InFront( vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold );

void WP_SaberBlockNonRandom( gentity_t *self, vec3_t hitloc, qboolean missileBlock );
float RS_BlockArcDot( void );
qboolean BG_SabersOff( playerState_t *ps );
qboolean PM_InKnockDown( playerState_t *ps );
qboolean BG_KnockDownable( playerState_t *ps );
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
	int			flags;
} rsCvarInfo_t;

static const rsCvarInfo_t rsCvars[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { & name, #name, defVal, desc, (int)RS_FLAGS( flags ) },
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

// 1.3.4: a regra número i, para quem administra (rs_admin.c)
qboolean RS_RuleAt( int i, const char **name, const char **def, const char **value, int *flags ) {
	if ( i < 0 || i >= (int)rsNumCvars )
		return qfalse;
	*name = rsCvars[i].name;
	*def = rsCvars[i].defVal;
	*value = rsCvars[i].cv->string;
	if ( flags )
		*flags = rsCvars[i].flags;
	return qtrue;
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

	// 1.3.4: as regras são do servidor. Só as vê quem o dono, ou um admin, deixar
	if ( !RS_AdminRulesAccess( ent - g_entities ) ) {
		RS_AdminRulesHidden( ent - g_entities );
		return;
	}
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

// Chamado em ClientSpawn: o jogador nasce calmo (postura 0), guarda solta e sem golpe.
void RS_ClientSpawn( gentity_t *ent ) {
	playerState_t *ps;

	if ( !ent || !ent->client )
		return;
	RS_AIReset( ent->s.number );

	ps = &ent->client->ps;
	ps->stats[STAT_RS_POSTURE] = 0;
	ps->stats[STAT_RS_GUARD] = -RS_STAT_MAXVALUE;	// "soltou há muito tempo": o primeiro aperto pode dar perfeito
	ps->stats[STAT_RS_BREAK] = 0;
	ps->stats[STAT_RS_FLAGS] = 0;
	ps->stats[STAT_RS_SWING] = 0;
	ps->stats[STAT_RS_FLAGS2] = 0;
	RS_MemoClear( ps );
	memset( &ent->client->rs, 0, sizeof( ent->client->rs ) );
	ent->client->rs.prevGuard = ps->stats[STAT_RS_GUARD];
	ent->client->rs.lastThink = level.time;
}

// Copia as cvars para rsParams. Chamado na inicialização e a cada quadro.
void RS_UpdateParams( void ) {
	#define RS_CVAR( name, defVal, flags, desc ) rsParams.name = RS_ParamValue( #name, name.string );
		#include "rs_cvars.h"
	#undef RS_CVAR
}

/*
O que sai do servidor sobre as regras. O resumo para a lista de servidores (cartão do servidor no
menu) só com a permissão do dono ou de um admin (rs_infoPublic); os números para a previsão dos
clientes, sempre, mas sem nome. Só quando algo muda.
*/
void RS_UpdatePublic( void ) {
	static char	list[MAX_STRING_CHARS], brief[32] = "?";
	char		now[MAX_STRING_CHARS];

	RS_ParamsPack( &rsParams, now, sizeof( now ) );
	if ( strcmp( now, list ) ) {
		Q_strncpyz( list, now, sizeof( list ) );
		trap->SetConfigstring( CS_RS_RULES, list );
	}
	now[0] = 0;
	if ( rsParams.rs_infoPublic )
		Com_sprintf( now, sizeof( now ), "%d/%d", rsParams.rs_pbWindow, rsParams.rs_botSkill );
	if ( strcmp( now, brief ) ) {
		Q_strncpyz( brief, now, sizeof( brief ) );
		trap->Cvar_Set( "rs_public", brief );
	}
}

// Todas as regras, com o padrão de cada uma, e os padrões salvos por versões antigas.
static const rsSavedCvar_t rsRules[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { #name, defVal, flags },
		#include "rs_cvars.h"
	#undef RS_CVAR
	{ NULL, NULL, 0 }
};
static const rsOldDefault_t rsOldRules[] = {
	#define RS_OLD_RULE( name, defVal ) { name, defVal },
		#include "rs_old_defaults.h"
	#undef RS_OLD_RULE
	{ NULL, NULL }
};

// Em G_ShutdownGame: as regras desta partida são as da pessoa, antes de ela entrar em outro servidor.
void RS_Shutdown( void ) {
	RS_RememberRules( rsRules );
}

/*
Só para configurações salvas até a 1.3.2, que guardavam também o que era padrão. De lá
para cá um padrão novo chega sozinho (rs_saved.h) e NADA precisa ser acrescentado aqui.

As regras ficavam salvas na configuração de quem hospeda, então um padrão novo não
chegava a quem já jogou. Quando um padrão muda, quem ainda está com o antigo passa
para o novo, uma vez só (rs_rulesSaved guarda até onde já foi). Outro valor é
escolha da pessoa e fica.
*/
static void RS_UpdateSavedRules( void ) {
	static const struct { float since; vmCvar_t *cv; const char *name, *oldDef, *newDef; } changed[] = {
		{ 131, &rs_pistolRate, "rs_pistolRate", "120", "130" },
		{ 131, &rs_pistolSpeed, "rs_pistolSpeed", "120", "130" },
		{ 132, &rs_postureDelay, "rs_postureDelay", "2000", "3000" },
		{ 132.1f, &rs_kickRoll, "rs_kickRoll", "350", "400" },	// o primeiro pacote de teste da 1.3.2 salvou 350
		{ 132.2f, &rs_feintLimit, "rs_feintLimit", "60", "85" },	// e os dois primeiros, 60
		{ 132.3f, &rs_breakTime, "rs_breakTime", "3000", "1500" },
		{ 132.3f, &rs_breakDecay, "rs_breakDecay", "8", "15" },	// pacotes de teste de 27/12
	};
	vmCvar_t	saved;
	size_t		i;

	trap->Cvar_Register( &saved, "rs_rulesSaved", "0", CVAR_ARCHIVE );	// de uso interno
	// 1.3.2: o par do preset Hardcore de antes (queda 2 é também o padrão novo, então vai junto)
	if ( saved.value < 132.0f && !strcmp( rs_postureDelay.string, "2500" ) && !strcmp( rs_postureDecay.string, "2" ) ) {
		trap->Cvar_Set( "rs_postureDelay", "3500" );
		trap->Cvar_Set( "rs_postureDecay", "1" );
		trap->Cvar_Update( &rs_postureDelay );
		trap->Cvar_Update( &rs_postureDecay );
	}
	// Regras salvas pela 0.3.x (17/12/2026), que nunca chegaram a mudar. Os dois primeiros valores não estão em
	// nenhum menu e, juntos, só existiram como padrão naquela versão: não são escolha da pessoa.
	if ( saved.value < 132.3f && !strcmp( rs_blockArc.string, "180" ) && !strcmp( rs_postureDecayHeavy.string, "200" ) ) {
		static const struct { vmCvar_t *cv; const char *name, *oldDef, *newDef; } old[] = {
			{ &rs_blockArc, "rs_blockArc", "180", "240" }, { &rs_postureDecayHeavy, "rs_postureDecayHeavy", "200", "150" },
			{ &rs_postureDecay, "rs_postureDecay", "10", "3" }, { &rs_postureDelay, "rs_postureDelay", "1000", "3000" },
			{ &rs_quickAttackCut, "rs_quickAttackCut", "50", "0" }, { &rs_botSkill, "rs_botSkill", "2", "0" },
		};
		for ( i = 0; i < ARRAY_LEN( old ); i++ ) {
			if ( !strcmp( old[i].cv->string, old[i].oldDef ) ) {
				trap->Cvar_Set( old[i].name, old[i].newDef );
				trap->Cvar_Update( old[i].cv );
			}
		}
	}
	// os primeiros pacotes de teste da 1.3.2 salvaram a queda em 2; antes e depois deles, o padrão é 3
	if ( saved.value >= 132.0f && saved.value < 132.3f && !strcmp( rs_postureDecay.string, "2" ) ) {
		trap->Cvar_Set( "rs_postureDecay", "3" );
		trap->Cvar_Update( &rs_postureDecay );
	}
	for ( i = 0; i < ARRAY_LEN( changed ); i++ ) {
		if ( saved.value < changed[i].since && !strcmp( changed[i].cv->string, changed[i].oldDef ) ) {
			trap->Cvar_Set( changed[i].name, changed[i].newDef );
			trap->Cvar_Update( changed[i].cv );
		}
	}
	// de agora em diante só o que a pessoa mudou é salvo; a configuração de antes tinha tudo
	RS_DropOldDefaults( rsRules, saved.value < 133.0f ? rsOldRules : NULL );
	if ( saved.value < 133.0f )
		trap->Cvar_Set( "rs_rulesSaved", "133" );
}

// Chamado em G_InitGame, depois do registro das cvars.
void RS_Init( void ) {
	char	list[512] = "";
	int		count = 0;

	RS_RegisterMine();
	if ( RS_MineAway() )
		RS_RestoreRules( rsRules );	// voltou do servidor de outra pessoa direto para uma partida própria
	RS_UpdateSavedRules();
	#define RS_CVAR( name, defVal, flags, desc ) trap->Cvar_Update( &name );
		#include "rs_cvars.h"
	#undef RS_CVAR
	RS_UpdateParams();
	trap->Print( "^3%s^7 %s carregado (combate %s). Digite /rs_info para ver os valores.\n",
		RS_NAME, RS_VERSION, rs_enable.integer ? "ligado" : "desligado" );

	// 1.3.2: regras salvas diferentes do padrão. Sem isto, um valor antigo passa despercebido.
	#define RS_CVAR( name, defVal, flags, desc ) \
		if ( ( ( flags ) == ( RS_RULE ) || ( flags ) == ( RS_SRV ) ) && strcmp( name.string, defVal ) ) { \
			count++; Q_strcat( list, sizeof( list ), va( "%s%s %s", list[0] ? ", " : "", #name, name.string ) ); }
		#include "rs_cvars.h"
	#undef RS_CVAR
	RS_MixedFiles( "jampgame" );
	if ( count )
		trap->Print( "^3%s^7 %d regra(s) fora do padrao: %s\n", RS_NAME, count, list );
}

/*
===========================================================================
Combate
===========================================================================
*/

#define RS_IDLE_DAMAGE		1	// dano de toque com o sabre parado (SABER_NONATTACK_DAMAGE)
#define RS_OPEN_AFTER_HIT	300	// ms de desequilíbrio que sobram depois que o contra-ataque entra
#define RS_HIT_DEBOUNCE		300	// ms em que o mesmo golpe não é resolvido de novo depois de um bloqueio

static qboolean RS_IsHuman( gentity_t *ent ) {
	return ( ent && ent->client && ent->s.number < MAX_CLIENTS && !( ent->r.svFlags & SVF_BOT ) ) ? qtrue : qfalse;
}

// Mensagem do rs_debug para os jogadores humanos envolvidos (ou para o console do servidor).
void QDECL RS_DebugPrint( gentity_t *a, gentity_t *b, const char *fmt, ... ) {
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

const char *RS_Name( gentity_t *ent ) {
	if ( ent->client && ent->client->pers.netname[0] )
		return ent->client->pers.netname;
	if ( ent->NPC_type && ent->NPC_type[0] )
		return ent->NPC_type;
	return "?";
}

static int RS_Clamp255( int v ) {
	if ( v < 0 )
		return 0;
	if ( v > 255 )
		return 255;
	return v;
}

/*
Evento de combate para a HUD e os sons (EV_RS_COMBAT, ver rs_public.h).
Vai como entidade temporária: todos que estão perto recebem.
*/
static void RS_SendEvent( rsEventKind_t kind, gentity_t *subject, gentity_t *other, int guardMs, int subjectGain, int otherGain, int flags ) {
	gentity_t	*te;
	vec3_t		org;

	if ( !subject || !subject->client )
		return;

	VectorCopy( subject->client->ps.origin, org );
	te = G_TempEntity( org, EV_RS_COMBAT );
	te->s.eventParm = kind;
	te->s.otherEntityNum = subject->s.number;
	te->s.otherEntityNum2 = ( other && other->client ) ? other->s.number : ENTITYNUM_NONE;
	te->s.time2 = guardMs;
	te->s.generic1 = RS_Clamp255( subjectGain );
	te->s.weapon = RS_Clamp255( otherGain );
	te->s.constantLight = flags;
	te->r.svFlags |= SVF_BROADCAST;	// a HUD de quem está longe também precisa saber da própria postura
}

// O defensor está virado para o atacante? (rs_blockArc graus à frente)
static qboolean RS_InBlockArcOf( gentity_t *defender, vec3_t from ) {
	float arc = (float)rsParams.rs_blockArc;
	float threshold;

	if ( arc >= 360.0f )
		return qtrue;
	if ( arc <= 0.0f )
		return qfalse;

	threshold = RS_BlockArcDot();
	return InFront( from, defender->client->ps.origin, defender->client->ps.viewangles, threshold );
}

qboolean RS_InBlockArc( gentity_t *defender, gentity_t *attacker ) {
	return RS_InBlockArcOf( defender, attacker->client->ps.origin );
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

	if ( attacker->client->ps.weapon != WP_SABER || !attacker->client->ps.saberEntityNum || attacker->client->ps.saberInFlight )
		return qfalse;

	saberent = &g_entities[attacker->client->ps.saberEntityNum];

	// o sabre voa para longe de quem defendeu, um pouco para cima
	if ( defender && defender->client ) {
		VectorSubtract( attacker->client->ps.origin, defender->client->ps.origin, dir );
		dir[2] = 0;
		if ( VectorNormalize( dir ) < 0.1f )
			AngleVectors( defender->client->ps.viewangles, dir, NULL, NULL );
	}
	else {	// sem culpado: para trás de quem perdeu
		AngleVectors( attacker->client->ps.viewangles, dir, NULL, NULL );
		VectorScale( dir, -1.0f, dir );
		dir[2] = 0;
		VectorNormalize( dir );
	}
	VectorScale( dir, 300.0f, dir );
	dir[2] = 200.0f;

	return saberKnockOutOfHand( saberent, attacker, dir );
}

/*
RS_Stagger: desequilíbrio em pé de quem teve a postura quebrada no modo
de queda (rs_breakMode 2) mas não pode cair (em veículo, por exemplo). Usa as animações de "golpe recebido no
sabre" do JKA (LS_H1_*), na direção de onde veio o golpe.
*/
static void RS_Stagger( gentity_t *ent, gentity_t *from ) {
	playerState_t	*ps = &ent->client->ps;
	vec3_t			point;
	int				parry;

	if ( ps->weapon != WP_SABER || ps->saberInFlight || BG_SabersOff( ps ) || PM_InKnockDown( ps ) )
		return;

	if ( from && from->client )
		VectorCopy( from->client->ps.origin, point );
	else {
		vec3_t fwd;
		AngleVectors( ps->viewangles, fwd, NULL, NULL );
		VectorMA( ps->origin, 32.0f, fwd, point );
	}

	WP_SaberBlockNonRandom( ent, point, qfalse );	// só para saber o lado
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
Para que lado o golpe corta, visto por quem golpeia: 1 = da esquerda para a
direita, -1 = da direita para a esquerda, 0 = de cima para baixo. Vem do
desenho do golpe, e não da lâmina no instante do contato: no começo do corte ela
ainda está descendo para o lado de onde vai sair. Devolve qfalse nos golpes
especiais, em que só a medida da lâmina serve.
*/
static qboolean RS_SwingSide( const playerState_t *ps, float *side ) {
	static const float quadX[Q_NUM_QUADS] = { 0.7f, 1.0f, 0.7f, 0.0f, -0.7f, -1.0f, -0.7f, 0.0f };	// Q_BR, Q_R, Q_TR, Q_T, Q_TL, Q_L, Q_BL, Q_B
	const saberMoveData_t *m;

	if ( ps->saberMove < LS_A_TL2BR || ps->saberMove > LS_A_T2B )
		return qfalse;
	m = &saberMoveData[ps->saberMove];
	*side = Com_Clamp( -1.0f, 1.0f, ( quadX[m->endQuad] - quadX[m->startQuad] ) * 0.7f );
	return qtrue;
}

/*
1.3.1: a quebra empurra. O lado é o do golpe: a lâmina que vinha da esquerda de
quem defendia joga ele para a direita. Golpe de frente, estocada e tiro
empurram para trás. É curto: tira do lugar e devolve o controle (rs_breakMove).
Na beira de um buraco não empurra, para a quebra não virar queda.
Devolve o lado, visto por quem foi empurrado, para o rs_debug.
*/
static const char *RS_BreakPush( gentity_t *ent, gentity_t *from ) {
	playerState_t	*ps = &ent->client->ps;
	vec3_t			away, perp, blade, dir, ang, right, start, end;
	float			speed = Com_Clamp( 0.0f, 600.0f, (float)rsParams.rs_breakPush ), side = 0.0f, cut;
	trace_t			tr;

	if ( speed <= 0.0f || ps->m_iVehicleNum || ent->health <= 0 || !trap->Trace )
		return "";
	if ( from && from->client && from != ent ) {
		VectorSubtract( ps->origin, from->client->ps.origin, away );
		away[2] = 0.0f;
	}
	else
		VectorClear( away );
	VectorSet( ang, 0.0f, ps->viewangles[YAW], 0.0f );
	AngleVectors( ang, dir, right, NULL );
	if ( VectorNormalize( away ) < 1.0f )
		VectorScale( dir, -1.0f, away );
	VectorSet( perp, -away[1], away[0], 0.0f );

	// perp aponta para a esquerda de quem está em "from" e para a direita de "ent"
	if ( from && from->client && from != ent && RS_SwingSide( &from->client->ps, &cut ) )
		VectorScale( perp, -cut * 100.0f, blade ), side = 1.0f;
	else if ( from && from->client && from != ent && RS_SwingSide( ps, &cut ) )
		VectorScale( perp, cut * 100.0f, blade ), side = -1.0f;		// o próprio golpe, rebatido num perfeito: volta por onde veio
	else if ( from && from->client && from != ent && RS_InSwingMove( from->client->ps.saberMove ) && RS_BladeVelocity( from, blade ) )
		side = 1.0f;
	else if ( ( RS_InSwingMove( ps->saberMove ) || ps->saberBlocked == BLOCKED_PARRY_BROKEN ) && RS_BladeVelocity( ent, blade ) )
		side = -1.0f;
	if ( side != 0.0f ) {
		blade[2] = 0.0f;
		side = VectorNormalize( blade ) < 60.0f ? 0.0f : side * DotProduct( blade, perp );
	}

	VectorScale( away, 1.0f - 0.65f * fabsf( side ), dir );
	VectorMA( dir, side, perp, dir );
	VectorNormalize( dir );

	// há chão aonde ele vai parar?
	VectorMA( ps->origin, 56.0f, dir, start );
	trap->Trace( &tr, ps->origin, ent->r.mins, ent->r.maxs, start, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0 );
	VectorCopy( tr.endpos, start );
	VectorCopy( start, end );
	end[2] -= 72.0f;
	trap->Trace( &tr, start, NULL, NULL, end, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0 );
	if ( ps->groundEntityNum != ENTITYNUM_NONE && tr.fraction == 1.0f )
		return "";

	ps->velocity[0] = dir[0] * speed;
	ps->velocity[1] = dir[1] * speed;
	ps->pm_time = 120;		// um instante sem atrito, senão ele nem sai do lugar
	ps->pm_flags |= PMF_TIME_KNOCKBACK;
	side = DotProduct( dir, right );
	return side > 0.5f ? ", empurrado para a direita" : side < -0.5f ? ", empurrado para a esquerda" : ", empurrado para trás";
}

/*
RS_ApplyBreak: a postura de "ent" acabou de quebrar.
  rs_breakMode 0: o pmove joga o sabre para cima e segura a pose aberta;
  rs_breakMode 1: o mesmo, e o sabre voa da mão (desarme do JKA);
  rs_breakMode 2: queda do JKA (ou desequilíbrio em pé, se não pode cair).
Avisa a HUD e o rs_debug. "from" é quem causou, se houver.
*/
static void RS_ApplyBreak( gentity_t *ent, gentity_t *from ) {
	playerState_t	*ps = &ent->client->ps;
	int				breakTime = ps->stats[STAT_RS_BREAK];
	qboolean		disarmed = qfalse;
	const char		*how, *push;

	ps->stats[STAT_RS_FLAGS] &= ~RS_FLAG_BREAKNEW;
	ent->client->rs.prevBreak = breakTime;	// o aviso sai aqui; o RS_DebugEvents não repete

	switch ( rsParams.rs_breakMode ) {
	case RS_BREAK_KNOCKDOWN:
		if ( BG_KnockDownable( ps ) && ps->forceHandExtend != HANDEXTEND_KNOCKDOWN ) {
			// queda: mesmo caminho do Empurrão da Força nível 3
			ps->forceHandExtend = HANDEXTEND_KNOCKDOWN;
			ps->forceHandExtendTime = level.time + breakTime / 2;	// metade caído, o resto levantando
			ps->forceDodgeAnim = 0;
			ps->quickerGetup = qfalse;
		}
		else {
			RS_Stagger( ent, from );
		}
		how = "cai";
		break;

	case RS_BREAK_DISARM:
		disarmed = RS_Disarm( ent, from );
		how = disarmed ? "perde o sabre e fica aberto" : "fica aberto";
		break;

	default:	// RS_BREAK_OPEN
		how = "fica aberto, com o sabre jogado para cima";
		break;
	}

	push = rsParams.rs_breakMode == RS_BREAK_KNOCKDOWN ? "" : RS_BreakPush( ent, from );

	RS_SendEvent( RS_EV_BREAK, ent, from, 0, 0, 0, 0 );
	if ( disarmed )
		RS_SendEvent( RS_EV_DISARM, ent, from, 0, 0, 0, 0 );
	RS_DebugPrint( ent, from ? from : ent, "^3RESOLVE^7 ^1POSTURA QUEBRADA^7 | %s ^7%s por %d ms, sem bloquear nem atacar%s; o próximo golpe que acertar tira +%d%%",
		RS_Name( ent ), how, breakTime, push, rsParams.rs_breakDamageBonus );
}

/*
RS_SaberHit

Um golpe de sabre (dmg > dano de toque) acertou o defensor ou o sabre dele.
Decide o resultado pelo tempo de guarda e aplica postura, desequilíbrio,
desarme, contra-ataque, golpe decisivo, interrupção e a animação de aparar.
Ajusta *dmg para o dano que passa.

Devolve -1 quando o golpe não é do Resolve resolver (mod desligado, sem
cliente); senão devolve o rsBlockResult_t, ou RS_HIT_REPEAT* quando é o resto
de um golpe já defendido. Toque com o sabre parado não chega aqui: quem chama
separa (o dano não serve para isso, porque o JKA fatia o golpe em pedacinhos
que valem 1 de dano cada).

1.3.0, um golpe conta uma vez: o primeiro contato decide e cobra a Postura; os
seguintes do MESMO golpe seguem a decisão. O golpe é reconhecido pela hora em
que começou, então o próximo sempre conta de novo.
*/
#define RS_SWING_WARMUP		80		// ms do começo de um golpe em que a lâmina ainda não saiu do lugar
#define RS_SWING_TOLERANCE	60		// ms de folga entre o relógio do golpe e o do jogador

static int RS_SwingStart( const playerState_t *ps ) {
	return ps->commandTime - ps->stats[STAT_RS_SWING];
}

/*
Golpes seguidos na mesma direção (rs_repeatDrop, 1.3.2): cada repetição pressiona
menos a Postura de quem defende. Vale o golpe dado, mesmo no vazio; mudar a
direção ou ficar rs_repeatReset ms sem golpear volta ao normal.
*/
static void RS_NoteSwingDir( gentity_t *ent ) {
	const playerState_t	*ps = &ent->client->ps;
	struct rsClient		*rs = &ent->client->rs;
	int					dir, start;

	if ( ps->stats[STAT_RS_SWING] <= 0 || ps->saberMove < LS_A_TL2BR || ps->saberMove > LS_A_T2B )
		return;
	dir = ps->saberMove - LS_A_TL2BR + 1;
	start = RS_SwingStart( ps );
	if ( !rs->dirLast || abs( start - rs->dirSwing ) > RS_SWING_TOLERANCE ) {
		rs->dirCount = ( dir == rs->dirLast && level.time - rs->dirTime < rsParams.rs_repeatReset ) ? rs->dirCount + 1 : 0;
		rs->dirLast = dir;
		rs->dirSwing = start;
	}
	rs->dirTime = level.time;
}

// % da Postura normal que o golpe atual cobra de quem o defende
static int RS_RepeatPct( gentity_t *ent ) {
	int pct;

	RS_NoteSwingDir( ent );
	pct = 100 - RS_ClampPercent( rsParams.rs_repeatDrop ) * ent->client->rs.dirCount;
	return pct < RS_ClampPercent( rsParams.rs_repeatMin ) ? RS_ClampPercent( rsParams.rs_repeatMin ) : pct;
}

// o contato anterior deste mesmo golpe com este adversário, ou NULL
static struct rsContact *RS_FindContact( gentity_t *attacker, int target, qboolean thrown ) {
	const playerState_t	*aps = &attacker->client->ps;
	int					i;

	for ( i = 0; i < (int)ARRAY_LEN( attacker->client->rs.contact ); i++ ) {
		struct rsContact *c = &attacker->client->rs.contact[i];

		if ( !c->used || c->target != target || ( c->swing == 0 ) != ( thrown || aps->stats[STAT_RS_SWING] <= 0 ) )
			continue;
		if ( c->swing == 0 ) {	// arremessado, ou fora de um golpe com relógio: vale o tempo
			if ( level.time < c->until )
				return c;
		}
		else if ( abs( RS_SwingStart( aps ) - c->swing ) <= RS_SWING_TOLERANCE )
			return c;
	}
	return NULL;
}

// este adversário defendeu um golpe meu há menos de RS_HIT_DEBOUNCE ms
static qboolean RS_JustBlocked( gentity_t *attacker, int target ) {
	int i;

	for ( i = 0; i < (int)ARRAY_LEN( attacker->client->rs.contact ); i++ ) {
		struct rsContact *c = &attacker->client->rs.contact[i];

		if ( c->used && c->target == target && c->result != RS_BLOCK_NONE && level.time < c->until )
			return qtrue;
	}
	return qfalse;
}

static struct rsContact *RS_NewContact( gentity_t *attacker, int target, qboolean thrown ) {
	struct rsClient		*rs = &attacker->client->rs;
	struct rsContact	*c = NULL;
	int					i;

	for ( i = 0; i < (int)ARRAY_LEN( rs->contact ); i++ ) {	// um por adversário
		if ( rs->contact[i].used && rs->contact[i].target == target )
			c = &rs->contact[i];
	}
	if ( !c ) {
		c = &rs->contact[rs->contactNext];
		rs->contactNext = ( rs->contactNext + 1 ) % (int)ARRAY_LEN( rs->contact );
	}
	memset( c, 0, sizeof( *c ) );
	c->used = qtrue;
	c->target = target;
	c->pass = RS_PASS_ALL;
	c->until = level.time + RS_HIT_DEBOUNCE;
	if ( !thrown && attacker->client->ps.stats[STAT_RS_SWING] > 0 ) {
		c->swing = RS_SwingStart( &attacker->client->ps );
		if ( !c->swing )
			c->swing = 1;
	}
	return c;
}

// dano deste pedaço do golpe, com o que passa e o que ganhou a mais. Os milésimos
// ficam para o pedaço seguinte, senão pedaços de 1 de dano perderiam o bônus.
static int RS_ContactDamage( struct rsContact *c, int dmg ) {
	long long total;

	if ( dmg <= 0 )
		return 0;
	if ( c->pass == RS_PASS_ALL && !c->bonus )
		return dmg;
	total = (long long)dmg * c->pass * ( 100 + c->bonus ) / 100 + c->frac;
	c->frac = (int)( total % RS_PASS_ALL );
	return (int)( total / RS_PASS_ALL );
}

static int RS_ResolveHit( gentity_t *attacker, gentity_t *defender, vec3_t point, int *dmg, qboolean unblockable, gentity_t *thrown );

int RS_SaberHit( gentity_t *attacker, gentity_t *defender, vec3_t point, int *dmg, qboolean unblockable ) {
	return RS_ResolveHit( attacker, defender, point, dmg, unblockable, NULL );
}

// sabre arremessado: a mesma regra de tempo e Postura; o lado é o do sabre, não o de quem jogou
int RS_ThrownHit( gentity_t *attacker, gentity_t *defender, gentity_t *saber, vec3_t point, int *dmg, qboolean unblockable ) {
	return RS_ResolveHit( attacker, defender, point, dmg, unblockable, saber );
}

// Postura de um bloqueio com a direção repetida e o bônus da finta; um bloqueio que custa nunca fica de graça
static int RS_PressurePosture( int base, int pct, int bonus ) {
	int v = base * pct / 100;

	if ( base > 0 && v < 1 )
		v = 1;
	return v + bonus;
}

static int RS_ResolveHit( gentity_t *attacker, gentity_t *defender, vec3_t point, int *dmg, qboolean unblockable, gentity_t *thrown ) {
	struct rsContact	*contact;
	playerState_t		*dps, *aps;
	rsBlockResult_t		result;
	rsBlockOutcome_t	o;
	rsParams_t			p;
	int					guardMs, defBefore, atkBefore, evFlags = 0, pressure = 100;
	qboolean			late, mash, feinted = qfalse, heavy = qfalse, disarmed = qfalse, countered = qfalse, interrupted = qfalse;
	qboolean			first, decisive = qfalse, defBroke = qfalse, atkBroke = qfalse;
	const char			*note = "";

	if ( !rsParams.rs_enable )
		return -1;
	if ( !attacker || !attacker->client || !defender || !defender->client || !dmg )
		return -1;
	if ( RS_DuelPreparing( &attacker->client->ps, level.time ) || RS_DuelPreparing( &defender->client->ps, level.time ) ) {
		*dmg = 0;	// 1.3.0: contagem do duelo: a lâmina não conta
		return RS_HIT_REPEAT;
	}
	RS_DuelMarkFight( attacker, defender );	// 1.3.0

	dps = &defender->client->ps;
	aps = &attacker->client->ps;

	// o resto de um golpe que este adversário já defendeu, enquanto ele segue na guarda
	contact = RS_FindContact( attacker, defender->s.number, thrown ? qtrue : qfalse );
	if ( contact && contact->result != RS_BLOCK_NONE && ( RS_IsGuarding( dps ) || level.time < contact->until ) ) {
		if ( contact->result == RS_BLOCK_POOR ) {
			*dmg = RS_ContactDamage( contact, *dmg );
			return RS_HIT_REPEAT_POOR;
		}
		*dmg = 0;
		return RS_HIT_REPEAT;
	}

	// golpe emendado logo depois de um bloqueio, com a lâmina ainda encostada: isso ainda é o
	// contato anterior. Conta quando ela tiver se movido (se continuar atravessando a guarda).
	if ( !contact && !thrown && aps->stats[STAT_RS_SWING] > 0 && aps->stats[STAT_RS_SWING] <= RS_SWING_WARMUP && RS_IsGuarding( dps )
		&& RS_JustBlocked( attacker, defender->s.number ) )
	{
		attacker->client->rs.restSwing = RS_SwingStart( aps );
		attacker->client->rs.restTarget = defender->s.number;
		*dmg = 0;
		return RS_HIT_REPEAT;
	}

	guardMs = RS_IsGuarding( dps ) ? RS_GuardMs( dps ) : -1;
	mash = ( dps->stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ) ? qtrue : qfalse;
	late = ( contact && contact->result == RS_BLOCK_NONE ) ? qtrue : qfalse;	// este golpe já entrou: erguer a guarda agora segura o resto, mas não é perfeito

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
	else if ( guardMs >= 0 && !RS_InBlockArcOf( defender, thrown ? thrown->r.currentOrigin : attacker->client->ps.origin ) ) {
		guardMs = -1;
		note = " (pelas costas)";
	}
	else if ( guardMs < 0 ) {
		if ( RS_PostureBroken( dps ) )
			note = " (postura quebrada)";
		else if ( dps->stats[STAT_RS_BREAK] > 0 )
			note = " (abertura de especial)";
		else
			note = " (tecla solta)";
	}

	// guarda pesada: andando com a tecla de andar
	p = rsParams;
	if ( guardMs >= 0 && !thrown ) {	// 1.3.2: direção repetida pressiona menos; o golpe depois da finta, um pouco mais
		pressure = RS_RepeatPct( attacker );
		feinted = ( attacker->client->rs.feintSwing && abs( RS_SwingStart( aps ) - attacker->client->rs.feintSwing ) <= RS_SWING_TOLERANCE ) ? qtrue : qfalse;
		p.rs_blockNormalPosture = RS_PressurePosture( p.rs_blockNormalPosture, pressure, feinted ? p.rs_feintBonus : 0 );
		p.rs_blockPoorPosture = RS_PressurePosture( p.rs_blockPoorPosture, pressure, feinted ? p.rs_feintBonus : 0 );
	}
	if ( guardMs >= 0 && ( dps->stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ) ) {
		heavy = qtrue;
		evFlags |= RS_EVF_HEAVY;
		RS_HeavyParams( &p );
	}

	result = RS_ResolveBlock( guardMs, ( mash || late ) ? qtrue : qfalse, &p );
	o = RS_BlockOutcome( result, &p );

	if ( result == RS_BLOCK_NORMAL && mash && guardMs <= p.rs_pbWindow ) {
		note = " (anti-spam: soltou e apertou rápido demais)";
		evFlags |= RS_EVF_MASHLOCK;
	}
	else if ( result == RS_BLOCK_NORMAL && late )
		note = " (o golpe já tinha entrado)";

	// registro do golpe: o que ele ganhou de dano vale até ele acabar
	first = contact ? qfalse : qtrue;
	if ( !contact || result != RS_BLOCK_NONE ) {
		int bonus = contact ? contact->bonus : 0;

		contact = RS_NewContact( attacker, defender->s.number, thrown ? qtrue : qfalse );
		contact->bonus = bonus;
	}
	contact->result = result;
	contact->pass = o.damagePass;

	if ( !o.damagePass )
		*dmg = 0;

	// golpe decisivo: o primeiro golpe que acerta quem está com a postura quebrada
	if ( *dmg > 0 && RS_PostureBroken( dps ) && !( dps->stats[STAT_RS_FLAGS] & RS_FLAG_DECISIVE ) ) {
		int bonus = rsParams.rs_breakDamageBonus > 0 ? rsParams.rs_breakDamageBonus : 0;
		contact->bonus = ( 100 + contact->bonus ) * ( 100 + bonus ) / 100 - 100;
		dps->stats[STAT_RS_FLAGS] |= RS_FLAG_DECISIVE;
		decisive = qtrue;
	}

	// contra-ataque: golpe que passa logo depois de um perfeito do atacante tira mais dano
	if ( *dmg > 0 && attacker->client->rs.counterUntil > level.time ) {
		int bonus = rsParams.rs_counterBonus > 0 ? rsParams.rs_counterBonus : 0;
		contact->bonus = ( 100 + contact->bonus ) * ( 100 + bonus ) / 100 - 100;
		attacker->client->rs.counterUntil = 0;
		countered = qtrue;
		evFlags |= RS_EVF_COUNTER;
	}
	*dmg = RS_ContactDamage( contact, *dmg );

	// perfeito contra quem está com a postura alta: desarme (conta a postura de antes do perfeito)
	defBefore = dps->stats[STAT_RS_POSTURE];
	atkBefore = aps->stats[STAT_RS_POSTURE];
	if ( result == RS_BLOCK_PERFECT && rsParams.rs_disarmPosture > 0 && atkBefore > rsParams.rs_disarmPosture )
		disarmed = RS_Disarm( attacker, defender );

	// 1.3.2: esta guarda defendeu um golpe: soltar e reapertar na hora é livre. O bloqueio ruim não conta.
	if ( result != RS_BLOCK_NONE )
		RS_MemoSet( dps, RS_MEMO_DEFENDED, result == RS_BLOCK_POOR ? 0 : 1 );

	// postura: bloquear enche a de quem defende; o perfeito enche a do atacante
	if ( result == RS_BLOCK_PERFECT && rsParams.rs_pbSafe && defBefore + o.defenderPosture >= RS_PostureMax() ) {
		o.defenderPosture = defBefore < RS_PostureMax() ? RS_PostureMax() - 1 - defBefore : 0;	// 1.3.2: o perfeito não quebra quem o faz
		defender->client->rs.lastGain = level.time;
	}
	RS_NoteAttacked( defender );	// 1.3.2
	if ( result != RS_BLOCK_NONE && rsParams.rs_breakBlocked )
		RS_NoteAttacked( attacker );	// golpe defendido: a barra de quem atacou também trava
	if ( o.defenderPosture )
		defBroke = RS_AddPosture( dps, o.defenderPosture );
	if ( o.attackerPosture )
		atkBroke = RS_AddPosture( aps, o.attackerPosture );

	// perfeito: abre a janela de contra-ataque de quem defendeu
	if ( result == RS_BLOCK_PERFECT && rsParams.rs_counterWindow > 0 )
		defender->client->rs.counterUntil = level.time + rsParams.rs_counterWindow;

	// atacante: desequilíbrio ou rebote, e atraso (golpes especiais não quicam, só atrasam)
	if ( !thrown && !disarmed && !atkBroke && o.attackerBounce && BG_SaberInAttack( aps->saberMove ) && !BG_SaberInSpecial( aps->saberMove ) ) {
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
	if ( !thrown && !atkBroke && ( o.attackerStaggerMs > 0 || ( result == RS_BLOCK_PERFECT && rsParams.rs_pbOpenTime > 0 ) ) )
		aps->stats[STAT_RS_FLAGS] |= RS_FLAG_STAGGER;

	// interrupção: acertado no meio do próprio golpe, o golpe do defensor é cancelado
	if ( *dmg > 0 && rsParams.rs_interrupt
		&& BG_SaberInAttack( dps->saberMove ) && !RS_IsSpecialMove( dps->saberMove ) )
	{
		dps->saberBlocked = BLOCKED_ATK_BOUNCE;
		interrupted = qtrue;
	}

	// defensor: animação de aparar (se a postura não quebrou agora)
	if ( o.defenderParry && !defBroke && dps->weapon == WP_SABER ) {
		WP_SaberBlockNonRandom( defender, point, qfalse );
		dps->saberEventFlags |= SEF_PARRIED;
		aps->saberEventFlags |= SEF_BLOCKED;
	}

	// bots e NPCs aprendem quanto o golpe deste estilo leva até chegar
	// RESOLVE 1.0.3: também quando o golpe acerta (é quando a estimativa mais errou)
	if ( first && !thrown )
		RS_AILearnImpact( defender, attacker );

	// 1.3.0: contra-ataque em quem levou um perfeito: entrou, o desequilíbrio acaba em pouco tempo
	if ( result == RS_BLOCK_NONE && *dmg > 0 && dps->stats[STAT_RS_BREAK] <= 0 && !defBroke && RS_OffBalance( dps ) && !defender->client->rs.openEnd )
		defender->client->rs.openEnd = level.time + RS_OPEN_AFTER_HIT;

	// HUD e sons
	if ( result != RS_BLOCK_NONE )
		RS_SendEvent( (rsEventKind_t)result, defender, attacker, guardMs,
			dps->stats[STAT_RS_POSTURE] - defBefore, aps->stats[STAT_RS_POSTURE] - atkBefore, evFlags );
	if ( disarmed )
		RS_SendEvent( RS_EV_DISARM, attacker, defender, 0, 0, 0, 0 );
	if ( decisive )
		RS_SendEvent( RS_EV_DECISIVE, defender, attacker, 0, 0, 0, evFlags );

	// rs_debug
	if ( rs_debug.integer && ( first || result != RS_BLOCK_NONE || decisive || countered ) ) {	// o resto do golpe não repete a linha
		char guardText[48];
		char extraText[200] = "";

		if ( !disarmed && aps->saberBlocked == BLOCKED_PARRY_BROKEN && rsParams.rs_pbOpenTime > 0 )
			Q_strcat( extraText, sizeof( extraText ), va( ", aberto por %d ms", rsParams.rs_pbOpenTime ) );
		else if ( o.attackerStaggerMs > 0 && !disarmed )
			Q_strcat( extraText, sizeof( extraText ), va( ", atraso %d ms", o.attackerStaggerMs ) );
		if ( disarmed )
			Q_strcat( extraText, sizeof( extraText ), " | ^1DESARMADO^7" );
		if ( countered )
			Q_strcat( extraText, sizeof( extraText ), va( " | CONTRA-ATAQUE +%d%%", rsParams.rs_counterBonus ) );
		if ( decisive )
			Q_strcat( extraText, sizeof( extraText ), va( " | ^1GOLPE DECISIVO^7 +%d%%", rsParams.rs_breakDamageBonus ) );
		if ( result != RS_BLOCK_NONE && result != RS_BLOCK_PERFECT && pressure < 100 )
			Q_strcat( extraText, sizeof( extraText ), va( " | direcao repetida: %d%% da Postura", pressure ) );
		if ( result != RS_BLOCK_NONE && result != RS_BLOCK_PERFECT && feinted )
			Q_strcat( extraText, sizeof( extraText ), " | depois de uma finta" );
		if ( interrupted )
			Q_strcat( extraText, sizeof( extraText ), " | golpe do defensor interrompido" );

		if ( guardMs >= 0 )
			Com_sprintf( guardText, sizeof( guardText ), "guarda %d ms%s", guardMs, heavy ? " (pesada)" : "" );
		else
			Q_strncpyz( guardText, "sem guarda", sizeof( guardText ) );

		RS_DebugPrint( attacker, defender,
			"^3RESOLVE^7 %s%s | %s | dano %g%% | %s ^7postura %d -> %d | %s ^7postura %d -> %d%s",
			RS_ResultName( result ), note, guardText, o.damagePass / 10.0f,
			RS_Name( defender ), defBefore, dps->stats[STAT_RS_POSTURE],
			RS_Name( attacker ), atkBefore, aps->stats[STAT_RS_POSTURE],
			extraText );
	}

	// postura quebrada agora: queda ou desequilíbrio, aviso
	if ( defBroke )
		RS_ApplyBreak( defender, attacker );
	if ( atkBroke )
		RS_ApplyBreak( attacker, defender );

	return (int)result;
}

/*
RS_KickCanKnockdown

Chute (decisão 5 da pesquisa, estilo OJP): só derruba quem está exposto
— postura quebrada, abertura de especial, desequilibrado (braço jogado
para trás ou aparada quebrada) ou com a postura alta. Os outros só são
empurrados. Sem o mod, a regra do JKA.
*/
qboolean RS_KickCanKnockdown( gentity_t *target ) {
	playerState_t *ps;

	if ( !rsParams.rs_enable || !target || !target->client )
		return qtrue;
	ps = &target->client->ps;
	if ( RS_PostureBroken( ps ) || ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_EXPOSED ) )
		return qtrue;
	if ( PM_SaberInBrokenParry( ps->saberMove ) || ps->saberBlocked == BLOCKED_PARRY_BROKEN )
		return qtrue;
	if ( rsParams.rs_forceKnockPosture > 0 && ps->stats[STAT_RS_POSTURE] >= rsParams.rs_forceKnockPosture )
		return qtrue;
	return qfalse;
}

/*
RS_KickHit (1.3.2)

Um chute acertou "target" sem a guarda no caminho (RS_GuardStopsMelee já passou).
  - acabou de levar um perfeito: +rs_kickPerfect e cai
  - abertura de especial ou Postura de rs_forceKnockPosture: +rs_kickPosture e cai
  - Postura já quebrada: cai, sem somar
  - nenhum desses: +rs_kickPosture e um empurrão leve
Se a Postura encheu com o chute, vale a quebra normal, sem queda. Quem já está no
chão não cai de novo. "getup": o chute de quem se levanta rolando não soma Postura.
Devolve qfalse se a regra é a do JKA.
*/
#define RS_KICK_FALL_PUSH	80.0f	// quem cai fica ao alcance do golpe seguinte

qboolean RS_KickHit( gentity_t *attacker, gentity_t *target, const vec3_t dir, qboolean getup ) {
	playerState_t	*ps;
	qboolean		perfect, fall, down;
	int				before, gain;
	float			push;
	vec3_t			d;

	if ( !rsParams.rs_enable || !rsParams.rs_kick || !attacker || !attacker->client || !target || !target->client || target->health <= 0 )
		return qfalse;
	if ( target->s.eType == ET_NPC && target->s.NPC_class == CLASS_VEHICLE )
		return qfalse;
	ps = &target->client->ps;
	attacker->client->rs.counterUntil = 0;	// a escolha depois do perfeito foi o chute, não o golpe mais forte

	perfect = ( RS_OffBalance( ps ) || PM_SaberInBrokenParry( ps->saberMove ) || ps->saberBlocked == BLOCKED_PARRY_BROKEN ) ? qtrue : qfalse;
	fall = RS_KickCanKnockdown( target );
	down = ( ps->forceHandExtend == HANDEXTEND_KNOCKDOWN || PM_InKnockDown( ps ) || !BG_KnockDownable( ps ) ) ? qtrue : qfalse;
	before = ps->stats[STAT_RS_POSTURE];
	gain = ( getup || RS_PostureBroken( ps ) ) ? 0 : perfect ? rsParams.rs_kickPerfect : rsParams.rs_kickPosture;

	if ( gain > 0 && RS_AddPosture( ps, gain ) ) {
		RS_SendEvent( RS_EV_KICK, target, attacker, 0, ps->stats[STAT_RS_POSTURE] - before, 0, 0 );
		RS_DebugPrint( attacker, target, "^3RESOLVE^7 CHUTE | %s ^7postura %d -> %d", RS_Name( target ), before, ps->stats[STAT_RS_POSTURE] );
		RS_ApplyBreak( target, attacker );	// encheu: a quebra normal, sem queda
		return qtrue;
	}

	if ( down )
		fall = qfalse;
	VectorSet( d, dir[0], dir[1], 0.0f );
	VectorNormalize( d );
	push = fall ? RS_KICK_FALL_PUSH : (float)rsParams.rs_kickPush;
	if ( push > 0.0f )
		VectorMA( ps->velocity, push, d, ps->velocity );
	if ( fall ) {
		ps->forceHandExtend = HANDEXTEND_KNOCKDOWN;
		ps->forceHandExtendTime = level.time + 700;
		ps->forceDodgeAnim = 0;
		ps->quickerGetup = qfalse;
		target->client->rs.kickRollAt = rsParams.rs_kickRoll > 0 ? level.time + rsParams.rs_kickRoll : 0;
		target->client->rs.openEnd = 0;
	}
	RS_SendEvent( RS_EV_KICK, target, attacker, 0, ps->stats[STAT_RS_POSTURE] - before, 0, fall ? RS_EVF_FELL : 0 );
	RS_DebugPrint( attacker, target, "^3RESOLVE^7 CHUTE%s | %s ^7postura %d -> %d%s", perfect ? " depois do perfeito" : "",
		RS_Name( target ), before, ps->stats[STAT_RS_POSTURE], fall ? " | caiu" : "" );
	return qtrue;
}

// caído por um chute, com uma direção apertada: já pode sair rolando?
qboolean RS_KickRollReady( gentity_t *ent ) {
	const usercmd_t	*cmd = &ent->client->pers.cmd;
	int				at = ent->client->rs.kickRollAt;

	if ( at && ( ent->r.svFlags & SVF_BOT ) ) {	// os mais fracos demoram a rolar; todos saem de lado ou para trás
		const int	skill = RS_BotSkillLevel( ent->s.number );
		usercmd_t	*move = &ent->client->pers.cmd;

		at += skill == 1 ? 10000 : skill == 2 ? 200 : skill == 3 ? 80 : 0;
		if ( level.time >= at ) {
			const int side = Q_irand( 0, 4 );

			move->forwardmove = side == 4 ? -127 : 0;
			move->rightmove = side == 4 ? 0 : ( side & 1 ) ? 127 : -127;
		}
	}

	return ( rsParams.rs_enable && at && level.time >= at && level.time < at + 1000 && ent->health > 0 && !ent->client->ps.forceDodgeAnim
		&& ( cmd->forwardmove || cmd->rightmove ) ) ? qtrue : qfalse;
}

// bloqueio seguro durante o próprio golpe, no chão
static qboolean RS_SwingBlocking( const playerState_t *ps ) {
	return ( rsParams.rs_swingBlock && !RS_OffBalance( ps ) && ( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_SWINGBLOCK )
		&& ps->groundEntityNum != ENTITYNUM_NONE ) ? qtrue : qfalse;
}

/*
RS_GuardStopsMelee (1.0.3)

Chute ou soco de frente (RS_InBlockArc) em quem está:
- na guarda erguida, ou
- no swingblock (bloqueio seguro durante o próprio golpe, no chão;
  RS_FLAG2_SWINGBLOCK), como no MB2.
Não passa nada: nem dano nem empurrão. A guarda ganha
rs_meleeBlockPosture de postura (metade na guarda pesada) e pode quebrar.
A HUD mostra bloqueio.
*/
qboolean RS_GuardStopsMelee( gentity_t *attacker, gentity_t *target ) {
	playerState_t	*ps;
	qboolean		swingBlock, guard;
	int				gain, flags = 0;

	if ( !rsParams.rs_enable )
		return qfalse;
	if ( !attacker || !attacker->client || !target || !target->client || target == attacker )
		return qfalse;
	ps = &target->client->ps;
	if ( RS_DuelPreparing( ps, level.time ) || RS_DuelPreparing( &attacker->client->ps, level.time ) )
		return qtrue;	// 1.3.0: contagem do duelo
	if ( ps->stats[STAT_HEALTH] <= 0 || RS_PostureBroken( ps ) )
		return qfalse;

	guard = RS_IsGuarding( ps );
	swingBlock = RS_SwingBlocking( ps );
	if ( !guard && !swingBlock )
		return qfalse;
	if ( !RS_InBlockArc( target, attacker ) )
		return qfalse;

	gain = rsParams.rs_meleeBlockPosture;
	if ( gain < 0 )
		gain = 0;
	if ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ) {
		gain /= 2;
		flags |= RS_FLAG_HEAVY;
	}

	RS_SendEvent( RS_EV_NORMAL, target, attacker, guard ? RS_GuardMs( ps ) : 0, gain, 0, flags );
	G_Sound( target, CHAN_AUTO, G_SoundIndex( "sound/weapons/saber/saberblock3" ) );
	RS_DebugPrint( target, attacker, "^3RESOLVE^7 %s | %s ^7segurou o golpe desarmado de %s ^7(+%d postura)",
		swingBlock && !guard ? "SWINGBLOCK" : "GUARDA", RS_Name( target ), RS_Name( attacker ), gain );
	RS_NoteAttacked( target );
	if ( rsParams.rs_breakBlocked )
		RS_NoteAttacked( attacker );	// 1.3.2: chute ou soco defendido
	if ( gain > 0 && RS_AddPosture( ps, gain ) )
		RS_ApplyBreak( target, attacker );
	return qtrue;
}

/*
RS_GuardStopsLightning, 1.3.2 (pedido do Bruno, como no MB2)

Com Defesa de sabre rs_lightningBlock (3), a guarda erguida ou o swingblock, de
frente, segura o Relâmpago da Força inteiro: nem dano nem choque. Não é questão
de tempo: basta estar defendendo. Gasta rs_lightningForce pontos de Força por
segundo, que também não voltam enquanto isso; sem Força, o raio passa. Não mexe
na Postura. msec = quanto tempo de raio este toque vale; absorbed = Absorver
ligado, que já cuida da Força do jeito do JKA.
*/
qboolean RS_CanBlockLightning( gentity_t *attacker, gentity_t *target ) {
	playerState_t *ps;

	if ( !rsParams.rs_enable || rsParams.rs_lightningBlock <= 0 )
		return qfalse;
	if ( !attacker || !attacker->client || !target || !target->client || target == attacker )
		return qfalse;
	ps = &target->client->ps;
	return ( ps->stats[STAT_HEALTH] > 0 && !RS_PostureBroken( ps ) && ps->fd.forcePowerLevel[FP_SABER_DEFENSE] >= rsParams.rs_lightningBlock
		&& ( rsParams.rs_lightningForce <= 0 || ps->fd.forcePower > 0 ) ) ? qtrue : qfalse;
}

qboolean RS_GuardStopsLightning( gentity_t *attacker, gentity_t *target, int msec, qboolean absorbed ) {
	playerState_t	*ps;

	if ( !RS_CanBlockLightning( attacker, target ) )
		return qfalse;
	ps = &target->client->ps;
	if ( ( !RS_IsGuarding( ps ) && !RS_SwingBlocking( ps ) ) || !RS_InBlockArc( target, attacker ) )
		return qfalse;

	if ( rsParams.rs_lightningForce > 0 && !absorbed ) {
		target->client->rs.lightningMilli += rsParams.rs_lightningForce * msec;
		ps->fd.forcePower -= target->client->rs.lightningMilli / 1000;
		target->client->rs.lightningMilli %= 1000;
		if ( ps->fd.forcePower < 0 )
			ps->fd.forcePower = 0;
		if ( ps->fd.forcePowerRegenDebounceTime < level.time + 300 )
			ps->fd.forcePowerRegenDebounceTime = level.time + 300;
	}
	RS_NoteAttacked( target );

	// faísca em algum ponto da lâmina, e o som do choque no sabre
	if ( level.time >= target->client->rs.lightningNext || level.time < target->client->rs.lightningNext - 1000 ) {
		const bladeInfo_t	*blade = &target->client->saber[0].blade[0];
		vec3_t				org, dir;
		gentity_t			*te;

		if ( blade->lengthMax > 0.0f && Distance( blade->muzzlePoint, ps->origin ) < 96.0f )
			VectorMA( blade->muzzlePoint, blade->lengthMax * flrand( 0.25f, 0.85f ), blade->muzzleDir, org );
		else
			VectorCopy( ps->origin, org );
		VectorSubtract( attacker->client->ps.origin, org, dir );
		VectorNormalize( dir );
		te = G_TempEntity( org, EV_SABER_BLOCK );	// eventParm 0: a faísca do tiro aparado
		VectorCopy( org, te->s.origin );
		VectorCopy( dir, te->s.angles );
		te->s.eventParm = 0;
		if ( !Q_irand( 0, 1 ) )
			G_Sound( target, CHAN_AUTO, G_SoundIndex( va( "sound/weapons/force/lightninghit%i", Q_irand( 1, 3 ) ) ) );
		target->client->rs.lightningNext = level.time + 100;
		RS_DebugPrint( target, attacker, "^3RESOLVE^7 RELAMPAGO | %s ^7defendeu o de %s ^7| Forca %d", RS_Name( target ), RS_Name( attacker ), ps->fd.forcePower );
	}
	return qtrue;
}

/*
RS_GuardStopsTouch

Toque fraco (dano de "sabre encostado", no começo ou no fim de um golpe)
em quem está na guarda e virado para o atacante: o Resolve segura sem
efeito nenhum. Golpes especiais imbloqueáveis passam.
*/
qboolean RS_GuardStopsTouch( gentity_t *attacker, gentity_t *defender, qboolean unblockable ) {
	if ( !rsParams.rs_enable || !attacker || !attacker->client || !defender || !defender->client )
		return qfalse;
	if ( unblockable && !rsParams.rs_specialsBlockable )
		return qfalse;
	if ( !RS_IsGuarding( &defender->client->ps ) )
		return qfalse;
	return RS_InBlockArc( defender, attacker );
}

/*
RS_SaberClash

Duas lâminas golpeando se chocaram. Com rs_interrupt, os dois golpes se
cancelam (os dois quicam), sem dano e sem a trava de sabres do JKA, e cada
um ganha rs_clashPosture de postura (pode quebrar).
Golpes especiais ficam com o JKA. Devolve qtrue se o choque foi tratado.
*/
qboolean RS_SaberClash( gentity_t *a, gentity_t *b ) {
	int			aBefore, bBefore;
	qboolean	aBroke = qfalse, bBroke = qfalse;

	if ( !rsParams.rs_enable || !rsParams.rs_interrupt )
		return qfalse;
	if ( !a || !a->client || !b || !b->client )
		return qfalse;
	RS_DuelMarkFight( a, b );	// 1.3.0
	if ( RS_IsSpecialMove( a->client->ps.saberMove ) || RS_IsSpecialMove( b->client->ps.saberMove ) )
		return qfalse;

	if ( BG_SaberInAttack( a->client->ps.saberMove ) )
		a->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	if ( BG_SaberInAttack( b->client->ps.saberMove ) )
		b->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	a->client->ps.saberAttackWound = level.time + RS_HIT_DEBOUNCE;
	b->client->ps.saberAttackWound = level.time + RS_HIT_DEBOUNCE;

	// o choque custa postura aos dois
	aBefore = a->client->ps.stats[STAT_RS_POSTURE];
	bBefore = b->client->ps.stats[STAT_RS_POSTURE];
	if ( rsParams.rs_clashPosture > 0 ) {
		aBroke = RS_AddPosture( &a->client->ps, rsParams.rs_clashPosture );
		bBroke = RS_AddPosture( &b->client->ps, rsParams.rs_clashPosture );
	}

	RS_SendEvent( RS_EV_CLASH, b, a, 0, b->client->ps.stats[STAT_RS_POSTURE] - bBefore, a->client->ps.stats[STAT_RS_POSTURE] - aBefore, 0 );

	// o outro sabre detecta o mesmo choque no mesmo quadro, mas já com o dano
	// de toque (saberAttackWound acima), então esta mensagem sai uma vez só
	RS_DebugPrint( a, b, "^3RESOLVE^7 CHOQUE | %s ^7e %s ^7golpearam juntos: os dois golpes se cancelaram | postura %d -> %d e %d -> %d",
		RS_Name( a ), RS_Name( b ), aBefore, a->client->ps.stats[STAT_RS_POSTURE], bBefore, b->client->ps.stats[STAT_RS_POSTURE] );

	if ( aBroke )
		RS_ApplyBreak( a, b );
	if ( bBroke )
		RS_ApplyBreak( b, a );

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
RS_ForceCanKnockdown

Empurrão e Puxão da Força: com o Resolve, derrubam só quem está com a
postura alta (rs_forceKnockPosture); quem está calmo só é empurrado.
Devolve -1 para "decida como o JKA", 0 para "não derruba", 1 para "derruba".
*/
int RS_ForceCanKnockdown( gentity_t *target ) {
	if ( !rsParams.rs_enable || rsParams.rs_forceKnockPosture <= 0 || !target || !target->client )
		return -1;
	if ( target->client->ps.stats[STAT_RS_POSTURE] >= rsParams.rs_forceKnockPosture )
		return 1;
	return 0;
}

/*
RS_AutoParry

Na guarda, o sabre segue sozinho o golpe que está chegando: procura o
adversário mais perto que está golpeando na sua direção e põe a aparada
(LS_PARRY_*) do lado em que a lâmina dele está, antes do contato. Usa a
mesma escolha de lado do JKA (WP_SaberBlockNonRandom).
*/
static int RS_ParryForBlocked( int blocked ) {
	switch ( blocked ) {
	case BLOCKED_UPPER_RIGHT:	return LS_PARRY_UR;
	case BLOCKED_UPPER_LEFT:	return LS_PARRY_UL;
	case BLOCKED_LOWER_RIGHT:	return LS_PARRY_LR;
	case BLOCKED_LOWER_LEFT:	return LS_PARRY_LL;
	case BLOCKED_TOP:			return LS_PARRY_UP;
	default:					return LS_NONE;
	}
}

// Ponto da lâmina do adversário mais perto do defensor (dois sabres e bastão inclusos).
static float RS_NearestBladePoint( gentity_t *enemy, const vec3_t from, vec3_t out ) {
	float best = -1.0f;
	int i, j;

	for ( i = 0; i < MAX_SABERS; i++ ) {
		saberInfo_t *saber = &enemy->client->saber[i];

		if ( !saber->model[0] )
			continue;
		for ( j = 0; j < saber->numBlades && j < MAX_BLADES; j++ ) {
			bladeInfo_t	*blade = &saber->blade[j];
			vec3_t		pt;
			float		d;

			// lengthMax: o servidor nunca preenche length (só o cliente anima a lâmina). Até a
			// 1.3.0 este código lia length, sempre 0, e a guarda não seguia golpe nenhum.
			if ( blade->lengthMax <= 0.0f )
				continue;
			VectorMA( blade->muzzlePoint, blade->lengthMax * 0.6f, blade->muzzleDir, pt );
			d = DistanceSquared( pt, from );
			if ( best < 0.0f || d < best ) {
				best = d;
				VectorCopy( pt, out );
			}
		}
	}
	return best;
}

// até onde o golpe dele chega (lâmina e braço), mais o que ele avança até o contato
static float RS_SwingReach( gentity_t *enemy, const vec3_t target ) {
	float	blade = 0.0f, closing;
	vec3_t	dir;
	int		i, j;

	for ( i = 0; i < MAX_SABERS; i++ ) {
		saberInfo_t *saber = &enemy->client->saber[i];

		for ( j = 0; saber->model[0] && j < saber->numBlades && j < MAX_BLADES; j++ ) {
			if ( saber->blade[j].lengthMax > blade )
				blade = saber->blade[j].lengthMax;
		}
	}
	VectorSubtract( target, enemy->client->ps.origin, dir );
	VectorNormalize( dir );
	closing = DotProduct( enemy->client->ps.velocity, dir );
	return blade + 40.0f + ( closing > 0.0f ? closing * 0.25f : 0.0f );
}

/*
RS_GuardSweep, 1.3.0

O servidor vê a lâmina em 20 fotos por segundo, e um golpe rápido cabe em duas
ou três. Aqui o caminho entre a foto anterior e a atual é medido até quem está
na guarda: se a lâmina passou ao alcance do sabre dele (RS_GUARD_RADIUS), foi
aparada, e o golpe conta. Só vale para golpes que o teste normal não pegou.
*/
#define RS_GUARD_RADIUS		26.0f	// do eixo do corpo: a metade da caixa (15) mais o sabre à frente
#define RS_SWEEP_STEPS		8

static float RS_BladeToBody( const vec3_t base, const vec3_t dir, float length, const vec3_t body, vec3_t out ) {
	float	t, best = 99999.0f;
	vec3_t	p;

	for ( t = 0.0f; t <= length; t += 4.0f ) {
		float dx, dy, d;

		VectorMA( base, t, dir, p );
		if ( p[2] < body[2] - 24.0f || p[2] > body[2] + 44.0f )
			continue;
		dx = p[0] - body[0];
		dy = p[1] - body[1];
		d = sqrt( dx * dx + dy * dy );
		if ( d < best ) {
			best = d;
			VectorCopy( p, out );
		}
	}
	return best;
}

void RS_GuardSweep( gentity_t *ent ) {
	int i, j, k, n;

	if ( !rsParams.rs_enable || RS_IsSpecialMove( ent->client->ps.saberMove ) || ent->client->ps.saberAttackWound >= level.time )
		return;
	for ( n = 0; n < level.num_entities; n++ ) {
		gentity_t	*e = &g_entities[n];
		float		best = 99999.0f;
		vec3_t		at;

		if ( e == ent || !e->inuse || !e->client || e->health <= 0 || !RS_IsGuarding( &e->client->ps ) )
			continue;
		if ( ( OnSameTeam( ent, e ) && !g_friendlySaber.integer ) || !RS_SameDim( ent, e ) || !RS_InBlockArc( e, ent ) )
			continue;
		if ( DistanceSquared( ent->client->ps.origin, e->client->ps.origin ) > 128.0f * 128.0f || RS_FindContact( ent, n, qfalse ) )
			continue;

		for ( i = 0; i < MAX_SABERS; i++ ) {
			saberInfo_t *saber = &ent->client->saber[i];

			for ( j = 0; saber->model[0] && j < saber->numBlades && j < MAX_BLADES; j++ ) {
				bladeInfo_t *b = &saber->blade[j];

				if ( b->lengthMax <= 0.0f || b->storageTime != level.time )
					continue;	// apagada
				for ( k = 0; k <= RS_SWEEP_STEPS; k++ ) {
					const float	f = (float)k / RS_SWEEP_STEPS;
					vec3_t		base, dir, p;
					float		d;

					VectorSubtract( b->muzzlePoint, b->muzzlePointOld, base );
					VectorMA( b->muzzlePointOld, f, base, base );
					VectorSubtract( b->muzzleDir, b->muzzleDirOld, dir );
					VectorMA( b->muzzleDirOld, f, dir, dir );
					if ( VectorNormalize( dir ) < 0.1f )
						continue;
					d = RS_BladeToBody( base, dir, b->lengthMax, e->client->ps.origin, p );
					if ( d < best ) {
						best = d;
						VectorCopy( p, at );
					}
				}
			}
		}
		if ( best <= RS_GUARD_RADIUS ) {
			trace_t	tr;
			int		dmg = 0;

			// nada de aparar através de uma parede
			trap->Trace( &tr, ent->client->ps.origin, NULL, NULL, e->client->ps.origin, ent->s.number, MASK_SOLID, qfalse, 0, 0 );
			if ( tr.fraction == 1.0f )
				RS_SaberHit( ent, e, at, &dmg, qfalse );
		}
	}
}

static void RS_AutoParry( gentity_t *ent ) {
	playerState_t	*ps = &ent->client->ps;
	gentity_t		*threat = NULL;
	float			bestDist = 0.0f, range = (float)rsParams.rs_autoParryRange;
	vec3_t			bladePt;
	int				i, saved, parry;

	if ( !rsParams.rs_autoParry || range <= 0.0f || !RS_IsGuarding( ps ) )
		return;
	if ( ps->saberBlocked != BLOCKED_NONE || ps->weapon != WP_SABER || ps->saberInFlight || BG_SabersOff( ps ) )
		return;
	if ( ps->forceHandExtend != HANDEXTEND_NONE || PM_InKnockDown( ps ) )
		return;
	if ( PM_SaberInBrokenParry( ps->saberMove ) || PM_SaberInKnockaway( ps->saberMove ) )
		return;
	if ( ent->client->rs.nextAutoParry > level.time )
		return;

	for ( i = 0; i < level.num_entities; i++ ) {
		gentity_t		*e = &g_entities[i];
		playerState_t	*eps;
		float			d;

		if ( e == ent || !e->inuse || !e->client || e->health <= 0 )
			continue;
		eps = &e->client->ps;
		if ( eps->weapon != WP_SABER || eps->saberInFlight || BG_SabersOff( eps ) )
			continue;
		if ( !RS_InSwingMove( eps->saberMove ) || PM_SaberInStart( eps->saberMove ) )
			continue;	// armando o golpe ainda não: a aparada acabaria antes de ele chegar
		if ( RS_IsSpecialMove( eps->saberMove ) && !rsParams.rs_specialsBlockable )
			continue;	// especial passa pela guarda: o sabre não finge que vai segurar
		if ( OnSameTeam( ent, e ) || !RS_SameDim( ent, e ) )
			continue;

		d = Distance( eps->origin, ps->origin );
		if ( d > range || d > RS_SwingReach( e, ps->origin ) )
			continue;	// 1.3.0: golpe no vazio: o sabre não finge que aparou
		if ( !RS_InBlockArc( ent, e ) )
			continue;
		if ( !InFront( ps->origin, eps->origin, eps->viewangles, 0.0f ) )
			continue;	// ele não está golpeando para o meu lado
		if ( !threat || d < bestDist ) {
			threat = e;
			bestDist = d;
		}
	}

	if ( !threat || RS_NearestBladePoint( threat, ps->origin, bladePt ) < 0.0f )
		return;

	// lado da aparada, como o JKA escolhe para um golpe que acerta ali
	saved = ps->saberBlocked;
	WP_SaberBlockNonRandom( ent, bladePt, qfalse );
	parry = RS_ParryForBlocked( ps->saberBlocked );
	if ( parry == LS_NONE || ( ps->saberMove == parry && ps->weaponTime > 0 ) ) {
		ps->saberBlocked = saved;	// já está aparando desse lado
		return;
	}
	ent->client->rs.nextAutoParry = level.time + 150;
}

/*
Compara os valores do mod com os do quadro anterior e avisa no rs_debug
o que começou ou terminou: guarda erguida, anti-spam, abertura de
especial, fim da quebra e golpes (com a postura).
*/
static void RS_DebugEvents( gentity_t *ent ) {
	gclient_t	*client = ent->client;
	int			guard = client->ps.stats[STAT_RS_GUARD];
	int			brk = client->ps.stats[STAT_RS_BREAK];
	int			swing = client->ps.stats[STAT_RS_SWING];
	int			flags = client->ps.stats[STAT_RS_FLAGS];
	int			posture = client->ps.stats[STAT_RS_POSTURE];

	if ( rs_debug.integer ) {
		// guarda erguida agora
		if ( guard > 0 && client->rs.prevGuard <= 0 ) {
			if ( flags & RS_FLAG_MASHLOCK )
				RS_DebugSelf( ent, 1, "^3RESOLVE^7 ANTI-SPAM | soltou e apertou em menos de %d ms: a guarda continua de %d ms, sem perfeito | postura %d",
					rsParams.rs_pbMashLock, guard - 1, posture );
			else
				RS_DebugSelf( ent, 2, "^3RESOLVE^7 guarda erguida%s | postura %d", ( flags & RS_FLAG_HEAVY ) ? " (pesada)" : "", posture );
		}

		// abertura de especial começou (a postura quebrada avisa em RS_ApplyBreak)
		if ( brk > 0 && client->rs.prevBreak <= 0 && ( flags & RS_FLAG_EXPOSED ) )
			RS_DebugSelf( ent, 1, "^3RESOLVE^7 ABERTURA | golpe especial: %d ms sem bloquear nem atacar | postura %d", brk, posture );

		// acabou
		if ( brk <= 0 && client->rs.prevBreak > 0 )
			RS_DebugSelf( ent, 1, "^3RESOLVE^7 guarda livre de novo (solte e aperte o bloqueio) | postura %d", posture );

		// golpe novo
		if ( swing > 0 && ( client->rs.prevSwing <= 0 || swing < client->rs.prevSwing ) ) {
			if ( flags & RS_FLAG_QUICKCUT )
				RS_DebugSelf( ent, 1, "^3RESOLVE^7 ATAQUE RAPIDO | soltou o bloqueio com o ataque seguro: preparacao cortada, +%d de postura | postura %d",
					rsParams.rs_quickAttackPosture, posture );
			else
				RS_DebugSelf( ent, 2, "^3RESOLVE^7 golpe%s | %do do combo | estilo %d | postura %d", RS_IsSpecialMove( client->ps.saberMove ) ? " especial" : "",
					client->ps.saberAttackChainCount > 0 ? client->ps.saberAttackChainCount : 1, client->ps.fd.saberAnimLevel, posture );
		}
	}

	client->rs.prevGuard = guard;
	client->rs.prevBreak = brk;
	client->rs.prevSwing = swing;
}

/*
RS_NoteAttacked, 1.3.2: depois de uma quebra, quem é atacado de novo (golpe
defendido ou não, tiro, chute, Força) fica com a Postura no valor em que estava
até passar rs_postureDelay sem outro ataque. Fora dessa fase, não muda nada.
*/
void RS_NoteAttacked( gentity_t *ent ) {
	if ( !rsParams.rs_enable || !ent || !ent->client || !ent->client->rs.breakWait )
		return;
	ent->client->rs.breakWait = 2;
	ent->client->rs.lastGain = level.time;
}

/*
RS_ClientThink

Chamado em ClientThink_real depois do movimento. Faz a postura cair com
o tempo, aplica a quebra que o pmove marcou (golpe especial) e avisa as
fintas no rs_debug. A contagem da quebra fica no pmove, para o cliente
prever quando pode bloquear de novo.
*/
void RS_ClientThink( gentity_t *ent ) {
	gclient_t		*client;
	playerState_t	*ps;
	int				msec, posture;
	qboolean		heavy, moving;

	if ( !rsParams.rs_enable || !ent || !ent->client )
		return;

	client = ent->client;
	ps = &client->ps;

	msec = level.time - client->rs.lastThink;
	client->rs.lastThink = level.time;
	if ( msec < 0 || msec > 1000 )
		msec = 0;

	// postura quebrada marcada pelo pmove (especial ou entrada na guarda)
	if ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_BREAKNEW )
		RS_ApplyBreak( ent, NULL );

	// postura cai com o tempo (não durante a quebra, e só depois de rs_postureDelay sem ganhar)
	posture = ps->stats[STAT_RS_POSTURE];
	if ( posture > client->rs.prevPosture ) {
		client->rs.lastGain = level.time;
		if ( client->rs.breakWait )
			client->rs.breakWait = 2;
	}
	// 1.3.2: a quebra não zera a barra. Ela começa a cair rs_breakDelay depois do fim da quebra, mesmo golpeando;
	// ser atacado (RS_NoteAttacked) ou ganhar Postura trava a queda por rs_postureDelay
	if ( RS_PostureBroken( ps ) ) {
		client->rs.lastGain = level.time;
		client->rs.breakWait = 1;
	}
	else if ( posture <= 0 || ps->stats[STAT_HEALTH] <= 0 )
		client->rs.breakWait = 0;	// esvaziou: volta tudo ao normal

	if ( ps->stats[STAT_HEALTH] <= 0 || client->sess.sessionTeam == TEAM_SPECTATOR ) {
		client->rs.decayMilli = 0;
	}
	else if ( posture > 0 && !RS_PostureBroken( ps ) && level.time - client->rs.lastGain >= ( client->rs.breakWait == 1 ? rsParams.rs_breakDelay : rsParams.rs_postureDelay ) ) {
		rsParams_t	rules = rsParams;
		int			decay;

		moving = ( ps->stats[STAT_RS_SWING] > 0 ) ? qtrue : qfalse;
		// guarda andando devagar ou parado (1.3.2: parado não é mais a guarda pesada, mas a queda continua igual)
		heavy = ( !moving && RS_IsGuarding( ps ) && ( ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY )
			|| ( ps->groundEntityNum != ENTITYNUM_NONE && !client->pers.cmd.forwardmove && !client->pers.cmd.rightmove ) ) ) ? qtrue : qfalse;
		if ( !moving && !heavy && ps->groundEntityNum != ENTITYNUM_NONE ) {
			float speed2 = ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1];
			if ( speed2 > 150.0f * 150.0f )
				moving = qtrue;	// correndo
		}

		// 1.3.2: depois de uma quebra, rs_breakDecay por segundo; com rs_breakDecayFull, ferido ou correndo também. Golpear custa: rs_breakDecaySwing %
		if ( client->rs.breakWait && rsParams.rs_breakDecay > rsParams.rs_postureDecay )
			rules.rs_postureDecay = rsParams.rs_breakDecay;
		decay = RS_PostureDecay( msec, heavy, moving, ps->stats[STAT_HEALTH], ps->stats[STAT_MAX_HEALTH], &rules );
		if ( client->rs.breakWait && rsParams.rs_breakDecayFull && rsParams.rs_breakDecay > 0 )
			decay = rules.rs_postureDecay * msec * ( ps->stats[STAT_RS_SWING] > 0 ? Com_Clampi( 0, 100, rsParams.rs_breakDecaySwing ) : 100 ) / 100;
		client->rs.decayMilli += decay;
		if ( client->rs.decayMilli >= 1000 ) {
			RS_AddPosture( ps, -( client->rs.decayMilli / 1000 ) );
			client->rs.decayMilli %= 1000;
		}
	}
	if ( ps->stats[STAT_RS_POSTURE] > 0 && RS_AdminGod( &g_entities[ps->clientNum] ) )
		ps->stats[STAT_RS_POSTURE] = 0;	// 1.3.4: rs_admin god
	client->rs.prevPosture = ps->stats[STAT_RS_POSTURE];

	// 1.3.0: a espera depois de um choque é só do golpe que chocou: o próximo já conta
	if ( ps->stats[STAT_RS_SWING] > 0 && abs( RS_SwingStart( ps ) - client->rs.lastSwing ) > RS_SWING_TOLERANCE ) {
		client->rs.lastSwing = RS_SwingStart( ps );
		// 1.3.2: o primeiro golpe depois de uma finta
		if ( client->rs.feintAt && level.time - client->rs.feintAt <= rsParams.rs_feintBonusTime )
			client->rs.feintSwing = client->rs.lastSwing;
		client->rs.feintAt = 0;
		if ( !ps->saberInFlight )
			ps->saberAttackWound = 0;
	}

	// golpe emendado que começou encostado na guarda (ver RS_ResolveHit): conta agora
	if ( client->rs.restSwing && ps->stats[STAT_RS_SWING] > RS_SWING_WARMUP ) {
		gentity_t *target = &g_entities[client->rs.restTarget];

		if ( abs( RS_SwingStart( ps ) - client->rs.restSwing ) <= RS_SWING_TOLERANCE && BG_SaberInAttack( ps->saberMove )
			&& target->inuse && target->client && target->health > 0 && RS_IsGuarding( &target->client->ps )
			&& RS_InBlockArc( target, ent ) && !RS_FindContact( ent, target->s.number, qfalse ) )
		{
			int		dmg = 0;
			vec3_t	point;

			if ( RS_NearestBladePoint( ent, target->client->ps.origin, point ) >= 0.0f )
				RS_SaberHit( ent, target, point, &dmg, qfalse );
		}
		client->rs.restSwing = 0;
	}

	RS_NoteSwingDir( ent );	// 1.3.2
	RS_AutoParry( ent );
	RS_GrappleClientThink( ent );	// 1.3.0

	// 1.3.0: o contra-ataque já entrou: o desequilíbrio acaba logo, para não virar uma série de golpes de graça
	if ( client->rs.openEnd && level.time >= client->rs.openEnd ) {
		client->rs.openEnd = 0;
		if ( RS_OffBalance( ps ) && ps->stats[STAT_RS_BREAK] <= 0 ) {
			ps->saberMove = LS_READY;
			ps->saberBlocked = BLOCKED_NONE;
			ps->weaponTime = ps->torsoTimer = 0;
			ps->stats[STAT_RS_FLAGS] &= ~RS_FLAG_STAGGER;
		}
	}

	if ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_FEINTED ) {
		ps->stats[STAT_RS_FLAGS] &= ~RS_FLAG_FEINTED;
		client->rs.feintAt = level.time;
		client->rs.feintSwing = 0;
		client->rs.lastGain = level.time;	// 1.3.2: cada finta recomeça a espera para a Postura cair
		RS_DebugSelf( ent, 1, "^3RESOLVE^7 FINTA %d | golpe cancelado | postura %d", RS_MemoGet( ps, RS_MEMO_FEINTS ), ps->stats[STAT_RS_POSTURE] );
	}

	RS_DebugEvents( ent );
}

/*
===========================================================================
RESOLVE 1.0.4 — morte por sabre: corte e empurrão
===========================================================================
*/

// velocidade do meio da lâmina de quem golpeou, pelas duas últimas medidas do servidor
qboolean RS_BladeVelocity( const gentity_t *ent, vec3_t vel ) {
	const gclient_t	*cl;
	vec3_t			a, b;
	float			half;

	VectorClear( vel );
	if ( !ent || !ent->client )
		return qfalse;
	cl = ent->client;
	if ( cl->ps.weapon != WP_SABER || !cl->olderIsValid || cl->rs.saberMs <= 0 || cl->rs.saberMs > 200 || level.time - cl->lastSaberStorageTime >= 200 )
		return qfalse;
	half = cl->saber[0].blade[0].lengthMax * 0.6f;
	VectorMA( cl->olderSaberBase, half, cl->rs.olderSaberDir, a );
	VectorMA( cl->lastSaberBase_Always, half, cl->lastSaberDir_Always, b );
	VectorSubtract( b, a, vel );
	VectorScale( vel, 1000.0f / cl->rs.saberMs, vel );
	return qtrue;
}

int RS_DismemberChance( const gentity_t *ent ) {
	if ( rsParams.rs_dismember <= 0 )
		return 0;
	if ( ent && ent->client && ( ent->client->ps.stats[STAT_RS_FLAGS] & RS_FLAG_DECISIVE ) )
		return 100;		// morreu no golpe decisivo
	return Com_Clampi( 0, 100, rsParams.rs_dismemberChance );
}

qboolean RS_DismemberAllowed( int limbType ) {
	if ( rsParams.rs_dismember <= 0 )
		return qfalse;
	if ( rsParams.rs_dismember == 1 && ( limbType == G2_MODELPART_HEAD || limbType == G2_MODELPART_WAIST ) )
		return qfalse;
	return qtrue;
}

// o corpo vai na direção do golpe e para longe de quem bateu
void RS_DeathPush( gentity_t *self, gentity_t *attacker, int mod ) {
	vec3_t	dir, away;
	float	push = rsParams.rs_deathPush;

	if ( push <= 0.0f || mod != MOD_SABER || !self || !self->client || !attacker || !attacker->client || attacker == self )
		return;
	if ( push > 600.0f )
		push = 600.0f;
	if ( self->client->ps.stats[STAT_RS_FLAGS] & RS_FLAG_DECISIVE )
		push *= 1.5f;

	VectorSubtract( self->r.currentOrigin, attacker->r.currentOrigin, away );
	away[2] = 0;
	VectorNormalize( away );
	if ( RS_BladeVelocity( attacker, dir ) ) {
		dir[2] = 0;
		if ( VectorNormalize( dir ) < 60.0f )
			VectorClear( dir );		// lâmina quase parada: só para longe
	}
	VectorScale( dir, 0.65f, dir );
	VectorMA( dir, 0.7f, away, dir );
	if ( VectorNormalize( dir ) < 0.01f )
		return;
	VectorMA( self->client->ps.velocity, push, dir, self->client->ps.velocity );
	self->client->ps.velocity[2] += push * 0.55f;
}

/*
===========================================================================
Armas de fogo (1.2.0)
===========================================================================
*/

// Correndo ou no ar, o tiro sai fora do centro. Parado ou andando, como no JKA.
void RS_GunSpread( gentity_t *ent, vec3_t forward, vec3_t right, vec3_t up ) {
	float	max = (float)rsParams.rs_gunRunSpread, r, a;

	if ( max <= 0.0f || !ent || !ent->client || !( RS_GunRule( &ent->client->ps ) || RS_PistolAiming( &ent->client->ps ) ) || RS_GunSteady( &ent->client->ps ) )
		return;
	if ( max > 30.0f )
		max = 30.0f;
	r = tanf( DEG2RAD( max ) ) * sqrtf( flrand( 0.0f, 1.0f ) );	// espalhado por igual no círculo
	a = flrand( 0.0f, 2.0f * M_PI );
	VectorMA( forward, r * cosf( a ), right, forward );
	VectorMA( forward, r * sinf( a ), up, forward );
	VectorNormalize( forward );
	MakeNormalVectors( forward, right, up );
}

/*
RS_ShotBlocked, 1.3.0: tiro aparado na guarda também custa Postura.

A conta: no bloqueio normal, rs_shotPosture % do dano do tiro (E-11: 20 de dano,
4 de Postura; um golpe custa 15). No ruim, no perfeito e na guarda pesada, o tiro
muda na mesma proporção em que o golpe muda (ruim: 40 / 15, quase o triplo).
Limite: somados, os tiros de um segundo nunca custam mais que um golpe defendido
do mesmo jeito; senão um Repeater, com 10 tiros por segundo, quebraria a guarda
em 3 s. Quem apara com a lâmina no meio de um golpe, sem guarda, não paga.
*/
void RS_ShotBlocked( gentity_t *defender, gentity_t *shooter, int damage, qboolean returned ) {
	playerState_t	*ps;
	rsParams_t		p = rsParams;
	rsBlockResult_t	result;
	int				guardMs, full, base = rsParams.rs_blockNormalPosture, gain = 0, flags = RS_EVF_SHOT;
	qboolean		mash;

	if ( !rsParams.rs_enable || !defender || !defender->client )
		return;
	ps = &defender->client->ps;
	defender->client->rs.shotGain = 0;
	if ( !RS_IsGuarding( ps ) )
		return;
	if ( !shooter || !shooter->inuse || !shooter->client || shooter == defender )
		shooter = NULL;
	if ( shooter )
		RS_DuelMarkFight( shooter, defender );
	RS_NoteAttacked( defender );	// 1.3.2

	guardMs = RS_GuardMs( ps );
	mash = ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ) ? qtrue : qfalse;
	if ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ) {
		flags |= RS_EVF_HEAVY;
		RS_HeavyParams( &p );
	}
	result = RS_ResolveBlock( guardMs, mash, &p );
	full = RS_BlockOutcome( result, &p ).defenderPosture;	// quanto custaria um golpe

	if ( rsParams.rs_shotPosture > 0 && damage > 0 && full > 0 && base > 0 ) {
		if ( level.time - defender->client->rs.shotStart >= 1000 || level.time < defender->client->rs.shotStart ) {
			defender->client->rs.shotStart = level.time;
			defender->client->rs.shotSum = 0;
		}
		gain = (int)( (float)damage * rsParams.rs_shotPosture / 100.0f * full / base + 0.5f );
		if ( gain < 1 )
			gain = 1;
		if ( gain > full - defender->client->rs.shotSum )
			gain = full - defender->client->rs.shotSum;
		if ( gain < 0 )
			gain = 0;
		if ( result == RS_BLOCK_PERFECT && rsParams.rs_pbSafe && ps->stats[STAT_RS_POSTURE] + gain >= RS_PostureMax() ) {
			gain = RS_PostureMax() - 1 - ps->stats[STAT_RS_POSTURE];	// 1.3.2: nem o perfeito num tiro quebra quem o faz
			if ( gain < 0 )
				gain = 0;
			defender->client->rs.lastGain = level.time;
		}
		defender->client->rs.shotSum += gain;
		defender->client->rs.shotGain = gain;
	}

	// o perfeito que devolve o tiro mais forte avisa em RS_ShotReturned
	if ( gain > 0 && !( result == RS_BLOCK_PERFECT && returned && rsParams.rs_gunPerfectMult > 100 ) )
		RS_SendEvent( (rsEventKind_t)result, defender, shooter, guardMs, gain, 0, flags );
	RS_DebugPrint( defender, shooter, "^3RESOLVE^7 TIRO | %s | %s ^7| guarda %d ms%s | dano %d | +%d postura",
		RS_ResultName( result ), RS_Name( defender ), guardMs, ( flags & RS_EVF_HEAVY ) ? " (pesada)" : "", damage, gain );
	if ( gain > 0 && RS_AddPosture( ps, gain ) )
		RS_ApplyBreak( defender, shooter );
}

/*
O sabre devolveu um tiro. Se a guarda ainda está na janela do perfeito, ele
volta com mais dano e (1.3.1, rs_gunPerfectAim) exatamente para a mira de quem
defendeu: com Defesa de sabre 3, todos os tiros da janela; com 1 ou 2, um só
por guarda erguida. Fora da janela, e nos outros tiros, o rumo é o do JKA
(3 volta em quem atirou, 2 sai torto, 1 some).
*/
static qboolean RS_ShotPerfect( const gentity_t *defender ) {
	const playerState_t *ps;

	if ( !rsParams.rs_enable || !defender || !defender->client )
		return qfalse;
	ps = &defender->client->ps;
	return ( RS_IsGuarding( ps ) && RS_GuardMs( ps ) <= rsParams.rs_pbWindow && !( ps->stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ) ) ? qtrue : qfalse;
}

// quando esta guarda foi erguida, no relógio dos comandos dele: identifica o aperto
static int RS_GuardStart( const playerState_t *ps ) {
	return ps->commandTime - RS_GuardMs( ps );
}

static qboolean RS_ShotAims( const gentity_t *defender, int defLevel ) {
	if ( !rsParams.rs_gunPerfectAim || !RS_ShotPerfect( defender ) )
		return qfalse;
	return ( defLevel >= FORCE_LEVEL_3 || !defender->client->rs.shotAimed
		|| defender->client->rs.shotAimed != RS_GuardStart( &defender->client->ps ) + 1 ) ? qtrue : qfalse;
}

// este tiro vai voltar (ou sair torto), em vez de sumir na lâmina?
qboolean RS_ShotWillReturn( const gentity_t *defender, int defLevel ) {
	return ( defLevel != FORCE_LEVEL_1 || RS_ShotAims( defender, defLevel ) ) ? qtrue : qfalse;
}

// de onde o tiro está até o ponto que a mira mostra. Bots e NPCs erram conforme o nível.
static void RS_ShotAimDir( gentity_t *defender, gentity_t *missile, vec3_t dir ) {
	static const float	miss[4] = { 7.0f, 4.0f, 2.0f, 0.8f };	// graus
	playerState_t		*ps = &defender->client->ps;
	vec3_t				eye, angles, forward, end;
	trace_t				tr;

	VectorCopy( ps->origin, eye );
	eye[2] += ps->viewheight;
	VectorCopy( ps->viewangles, angles );
	if ( !RS_IsHuman( defender ) ) {
		const float m = miss[Com_Clampi( 0, 3, RS_BotSkillLevel( defender->s.number ) - 1 )];
		angles[YAW] += flrand( -m, m );
		angles[PITCH] += flrand( -m, m ) * 0.6f;
	}
	AngleVectors( angles, forward, NULL, NULL );
	VectorMA( eye, 8192.0f, forward, end );
	trap->Trace( &tr, eye, NULL, NULL, end, defender->s.number, MASK_SHOT, qfalse, 0, 0 );
	VectorSubtract( tr.endpos, missile->r.currentOrigin, dir );
	if ( tr.startsolid || DotProduct( dir, forward ) < 24.0f )
		VectorCopy( forward, dir );		// alvo colado: o ponto pode ficar atrás do tiro
	VectorNormalize( dir );
}

// Devolve qtrue se o tiro continua no ar.
qboolean RS_ShotReturned( gentity_t *defender, gentity_t *missile, int defLevel ) {
	const playerState_t	*ps;
	const qboolean		aims = missile && RS_ShotAims( defender, defLevel ) ? qtrue : qfalse;
	int					mult = rsParams.rs_gunPerfectMult, max;

	if ( !missile || !defender || !defender->client )
		return ( defLevel != FORCE_LEVEL_1 ) ? qtrue : qfalse;
	if ( defLevel == FORCE_LEVEL_1 && !aims )
		return qfalse;
	missile->rsReturned = qtrue;
	if ( !RS_ShotPerfect( defender ) || ( !aims && mult <= 100 ) )
		return qtrue;
	ps = &defender->client->ps;

	if ( aims ) {
		vec3_t	dir;
		float	speed;

		if ( defLevel == FORCE_LEVEL_1 ) {	// ele ia sumir: passa a ser de quem defendeu, como nos outros níveis
			AngleVectors( ps->viewangles, dir, NULL, NULL );
			G_ReflectMissile( defender, missile, dir );
		}
		speed = VectorLength( missile->s.pos.trDelta );
		RS_ShotAimDir( defender, missile, dir );
		VectorScale( dir, speed, missile->s.pos.trDelta );
		VectorCopy( missile->r.currentOrigin, missile->s.pos.trBase );
		missile->s.pos.trTime = level.time;
		defender->client->rs.shotAimed = RS_GuardStart( ps ) + 1;
	}

	if ( mult > 100 ) {
		if ( !missile->rsShotDamage )
			missile->rsShotDamage = missile->damage;
		max = missile->rsShotDamage * ( rsParams.rs_gunPerfectMax > 100 ? rsParams.rs_gunPerfectMax : 100 ) / 100;
		missile->damage = missile->damage * mult / 100;
		if ( missile->damage > max )
			missile->damage = max;
		if ( missile->splashDamage > 0 )
			missile->splashDamage = missile->splashDamage * mult / 100;
		RS_SendEvent( RS_EV_PERFECT, defender, NULL, RS_GuardMs( ps ), defender->client->rs.shotGain, 0, RS_EVF_SHOT | ( aims ? RS_EVF_AIMED : 0 ) );
	}
	RS_DebugPrint( defender, NULL, "^3RESOLVE^7 TIRO DEVOLVIDO NO PERFEITO | %s ^7| guarda %d ms | dano %d (era %d)%s",
		RS_Name( defender ), RS_GuardMs( ps ), missile->damage, missile->rsShotDamage ? missile->rsShotDamage : missile->damage, aims ? " | na mira" : "" );
	return qtrue;
}

// um tiro devolvido por "owner" acertou "target" (para os números do perfil)
void RS_ShotHit( gentity_t *target, gentity_t *owner ) {
	if ( !rsParams.rs_enable || !target || !target->client || !owner || !owner->client || owner == target )
		return;
	RS_SendEvent( RS_EV_SHOTHIT, target, owner, 0, 0, 0, RS_EVF_SHOT );
}
