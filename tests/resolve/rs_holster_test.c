/*
RESOLVE 1.1.0 — coldre: guardar sozinho e segurar a tecla do sabre.
O código real do cgame com um motor falso (relógio, teclado e comandos).
*/
#include "cg_resolve_holster.c"

static int		tests, fails;
#define CHECK( c, name ) do { tests++; if ( !(c) ) { fails++; printf( "  FALHOU: %s (linha %d)\n", name, __LINE__ ); } } while ( 0 )

cg_t				cg;
cgs_t				cgs;
centity_t			cg_entities[MAX_GENTITIES];
vmCvar_t			rs_holster, rs_holsterStaff, rs_holsterAuto, rs_holsterHold, rs_gunHolster;
int					WeaponReadyAnim[WP_NUM_WEAPONS] = { [WP_BRYAR_PISTOL] = TORSO_WEAPONREADY2, [WP_BLASTER] = TORSO_WEAPONREADY3 };
int					WeaponAttackAnim[WP_NUM_WEAPONS] = { [WP_BRYAR_PISTOL] = BOTH_ATTACK2, [WP_BLASTER] = BOTH_ATTACK3 };
cgameImport_t		*trap;

qboolean BG_InSlopeAnim( int anim ) { return ( anim >= LEGS_LEFTUP1 && anim <= LEGS_RIGHTUP5 ) ? qtrue : qfalse; }

static cgameImport_t	fake;
static snapshot_t		snap;
static qboolean			down[256];
static int				bound1 = '1', catcher, toggles, buttons;

static int		F_GetKey( const char *b ) { return !Q_stricmp( b, "weapon 1" ) ? bound1 : -1; }
static qboolean	F_IsDown( int k ) { return down[k]; }
static int		F_Catcher( void ) { return catcher; }
static void		F_Console( const char *t ) { if ( strstr( t, "sv_saberswitch" ) ) toggles++; }
static int		F_CmdNum( void ) { return 1; }
static qboolean	F_Cmd( int n, usercmd_t *c ) { memset( c, 0, sizeof( *c ) ); c->buttons = buttons; return qtrue; }

static void Reset( void ) {
	memset( &cg, 0, sizeof( cg ) );
	memset( &snap, 0, sizeof( snap ) );
	memset( &rsSaberKey, 0, sizeof( rsSaberKey ) );
	memset( down, 0, sizeof( down ) );
	cg.time = 10000;
	cg.snap = &snap;
	cg.weaponSelect = WP_SABER;
	cg.predictedPlayerState.weapon = WP_SABER;
	cg.predictedPlayerState.saberEntityNum = 100;
	cg.predictedPlayerState.stats[STAT_HEALTH] = 100;
	cg.predictedPlayerState.stats[STAT_WEAPONS] = 1 << WP_SABER;
	snap.ps = cg.predictedPlayerState;
	rsParams.rs_enable = rsParams.rs_fists = 1;
	rs_holsterHold.integer = 400;
	bound1 = '1'; catcher = toggles = buttons = 0;
}

// o aperto como em CG_Weapon_f, sem a finta
static void Press( void ) {
	down['1'] = qtrue;
	if ( CG_RsSaberKeyHeld() )
		return;
	if ( cg.predictedPlayerState.weapon == WP_SABER ) {
		if ( cg.predictedPlayerState.weaponTime < 1 )
			CG_RsSaberKey();
	}
	else
		cg.weaponSelect = WP_SABER;
}

static void Run( int ms, qboolean repeat ) {
	int t;
	for ( t = 0; t < ms; t += 10 ) {
		cg.time += 10;
		if ( repeat && down['1'] && t % 30 == 0 )
			Press();
		CG_RsSaberKeyFrame();
	}
}

static void Release( void ) { down['1'] = qfalse; Run( 10, qfalse ); }

