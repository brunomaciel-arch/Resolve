/*
===========================================================================
RESOLVE — HUD a pé e feedback do combate (refinada na 1.3.3)

  1. Anel de guarda em volta da mira: três faixas sempre visíveis (perfeito,
     normal, ruim), que acendem com o tempo, e uma ponta que mostra onde ele
     está. Losango âmbar em cima = ataque rápido armado. Depois de um perfeito,
     o anel âmbar que se fecha é o tempo do contra-ataque.
  2. Postura (rs_hudStyle 1: em cima da vida; 2: no centro, embaixo).
     Zona de 80 a 100 tingida, realce branco do que acabou de subir, e o fio
     de baixo com a espera até ela começar a cair (vermelho = travada).
  3. Canto da esquerda: cristal na cor do estilo de luta, vida, escudo e Força,
     cada um com o seu número. Canto da direita: pontos, estilo ou arma, chute.
  4. Etiqueta do resultado, números sobre o adversário e a Postura dele.
  5. 10 guardas (rs_hudTiming): perfeito cheia, normal pela metade, ruim
     riscada; a forma já diferencia, sem depender da cor.
  6. Clarão na borda da tela: perfeito e Postura quebrada.

O desenho é o de ui/rs_draw.c, em medidas de 1920x1080.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "ui/menudef.h"
#include "rs_hud.h"
#include "ui/rs_draw.h"
#include "ui/rs_icons.h"
#include "ghoul2/G2.h"

qboolean CG_WorldCoordToScreenCoordFloat( vec3_t worldCoord, float *x, float *y );
qboolean BG_SabersOff( playerState_t *ps );

/*
===========================================================================
Estado da HUD
===========================================================================
*/

typedef struct rsLabel_s {
	char	text[32];
	char	detail[64];
	vec4_t	color;
	int		startTime;
	qboolean blink;
} rsLabel_t;

#define RS_BLADE_SOUNDS		3	// variações de cada choque de lâminas

typedef struct rsFloater_s {
	int		entityNum;
	char	text[32];
	vec4_t	color;
	int		startTime;
} rsFloater_t;

typedef struct rsHistory_s {
	int		kind;		// rsEventKind_t (PERFECT, NORMAL, POOR)
	int		guardMs;
} rsHistory_t;

static struct {
	rsLabel_t	label;
	rsFloater_t	floaters[RS_MAX_FLOATERS];
	int			nextFloater;
	rsHistory_t	history[RS_HISTORY_SIZE];
	int			historyCount;
	int			historyTime;	// RESOLVE: hora do último bloqueio do histórico
	int			flashTime;
	int			flashKind;		// 1 = perfeito, 2 = postura quebrada
	float		shownPosture;	// valor desenhado (anda suave até o real)
	float		gainFrom;		// onde a barra estava antes da última subida (realce do ganho)
	int			gainTime;
	int			lastPosture;
	float		healthGhost;	// rastro vermelho do dano recebido
	int			lastHealth;
	int			healthHitTime;
	int			lastActive;		// última vez que algo de combate aconteceu (barra apagada fora de combate)
	int			lastDrawTime;
	int			riseTime;		// 1.3.3: última vez que a Postura subiu (fio de espera)
	int			attackedTime;	// atacado, ou golpe defendido: depois de uma quebra, a queda trava
	qboolean	afterBreak;		// da quebra até a barra esvaziar
	int			breakEnd;
	float		ringX, ringY;	// o anel acompanha a mira
	int			ringTime;
	sfxHandle_t	sounds[RS_EV_NUM];
	sfxHandle_t	blade[RS_EV_NUM][RS_BLADE_SOUNDS];	// lâmina contra lâmina: perfeito, normal, ruim e choque
	int			bladeLast[RS_EV_NUM];
	qboolean	mediaLoaded;
} rsHud;

#define rsCyan		rsdCyan
#define rsViolet	rsdViolet
#define rsOrange	rsdOrange
#define rsWhite		rsdWhite
#define rsAmber		rsdAmber
#define rsRed		rsdRed


/*
===========================================================================
Ajuda para desenhar
===========================================================================
*/

// medidas antigas das opções (tela de 480 linhas) para as novas (1080)
#define RS_OLDUNIT	2.25f

static float RS_Scale( void ) {
	return Com_Clamp( 0.25f, 4.0f, rs_hudScale.value );
}

static void RS_Screen( void ) {
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
}

// embaixo: cantos e centro crescem a partir da borda da tela
static void RS_Bottom( rsdAlign_t side ) {
	RSD_View( side, RSD_RIGHT, RS_Scale(), rs_hudX.value * RS_OLDUNIT * ( side == RSD_RIGHT ? 0.0f : 1.0f ), rs_hudY.value * RS_OLDUNIT );
}

// em volta de um ponto da tela, no tamanho escolhido
static void RS_Around( float x, float y ) {
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
	RSD_Zoom( x, y, RS_Scale() );
}

// ícone do Resolve (ui/rs_icons.h), centrado
void CG_RsIcon( int icon, float cx, float cy, float size, const vec4_t color, float alpha ) {
	const float s = ( icon % 8 ) * 0.125f, t = ( icon / 8 ) * 0.125f;

	RSD_PicST( cx - size * 0.5f, cy - size * 0.5f, size, size, s, t, s + 0.125f, t + 0.125f, trap->R_RegisterShaderNoMip( "gfx/rs/icons" ), color, alpha );
}

static const vec_t *va4( const vec4_t color, float alpha ) {
	static vec4_t c;

	VectorCopy( color, c );
	c[3] = alpha;
	return c;
}

static float RS_Blink( void ) {
	return ( ( cg.time / 150 ) & 1 ) ? 1.0f : 0.45f;
}

#define T_NUM( size, x, y, align, color, alpha, text )	RSD_Text( RSF_MONO, size, x, y, align, 0.0f, color, alpha, RSD_SHADOW, text )

/*
===========================================================================
Sons (todos já existem no JKA; sons próprios ficam para depois)
===========================================================================
*/

void CG_RsRegisterMedia( void ) {
	memset( rsHud.sounds, 0, sizeof( rsHud.sounds ) );
	rsHud.sounds[RS_EV_PERFECT]		= trap->S_RegisterSound( "sound/weapons/saber/saberblock9.wav" );
	rsHud.sounds[RS_EV_NORMAL]		= trap->S_RegisterSound( "sound/weapons/saber/saberblock3.wav" );
	rsHud.sounds[RS_EV_POOR]		= trap->S_RegisterSound( "sound/weapons/saber/saberhit1.wav" );
	rsHud.sounds[RS_EV_BREAK]		= trap->S_RegisterSound( "sound/weapons/saber/saberhitwall1" );
	rsHud.sounds[RS_EV_DISARM]		= trap->S_RegisterSound( "sound/weapons/saber/bounce1.wav" );
	rsHud.sounds[RS_EV_CLASH]		= trap->S_RegisterSound( "sound/weapons/saber/saberblock5.wav" );
	rsHud.sounds[RS_EV_DECISIVE]	= trap->S_RegisterSound( "sound/weapons/saber/saberhit3.wav" );
	{
		static const struct { int kind; const char *name; } blade[] = {
			{ RS_EV_PERFECT, "perfect" }, { RS_EV_NORMAL, "normal" }, { RS_EV_POOR, "poor" }, { RS_EV_CLASH, "clash" } };
		size_t	k;
		int		n;

		for ( k = 0; k < ARRAY_LEN( blade ); k++ )
			for ( n = 0; n < RS_BLADE_SOUNDS; n++ )
				rsHud.blade[blade[k].kind][n] = trap->S_RegisterSound( va( "sound/rs/blade_%s%d.wav", blade[k].name, n + 1 ) );
	}
	rsHud.mediaLoaded = qtrue;
}

static const float *RS_KindColor( int kind ) {
	switch ( kind ) {
	case RS_EV_PERFECT:	return rsWhite;
	case RS_EV_NORMAL:	return rsCyan;
	case RS_EV_POOR:	return rsRed;
	default:			return rsAmber;
	}
}

static const float *RS_PostureColor( float frac, qboolean broken ) {
	if ( broken || frac > 0.8f )
		return rsRed;
	if ( frac > 0.5f )
		return rsAmber;
	return rsWhite;
}

/*
===========================================================================
Eventos (EV_RS_COMBAT)
===========================================================================
*/

// RESOLVE 1.0.3: textos da HUD no idioma do menu (ui_rsLang: "pt" = português, o resto = inglês)
static qboolean RS_HudPT( void ) {
	static int		checked = -1;
	static qboolean	pt = qfalse;
	char			lang[8];

	if ( checked != cg.time ) {
		checked = cg.time;
		lang[0] = 0;
		trap->Cvar_VariableStringBuffer( "ui_rsLang", lang, sizeof( lang ) );
		pt = ( !Q_stricmpn( lang, "pt", 2 ) ) ? qtrue : qfalse;
	}
	return pt;
}

#define RS_L( pt, en )	( RS_HudPT() ? ( pt ) : ( en ) )

/*
Truque mental e camuflagem (1.3.3): quem está invisível para mim não pode ser entregue pela
HUD. Vale a mesma regra que esconde o corpo (CG_IsMindTricked e PW_CLOAKED em CG_Player):
com o Sentir da Força ligado, tudo volta a aparecer. O jogo já escondia o nome na mira; aqui é o que o Resolve desenha sobre ele.
*/
qboolean CG_RsUnseen( int num ) {
	const entityState_t *es;

	if ( !cg.snap || num < 0 || num >= ENTITYNUM_WORLD || num == cg.snap->ps.clientNum )
		return qfalse;
	es = &cg_entities[num].currentState;
	if ( es->eType != ET_PLAYER && es->eType != ET_NPC )
		return qfalse;
	if ( ( es->powerups & ( 1 << PW_CLOAKED ) ) && !( cg.snap->ps.fd.forcePowersActive & ( 1 << FP_SEE ) ) )
		return qtrue;
	return CG_IsMindTricked( es->trickedentindex, es->trickedentindex2, es->trickedentindex3, es->trickedentindex4, cg.snap->ps.clientNum ) ? qtrue : qfalse;
}

static void RS_SetLabel( const char *text, const char *detail, const vec4_t color, qboolean blink ) {
	Q_strncpyz( rsHud.label.text, text, sizeof( rsHud.label.text ) );
	Q_strncpyz( rsHud.label.detail, detail ? detail : "", sizeof( rsHud.label.detail ) );
	VectorCopy4( color, rsHud.label.color );
	rsHud.label.startTime = cg.time;
	rsHud.label.blink = blink;
}

static void RS_AddFloater( int entityNum, const char *text, const vec4_t color ) {
	rsFloater_t *f;

	if ( entityNum < 0 || entityNum >= ENTITYNUM_WORLD )
		return;

	f = &rsHud.floaters[rsHud.nextFloater];
	rsHud.nextFloater = ( rsHud.nextFloater + 1 ) % RS_MAX_FLOATERS;
	f->entityNum = entityNum;
	Q_strncpyz( f->text, text, sizeof( f->text ) );
	VectorCopy4( color, f->color );
	f->startTime = cg.time;
}

static void RS_AddHistory( int kind, int guardMs ) {
	if ( rsHud.historyCount == RS_HISTORY_SIZE ) {
		memmove( &rsHud.history[0], &rsHud.history[1], sizeof( rsHistory_t ) * ( RS_HISTORY_SIZE - 1 ) );
		rsHud.historyCount--;
	}
	rsHud.history[rsHud.historyCount].kind = kind;
	rsHud.history[rsHud.historyCount].guardMs = guardMs;
	rsHud.historyCount++;
	rsHud.historyTime = cg.time;
}

