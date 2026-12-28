/*
===========================================================================
RESOLVE 1.2.0 — voltar no tempo numa demo, na hora

O motor só lê a demo para a frente. Para voltar, o cgame guarda cada
snapshot que recebeu (o estado de tudo que aparecia) enquanto a demo toca.
Voltar é: limpar as entidades, recomeçar de um snapshot um pouco anterior e
correr até o instante pedido sem desenhar nem fazer som. Correr serve para
as animações, as lâminas e os rastros chegarem ali na posição certa.

O motor fica parado no ponto mais avançado (cg_resolve_clock.c). Entre o
instante mostrado e esse ponto, a cena anda com os snapshots guardados;
quando chega nele, o motor volta a ler a demo.

Sem desenho e sem som: durante a corrida, "trap" aponta para uma cópia da
tabela do motor em que essas funções não fazem nada.

Limites: o que o cgame não recebe por snapshot não volta (placar, mudança
de personagem no meio da demo, marcas na parede). Faíscas recomeçam quando a
cena volta a andar.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

#define RS_RW_MAX		32768					// snapshots
#define RS_RW_BYTES		( 160 * 1024 * 1024 )	// uns 5 minutos de duelo; passou disso, esquece o mais antigo
#define RS_RW_WARMUP	2500					// ms de corrida antes do instante pedido
#define RS_RW_GRID		3000					// a corrida parte de pontos fixos, para os ciclos (andar, correr) não mudarem de um passo para o outro
#define RS_RW_FINE		8						// ms: passos internos quando o quadro anda mais que isto
#define RS_RW_FXTIME	1500					// faíscas refeitas ao voltar a andar

typedef struct {
	int			num, bytes;
	int			numServerCommands, serverCommandSequence;
	snapshot_t	*snap;		// só até a última entidade usada
} rsRwSnap_t;

static struct {
	rsRwSnap_t	ring[RS_RW_MAX];
	int			head, count;		// head = o mais antigo
	int			bytes;
	qboolean	sim;				// correndo sem desenhar
	qboolean	stale;				// voltou, e os efeitos ainda são os de antes
	int			time;				// última hora de cena mostrada
	cgameImport_t	mute, muteFx;
} rw;

static rsRwSnap_t *RsAt( int i ) {
	return &rw.ring[( rw.head + i ) % RS_RW_MAX];
}

static void RsDropOldest( void ) {
	rsRwSnap_t *s = RsAt( 0 );

	free( s->snap );
	rw.bytes -= s->bytes;
	memset( s, 0, sizeof( *s ) );
	rw.head = ( rw.head + 1 ) % RS_RW_MAX;
	rw.count--;
}

void CG_RsRewindReset( void ) {
	while ( rw.count )
		RsDropOldest();
	rw.head = rw.time = 0;
	rw.sim = rw.stale = qfalse;
}

static void RsStore( int num, const snapshot_t *snap ) {
	const int	n = Com_Clampi( 0, MAX_ENTITIES_IN_SNAPSHOT, snap->numEntities );
	const int	bytes = (int)( offsetof( snapshot_t, entities ) + n * sizeof( entityState_t ) );
	rsRwSnap_t	*s;

	while ( rw.count && ( rw.count >= RS_RW_MAX || rw.bytes + bytes > RS_RW_BYTES ) )
		RsDropOldest();
	s = RsAt( rw.count );
	s->snap = (snapshot_t *)malloc( bytes );
	if ( !s->snap )
		return;
	memcpy( s->snap, snap, bytes );
	s->num = num;
	s->bytes = bytes;
	s->numServerCommands = snap->numServerCommands;
	s->serverCommandSequence = snap->serverCommandSequence;
	rw.bytes += bytes;
	rw.count++;
}

static int RsFindNum( int num ) {
	int lo = 0, hi = rw.count - 1;

	while ( lo <= hi ) {
		const int mid = ( lo + hi ) / 2, v = RsAt( mid )->num;
		if ( v == num )
			return mid;
		if ( v < num ) lo = mid + 1; else hi = mid - 1;
	}
	return -1;
}

// no lugar do trap->GetSnapshot: guarda o que chega e devolve o que já passou
qboolean CG_RsGetSnapshot( int num, snapshot_t *dest ) {
	qboolean ok;

	if ( cg.demoPlayback && rw.count && num <= RsAt( rw.count - 1 )->num ) {
		const int			i = RsFindNum( num );
		const rsRwSnap_t	*s;

		if ( i < 0 )
			return qfalse;
		s = RsAt( i );
		memcpy( dest, s->snap, s->bytes );
		dest->numServerCommands = s->numServerCommands;
		dest->serverCommandSequence = s->serverCommandSequence;
		CG_RsDimFilter( dest );	// 1.3.0
		return qtrue;
	}
	ok = trap->GetSnapshot( num, dest );
	if ( ok && cg.demoPlayback )
		RsStore( num, dest );
	if ( ok )
		CG_RsDimFilter( dest );	// 1.3.0: tira o que é de outra dimensão
	return ok;
}

// o instante mais antigo a que dá para voltar, ou -1
int CG_RsRewindFirst( void ) {
	int i;

	for ( i = 0; i < rw.count; i++ )
		if ( !( RsAt( i )->snap->snapFlags & SNAPFLAG_NOT_ACTIVE ) )
			return RsAt( i )->snap->serverTime;
	return -1;
}

qboolean CG_RsSimulating( void ) {
	return rw.sim;
}

// ---------------------------------------------------------------- a tabela muda

static void M_Print( const char *msg, ... ) { (void)msg; }
static void M_CvarSet( const char *n, const char *v ) { (void)n; (void)v; }
static void M_Text( const char *t ) { (void)t; }
static void M_Void( void ) { }
static int M_AddLocalSet( const char *n, vec3_t a, vec3_t b, int e, int t ) { (void)n; (void)a; (void)b; (void)e; return t; }
static void M_AddLoop( int e, const vec3_t o, const vec3_t v, sfxHandle_t s ) { (void)e; (void)o; (void)v; (void)s; }
static void M_MuteSound( int e, int c ) { (void)e; (void)c; }
static void M_StartLocal( sfxHandle_t s, int c ) { (void)s; (void)c; }
static void M_StartSound( const vec3_t o, int e, int c, sfxHandle_t s ) { (void)o; (void)e; (void)c; (void)s; }
static void M_Track( const char *a, const char *b, qboolean c ) { (void)a; (void)b; (void)c; }
static void M_Light( const vec3_t o, float i, float r, float g, float b ) { (void)o; (void)i; (void)r; (void)g; (void)b; }
static void M_Decal( qhandle_t s, const vec3_t o, const vec3_t d, float t, float r, float g, float b, float a, qboolean f, float rad, qboolean tmp ) { (void)s; (void)o; (void)d; (void)t; (void)r; (void)g; (void)b; (void)a; (void)f; (void)rad; (void)tmp; }
static void M_Polys( qhandle_t s, int n, const polyVert_t *v, int c ) { (void)s; (void)n; (void)v; (void)c; }
static void M_RefEnt( const refEntity_t *re ) { (void)re; }
static int M_Marks( int n, const vec3_t *p, const vec3_t pr, int m, vec3_t b, int f, markFragment_t *fb ) { (void)n; (void)p; (void)pr; (void)m; (void)b; (void)f; (void)fb; return 0; }
static void M_World( const char *c ) { (void)c; }
static void M_FxLine( vec3_t s, vec3_t e, float a, float b, float c, float d, float f, float g, vec3_t h, vec3_t i, float j, int k, qhandle_t l, int m ) { (void)s; (void)e; (void)a; (void)b; (void)c; (void)d; (void)f; (void)g; (void)h; (void)i; (void)j; (void)k; (void)l; (void)m; }
static void M_FxPlay( const char *f, vec3_t o, vec3_t d, int v, int r ) { (void)f; (void)o; (void)d; (void)v; (void)r; }
static void M_FxPlayID( int i, vec3_t o, vec3_t d, int v, int r, qboolean p ) { (void)i; (void)o; (void)d; (void)v; (void)r; (void)p; }
static void M_FxPlayEnt( int i, vec3_t o, matrix3_t a, const int b, const int e, int v, int r ) { (void)i; (void)o; (void)a; (void)b; (void)e; (void)v; (void)r; }
static qboolean M_FxPlayBolt( int i, vec3_t o, void *g, const int b, const int e, const int m, int l, qboolean r ) { (void)i; (void)o; (void)g; (void)b; (void)e; (void)m; (void)l; (void)r; return qfalse; }
static void M_FxSched( qboolean p ) { (void)p; }
static void M_FxTime( int t ) { (void)t; }
static void M_FxPoly( addpolyArgStruct_t *p ) { (void)p; }
static void M_FxBezier( addbezierArgStruct_t *p ) { (void)p; }
static void M_FxPrim( effectTrailArgStruct_t *p ) { (void)p; }
static void M_FxSprite( addspriteArgStruct_t *p ) { (void)p; }
static void M_FxElec( addElectricityArgStruct_t *p ) { (void)p; }

static void RsMuteTables( const cgameImport_t *real ) {
	cgameImport_t *m = &rw.muteFx;

	*m = *real;
	m->Print = M_Print;
	m->Cvar_Set = M_CvarSet;
	m->SendClientCommand = M_Text;
	m->SendConsoleCommand = M_Text;
	m->S_AddLocalSet = M_AddLocalSet;
	m->S_AddLoopingSound = M_AddLoop;
	m->S_ClearLoopingSounds = M_Void;
	m->S_MuteSound = M_MuteSound;
	m->S_StartLocalSound = M_StartLocal;
	m->S_StartSound = M_StartSound;
	m->S_StartBackgroundTrack = M_Track;
	m->R_AddAdditiveLightToScene = M_Light;
	m->R_AddLightToScene = M_Light;
	m->R_AddDecalToScene = M_Decal;
	m->R_AddPolysToScene = M_Polys;
	m->R_AddRefEntityToScene = M_RefEnt;
	m->R_MarkFragments = M_Marks;
	m->R_WorldEffectCommand = M_World;

	rw.mute = *m;		// e, na corrida comum, também sem efeitos
	m = &rw.mute;
	m->FX_AddLine = M_FxLine;
	m->FX_PlayEffect = M_FxPlay;
	m->FX_PlayEffectID = M_FxPlayID;
	m->FX_PlayEntityEffectID = M_FxPlayEnt;
	m->FX_PlayBoltedEffectID = M_FxPlayBolt;
	m->FX_AddScheduledEffects = M_FxSched;
	m->FX_AdjustTime = M_FxTime;
	m->FX_AddPoly = M_FxPoly;
	m->FX_AddBezier = M_FxBezier;
	m->FX_AddPrimitive = M_FxPrim;
	m->FX_AddSprite = M_FxSprite;
	m->FX_AddElectricity = M_FxElec;
}

// ---------------------------------------------------------------- a corrida

// apaga o que as entidades lembram do futuro
static void RsForget( void ) {
	int i;

	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		centity_t *cent = &cg_entities[i];

		// pedaço cortado: refeito se o corte acontecer de novo
		if ( cent->ghoul2 && i >= MAX_CLIENTS && cent->currentState.weapon == G2_MODEL_PART
			&& cent->currentState.modelGhoul2 >= G2_MODELPART_HEAD && cent->currentState.modelGhoul2 <= G2_MODELPART_RLEG )
			trap->G2API_CleanGhoul2Models( &cent->ghoul2 );
		if ( cent->currentState.eType == ET_PLAYER || cent->currentState.eType == ET_NPC || i < MAX_CLIENTS ) {
			if ( cent->ghoul2 && cent->torsoBolt )
				CG_ReattachLimb( cent );
			if ( cent->ghoul2 && cent->isRagging )
				trap->G2API_SetRagDoll( cent->ghoul2, NULL );
			cent->isRagging = qfalse;
			{	// senão a primeira animação da corrida acha que já estava tocando
				clientInfo_t *ci = i < MAX_CLIENTS ? &cgs.clientinfo[i] : cent->npcClient;
				if ( ci )
					ci->legsAnim = ci->torsoAnim = -1;
			}
		}
		cent->currentValid = cent->interpolate = qfalse;
		cent->previousEvent = cent->snapShotTime = 0;
		cent->muzzleFlashTime = cent->trailTime = cent->dustTrailTime = cent->miscTime = cent->damageTime = 0;
		cent->pe.painTime = 0;
		cent->trickAlphaTime = cent->teamPowerEffectTime = cent->bodyFadeTime = 0;
		cent->serverSaberHitTime = cent->frame_minus1_refreshed = cent->frame_minus2_refreshed = 0;
		cent->numLoopingSounds = 0;
	}
	CG_InitLocalEntities();
	CG_RsTrailForget();
	CG_RsContactReset();
	cg.damageTime = cg.landTime = cg.duckTime = cg.stepTime = cg.centerPrintTime = cg.rewardTime = 0;
	cg.weaponSelectTime = cg.crosshairClientTime = cg.itemPickupTime = 0;
	cg.oldTime = 0;
}

// As animações dos modelos andam pelo relógio do Ghoul2, que o motor acerta com a hora dele a cada
// quadro. O argumento de tempo das funções não vale nada. 0 = servidor, 1 = cgame.
static void RsModelTime( int t ) {
	trap->G2API_SetTime( t, 0 );
	trap->G2API_SetTime( t, 1 );
}

static void RsSimFrame( int t ) {
	cg.time = t;
	RsModelTime( t );
	trap->FX_AdjustTime( t );
	CG_ProcessSnapshots();
	if ( !cg.snap )
		return;
	cg.clientFrame++;
	CG_PredictPlayerState();
	cg.renderingThirdPerson = qtrue;
	CG_AddPacketEntities( qfalse );
	trap->FX_AddScheduledEffects( qfalse );
	CG_AddLocalEntities();
	cg.frametime = cg.oldTime ? cg.time - cg.oldTime : 0;
	cg.oldTime = cg.time;
}

// deixa o cgame como ele estava na hora t. fx: refaz também as faíscas do fim
static void RsRunTo( int t, qboolean fx ) {
	cgameImport_t	*real = trap;
	const int		first = CG_RsRewindFirst();
	int				from, i, last;

	if ( first < 0 )
		return;
	from = t - RS_RW_WARMUP;
	from = from <= first ? first : first + ( from - first ) / RS_RW_GRID * RS_RW_GRID;
	for ( i = rw.count - 1; i > 0; i-- )
		if ( RsAt( i )->snap->serverTime <= from && !( RsAt( i )->snap->snapFlags & SNAPFLAG_NOT_ACTIVE ) )
			break;

	RsMuteTables( real );
	RsForget();
	rw.sim = qtrue;
	cg.snap = cg.nextSnap = NULL;
	cgs.processedSnapshotNum = RsAt( i )->num - 1;

	trap = &rw.mute;
	last = -1;
	for ( ; i < rw.count; i++ ) {
		int s = RsAt( i )->snap->serverTime;

		if ( s > t )
			break;
		if ( s <= last )
			continue;
		if ( fx && s >= t - RS_RW_FXTIME )
			trap = &rw.muteFx;
		if ( last >= 0 && t - s < 500 )		// perto do fim, passos menores: o rastro da lâmina fica liso
			RsSimFrame( ( last + s ) / 2 );
		RsSimFrame( s );
		last = s;
	}
	if ( last >= 0 && t - last > 20 )
		RsSimFrame( ( last + t ) / 2 );
	RsSimFrame( t );
	trap = real;
	rw.sim = qfalse;
	trap->R_ClearScene();
}

// apaga os efeitos vivos: com a hora bem adiante, todos já acabaram (duas vezes, pelos que estavam na fila)
static void RsKillEffects( void ) {
	trap->FX_AdjustTime( cg.time + 1000000 );
	trap->FX_AddScheduledEffects( qfalse );
	trap->FX_AdjustTime( cg.time + 2000000 );
	trap->FX_AddScheduledEffects( qfalse );
	trap->R_ClearScene();
}

/*
Começo de cada quadro: a hora de cena que ele mostra. O motor está em
serverTime; o Photo mode pode estar atrás dele.
*/
int CG_RsSceneTime( int serverTime ) {
	const int back = CG_RsClockBack(), t = serverTime - back;

	if ( !cg.demoPlayback || !cg.snap || !rw.count ) {
		rw.time = serverTime;
		return serverTime;
	}
	if ( back > 0 && t < rw.time ) {
		RsRunTo( t, qfalse );
		rw.stale = qtrue;
	} else if ( rw.stale && t > rw.time ) {
		RsKillEffects();
		RsRunTo( rw.time, qtrue );
		rw.stale = qfalse;
	}
	/*
	Um quadro de vídeo ou um toque no "." anda 33 ms, e uma animação que devia começar no meio deles só
	começaria no fim: o golpe saía atrasado e o mesmo instante tinha duas poses. Anda em passos curtos.
	*/
	if ( CG_RsPhotoActive() && t - rw.time > RS_RW_FINE && t - rw.time <= 150 ) {
		int x;
		rw.sim = qtrue;
		for ( x = rw.time + RS_RW_FINE; x < t; x += RS_RW_FINE )
			RsSimFrame( x );
		rw.sim = qfalse;
		RsModelTime( t );
	}
	if ( back > 0 )
		RsModelTime( t );
	rw.time = t;
	return t;
}