static void TestKey( void ) {
	// lâmina acesa: toque apaga no aperto, sem espera
	Reset(); Press();
	CHECK( toggles == 1, "acesa: apaga no próprio aperto" );
	Run( 100, qfalse ); Release(); Run( 1000, qfalse );
	CHECK( toggles == 1 && cg.weaponSelect == WP_SABER, "toque curto: só apaga" );

	// segurar, com a repetição do teclado
	Reset(); Press(); cg.predictedPlayerState.saberHolstered = 2;
	Run( 380, qtrue );
	CHECK( cg.weaponSelect == WP_SABER, "ainda não guardou antes do tempo" );
	Run( 40, qtrue );
	CHECK( cg.weaponSelect == WP_MELEE && toggles == 1, "segurar: guarda, e a repetição do teclado não liga e apaga" );
	cg.predictedPlayerState.weapon = snap.ps.weapon = WP_MELEE;
	Run( 2000, qtrue );
	CHECK( cg.weaponSelect == WP_MELEE, "tecla ainda segura não saca de novo" );
	down['1'] = qfalse; CG_RsSaberKeyHeld() ? 0 : ( cg.weaponSelect = WP_SABER );
	CHECK( cg.weaponSelect == WP_MELEE, "repetição que o motor só executa depois de a tecla subir não saca" );
	Release(); Press();
	CHECK( cg.weaponSelect == WP_MELEE, "repetição do teclado que chega como soltou-e-apertou não saca" );
	Release(); Run( 100, qfalse ); Press();
	CHECK( cg.weaponSelect == WP_SABER, "toque saca" );
	cg.predictedPlayerState.weapon = snap.ps.weapon = WP_SABER; cg.predictedPlayerState.saberHolstered = 0;
	Run( 1500, qtrue );
	CHECK( cg.weaponSelect == WP_SABER && toggles == 1, "continuar segurando depois de sacar não guarda nem apaga" );

	// lâmina apagada: acende ao soltar; segurar guarda sem acender
	Reset(); cg.predictedPlayerState.saberHolstered = 2; Press();
	CHECK( toggles == 0, "apagada: espera saber se é toque" );
	Run( 80, qfalse ); Release();
	CHECK( toggles == 1, "apagada: o toque acende ao soltar" );
	Reset(); cg.predictedPlayerState.saberHolstered = 2; Press(); Run( 500, qtrue ); Release();
	CHECK( toggles == 0 && cg.weaponSelect == WP_MELEE, "apagada: segurar guarda sem piscar a lâmina" );

	// no meio do golpe (ou da finta) segurar nunca guarda
	Reset(); cg.predictedPlayerState.weaponTime = 300; Press(); cg.predictedPlayerState.weaponTime = 0;
	Run( 2000, qtrue );
	CHECK( toggles == 0 && cg.weaponSelect == WP_SABER, "aperto no meio do golpe: segurar não guarda nem apaga" );
	Reset(); down['1'] = qtrue; CG_RsSaberKeyHeld();	// virou finta: CG_RsSaberKey não é chamado
	Run( 2000, qtrue );
	CHECK( toggles == 0 && cg.weaponSelect == WP_SABER, "finta com a tecla presa: não guarda nem apaga" );

	// atacar ou bloquear cancela
	Reset(); Press(); Run( 200, qfalse ); buttons = BUTTON_ATTACK; Run( 20, qfalse ); buttons = 0; Run( 1000, qfalse );
	CHECK( cg.weaponSelect == WP_SABER, "atacar cancela o guardar" );
	Reset(); Press(); Run( 200, qfalse ); buttons = BUTTON_RS_BLOCK; Run( 20, qfalse ); buttons = 0; Run( 1000, qfalse );
	CHECK( cg.weaponSelect == WP_SABER, "bloquear cancela o guardar" );
	Reset(); Press(); Run( 100, qfalse ); catcher = KEYCATCH_MESSAGE; Run( 1000, qfalse );
	CHECK( cg.weaponSelect == WP_SABER, "abrir o chat cancela" );

	// recusado pelo servidor
	Reset(); Press(); Run( 500, qfalse ); CHECK( cg.weaponSelect == WP_MELEE, "pediu" );
	Run( 1600, qfalse );
	CHECK( cg.weaponSelect == WP_SABER, "servidor recusou: desiste em vez de guardar mais tarde" );

	// jeito antigo
	Reset(); rs_holsterHold.integer = 0; cg.predictedPlayerState.saberHolstered = 2; Press();
	CHECK( toggles == 1, "rs_holsterHold 0: tudo no aperto" );
	Reset(); rsParams.rs_fists = 0; cg.predictedPlayerState.saberHolstered = 2; Press(); Run( 1000, qfalse );
	CHECK( toggles == 1 && cg.weaponSelect == WP_SABER, "servidor sem a regra: tudo no aperto" );
	Reset(); bound1 = -1; cg.predictedPlayerState.saberHolstered = 2; Press(); Run( 1000, qfalse );
	CHECK( toggles == 1 && cg.weaponSelect == WP_SABER, "tecla não achada: tudo no aperto" );
	Reset(); cg.predictedPlayerState.duelInProgress = qtrue; Press(); Run( 1000, qfalse );
	CHECK( toggles == 1 && cg.weaponSelect == WP_SABER, "duelo: só apaga" );

	// bloquear e /rs_stow
	Reset(); CG_RsStow_f(); CHECK( cg.weaponSelect == WP_MELEE, "/rs_stow guarda" );
	cg.predictedPlayerState.weapon = snap.ps.weapon = WP_MELEE;
	CG_RsStowDraw(); CHECK( cg.weaponSelect == WP_SABER, "bloquear saca" );
	Reset(); snap.ps.weapon = cg.predictedPlayerState.weapon = cg.weaponSelect = WP_BLASTER;
	CG_RsStowDraw(); CHECK( cg.weaponSelect == WP_BLASTER, "bloquear com o blaster não troca de arma" );
}