// o som de duas lâminas se chocando, sem repetir o último; 0 = não foram duas lâminas (tiro, chute, soco)
sfxHandle_t CG_RsBladeSound( int kind, int attacker, int flags ) {
	const entityState_t	*es;
	int					n;

	if ( ( flags & RS_EVF_SHOT ) || attacker < 0 || attacker >= ENTITYNUM_WORLD || !rsHud.blade[kind][0] )
		return 0;
	es = &cg_entities[attacker].currentState;
	if ( es->weapon != WP_SABER || BG_KickMove( es->saberMove ) || BG_KickingAnim( es->legsAnim ) || BG_KickingAnim( es->torsoAnim ) )
		return 0;
	n = ( rsHud.bladeLast[kind] + Q_irand( 1, RS_BLADE_SOUNDS - 1 ) ) % RS_BLADE_SOUNDS;
	rsHud.bladeLast[kind] = n;
	return rsHud.blade[kind][n];
}

// som no lugar do golpe, para todo mundo ouvir, e o tremor. Com o contato das lâminas, sai no toque
// (o tiro aparado já tem o som do JKA; só o perfeito e o ruim levam o nosso)
void CG_RsCombatStrike( int kind, int subject, int other, int flags, const vec3_t at ) {
	vec3_t org;

	const sfxHandle_t blade = CG_RsBladeSound( kind, other, flags );

	VectorCopy( at, org );
	if ( blade ) {
		trap->S_StartSound( org, ENTITYNUM_WORLD, CHAN_AUTO, blade );
		CG_RsContactSounded( subject, other );
	}
	else if ( rsHud.sounds[kind] && !( kind == RS_EV_NORMAL && ( flags & RS_EVF_SHOT ) ) )
		trap->S_StartSound( org, ENTITYNUM_WORLD, CHAN_AUTO, rsHud.sounds[kind] );
	CG_RsFeelEvent( kind, subject, other, flags );	// 1.3.1
}

void CG_RsCombatEvent( centity_t *cent ) {
	entityState_t	*es = &cent->currentState;
	int				kind = es->eventParm;
	int				subject = es->otherEntityNum;
	int				other = es->otherEntityNum2;
	int				me = cg.snap ? cg.snap->ps.clientNum : -1;
	int				subjectGain = es->generic1;
	int				otherGain = es->weapon;
	int				flags = es->constantLight;
	int				guardMs = es->time2;
	char			detail[48] = "";
	char			buf[32];

	if ( kind <= RS_EV_NONE || kind >= RS_EV_NUM )
		return;

	if ( !rsHud.mediaLoaded )
		CG_RsRegisterMedia();

	if ( !CG_RsContactEvent( kind, subject, other, flags ) )
		CG_RsCombatStrike( kind, subject, other, flags, cent->lerpOrigin );
	CG_RsProfileCombat( kind, subject, other, flags );
	if ( kind == RS_EV_SHOTHIT )
		return;
	if ( subject == me || other == me )
		rsHud.lastActive = cg.time;
	// 1.3.3: o que trava a queda depois de uma quebra (RS_NoteAttacked, no servidor)
	if ( ( subject == me && ( kind <= RS_EV_POOR || kind == RS_EV_CLASH || kind == RS_EV_KICK ) ) || ( other == me && kind <= RS_EV_CLASH && kind != RS_EV_BREAK ) )
		rsHud.attackedTime = cg.time;

	if ( rs_hudTiming.integer && guardMs >= 0 && kind <= RS_EV_POOR ) {
		if ( guardMs >= 1000 )
			Com_sprintf( detail, sizeof( detail ), RS_L( "%d,%d s de guarda", "guard held %d.%d s" ), guardMs / 1000, guardMs % 1000 / 100 );
		else
			Com_sprintf( detail, sizeof( detail ), "%d ms", guardMs );
		if ( flags & RS_EVF_HEAVY )
			Q_strcat( detail, sizeof( detail ), RS_L( "  ·  pesada", "  ·  heavy" ) );
		if ( flags & RS_EVF_MASHLOCK )
			Q_strcat( detail, sizeof( detail ), "  ·  anti-spam" );
	}

	switch ( kind ) {
	case RS_EV_PERFECT:
	case RS_EV_NORMAL:
	case RS_EV_POOR:
		if ( subject == me ) {
			// eu defendi
			if ( kind == RS_EV_PERFECT )
				Q_strncpyz( buf, RS_L( "PERFEITO", "PERFECT" ), sizeof( buf ) );
			else
				Com_sprintf( buf, sizeof( buf ), "%s +%d", kind == RS_EV_NORMAL ? RS_L( "BLOQUEIO", "BLOCK" ) : RS_L( "RUIM", "POOR" ), subjectGain );
			if ( ( flags & RS_EVF_SHOT ) && !detail[0] )	// 1.2.0
				Q_strncpyz( detail, kind == RS_EV_PERFECT ? ( flags & RS_EVF_AIMED ) ? RS_L( "tiro na mira", "shot on target" ) : RS_L( "tiro devolvido mais forte", "shot sent back stronger" ) : RS_L( "tiro", "shot" ), sizeof( detail ) );
			if ( rs_hudText.integer )
				RS_SetLabel( buf, detail, RS_KindColor( kind ), qfalse );
			if ( kind == RS_EV_PERFECT || !( flags & RS_EVF_SHOT ) )	// uma rajada não enche o histórico
				RS_AddHistory( kind, guardMs );
			if ( kind == RS_EV_PERFECT ) {
				rsHud.flashTime = cg.time;
				rsHud.flashKind = 1;
			}
			if ( otherGain > 0 ) {	// a postura de quem me atacou subiu
				Com_sprintf( buf, sizeof( buf ), "+%d", otherGain );
				RS_AddFloater( other, buf, rsAmber );
			}
		}
		else if ( other == me ) {
			// meu golpe foi bloqueado
			if ( kind == RS_EV_PERFECT && rs_hudText.integer ) {
				Com_sprintf( buf, sizeof( buf ), "%s +%d", RS_L( "APARADO", "PARRIED" ), otherGain );
				RS_SetLabel( buf, NULL, rsAmber, qfalse );
			}
			if ( subjectGain > 0 ) {	// a postura dele subiu: estou pressionando
				Com_sprintf( buf, sizeof( buf ), "+%d", subjectGain );
				RS_AddFloater( subject, buf, rsAmber );
			}
		}
		break;

	case RS_EV_BREAK:
		if ( subject == me ) {
			if ( rs_hudText.integer )
				RS_SetLabel( RS_L( "POSTURA QUEBRADA", "POSTURE BROKEN" ), RS_L( "aberto: sem bloquear nem atacar", "open: cannot block or attack" ), rsRed, qtrue );
			rsHud.flashTime = cg.time;
			rsHud.flashKind = 2;
		}
		else {
			RS_AddFloater( subject, RS_L( "POSTURA QUEBRADA", "POSTURE BROKEN" ), rsRed );
		}
		break;

	case RS_EV_DISARM:
		if ( subject == me ) {
			if ( rs_hudText.integer )
				RS_SetLabel( RS_L( "DESARMADO", "DISARMED" ), RS_L( "segure ataque para puxar o sabre", "hold attack to pull your saber back" ), rsRed, qtrue );
		}
		else {
			RS_AddFloater( subject, RS_L( "DESARMADO", "DISARMED" ), rsRed );
		}
		break;

	case RS_EV_CLASH:
		if ( subject == me || other == me ) {
			int mine = ( subject == me ) ? subjectGain : otherGain;
			int theirs = ( subject == me ) ? otherGain : subjectGain;

			if ( rs_hudText.integer ) {
				if ( mine > 0 )
					Com_sprintf( buf, sizeof( buf ), "%s +%d", RS_L( "CHOQUE", "CLASH" ), mine );
				else
					Q_strncpyz( buf, RS_L( "CHOQUE", "CLASH" ), sizeof( buf ) );
				RS_SetLabel( buf, NULL, rsWhite, qfalse );
			}
			if ( theirs > 0 ) {
				Com_sprintf( buf, sizeof( buf ), "+%d", theirs );
				RS_AddFloater( subject == me ? other : subject, buf, rsAmber );
			}
		}
		break;

	case RS_EV_KICK:	// 1.3.2
		if ( subject == me && rs_hudText.integer ) {
			if ( subjectGain > 0 )
				Com_sprintf( buf, sizeof( buf ), "%s +%d", RS_L( "CHUTE", "KICK" ), subjectGain );
			else
				Q_strncpyz( buf, RS_L( "CHUTE", "KICK" ), sizeof( buf ) );
			RS_SetLabel( buf, ( flags & RS_EVF_FELL ) ? RS_L( "uma direção: sai rolando", "any direction: roll away" ) : NULL, rsRed, qfalse );
		}
		else if ( other == me && subjectGain > 0 ) {
			Com_sprintf( buf, sizeof( buf ), "+%d", subjectGain );
			RS_AddFloater( subject, buf, rsAmber );
		}
		break;

	case RS_EV_DECISIVE:
		CG_RsDecisiveHit( subject );	// RESOLVE 1.0.4: se for fatal, o corpo voa mais
		if ( other == me && rs_hudText.integer )
			RS_SetLabel( RS_L( "GOLPE DECISIVO", "DECISIVE BLOW" ), NULL, rsAmber, qfalse );
		break;

	default:
		break;
	}
}