static rsHolster_t H;
static void Think( entityState_t *s, int ms ) { int t; for ( t = 0; t < ms; t += 20 ) { cg.time += 20; RsStowThink( &H, s ); } }

static void TestAuto( void ) {
	entityState_t s;

	Reset(); memset( &s, 0, sizeof( s ) ); memset( &H, 0, sizeof( H ) );
	rs_holster.integer = 1; rs_holsterAuto.value = 3;
	s.weapon = WP_SABER; s.saberEntityNum = 100; s.legsAnim = s.torsoAnim = BOTH_STAND1;

	Think( &s, 5000 ); CHECK( !H.stowed && !H.gestureTime, "acesa: fica na mão" );
	s.saberHolstered = 2;
	Think( &s, 2700 ); CHECK( !H.stowed && !H.gestureTime, "apagada há pouco: fica na mão" );
	Think( &s, 200 ); CHECK( !H.stowed && H.gestureTime, "faz o gesto" );
	Think( &s, 200 ); CHECK( H.stowed, "3 segundos: no cinto" );
	s.torsoAnim = BOTH_FORCEPUSH; Think( &s, 500 ); CHECK( H.stowed, "usar a Força não traz de volta" );
	s.saberHolstered = 0; Think( &s, 20 ); CHECK( !H.stowed && !H.gestureTime, "acendeu: na mão no mesmo quadro" );

	s.saberHolstered = 2; Think( &s, 6000 ); CHECK( !H.stowed, "braço ocupado: espera" );
	s.torsoAnim = BOTH_STAND1; Think( &s, 260 ); CHECK( H.stowed, "braço livre: guarda" );
	s.saberHolstered = 1; Think( &s, 20 ); CHECK( !H.stowed, "só uma lâmina apagada: na mão" );
	s.saberHolstered = 2; s.saberInFlight = qtrue; Think( &s, 5000 ); CHECK( !H.stowed, "sabre arremessado" );
	s.saberInFlight = qfalse; s.saberEntityNum = 0; Think( &s, 5000 ); CHECK( !H.stowed, "sabre arrancado" );
	s.saberEntityNum = 100; s.m_iVehicleNum = 5; Think( &s, 5000 ); CHECK( !H.stowed, "no veículo" );
	s.m_iVehicleNum = 0; rs_holsterAuto.value = 0; Think( &s, 5000 ); CHECK( !H.stowed, "rs_holsterAuto 0" );
	rs_holsterAuto.value = 3; rs_holster.integer = 0; Think( &s, 5000 ); CHECK( !H.stowed, "rs_holster 0" );
	rs_holster.integer = 1; memset( &H, 0, sizeof( H ) );
	Think( &s, 20 ); CHECK( H.stowed, "apareceu já apagada: já no cinto, sem o gesto" );
}

static void Gun( entityState_t *s, int ms, qboolean local ) { int t; for ( t = 0; t < ms; t += 20 ) { cg.time += 20; RsGunThink( &H, s, local ); } }