/*
Chute (1.3.2): +rs_kick / -rs_kick repassam para o botão 15, como o +rs_block faz com
o 12. Apertado antes da hora, a tela diz quanto falta: sem isso pareceria que falhou.
*/
void CG_RsKickDown_f( void ) {
	const playerState_t *ps = &cg.predictedPlayerState;

	trap->SendConsoleCommand( va( "+button%i %s %s\n", RS_KICK_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
	if ( cg.snap && !cg.demoPlayback && rs_hudText.integer && RS_KickRule( ps ) && ps->stats[STAT_HEALTH] > 0 ) {
		const int left = RS_KickWaitMs( ps, ps->commandTime );

		if ( left > 150 ) {
			char buf[32];

			Com_sprintf( buf, sizeof( buf ), RS_L( "em %d,%d s", "in %d.%d s" ), left / 1000, left % 1000 / 100 );
			RS_SetLabel( RS_L( "CHUTE", "KICK" ), buf, rsWhite, qfalse );
		}
	}
}

void CG_RsKickUp_f( void ) {
	trap->SendConsoleCommand( va( "-button%i %s %s\n", RS_KICK_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
}

/*
===========================================================================
1. Anel de guarda e janela do contra-ataque
===========================================================================
*/

/*
O anel fica em volta da mira. Em terceira pessoa ela anda com o que está na
frente, às vezes aos pulos: o anel vai atrás em ~80 ms, sem tremer junto.
*/
static void RS_RingPlace( float *x, float *y ) {
	float	wx = 320.0f, wy = 240.0f;
	const int dt = cg.time - rsHud.ringTime;

	CG_RsCrosshairAt( &wx, &wy );
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
	RSD_FromVirtual( &wx, &wy );
	if ( dt < 0 || dt > 250 ) {
		rsHud.ringX = wx;
		rsHud.ringY = wy;
	} else {
		const float f = 1.0f - expf( -dt / 45.0f );
		rsHud.ringX += ( wx - rsHud.ringX ) * f;
		rsHud.ringY += ( wy - rsHud.ringY ) * f;
	}
	rsHud.ringTime = cg.time;
	*x = rsHud.ringX;
	*y = rsHud.ringY;
}

static void RS_DrawRing( const playerState_t *ps, float cx, float cy ) {
	const float		r = RS_RING_RADIUS, gap = 0.035f;
	const qboolean	colorblind = rs_hudColorblind.integer ? qtrue : qfalse;
	const float		*col[3];
	float			at[4], full, p, a;
	int				ms, pb, nm, i;

	if ( !rs_hudRing.integer || !RS_IsGuarding( ps ) )
		return;
	ms = RS_GuardMs( ps );
	pb = rsParams.rs_pbWindow;
	nm = rsParams.rs_blockNormalMax;
	if ( ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ) && rsParams.rs_heavyNormalMax > nm )
		nm = rsParams.rs_heavyNormalMax;
	if ( nm < pb )
		nm = pb;
	full = nm * 1.25f;	// o último quinto do anel é a faixa do ruim
	if ( full < 1.0f )
		full = 1.0f;
	at[0] = 0.0f;
	at[1] = 2.0f * (float)M_PI * pb / full;
	at[2] = 2.0f * (float)M_PI * nm / full;
	at[3] = 2.0f * (float)M_PI;
	col[0] = rsWhite;
	col[1] = rsCyan;
	col[2] = colorblind ? rsOrange : rsRed;
	p = 2.0f * (float)M_PI * ( ms < full ? ms : full ) / full;

	RS_Around( cx, cy );
	RSD_Circle( cx, cy, r, 7.0f, rsdBlack, 0.45f );
	for ( i = 0; i < 3; i++ ) {
		const float a0 = at[i] + gap * 0.5f, a1 = at[i + 1] - gap * 0.5f;

		if ( a1 <= a0 )
			continue;
		if ( colorblind && i == 2 ) {	// modo daltônico: o ruim é tracejado
			for ( a = a0; a < a1; a += 0.16f )
				RSD_Arc( cx, cy, r, a, a + 0.08f < a1 ? a + 0.08f : a1, 3.0f, col[i], 0.6f );
		} else
			RSD_Arc( cx, cy, r, a0, a1, 3.0f, col[i], i == 1 ? 0.26f : 0.42f );
		if ( p > a0 )
			RSD_Arc( cx, cy, r, a0, p < a1 ? p : a1, i == 0 ? 6.0f : 4.5f, col[i], 1.0f );
	}
	if ( ms > 0 ) {	// a ponta
		const float *tip = ms <= pb ? col[0] : ms <= nm ? col[1] : col[2];
		RSD_Dia( cx + sinf( p ) * r, cy - cosf( p ) * r, 7.6f, 7.6f, rsdInk, 0.9f );
		RSD_Dia( cx + sinf( p ) * r, cy - cosf( p ) * r, 5.5f, 5.5f, tip, 1.0f );
	}
	if ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_QUICKARMED ) {	// ataque rápido carregado
		RSD_Dia( cx, cy - r - 20.0f, 9.5f, 14.0f, rsdInk, 0.6f );
		RSD_Dia( cx, cy - r - 20.0f, 8.0f, 12.0f, rsAmber, 0.75f + 0.25f * sinf( cg.time * 0.015f ) );
	}
}

// 1.3.1: janela do contra-ataque: um anel que se fecha sobre a mira
static void RS_DrawCounterRing( float cx, float cy ) {
	const float	left = CG_RsCounterLeft(), r = 20.0f + ( RS_RING_RADIUS * 1.55f - 20.0f ) * left;
	const float	alpha = left > 0.2f ? 1.0f : left * 5.0f;
	int			i;

	if ( left <= 0.0f )
		return;
	RS_Around( cx, cy );
	for ( i = 0; i < 16; i++ )
		RSD_Arc( cx, cy, 20.0f, i * ( (float)M_PI / 8.0f ), i * ( (float)M_PI / 8.0f ) + 0.16f, 1.5f, rsAmber, 0.45f * alpha );
	RSD_Circle( cx, cy, r, 6.0f, rsdBlack, 0.35f * alpha );
	RSD_Circle( cx, cy, r, 3.2f, rsAmber, alpha );
	for ( i = 0; i < 4; i++ ) {
		const float a = i * ( (float)M_PI * 0.5f );
		RSD_Dia( cx + sinf( a ) * r, cy - cosf( a ) * r, 5.0f, 5.0f, rsAmber, alpha );
	}
}

/*
===========================================================================
2. Postura
===========================================================================
*/

// rastro do dano: fica parado 400 ms e depois escorre até a vida
static void RS_TrackHealth( int health ) {
	if ( health < rsHud.lastHealth )
		rsHud.healthHitTime = rsHud.attackedTime = cg.time;
	if ( health > rsHud.healthGhost || cg.time - rsHud.lastDrawTime > 500 )
		rsHud.healthGhost = health;
	else if ( cg.time - rsHud.healthHitTime > 400 ) {
		rsHud.healthGhost -= ( cg.time - rsHud.lastDrawTime ) * 0.06f;
		if ( rsHud.healthGhost < health )
			rsHud.healthGhost = health;
	}
	rsHud.lastHealth = health;
}

// Anda o valor desenhado até o real (sobe rápido, desce devagar) e guarda o realce do ganho.
static void RS_TrackPosture( const playerState_t *ps ) {
	const int		posture = ps->stats[STAT_RS_POSTURE];
	const qboolean	broken = RS_PostureBroken( ps );
	float			dt = ( cg.time - rsHud.lastDrawTime ) * 0.001f;

	if ( dt < 0.0f || dt > 0.5f )
		dt = 0.0f;

	if ( posture > rsHud.lastPosture ) {
		rsHud.gainFrom = rsHud.shownPosture < rsHud.lastPosture ? rsHud.shownPosture : rsHud.lastPosture;
		rsHud.gainTime = cg.time;
		rsHud.riseTime = cg.time;
		rsHud.lastActive = cg.time;
	}
	rsHud.lastPosture = posture;

	if ( broken ) {
		rsHud.afterBreak = qtrue;
		rsHud.breakEnd = cg.time;
		rsHud.attackedTime = 0;
	} else if ( posture <= 0 )
		rsHud.afterBreak = qfalse;

	if ( posture > rsHud.shownPosture )
		rsHud.shownPosture += ( posture - rsHud.shownPosture ) * ( dt * 20.0f > 1.0f ? 1.0f : dt * 20.0f );
	else
		rsHud.shownPosture += ( posture - rsHud.shownPosture ) * ( dt * 6.0f > 1.0f ? 1.0f : dt * 6.0f );
	if ( fabsf( rsHud.shownPosture - posture ) < 0.2f )
		rsHud.shownPosture = posture;

	if ( posture > 0 || RS_IsGuarding( ps ) || broken )
		rsHud.lastActive = cg.time;
}

/*
Quanto falta para a Postura começar a cair, de 0 a 1. Depois de uma quebra ela já
cai em rs_breakDelay, mas ser atacado (ou ter o golpe defendido) trava a queda por
rs_postureDelay: *lock. O servidor não manda esse relógio; daqui se vê o mesmo que
o faz andar (a barra subindo, a vida caindo, os eventos do combate).
*/
static float RS_PostureWait( const playerState_t *ps, qboolean *lock ) {
	const int delay = rsParams.rs_postureDelay;
	int from = rsHud.riseTime, span = delay;

	*lock = qfalse;
	if ( ps->stats[STAT_RS_POSTURE] <= 0 || RS_PostureBroken( ps ) || delay <= 0 )
		return 0.0f;
	if ( rsHud.afterBreak ) {
		if ( rsHud.attackedTime && cg.time - rsHud.attackedTime < delay ) {
			*lock = qtrue;
			from = rsHud.attackedTime;
		} else {
			from = rsHud.breakEnd;
			span = rsParams.rs_breakDelay;
		}
	}
	if ( span <= 0 || cg.time < from || cg.time - from >= span )
		return 0.0f;
	return 1.0f - (float)( cg.time - from ) / span;
}

static float RS_LabelAlpha( void );

// Fora de combate a barra fica apagada ("menos é mais").
static float RS_IdleAlpha( void ) {
	const int idle = cg.time - rsHud.lastActive;

	if ( idle < 3000 )
		return 1.0f;
	if ( idle > 4000 )
		return 0.5f;
	return 1.0f - 0.5f * ( idle - 3000 ) / 1000.0f;
}

static float RS_Frac( float v ) {
	return Com_Clamp( 0.0f, 1.0f, v / (float)RS_PostureMax() );
}

static float RS_KnockFrac( void ) {
	const int k = rsParams.rs_forceKnockPosture;

	return ( k > 0 && k < RS_PostureMax() ) ? RS_Frac( (float)k ) : 0.0f;
}

// 1.3.1: Postura crítica: a barra treme e deixa um fantasma vermelho. Devolve a força (0 = parada).
static float RS_CriticalJitter( float *dx, float *dy ) {
	const float	crit = rs_critBar.integer ? CG_RsCritical() : 0.0f;
	const float	t = cg.time * 0.001f, amp = 1.1f + 3.4f * crit;

	*dx = *dy = 0.0f;
	if ( crit <= 0.0f )
		return 0.0f;
	*dx = amp * 0.6f * ( sinf( t * 71.0f ) + 0.6f * sinf( t * 113.0f + 1.3f ) );
	*dy = amp * 0.5f * ( sinf( t * 89.0f + 0.7f ) + 0.6f * sinf( t * 137.0f ) );
	return crit;
}

// pedaço de uma das lâminas do centro, de a até b (0 = no cristal, 1 = na ponta); side -1 ou 1
static void RS_Wing( float cx, float y, float gap, float len, float h, int side, float a, float b, const vec4_t color, float alpha ) {
	const float x0 = gap + ( len - h ) * a, x1 = gap + ( len - h ) * b;

	if ( b <= a )
		return;
	if ( side > 0 )
		RSD_Para( cx + x0, y, x1 - x0 + h, h, -h, color, alpha );
	else
		RSD_Para( cx - x1 - h, y, x1 - x0 + h, h, h, color, alpha );
}

typedef struct {
	float			frac, gainFrom, gainAlpha;	// 0 a 1
	const float		*color;
	float			alpha, zone, wait;
	qboolean		lock, broken;
	float			ghostX, ghostY, ghostAlpha;
} rsWings_t;

// Duas lâminas que saem do cristal do meio e crescem para as pontas: Postura e, nos veículos, velocidade
static void RS_DrawWings( float cx, float y, const rsWings_t *w ) {
	const float	half = RS_WING_HALF, h = RS_WING_H, gap = 17.0f, len = half - gap, dy = y + h * 0.5f;
	int			s;

	for ( s = -1; s <= 1; s += 2 ) {
		RS_Wing( cx, y, gap, len, h, s, 0.0f, 1.0f, rsdInk, 0.70f * w->alpha );
		if ( w->zone > 0.0f )
			RS_Wing( cx, y, gap, len, h, s, w->zone, 1.0f, rsRed, 0.20f * w->alpha );
		// contorno: em cima, na ponta e embaixo
		RSD_Rect( s > 0 ? cx + gap : cx - gap - ( len - h ), y, len - h, 1.0f, rsWhite, 0.20f * w->alpha );
		RSD_Rect( s > 0 ? cx + gap + h : cx - gap - len, y + h - 1.0f, len - h, 1.0f, rsWhite, 0.20f * w->alpha );
		RSD_Line( cx + s * ( gap + len - h ), y, cx + s * ( gap + len ), y + h, 1.0f, rsWhite, 0.20f * w->alpha );
		if ( w->ghostAlpha > 0.0f )
			RS_Wing( cx + s * w->ghostX, y + w->ghostY, gap, len, h, s, 0.0f, w->frac, rsRed, w->ghostAlpha );
		RS_Wing( cx, y, gap, len, h, s, 0.0f, w->frac, w->color, w->alpha );
		if ( w->gainAlpha > 0.0f && w->frac > w->gainFrom )
			RS_Wing( cx, y, gap, len, h, s, w->gainFrom, w->frac, rsWhite, 0.92f * w->gainAlpha * w->alpha );
		if ( w->zone > 0.0f ) {
			const float x = cx + s * ( gap + ( len - h ) * w->zone );
			RSD_Line( x - s * 4.0f, y - 6.0f, x + s * ( h + 4.0f ), y + h + 5.0f, 2.2f, rsRed, w->alpha );
		}
		if ( w->wait > 0.0f ) {
			const float l = ( len - h ) * w->wait * 0.92f;
			RSD_Rect( s > 0 ? cx + gap + 16.0f : cx - gap - 16.0f - l, y + h + 7.0f, l, 2.0f, w->lock ? rsRed : rsWhite, ( w->lock ? 0.9f : 0.55f ) * w->alpha );
		}
	}
	if ( w->broken ) {
		const float pulse = 1.0f + 0.12f * sinf( cg.time * 0.02f );
		RSD_Dia( cx, dy, 14.0f * pulse, 21.0f * pulse, rsRed, 1.0f );
	} else {
		const float k = w->frac < 0.35f ? 0.35f : w->frac;
		RSD_Dia( cx, dy, 12.0f, 18.0f, rsdInk, 0.75f * w->alpha );
		RSD_DiaLine( cx, dy, 12.0f, 18.0f, 2.0f, w->frac > 0.0f ? w->color : rsWhite, ( w->frac > 0.0f ? 1.0f : 0.4f ) * w->alpha );
		if ( w->frac > 0.0f )
			RSD_Dia( cx, dy, 8.5f * k, 13.0f * k, w->color, w->alpha );
	}
}

// as mesmas lâminas, para a velocidade dos veículos
void CG_RsWings( float cx, float y, float frac, const vec4_t color ) {
	rsWings_t w;

	memset( &w, 0, sizeof( w ) );
	w.frac = frac;
	w.color = color;
	w.alpha = 1.0f;
	RS_DrawWings( cx, y, &w );
}

static void RS_DrawPostureCenter( const playerState_t *ps ) {
	const qboolean	broken = RS_PostureBroken( ps );
	const float		cx = 960.0f, y = 1004.0f;
	float			jx = 0.0f, jy = 0.0f, crit;
	rsWings_t		w;
	char			num[8];

	memset( &w, 0, sizeof( w ) );
	w.broken = broken;
	w.frac = broken ? 1.0f : RS_Frac( rsHud.shownPosture );
	w.alpha = broken ? RS_Blink() : RS_IdleAlpha();
	w.color = RS_PostureColor( w.frac, broken );
	w.zone = RS_KnockFrac();
	w.wait = RS_PostureWait( ps, &w.lock );
	if ( !broken && cg.time - rsHud.gainTime < 400 ) {
		w.gainFrom = RS_Frac( rsHud.gainFrom );
		w.gainAlpha = 1.0f - ( cg.time - rsHud.gainTime ) / 400.0f;
	}
	crit = broken ? 0.0f : RS_CriticalJitter( &jx, &jy );
	if ( crit > 0.0f ) {
		w.ghostX = 4.0f + 3.0f * crit - jx;
		w.ghostY = 3.0f + crit - jy * 2.0f;
		w.ghostAlpha = 0.38f * ( 0.4f + 0.6f * crit );
	}
	RS_Bottom( RSD_MID );
	RS_DrawWings( cx + jx, y + jy, &w );
	if ( broken || ps->stats[STAT_RS_POSTURE] > 0 ) {
		Com_sprintf( num, sizeof( num ), "%d", ps->stats[STAT_RS_POSTURE] );
		T_NUM( 24.0f, cx + jx, y + 48.0f, RSD_MID, w.color, broken ? 1.0f : w.alpha, num );
	}
	if ( broken && RS_LabelAlpha() <= 0.0f )	// uma vez só na tela
		RSD_Text( RSF_BOLD, 24.0f, cx, y - 22.0f, RSD_MID, 0.14f, rsRed, RS_Blink(), RSD_SHADOW, RS_L( "POSTURA QUEBRADA", "POSTURE BROKEN" ) );
}

/*
===========================================================================
3. Cantos de baixo
===========================================================================
*/

static const char *RS_StyleName( int style ) {
	switch ( style ) {
	case SS_FAST:	return RS_L( "RÁPIDO", "FAST" );
	case SS_MEDIUM:	return RS_L( "MÉDIO", "MEDIUM" );
	case SS_STRONG:	return RS_L( "FORTE", "STRONG" );
	case SS_DESANN:	return "DESANN";
	case SS_TAVION:	return "TAVION";
	case SS_DUAL:	return RS_L( "DUPLO", "DUAL" );
	case SS_STAFF:	return RS_L( "BASTÃO", "STAFF" );
	default:		return RS_L( "SABRE", "SABER" );
	}
}

static const float *RS_StyleColor( int style ) {
	switch ( style ) {
	case SS_FAST:	return rsCyan;
	case SS_TAVION:	return rsViolet;	// 1.1.0: cor própria, para não confundir com o Rápido
	case SS_MEDIUM:
	case SS_STAFF:	return rsAmber;
	case SS_STRONG:	return rsRed;
	case SS_DESANN:	return rsOrange;	// idem, com o Forte
	default:		return rsWhite;
	}
}

// Barra da esquerda para a direita: trilho, rastro, valor e marcas. mirror = cresce da direita para a esquerda
void CG_RsBar( float x, float y, float w, float h, float frac, float ghost, const vec4_t color, const vec4_t ghostColor, int ticks, float alpha, qboolean mirror ) {
	const float	s = h * 0.8f, run = w - s;
	int			i;

	frac = Com_Clamp( 0.0f, 1.0f, frac );
	ghost = Com_Clamp( 0.0f, 1.0f, ghost );
	#define SPAN( f )	( mirror ? x + w - ( s + run * ( f ) ) : x ), y, s + run * ( f ), h, ( mirror ? -s : s )
	RSD_Para( SPAN( 1.0f ), rsdInk, 0.66f );
	RSD_ParaLine( SPAN( 1.0f ), 1.0f, rsWhite, 0.16f );
	if ( ghost > frac )
		RSD_Para( SPAN( ghost ), ghostColor, 0.85f );
	if ( frac > 0.0f ) {
		if ( ghost > frac )		// o valor cobre o rastro: por cima, só o que sobra dele aparece
			RSD_Para( SPAN( frac ), rsdInk, 1.0f );
		RSD_Para( SPAN( frac ), color, alpha );
	}
	#undef SPAN
	for ( i = 1; i < ticks; i++ ) {
		const float k = run * i / ticks;
		if ( mirror )
			RSD_Line( x + w - k - s, y, x + w - k, y + h, 1.5f, rsdInk, 0.55f );
		else
			RSD_Line( x + s + k, y, x + k, y + h, 1.5f, rsdInk, 0.55f );
	}
}

// Fileira de gomos inclinados (Força, munição, escudo da nave)
void CG_RsSegments( float x, float y, float w, float h, float slant, float gap, int n, float frac, const vec4_t color, float partAlpha ) {
	const float	sw = ( w - gap * ( n - 1 ) ) / n;
	int			i;

	for ( i = 0; i < n; i++ ) {
		const float sx = x + i * ( sw + gap ), p = Com_Clamp( 0.0f, 1.0f, frac * n - i );

		RSD_Para( sx, y, sw, h, slant, rsdInk, 0.66f );
		RSD_ParaLine( sx, y, sw, h, slant, 1.0f, rsWhite, 0.14f );
		if ( p > 0.02f )
			RSD_Para( sx, y, sw * p > slant + 2.0f ? sw * p : slant + 2.0f, h, slant, color, p < 1.0f ? partAlpha : 1.0f );
	}
}

static void RS_DrawLeftCluster( void ) {
	const playerState_t	*ps = &cg.predictedPlayerState, *snap = &cg.snap->ps;
	const float		x = 44.0f, y = 966.0f, bx = x + 62.0f, w = 372.0f, num = bx + w + 16.0f;
	const int		health = snap->stats[STAT_HEALTH] > 0 ? snap->stats[STAT_HEALTH] : 0;
	const int		maxHealth = snap->stats[STAT_MAX_HEALTH] > 0 ? snap->stats[STAT_MAX_HEALTH] : 100;
	const int		armor = snap->stats[STAT_ARMOR];
	const int		force = snap->fd.forcePower, forceMax = snap->fd.forcePowerMax > 0 ? snap->fd.forcePowerMax : 100;
	const qboolean	low = health * 4 <= maxHealth ? qtrue : qfalse;
	const float		*hcol = low ? rsRed : rsWhite;
	char			buf[16];

	RS_Bottom( RSD_LEFT );

	// cristal kyber do estilo de luta
	RSD_Dia( x + 23.0f, y + 34.0f, 21.0f, 34.0f, rsdInk, 0.7f );
	RSD_DiaLine( x + 23.0f, y + 34.0f, 21.0f, 34.0f, 1.6f, rsWhite, 0.85f );
	if ( snap->weapon == WP_SABER )
		RSD_Dia( x + 23.0f, y + 34.0f, 12.5f, 22.0f, RS_StyleColor( snap->fd.saberAnimLevel ), BG_SabersOff( &cg.snap->ps ) ? 0.35f : 1.0f );

	// Postura em cima da vida (rs_hudStyle 1)
	if ( rsParams.rs_enable && rs_hudPosture.integer && rs_hudStyle.integer == 1 ) {
		const qboolean	broken = RS_PostureBroken( ps );
		const float		frac = broken ? 1.0f : RS_Frac( rsHud.shownPosture ), zone = RS_KnockFrac(), alpha = broken ? RS_Blink() : RS_IdleAlpha();
		const float		*pcol = RS_PostureColor( frac, broken ), py = y - 14.0f, ph = 7.0f, run = w - ph * 0.8f;
		float			jx = 0.0f, jy = 0.0f, wait;
		qboolean		lock;

		if ( !broken && RS_CriticalJitter( &jx, &jy ) > 0.0f )
			RSD_Para( bx + 4.0f, py + 3.0f, ph * 0.8f + run * frac, ph, ph * 0.8f, rsRed, 0.3f );
		CG_RsBar( bx + jx, py + jy, w, ph, frac, 0.0f, pcol, rsRed, 0, alpha, qfalse );
		if ( !broken && cg.time - rsHud.gainTime < 400 && frac > RS_Frac( rsHud.gainFrom ) ) {
			const float from = RS_Frac( rsHud.gainFrom );
			RSD_Para( bx + jx + run * from, py + jy, run * ( frac - from ) + ph * 0.8f, ph, ph * 0.8f, rsWhite, 0.92f * ( 1.0f - ( cg.time - rsHud.gainTime ) / 400.0f ) );
		}
		if ( zone > 0.0f )
			RSD_Line( bx + run * zone + ph * 0.8f + 2.0f, py - 4.0f, bx + run * zone - 2.0f, py + ph + 3.0f, 2.0f, rsRed, 0.95f );
		wait = RS_PostureWait( ps, &lock );
		if ( wait > 0.0f )
			RSD_Rect( bx + 6.0f, py - 5.0f, run * wait, 2.0f, lock ? rsRed : rsWhite, lock ? 0.9f : 0.55f );
		if ( broken )
			RSD_Text( RSF_BOLD, 20.0f, bx + 6.0f, py - 12.0f, RSD_LEFT, 0.12f, rsRed, RS_Blink(), RSD_SHADOW, RS_L( "POSTURA QUEBRADA", "POSTURE BROKEN" ) );
		if ( broken || ps->stats[STAT_RS_POSTURE] > 0 ) {
			Com_sprintf( buf, sizeof( buf ), "%d", ps->stats[STAT_RS_POSTURE] );
			T_NUM( 17.0f, num, y - 3.0f, RSD_LEFT, pcol, 1.0f, buf );
		}
	}

	// vida, com o rastro do dano (branco quando a vida já está vermelha)
	CG_RsBar( bx, y + 4.0f, w, 20.0f, (float)health / maxHealth, rsHud.healthGhost / maxHealth, hcol, low ? rsWhite : rsRed, 4,
		low ? ( ( cg.time / 300 ) & 1 ? 1.0f : 0.72f ) : 1.0f, qfalse );
	Com_sprintf( buf, sizeof( buf ), "%d", health );
	RSD_Text( RSF_BOLD, 34.0f, num, y + 27.0f, RSD_LEFT, 0.0f, hcol, 1.0f, RSD_SHADOW, buf );

	// escudo: fio colado na vida, com o próprio número
	if ( armor > 0 ) {
		const float nx = num + RSD_TextWidth( RSF_BOLD, 34.0f, 0.0f, 0, buf ) + 10.0f;
		RSD_Para( bx - 3.0f, y + 28.0f, w - 14.0f, 4.0f, 3.0f, rsdInk, 0.6f );
		RSD_Para( bx - 3.0f, y + 28.0f, 3.0f + ( w - 17.0f ) * Com_Clamp( 0.0f, 1.0f, (float)armor / maxHealth ), 4.0f, 3.0f, rsCyan, 0.95f );
		Com_sprintf( buf, sizeof( buf ), "+%d", armor );
		T_NUM( 18.0f, nx, y + 27.0f, RSD_LEFT, rsCyan, 1.0f, buf );
	}

	// Força em gomos
	if ( snap->fd.forcePowersKnown ) {
		CG_RsSegments( bx - 9.0f, y + 40.0f, w - 13.0f, 10.0f, 7.0f, 5.0f, RS_FORCE_SEGMENTS, (float)force / forceMax, rsCyan, 0.55f );
		Com_sprintf( buf, sizeof( buf ), "%d", force > 0 ? force : 0 );
		T_NUM( 18.0f, num, y + 51.0f, RSD_LEFT, rsCyan, 0.95f, buf );
	}
}

/*
===========================================================================
Armas (1.2.0): nome, munição e troca de armas, poderes e itens
===========================================================================
*/

const char *CG_RsWeaponName( int weapon ) {
	switch ( weapon ) {
	case WP_STUN_BATON:			return RS_L( "BASTÃO ELÉTRICO", "STUN BATON" );
	case WP_MELEE:				return RS_L( "MÃOS LIVRES", "BARE HANDS" );
	case WP_SABER:				return RS_L( "SABRE DE LUZ", "LIGHTSABER" );
	case WP_BRYAR_PISTOL:		return RS_L( "PISTOLA DL-44", "DL-44 PISTOL" );
	case WP_BLASTER:			return RS_L( "RIFLE E-11", "E-11 RIFLE" );
	case WP_DISRUPTOR:			return RS_L( "DISRUPTOR", "DISRUPTOR" );
	case WP_BOWCASTER:			return RS_L( "BALESTRA WOOKIEE", "BOWCASTER" );
	case WP_REPEATER:			return RS_L( "REPETIDORA IMPERIAL", "IMPERIAL REPEATER" );
	case WP_DEMP2:				return "DEMP 2";
	case WP_FLECHETTE:			return "FLECHETTE";
	case WP_ROCKET_LAUNCHER:	return RS_L( "LANÇA-MÍSSEIS", "ROCKET LAUNCHER" );
	case WP_THERMAL:			return RS_L( "DETONADOR TÉRMICO", "THERMAL DETONATOR" );
	case WP_TRIP_MINE:			return RS_L( "MINA LASER", "TRIP MINE" );
	case WP_DET_PACK:			return RS_L( "CARGA DE DEMOLIÇÃO", "DET PACK" );
	case WP_CONCUSSION:			return RS_L( "RIFLE DE CONCUSSÃO", "CONCUSSION RIFLE" );
	case WP_BRYAR_OLD:			return RS_L( "PISTOLA BRYAR", "BRYAR PISTOL" );
	case WP_EMPLACED_GUN:		return RS_L( "METRALHADORA FIXA", "EMPLACED GUN" );
	case WP_TURRET:				return RS_L( "TORRE", "TURRET" );
	default:					return "";
	}
}

static qboolean RS_WeaponUsesAmmo( int weapon ) {
	return ( weapon > WP_NONE && weapon < WP_NUM_WEAPONS && weapon != WP_SABER && weapon != WP_MELEE && weapon != WP_STUN_BATON
		&& weaponData[weapon].ammoIndex > AMMO_NONE && weaponData[weapon].ammoIndex < AMMO_MAX
		&& ( weaponData[weapon].energyPerShot > 0 || weaponData[weapon].altEnergyPerShot > 0 ) ) ? qtrue : qfalse;	// a DL-44 do multiplayer não gasta
}

#define RS_AMMO_SEGMENTS	10

// Nome, contagem grande sobre o máximo e a barra em gomos. Vermelho quando está acabando. Devolve qtrue se pôs um aviso embaixo.
static qboolean RS_DrawAmmo( int weapon, float rx, float y ) {
	const playerState_t	*ps = &cg.snap->ps;
	const int			idx = weaponData[weapon].ammoIndex, cost = weaponData[weapon].energyPerShot, altCost = weaponData[weapon].altEnergyPerShot;
	const qboolean		gun = RS_GunRule( &cg.predictedPlayerState ), aiming = RS_GunAiming( &cg.predictedPlayerState );
	const int			ammo = ps->ammo[idx];
	int					max = ammoData[idx].max > 0 ? ammoData[idx].max : 1;
	char				buf[32];
	float				af;
	qboolean			low;

	if ( ps->eFlags & EF_DOUBLE_AMMO )
		max *= 2;
	af = Com_Clamp( 0.0f, 1.0f, (float)ammo / max );
	low = ( ammo >= 0 && ( af < 0.15f || ammo < cost * 3 ) ) ? qtrue : qfalse;

	RSD_Text( RSF_BOLD, 22.0f, rx, y + 20.0f, RSD_RIGHT, 0.08f, gun && aiming ? rsCyan : rsWhite, gun && !aiming ? 0.75f : 1.0f, RSD_SHADOW, CG_RsWeaponName( weapon ) );
	if ( ammo < 0 ) {	// servidor sem limite de munição
		RSD_Text( RSF_TEXT, 17.0f, rx, y + 46.0f, RSD_RIGHT, 0.0f, rsWhite, 0.78f, RSD_SHADOW, RS_L( "munição ilimitada", "unlimited ammo" ) );
		return qfalse;
	}
	Com_sprintf( buf, sizeof( buf ), "%d", ammo );
	RSD_Text( RSF_BOLD, 58.0f, rx - 2.0f, y + 76.0f, RSD_RIGHT, 0.0f, low ? rsRed : rsWhite, low ? 0.8f + 0.2f * sinf( cg.time * 0.010f ) : 1.0f, RSD_SHADOW, buf );
	T_NUM( 18.0f, rx - 14.0f - RSD_TextWidth( RSF_BOLD, 58.0f, 0.0f, 0, buf ), y + 76.0f, RSD_RIGHT, rsWhite, 0.6f, va( "/ %d", max ) );
	CG_RsSegments( rx - 236.0f, y + 92.0f, 236.0f, 9.0f, 6.0f, 4.0f, RS_AMMO_SEGMENTS, af, low ? rsRed : rsCyan, 0.6f );
	if ( ammo >= cost && altCost > ammo && weapon != WP_DISRUPTOR ) {	// o tiro especial não cabe mais no que sobrou
		RSD_Text( RSF_TEXT, 16.0f, rx, y + 126.0f, RSD_RIGHT, 0.0f, rsAmber, 1.0f, RSD_SHADOW, RS_L( "sem carga para o especial", "not enough for the special shot" ) );
		return qtrue;
	}
	return qfalse;
}

// Chute (1.3.2): losango cheio = pronto; âmbar com os segundos que faltam
static void RS_DrawKickWait( float rx, float y ) {
	const playerState_t	*ps = &cg.predictedPlayerState;
	int					left;
	char				buf[32];

	if ( !RS_KickRule( ps ) || ps->stats[STAT_HEALTH] <= 0 )
		return;
	left = RS_KickWaitMs( ps, ps->commandTime );
	if ( left > 0 )
		Com_sprintf( buf, sizeof( buf ), RS_L( "CHUTE %d,%d s", "KICK %d.%d s" ), left / 1000, left % 1000 / 100 );
	else
		Q_strncpyz( buf, RS_L( "CHUTE", "KICK" ), sizeof( buf ) );
	RSD_Text( RSF_CAPS, 15.0f, rx - 26.0f, y, RSD_RIGHT, 0.1f, left > 0 ? rsAmber : rsWhite, 0.9f, RSD_SHADOW, buf );
	RSD_Dia( rx - 8.0f, y - 5.0f, 8.5f, 8.5f, rsdInk, 0.5f );
	if ( left > 0 )
		RSD_DiaLine( rx - 8.0f, y - 5.0f, 7.0f, 7.0f, 1.5f, rsAmber, 0.9f );
	else
		RSD_Dia( rx - 8.0f, y - 5.0f, 7.5f, 7.5f, rsWhite, 1.0f );
}

static void RS_DrawRightCluster( void ) {
	const playerState_t	*snap = &cg.snap->ps;
	const float			rx = 1876.0f;
	const int			weapon = snap->weapon;
	const qboolean		ammo = ( RS_WeaponUsesAmmo( weapon ) && !RS_PistolAiming( &cg.predictedPlayerState ) ) ? qtrue : qfalse;
	const float			*col = rsWhite;
	const char			*name = "", *sub = "";
	float				alpha = 1.0f;
	qboolean			noted = qfalse;
	char				buf[64];

	RS_Bottom( RSD_RIGHT );

	// pontos
	if ( cgs.gametype == GT_DUEL )
		Com_sprintf( buf, sizeof( buf ), "%s %d/%d", RS_L( "PLACAR", "SCORE" ), snap->persistant[PERS_SCORE], cgs.fraglimit );
	else if ( cgs.gametype != GT_POWERDUEL && cgs.gametype != GT_SIEGE )
		Com_sprintf( buf, sizeof( buf ), "%s %d", RS_L( "PONTOS", "POINTS" ), snap->persistant[PERS_SCORE] );
	else
		buf[0] = 0;
	RSD_Text( RSF_CAPS, 16.0f, rx, ammo ? 900.0f : 964.0f, RSD_RIGHT, 0.12f, rsWhite, 0.85f, RSD_SHADOW, buf );

	if ( ammo )
		noted = RS_DrawAmmo( weapon, rx, 914.0f );
	else if ( RS_PistolAiming( &cg.predictedPlayerState ) ) {	// 1.2.2: pistola na mão esquerda
		name = CG_RsWeaponName( WP_BRYAR_PISTOL );
		col = rsCyan;
		sub = RS_L( "munição ilimitada  ·  Saber & Blaster Pistol", "unlimited ammo  ·  Saber & Blaster Pistol" );
	}
	else if ( weapon == WP_SABER ) {
		const int		style = snap->fd.saberAnimLevel;
		const qboolean	off = BG_SabersOff( &cg.snap->ps ), pistol = RS_PistolForm( &cg.predictedPlayerState );

		name = pistol ? "SABER & BLASTER PISTOL" : RS_StyleName( style );
		col = RS_StyleColor( style );
		alpha = off ? 0.45f : 1.0f;
		sub = off ? RS_L( "sabre desligado", "saber off" ) : pistol ? ( style == SS_DESANN ? "Desann" : "Tavion" ) : RS_L( "estilo de luta", "fighting style" );
	}
	else if ( weapon > WP_NONE && weapon < WP_NUM_WEAPONS ) {
		const qboolean gun = RS_GunRule( &cg.predictedPlayerState ), aiming = RS_GunAiming( &cg.predictedPlayerState );

		name = CG_RsWeaponName( weapon );
		col = gun && aiming ? rsCyan : rsWhite;
		alpha = gun && !aiming ? 0.75f : 1.0f;
		sub = weapon == WP_MELEE ? RS_L( "soco e chute", "punch and kick" ) : gun ? RS_L( "munição ilimitada", "unlimited ammo" ) : "";
	}
	RSD_Text( RSF_BOLD, 34.0f, rx, 1000.0f, RSD_RIGHT, 0.06f, col, alpha, RSD_SHADOW, name );
	RSD_Text( RSF_TEXT, 17.0f, rx, 1026.0f, RSD_RIGHT, 0.0f, rsWhite, 0.78f, RSD_SHADOW, sub );
	if ( !noted )
		RS_DrawKickWait( rx, ammo ? 1048.0f : 1052.0f );
}

/*
Tira de seleção: uma casa inclinada por arma, poder ou item, com a escolhida
maior. Uma função só para as três listas. Os desenhos são os do Resolve
(gfx/rs/icons, gen_icons.py).
*/
typedef struct rsSlot_s {
	int			icon;		// casa em gfx/rs/icons
	qboolean	chosen, dim;
	int			count;		// -1 = sem número
} rsSlot_t;

#define RS_MAXSLOTS		24

static void RS_DrawSelect( const rsSlot_t *slots, int num, const char *name, int startTime ) {
	const int	left = startTime + WEAPON_SELECT_TIME - cg.time;
	const float	alpha = left < 250 ? Com_Clamp( 0.0f, 1.0f, left / 250.0f ) : 1.0f, y = 900.0f;
	float		small = 60.0f, big = 80.0f, gap = 8.0f, x, w;
	int			i;

	if ( num <= 0 || alpha <= 0.0f )
		return;
	RS_Screen();
	RSD_View( RSD_MID, RSD_RIGHT, RS_Scale() > 1.25f ? 1.25f : RS_Scale(), 0.0f, rs_hudY.value * RS_OLDUNIT );
	w = num * ( small + gap ) - gap + ( big - small );
	if ( w > 1000.0f ) {	// muitas: encolhe para não passar dos cantos
		const float k = 1000.0f / w;
		small *= k; big *= k; gap *= k; w *= k;
	}
	x = 960.0f - w * 0.5f;
	RSD_Veil( 960.0f, y - 40.0f, w * 0.72f, 110.0f, 0.55f * alpha );
	for ( i = 0; i < num; i++ ) {
		const float		z = slots[i].chosen ? big : small, t = y - z, s = z / 6.0f;
		const float		on = slots[i].dim ? 0.3f : slots[i].chosen ? 1.0f : 0.72f;

		RSD_Para( x, t, z + s, z, s, rsdInk, ( slots[i].chosen ? 0.86f : 0.62f ) * alpha );
		CG_RsIcon( slots[i].icon, x + ( z + s ) * 0.5f, t + z * 0.5f, z * 0.78f, slots[i].dim ? rsRed : rsWhite, on * alpha );
		if ( slots[i].chosen ) {
			RSD_ParaLine( x, t, z + s, z, s, 1.6f, rsCyan, 0.95f * alpha );
			RSD_Para( x - 3.0f, y + 4.0f, z + 3.0f, 5.0f, 3.0f, rsCyan, alpha );
		}
		if ( slots[i].count >= 0 )
			RSD_Text( RSF_MONO, 16.0f, x + z * 0.5f - 2.0f, y + 27.0f, RSD_MID, 0.0f, slots[i].dim ? rsRed : rsWhite, ( slots[i].chosen ? 1.0f : 0.7f ) * alpha,
				RSD_SHADOW, va( "%d", slots[i].count ) );
		x += z + gap;
	}
	RSD_Text( RSF_BOLD, 24.0f, 960.0f, y - big - 18.0f, RSD_MID, 0.1f, rsWhite, alpha, RSD_SHADOW | RSD_UPPER, name );
}

static qboolean RS_SelectOn( void ) {
	return cg.snap ? qtrue : qfalse;
}

const char *CG_RsItemName( int holdable ) {
	switch ( holdable ) {
	case HI_SEEKER:		return RS_L( "Sonda rastreadora", "Seeker drone" );
	case HI_SHIELD:		return RS_L( "Campo de força", "Force field" );
	case HI_MEDPAC:		return RS_L( "Bacta", "Bacta canister" );
	case HI_MEDPAC_BIG:	return RS_L( "Bacta grande", "Big bacta canister" );
	case HI_BINOCULARS:	return RS_L( "Binóculo", "Binoculars" );
	case HI_SENTRY_GUN:	return RS_L( "Torre portátil", "Sentry gun" );
	case HI_JETPACK:	return RS_L( "Mochila a jato", "Jetpack" );
	case HI_HEALTHDISP:	return RS_L( "Distribuidor de vida", "Health dispenser" );
	case HI_AMMODISP:	return RS_L( "Distribuidor de munição", "Ammo dispenser" );
	case HI_EWEB:		return RS_L( "Canhão E-Web", "E-Web cannon" );
	case HI_CLOAK:		return RS_L( "Camuflagem", "Cloaking device" );
	default:			return "";
	}
}

const char *CG_RsForceName( int power ) {
	switch ( power ) {
	case FP_HEAL:			return RS_L( "Cura", "Heal" );
	case FP_LEVITATION:		return RS_L( "Pulo", "Jump" );
	case FP_SPEED:			return RS_L( "Velocidade", "Speed" );
	case FP_PUSH:			return RS_L( "Empurrão", "Push" );
	case FP_PULL:			return RS_L( "Puxão", "Pull" );
	case FP_TELEPATHY:		return RS_L( "Truque mental", "Mind trick" );
	case FP_GRIP:			return RS_L( "Estrangular", "Grip" );
	case FP_LIGHTNING:		return RS_L( "Relâmpago", "Lightning" );
	case FP_RAGE:			return RS_L( "Fúria", "Dark rage" );
	case FP_PROTECT:		return RS_L( "Proteção", "Protection" );
	case FP_ABSORB:			return RS_L( "Absorver", "Absorb" );
	case FP_TEAM_HEAL:		return RS_L( "Curar aliados", "Team heal" );
	case FP_TEAM_FORCE:		return RS_L( "Força para aliados", "Team force" );
	case FP_DRAIN:			return RS_L( "Drenar", "Drain" );
	case FP_SEE:			return RS_L( "Percepção", "Sense" );
	case FP_SABER_OFFENSE:	return RS_L( "Ataque de sabre", "Saber attack" );
	case FP_SABER_DEFENSE:	return RS_L( "Defesa de sabre", "Saber defense" );
	case FP_SABERTHROW:		return RS_L( "Arremesso de sabre", "Saber throw" );
	default:				return "";
	}
}

// qtrue = o Resolve cuidou (o JKA não desenha a dele)
qboolean CG_RsDrawWeaponSelect( void ) {
	static const int	order[] = { WP_STUN_BATON, WP_MELEE, WP_SABER, WP_BRYAR_PISTOL, WP_BRYAR_OLD, WP_BLASTER, WP_DISRUPTOR, WP_BOWCASTER,
		WP_REPEATER, WP_DEMP2, WP_FLECHETTE, WP_CONCUSSION, WP_ROCKET_LAUNCHER, WP_THERMAL, WP_TRIP_MINE, WP_DET_PACK };
	const playerState_t	*ps = &cg.predictedPlayerState;
	rsSlot_t			slots[RS_MAXSLOTS];
	int					i, num = 0;

	if ( !RS_SelectOn() )
		return qfalse;
	if ( ps->emplacedIndex )
		cg.weaponSelectTime = 0;
	if ( cg.weaponSelectTime + WEAPON_SELECT_TIME < cg.time || ps->stats[STAT_HEALTH] <= 0 )
		return qtrue;
	cg.itemPickupTime = 0;	// como no JKA: a troca toma o lugar do aviso de item

	for ( i = 0; i < (int)ARRAY_LEN( order ); i++ ) {
		const int	w = order[i], idx = weaponData[w].ammoIndex;
		qboolean	explosive = ( w == WP_THERMAL || w == WP_TRIP_MINE || w == WP_DET_PACK ) ? qtrue : qfalse;

		if ( !( ps->stats[STAT_WEAPONS] & ( 1 << w ) ) && w != cg.weaponSelect )
			continue;
		if ( explosive && w != WP_DET_PACK && w != cg.weaponSelect && ps->ammo[idx] <= 0 )
			continue;
		CG_RegisterWeapon( w );
		slots[num].count = RS_WeaponUsesAmmo( w ) ? ps->ammo[idx] : -1;
		slots[num].dim = ( slots[num].count >= 0 && slots[num].count < weaponData[w].energyPerShot && slots[num].count < weaponData[w].altEnergyPerShot ) ? qtrue : qfalse;
		if ( explosive )
			slots[num].dim = slots[num].count <= 0 ? qtrue : qfalse;
		slots[num].icon = RS_ICON_WEAPON + w;
		slots[num].chosen = ( w == cg.weaponSelect ) ? qtrue : qfalse;
		num++;
	}
	RS_DrawSelect( slots, num, CG_RsWeaponName( cg.weaponSelect ), cg.weaponSelectTime );
	return qtrue;
}

qboolean ForcePower_Valid( int i );		// cg_draw.c
extern int forcePowerSorted[NUM_FORCE_POWERS];

qboolean CG_RsDrawForceSelect( void ) {
	rsSlot_t	slots[RS_MAXSLOTS];
	int			i, num = 0;

	if ( !RS_SelectOn() )
		return qfalse;
	if ( cg.snap->ps.stats[STAT_HEALTH] <= 0 )
		return qtrue;
	if ( cg.forceSelectTime + WEAPON_SELECT_TIME < cg.time ) {
		cg.forceSelect = cg.snap->ps.fd.forcePowerSelected;
		return qtrue;
	}
	if ( !cg.snap->ps.fd.forcePowersKnown || cg.forceSelect < 0 || cg.forceSelect >= NUM_FORCE_POWERS )
		return qtrue;

	for ( i = 0; i < NUM_FORCE_POWERS && num < RS_MAXSLOTS; i++ ) {
		const int power = forcePowerSorted[i];

		if ( !ForcePower_Valid( power ) )
			continue;
		slots[num].icon = RS_ICON_FORCE + power;
		slots[num].chosen = ( power == cg.forceSelect ) ? qtrue : qfalse;
		slots[num].dim = qfalse;
		slots[num].count = -1;
		num++;
	}
	RS_DrawSelect( slots, num, CG_RsForceName( cg.forceSelect ), cg.forceSelectTime );
	return qtrue;
}

qboolean CG_RsDrawInvenSelect( void ) {
	const int	have = cg.snap ? cg.snap->ps.stats[STAT_HOLDABLE_ITEMS] : 0;
	rsSlot_t	slots[RS_MAXSLOTS];
	int			i, num = 0;

	if ( !RS_SelectOn() )
		return qfalse;
	if ( cg.snap->ps.stats[STAT_HEALTH] <= 0 || cg.invenSelectTime + WEAPON_SELECT_TIME < cg.time || !cg.snap->ps.stats[STAT_HOLDABLE_ITEM] || !have )
		return qtrue;
	if ( cg.itemSelect == -1 )
		cg.itemSelect = bg_itemlist[cg.snap->ps.stats[STAT_HOLDABLE_ITEM]].giTag;

	for ( i = 0; i < HI_NUM_HOLDABLE && num < RS_MAXSLOTS; i++ ) {
		if ( !( have & ( 1 << i ) ) || !cgs.media.invenIcons[i] || !BG_IsItemSelectable( &cg.predictedPlayerState, i ) )
			continue;
		slots[num].icon = RS_ICON_ITEM + i;
		slots[num].chosen = ( i == cg.itemSelect ) ? qtrue : qfalse;
		slots[num].dim = qfalse;
		slots[num].count = -1;
		num++;
	}
	RS_DrawSelect( slots, num, CG_RsItemName( cg.itemSelect ), cg.invenSelectTime );
	return qtrue;
}

/*
===========================================================================
Mira de cada arma de fogo (1.2.0)

Em volta do ponto, só com a arma erguida. O tamanho é o de verdade: correndo,
ela abre até onde o tiro pode ir (rs_gunRunSpread). O arco de fora é a carga
do tiro que se segura (pistola, balestra, DEMP 2).
===========================================================================
*/

static const char *RS_ReticleImage( int weapon ) {
	switch ( weapon ) {
	case WP_BRYAR_PISTOL: case WP_BRYAR_OLD:	return "gfx/rs/reticle_pistol";
	case WP_DISRUPTOR:							return "gfx/rs/reticle_precise";
	case WP_BOWCASTER:							return "gfx/rs/reticle_bow";
	case WP_REPEATER:							return "gfx/rs/reticle_auto";
	case WP_DEMP2:								return "gfx/rs/reticle_ion";
	case WP_FLECHETTE:							return "gfx/rs/reticle_wide";
	case WP_ROCKET_LAUNCHER: case WP_CONCUSSION:	return "gfx/rs/reticle_heavy";
	default:									return "gfx/rs/reticle_rifle";
	}
}

static int RS_ChargeMs( const playerState_t *ps ) {
	switch ( ps->weapon ) {
	case WP_BRYAR_PISTOL: case WP_BRYAR_OLD: case WP_BOWCASTER:	return 1000;	// 5 cargas de 200 ms
	case WP_DEMP2:												return 2100;	// 3 cargas de 700 ms
	default:													return 0;
	}
}

#define RS_RETICLE_RADIUS	45.0f

void CG_RsDrawReticle( float cx, float cy ) {
	const playerState_t	*ps = &cg.predictedPlayerState;
	const float			aim = CG_RsGunAimFrac(), open = CG_RsGunOpenFrac();
	const float			spread = Com_Clamp( 0.0f, 30.0f, (float)rsParams.rs_gunRunSpread );
	float				radius, size, half;
	int					full;

	if ( !rs_aimReticle.integer || aim <= 0.0f || !( RS_GunRule( ps ) || CG_RsPistolView() ) || cg.refdef.fov_y <= 0.0f )
		return;
	RS_Screen();
	RSD_FromVirtual( &cx, &cy );
	half = 240.0f / tanf( DEG2RAD( cg.refdef.fov_y ) * 0.5f ) * ( cgs.glconfig.vidHeight / 480.0f ) / RSD_K();	// medidas por tangente
	radius = RS_RETICLE_RADIUS * RS_Scale() + open * half * tanf( DEG2RAD( spread ) );
	radius *= 1.0f + 0.5f * ( 1.0f - aim );	// chega fechando
	size = radius * 2.0f / 0.86f;			// a forma vai até 86% da imagem
	RSD_Pic( cx - size * 0.5f, cy - size * 0.5f, size, size, trap->R_RegisterShaderNoMip( RS_ReticleImage( CG_RsPistolView() ? WP_BRYAR_PISTOL : ps->weapon ) ),
		rsWhite, aim * ( 0.95f - 0.35f * open ) );

	full = RS_ChargeMs( ps );
	if ( full > 0 && ( ps->weaponstate == WEAPON_CHARGING || ps->weaponstate == WEAPON_CHARGING_ALT ) ) {
		const float	f = Com_Clamp( 0.0f, 1.0f, (float)( cg.time - ps->weaponChargeTime ) / full ), r = radius + 12.0f;

		RSD_Circle( cx, cy, r, 7.0f, rsdBlack, 0.4f );
		RSD_Circle( cx, cy, r, 2.5f, rsWhite, 0.28f );
		RSD_Arc( cx, cy, r, 0.0f, f * 2.0f * (float)M_PI, 4.5f, rsAmber, f >= 1.0f ? 0.8f + 0.2f * sinf( cg.time * 0.02f ) : 1.0f );
	}
}

/*
CG_RsDrawFullHUD

Os dois cantos de baixo. Vale também com as regras do Resolve desligadas no
servidor: a HUD do JKA não existe mais.
*/
qboolean CG_RsDrawFullHUD( centity_t *cent ) {
	qboolean life = qtrue, vehicle = qfalse;

	if ( !cg.snap || cg.predictedPlayerState.pm_type == PM_SPECTATOR )
		return qtrue;

	if ( cg.predictedPlayerState.m_iVehicleNum )
		life = CG_RsVehicleHUD( &vehicle );
	RS_Screen();
	// véu de leitura: escuro e suave atrás dos números, para lerem sobre neve e clarão de sabre
	if ( life ) {
		RS_Bottom( RSD_LEFT );
		RSD_Veil( 190.0f, 1040.0f, 620.0f, 210.0f, 0.72f );
		RS_DrawLeftCluster();
	}
	if ( !vehicle ) {
		RS_Bottom( RSD_RIGHT );
		RSD_Veil( 1790.0f, 1040.0f, 520.0f, 230.0f, 0.72f );
		RS_DrawRightCluster();
		RS_Bottom( RSD_MID );
		RSD_Veil( 960.0f, 1030.0f, 420.0f, 130.0f, 0.58f );
	}
	return qtrue;
}

/*
===========================================================================
4. Etiqueta, números flutuando e Postura dos outros. 5. As 10 guardas
===========================================================================
*/

// a etiqueta fica embaixo do anel, sem encostar nele quando a mira desce
static float RS_LabelY( void ) {
	const float y = rsHud.ringY + ( RS_RING_RADIUS + 50.0f ) * RS_Scale();

	return ( cg.time - rsHud.ringTime < 250 && y > 636.0f ) ? ( y < 820.0f ? y : 820.0f ) : 636.0f;
}

static float RS_LabelAlpha( void ) {
	const int life = rs_hudTextTime.integer > 0 ? rs_hudTextTime.integer : 600, age = cg.time - rsHud.label.startTime;

	if ( !rsHud.label.text[0] || age < 0 || age > life )
		return 0.0f;
	// some no último terço
	return age < life * 2 / 3 ? 1.0f : 1.0f - (float)( age - life * 2 / 3 ) / (float)( life / 3 + 1 );
}

// aparece no primeiro bloqueio e some rs_hudTimingHold segundos depois do último
static float RS_HistoryAlpha( void ) {
	const int hold = (int)( rs_hudTimingHold.value * 1000.0f ), age = cg.time - rsHud.historyTime;

	if ( !rs_hudTiming.integer || !rsHud.historyCount )
		return 0.0f;
	if ( hold <= 0 )
		return 1.0f;
	if ( age < 0 || age > hold )
		return 0.0f;
	return age > hold - 600 ? (float)( hold - age ) / 600.0f : 1.0f;
}

// o escuro atrás dos textos do centro, antes de tudo: não apaga o anel nem as guardas
static void RS_DrawPlates( void ) {
	const float	y = RS_LabelY(), label = RS_LabelAlpha(), history = RS_HistoryAlpha();

	RS_Around( 960.0f, y );
	if ( history > 0.0f )
		RSD_Plate( 960.0f, y + ( label > 0.0f ? 34.0f : 74.0f ), 340.0f, label > 0.0f ? 118.0f : 62.0f, 0.72f * history );
	else if ( label > 0.0f )
		RSD_Plate( 960.0f, y + ( rsHud.label.detail[0] ? 6.0f : -10.0f ), RSD_TextWidth( RSF_BOLD, 38.0f, 0.15f, 0, rsHud.label.text ) * 0.5f + 110.0f,
			rsHud.label.detail[0] ? 74.0f : 56.0f, 0.72f * label );
}

static void RS_DrawLabel( void ) {
	const float	y = RS_LabelY(), alpha = RS_LabelAlpha();

	if ( alpha <= 0.0f )
		return;
	RS_Around( 960.0f, y );
	RSD_Text( RSF_BOLD, 38.0f, 960.0f, y, RSD_MID, 0.15f, rsHud.label.color, alpha * ( rsHud.label.blink ? RS_Blink() : 1.0f ), RSD_SHADOW, rsHud.label.text );
	RSD_Text( RSF_TEXT, 18.0f, 960.0f, y + 28.0f, RSD_MID, 0.0f, rsWhite, 0.9f * alpha, RSD_SHADOW, rsHud.label.detail );
}

/*
O ponto da tela acima da cabeça de alguém, se EU o vejo: nada do que o Resolve escreve sobre
os outros passa por parede. maxDist 0 = qualquer distância. O evento de combate vai para o mapa
inteiro, então quem não está na foto do servidor (longe, em outra dimensão) também fica de fora.
*/
#define RS_HEAD_DIST	700.0f

static qboolean RS_OverHead( int num, float maxDist, float *x, float *y ) {
	const centity_t	*cent = &cg_entities[num];
	vec3_t			head;
	trace_t			tr;

	if ( !cent->currentValid || CG_RsUnseen( num ) )
		return qfalse;
	VectorCopy( cent->lerpOrigin, head );
	head[2] += 50.0f;
	if ( maxDist > 0.0f && Distance( head, cg.refdef.vieworg ) > maxDist )
		return qfalse;
	CG_Trace( &tr, cg.refdef.vieworg, NULL, NULL, head, cg.snap->ps.clientNum, CONTENTS_SOLID );
	return ( tr.fraction >= 1.0f && CG_WorldCoordToScreenCoordFloat( head, x, y ) ) ? qtrue : qfalse;
}

static void RS_DrawFloaters( void ) {
	int i;

	for ( i = 0; i < RS_MAX_FLOATERS; i++ ) {
		rsFloater_t	*f = &rsHud.floaters[i];
		const int	age = cg.time - f->startTime;
		float		x, y, alpha;

		if ( !f->text[0] || age < 0 || age > 900 )
			continue;
		// o "+N" é a resposta do meu próprio golpe ou tiro: vale de longe também; os avisos, não
		if ( !RS_OverHead( f->entityNum, f->text[0] == '+' ? 0.0f : RS_HEAD_DIST, &x, &y ) )
			continue;
		RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
		RSD_FromVirtual( &x, &y );
		RS_Around( x, y );
		alpha = age < 600 ? 1.0f : 1.0f - (float)( age - 600 ) / 300.0f;
		if ( f->text[0] == '+' )	// ao lado da barra dele, subindo devagar
			RSD_Text( RSF_BOLD, 34.0f, x + 74.0f, y + 12.0f - age * 0.03f, RSD_LEFT, 0.0f, f->color, alpha, RSD_SHADOW, f->text );
		else
			RSD_Text( RSF_BOLD, 24.0f, x, y - 44.0f - age * 0.02f, RSD_MID, 0.12f, f->color, alpha, RSD_SHADOW, f->text );
	}
}

// uma guarda: 36 x 15, inclinada
static void RS_DrawGuardMark( float x, float y, int kind, float alpha ) {
	const float w = 36.0f, h = 15.0f, s = 10.0f;

	if ( kind == RS_EV_NONE ) {
		RSD_Para( x, y, w, h, s, rsdInk, 0.35f * alpha );
		RSD_ParaLine( x, y, w, h, s, 1.0f, rsWhite, 0.34f * alpha );
		return;
	}
	RSD_Para( x - 1.5f, y - 1.5f, w + 3.0f, h + 3.0f, s + 1.0f, rsdBlack, 0.55f * alpha );
	switch ( kind ) {
	case RS_EV_PERFECT:
		RSD_Para( x, y, w, h, s, rsWhite, alpha );
		break;
	case RS_EV_NORMAL:
		RSD_Para( x, y, w, h, s, rsCyan, 0.22f * alpha );
		RSD_Para( x, y + h * 0.5f, w - s * 0.5f, h * 0.5f, s * 0.5f, rsCyan, alpha );
		RSD_ParaLine( x, y, w, h, s, 1.4f, rsCyan, 0.9f * alpha );
		break;
	default:
		RSD_ParaLine( x, y, w, h, s, 1.6f, rs_hudColorblind.integer ? rsOrange : rsRed, alpha );
		RSD_Line( x + s + 3.0f, y + h - 3.0f, x + w - s - 3.0f, y + 3.0f, 2.0f, rs_hudColorblind.integer ? rsOrange : rsRed, alpha );
		break;
	}
}

static void RS_DrawHistory( void ) {
	const float	pitch = 41.0f, total = 10.0f * 36.0f + 9.0f * 5.0f, x = 960.0f - total * 0.5f;
	const float	alpha = RS_HistoryAlpha();
	int			i, streak = 0, sum = 0, n = 0;
	char		note[96];
	float		y;

	if ( alpha <= 0.0f )
		return;
	y = RS_LabelY() + 54.0f * RS_Scale();
	RS_Around( 960.0f, y );
	for ( i = 0; i < RS_HISTORY_SIZE; i++ )
		RS_DrawGuardMark( x + i * pitch, y, i < rsHud.historyCount ? rsHud.history[i].kind : RS_EV_NONE, alpha );
	for ( i = 0; i < rsHud.historyCount; i++ ) {
		if ( rsHud.history[i].guardMs >= 0 ) {
			sum += rsHud.history[i].guardMs;
			n++;
		}
	}
	for ( i = rsHud.historyCount - 1; i >= 0 && rsHud.history[i].kind == RS_EV_PERFECT; i-- )
		streak++;
	i = rsHud.historyCount - 1;
	RSD_Dia( x + i * pitch + 17.0f, y + 25.0f, 4.0f, 4.0f, rsWhite, alpha );
	note[0] = 0;
	if ( streak >= 2 )
		Com_sprintf( note, sizeof( note ), RS_L( "%d perfeitos seguidos", "%d perfects in a row" ), streak );
	else if ( rsHud.history[i].guardMs >= 0 )
		Com_sprintf( note, sizeof( note ), RS_L( "última: %d ms", "last: %d ms" ), rsHud.history[i].guardMs );
	if ( n > 1 )
		Q_strcat( note, sizeof( note ), va( RS_L( "%smédia %d ms", "%saverage %d ms" ), note[0] ? "  ·  " : "", sum / n ) );
	RSD_Text( RSF_TEXT, 16.0f, 960.0f, y + 51.0f, RSD_MID, 0.0f, rsWhite, 0.85f * alpha, RSD_SHADOW, note );
}

/*
Postura sobre a cabeça dos outros (rs_hudEnemy)

O servidor manda a postura de cada jogador e NPC em 7 bits do entityState
(RS_PackPosture). Só aparece com ela acima de 0 ou quebrada, e com a cabeça à
vista e perto (RS_OverHead).
*/
static void RS_DrawEnemyBars( void ) {
	const int	me = cg.snap->ps.clientNum;
	const float	zone = RS_KnockFrac();
	int			i, s;

	for ( i = 0; i < cg.snap->numEntities; i++ ) {
		const entityState_t	*es = &cg.snap->entities[i];
		centity_t			*cent;
		float				x, y, frac, alpha;
		qboolean			broken;
		const float			*col;

		if ( ( es->eType != ET_PLAYER && es->eType != ET_NPC ) || es->number == me || ( es->eFlags & EF_DEAD ) )
			continue;
		cent = &cg_entities[es->number];
		broken = cent->currentState.userInt1 ? qtrue : qfalse;
		frac = broken ? 1.0f : RS_UnpackPosture( &cent->currentState );
		if ( frac <= 0.0f )
			continue;
		if ( !RS_OverHead( es->number, RS_HEAD_DIST, &x, &y ) )
			continue;

		RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
		RSD_FromVirtual( &x, &y );
		RS_Around( x, y );
		x = floorf( x );
		col = RS_PostureColor( frac, broken );
		alpha = broken ? RS_Blink() : 1.0f;
		if ( es->eType == ET_PLAYER && es->number < MAX_CLIENTS && cgs.clientinfo[es->number].infoValid )
			RSD_Text( RSF_TEXTB, 17.0f, x, y - 14.0f, RSD_MID, 0.0f, rsWhite, 1.0f, RSD_SHADOW | RSD_STRIP, cgs.clientinfo[es->number].name );
		for ( s = -1; s <= 1; s += 2 ) {
			RS_Wing( x, y, 5.0f, 48.0f, 6.0f, s, 0.0f, 1.0f, rsdInk, 0.8f );
			RS_Wing( x, y, 5.0f, 48.0f, 6.0f, s, 0.0f, frac, col, alpha );
			if ( zone > 0.0f ) {
				const float kx = x + s * ( 5.0f + 42.0f * zone );
				RSD_Line( kx, y - 3.0f, kx + s * 6.0f, y + 9.0f, 1.8f, rsRed, 1.0f );
			}
		}
		RSD_Dia( x, y + 3.0f, 7.5f, 10.5f, rsdInk, 0.8f );
		RSD_Dia( x, y + 3.0f, 6.0f, 9.0f, broken ? rsRed : col, 1.0f );
		if ( broken )
			RSD_Text( RSF_BOLD, 18.0f, x, y + 32.0f, RSD_MID, 0.12f, rsRed, 1.0f, RSD_SHADOW, RS_L( "QUEBRADA", "BROKEN" ) );
	}
}

/*
===========================================================================
6. Clarão (chamado logo depois das tintas de tela)
===========================================================================
*/

void CG_RsDrawFlash( void ) {
	const int		age = cg.time - rsHud.flashTime;
	const qboolean	onCross = ( rs_hudFlash.integer == 2 ) ? qtrue : qfalse;	// 1.1.1: na mira
	const int		life = onCross ? ( rsHud.flashKind == 2 ? 400 : 280 ) : ( rsHud.flashKind == 2 ? 420 : 240 );
	float			a;

	if ( !rsParams.rs_enable || !rs_hudFlash.integer || !rsHud.flashKind || age < 0 || age > life )
		return;
	RS_Screen();
	a = 1.0f - (float)age / (float)life;
	if ( onCross ) {
		CG_RsCrosshairFlash( 1.0f - a, rsHud.flashKind == 2 ? rsRed : rsCyan );
		return;
	}
	a *= a;
	if ( rsHud.flashKind == 2 )
		RSD_Full( rsdImg.edge, rsRed, 0.85f * a );
	else {
		RSD_Full( rsdImg.edge, rsCyan, 0.62f * a );
		// o fio da borda, quase branco
		trap->R_SetColor( va4( rsWhite, 0.55f * a ) );
		trap->R_DrawStretchPic( 0, 0, 640, 480, 0.022f, 0.039f, 0.978f, 0.961f, rsdImg.edge );
		trap->R_SetColor( NULL );
	}
}

/*
1.3.0: braço jogado para trás por um perfeito. A pose dura rs_pbOpenTime em
qualquer estilo. Nas animações BOTH_V* os primeiros quadros são os mais abertos
e o resto é a volta: esticar tudo por igual fazia a pessoa parecer pronta bem
antes da hora. O começo segura a pose aberta, e a volta sai um pouco mais
lenta que a normal e termina junto com o tempo.
*/
static qboolean RS_IsOpenAnim( int anim ) {
	return ( ( anim >= BOTH_V1_BR_S1 && anim <= BOTH_V1_B__S1 )
		|| ( anim >= BOTH_V6_BR_S6 && anim <= BOTH_V6_B__S6 )
		|| ( anim >= BOTH_V7_BR_S7 && anim <= BOTH_V7_B__S7 ) ) ? qtrue : qfalse;
}

#define RS_OPEN_HOLD	0.15f	// parte da animação que fica na pose aberta (em V1_BL e V6_BR ela já fecha no 3º quadro)

// Velocidade das duas partes. Devolve quanto dura a primeira, em ms (0 = não mexe).
static int RS_OpenAnimPlan( const animation_t *animData, float *hold, float *back ) {
	float	length = animData->numFrames * fabsf( (float)animData->frameLerp );
	float	total = rsParams.rs_pbOpenTime * 0.97f;
	float	backMs;

	if ( rsParams.rs_pbOpenTime <= 0 || length <= 0.0f )
		return 0;
	backMs = length * ( 1.0f - RS_OPEN_HOLD ) * 1.2f;
	if ( backMs < 300.0f )
		backMs = 300.0f;
	if ( backMs > total * 0.55f )
		backMs = total * 0.55f;
	*back = length * ( 1.0f - RS_OPEN_HOLD ) / backMs;
	*hold = length * RS_OPEN_HOLD / ( total - backMs );
	return (int)( total - backMs );
}

// Chamado a cada quadro com a animação do tronco (ou das pernas) em andamento.
void CG_RsOpenAnimFrame( centity_t *cent, lerpFrame_t *lf, int anim, qboolean torsoOnly ) {
	const char	*bone = torsoOnly ? "lower_lumbar" : "model_root";
	animation_t	*a = lf->animation;
	float		hold, back, frame = 0.0f, mult;
	int			ms;

	if ( !lf->rsOpenTime || !a || !cent->ghoul2 || !rsParams.rs_enable )
		return;
	if ( !RS_IsOpenAnim( anim ) || a->frameLerp <= 0 || cent->noLumbar || ( ms = RS_OpenAnimPlan( a, &hold, &back ) ) <= 0 ) {
		lf->rsOpenTime = 0;
		return;
	}
	if ( cg.time - lf->rsOpenTime < ms )
		return;
	lf->rsOpenTime = 0;		// a volta: do quadro em que está, mais depressa
	mult = torsoOnly ? lf->animationTorsoSpeed : lf->animationSpeed;
	trap->G2API_GetBoneFrame( cent->ghoul2, bone, cg.time, &frame, NULL, 0 );
	if ( frame < a->firstFrame || frame > a->firstFrame + a->numFrames )
		frame = a->firstFrame + a->numFrames * RS_OPEN_HOLD;
	trap->G2API_SetBoneAnim( cent->ghoul2, 0, bone, a->firstFrame, a->firstFrame + a->numFrames, BONE_ANIM_OVERRIDE_FREEZE,
		50.0f / a->frameLerp * back * mult, cg.time, frame, 0 );
	if ( torsoOnly )
		trap->G2API_SetBoneAnim( cent->ghoul2, 0, "Motion", a->firstFrame, a->firstFrame + a->numFrames, BONE_ANIM_OVERRIDE_FREEZE,
			50.0f / a->frameLerp * back * mult, cg.time, frame, 0 );
}

/*
===========================================================================
Postura quebrada: a animação do sabre jogado para cima dura a quebra toda.
===========================================================================
*/

float CG_RsBreakAnimSpeed( centity_t *cent, int anim, animation_t *animData ) {
	float lengthMs, target;

	if ( !rsParams.rs_enable || !cent || !animData )
		return 1.0f;
	if ( RS_IsOpenAnim( anim ) ) {
		float hold, back;
		return RS_OpenAnimPlan( animData, &hold, &back ) ? hold : 1.0f;
	}
	if ( !cent->currentState.userInt1 )
		return 1.0f;
	if ( anim != RS_BREAK_ANIM || rsParams.rs_breakMode == RS_BREAK_KNOCKDOWN )
		return 1.0f;

	lengthMs = animData->numFrames * fabsf( (float)animData->frameLerp );
	target = rsParams.rs_breakTime * 0.9f;
	if ( lengthMs <= 0.0f || target <= lengthMs )
		return 1.0f;
	if ( lengthMs / target < 0.1f )
		return 0.1f;
	return lengthMs / target;
}

/*
===========================================================================
Entrada: chamado em CG_Draw2D, com o jogador vivo e sem placar aberto
===========================================================================
*/

void CG_RsDrawHUD( void ) {
	const playerState_t	*ps = &cg.predictedPlayerState;
	float				rx, ry;
	qboolean			inside = qfalse;

	if ( !rsParams.rs_enable || !cg.snap )
		return;

	RS_Screen();
	RS_TrackPosture( ps );
	RS_TrackHealth( cg.snap->ps.stats[STAT_HEALTH] );
	RS_RingPlace( &rx, &ry );
	RS_DrawPlates();
	if ( ps->m_iVehicleNum ) {	// dentro da nave ou do AT-ST não há guarda
		const Vehicle_t *v = cg_entities[ps->m_iVehicleNum].m_pVehicle;
		inside = ( v && v->m_pVehicleInfo && ( v->m_pVehicleInfo->type == VH_FIGHTER || v->m_pVehicleInfo->type == VH_WALKER ) ) ? qtrue : qfalse;
	}
	if ( !inside ) {
		RS_DrawRing( ps, rx, ry );
		RS_DrawCounterRing( rx, ry );
	}
	if ( rs_hudPosture.integer && rs_hudStyle.integer != 1 && !ps->m_iVehicleNum && !ps->zoomMode )	// num veículo, o lugar é da velocidade
		RS_DrawPostureCenter( ps );
	if ( rs_hudEnemy.integer )
		RS_DrawEnemyBars();
	RS_DrawHistory();
	RS_DrawLabel();
	RS_DrawFloaters();
	rsHud.lastDrawTime = cg.time;
}

// Limpa a HUD ao (re)conectar ou trocar de mapa.
void CG_RsResetHUD( void ) {
	sfxHandle_t sounds[RS_EV_NUM];
	qboolean loaded = rsHud.mediaLoaded;

	memcpy( sounds, rsHud.sounds, sizeof( sounds ) );
	memset( &rsHud, 0, sizeof( rsHud ) );
	memcpy( rsHud.sounds, sounds, sizeof( sounds ) );
	rsHud.mediaLoaded = loaded;
	rsHud.lastActive = -100000;
	rsHud.riseTime = rsHud.breakEnd = -100000;
	CG_RsVehicleReset();
}