static void TestGun( void ) {
	entityState_t s;

	Reset(); memset( &s, 0, sizeof( s ) ); memset( &H, 0, sizeof( H ) );
	rs_holster.integer = 1; rs_gunHolster.value = 8; rsParams.rs_gunAim = 1; cg.renderingThirdPerson = qtrue;
	s.eType = ET_PLAYER; s.weapon = WP_BLASTER; s.legsAnim = BOTH_STAND1; s.torsoAnim = TORSO_WEAPONIDLE3;

	Gun( &s, 7700, qtrue ); CHECK( !H.stowed && !H.gestureTime, "arma baixa há 7,7 s: na mão" );
	Gun( &s, 200, qtrue ); CHECK( !H.stowed && H.gestureTime, "faz o gesto" );
	Gun( &s, 300, qtrue ); CHECK( H.stowed, "8 s: no coldre" );
	s.torsoAnim = BOTH_MELEE1; Gun( &s, 400, qtrue ); CHECK( H.stowed, "soco: continua no coldre" );
	s.torsoAnim = BOTH_FORCEPUSH; Gun( &s, 400, qtrue ); CHECK( H.stowed, "Força: continua no coldre" );
	s.torsoAnim = BOTH_MELEE1; cg.predictedPlayerState.weapon = WP_BLASTER; cg.predictedPlayerState.stats[STAT_RS_FLAGS2] |= RS_FLAG2_GUNAIM; Gun( &s, 20, qtrue ); CHECK( !H.stowed, "mirar no meio do soco: volta na hora" );
	cg.predictedPlayerState.stats[STAT_RS_FLAGS2] = 0; s.torsoAnim = TORSO_WEAPONIDLE3; Gun( &s, 9000, qtrue );
	s.torsoAnim = TORSO_WEAPONREADY3; Gun( &s, 20, qtrue ); CHECK( !H.stowed, "mirou: na mão no mesmo quadro" );
	Gun( &s, 20000, qtrue ); CHECK( !H.stowed, "na mira ela nunca guarda" );
	s.torsoAnim = TORSO_WEAPONIDLE3; Gun( &s, 7000, qtrue ); CHECK( !H.stowed, "a contagem começa quando abaixa" );
	s.torsoAnim = BOTH_ATTACK3; Gun( &s, 20, qtrue ); s.torsoAnim = TORSO_WEAPONIDLE3; Gun( &s, 7000, qtrue ); CHECK( !H.stowed, "atirar zera a contagem" );
	Gun( &s, 1300, qtrue ); CHECK( H.stowed, "e guarda depois" );
	s.weapon = WP_BRYAR_PISTOL; s.torsoAnim = TORSO_WEAPONIDLE2; Gun( &s, 20, qtrue ); CHECK( !H.stowed, "trocou de arma: a nova está na mão" );
	s.torsoAnim = BOTH_JUMP1; Gun( &s, 12000, qtrue ); CHECK( !H.stowed, "braço ocupado: espera" );
	s.torsoAnim = TORSO_WEAPONIDLE2; Gun( &s, 260, qtrue ); CHECK( H.stowed, "braço livre: guarda" );
	cg.renderingThirdPerson = qfalse; s.torsoAnim = BOTH_MELEE2; Gun( &s, 20, qtrue ); CHECK( !H.stowed, "primeira pessoa: o soco é com a arma na mão" );
	Gun( &s, 20, qfalse ); cg.renderingThirdPerson = qtrue;
	s.torsoAnim = TORSO_WEAPONIDLE2; Gun( &s, 9000, qtrue ); s.eFlags = EF_FIRING; Gun( &s, 20, qtrue ); CHECK( !H.stowed, "atirando" ); s.eFlags = 0;
	s.m_iVehicleNum = 3; Gun( &s, 9000, qtrue ); CHECK( !H.stowed, "no veículo não" ); s.m_iVehicleNum = 0;
	rs_gunHolster.value = 0; Gun( &s, 60000, qtrue ); CHECK( !H.stowed, "rs_gunHolster 0" ); rs_gunHolster.value = 8;
	memset( &H, 0, sizeof( H ) ); Gun( &s, 20, qfalse ); CHECK( H.stowed, "outro jogador apareceu de arma baixa: já no coldre" );
	memset( &H, 0, sizeof( H ) ); Gun( &s, 20, qtrue ); CHECK( !H.stowed, "eu nasci: na mão" );
	s.torsoAnim = s.legsAnim = BOTH_STAND1IDLE1; Gun( &s, 9000, qtrue ); CHECK( H.stowed, "parado há tempo, com a animação de espera: guarda" ); s.legsAnim = BOTH_STAND1;
	/* sem a regra da mira a pose parada é a de pronto */
	rsParams.rs_gunAim = 0; s.torsoAnim = TORSO_WEAPONREADY2; Gun( &s, 9000, qtrue ); CHECK( H.stowed, "rs_gunAim 0: guarda pela pose do JKA" );
	s.torsoAnim = BOTH_ATTACK2; Gun( &s, 20, qtrue ); CHECK( !H.stowed, "rs_gunAim 0: atirar traz de volta" );
}

int main( void ) {
	TestGun();
	trap = &fake;
	fake.Key_GetKey = F_GetKey; fake.Key_IsDown = F_IsDown; fake.Key_GetCatcher = F_Catcher;
	fake.SendConsoleCommand = F_Console; fake.GetCurrentCmdNumber = F_CmdNum; fake.GetUserCmd = F_Cmd;
	TestKey();
	TestAuto();
	printf( "coldre: %d verificações, %d falhas\n", tests, fails );
	return fails ? 1 : 0;
}
