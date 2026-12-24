/*
===========================================================================
RESOLVE 1.2.0 — relógio do Photo mode: pausa de verdade

O cl_freezeDemo sozinho não pausa a demo. Ele segura a imagem, mas o relógio
do motor (cls.realtime) continua correndo: ao soltar, a demo salta para onde
estaria se nunca tivesse parado. Aqui o relógio também para.

Em demo, a cada quadro este módulo diz ao motor quantos milissegundos o
próximo quadro vale (fixedtime, com timescale 0):
  - parado: cl_freezeDemo 1 e +1, -1, +1, -1... (0 significaria "use o tempo
    de verdade"), então o relógio não sai do lugar;
  - andando: o tempo de verdade vezes a velocidade escolhida;
  - um passo: exatamente os milissegundos pedidos.
O que o relógio andou com a cena parada fica anotado (debt) e é descontado
quando ela volta a andar. A demo continua do mesmo instante em que parou.

Gravando com o "video" do motor, quem manda no tempo é o próprio motor:
1000 / (cl_aviFrameRate * timescale) por quadro. A velocidade vira timescale.

No próprio jogo contra bots, a pausa é a do motor (cl_paused), que já para o
servidor local; o fixedtime dá a velocidade e o passo.

O EternalJK (e o cliente do Jedi Offreedom, feito dele) não tem o
cl_freezeDemo. Lá, demo com cl_paused 1 já é uma pausa de verdade: o motor
desconta sozinho o tempo parado.

A cena pode estar atrás do motor (back): foi o jogador que voltou no tempo
(cg_resolve_rewind.c). Enquanto back > 0 o motor fica parado e andar gasta o
back; quando ele acaba, é o motor que volta a andar.

São só cvars que o motor já tem. Se o jogo fechar no meio, CG_RsClockInit
põe tudo no lugar no próximo mapa.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

#define RS_CLK_MAXSTEP	150		// ms de cena num quadro só, no máximo (um engasgo não vira salto)

static struct {
	rsClock_t	mode;
	qboolean	ejk;			// EternalJK: cl_paused para a demo, sem dívida
	qboolean	playing;
	float		rate;
	float		frac;			// sobra de milissegundo entre quadros
	int			lastReal;

	int			step;			// passo pedido, em ms de cena
	int			stepEnd;		// contra bots: hora em que o passo termina
	int			stepTries;

	int			debt;			// demo: quanto o relógio do motor andou com a cena parada
	int			held;			// demo: o que o último quadro parado somou
	int			back;			// demo: quanto a cena mostrada está atrás do motor

	float		recFps;			// > 0: gravando
	qboolean	recLive;		// a cena anda na gravação
	float		recFrac, recHeld;
	int			recClose;		// quadros até o motor fechar o AVI
} clk;

static void RsSetInt( const char *name, int v ) {
	trap->Cvar_Set( name, va( "%i", v ) );
}

static void RsFreeze( qboolean on ) {
	RsSetInt( clk.ejk ? "cl_paused" : "cl_freezeDemo", on );
}

static void RsHold( void ) {
	RsFreeze( qtrue );
	if ( clk.ejk ) {
		clk.held = clk.debt = 0;
		trap->Cvar_Set( "timescale", "1" );
		trap->Cvar_Set( "fixedtime", "0" );
		return;
	}
	// debt 0 -> +1, senão devolve: o relógio fica no lugar e o fixedtime nunca é 0
	clk.held = clk.debt ? -clk.debt : 1;
	trap->Cvar_Set( "timescale", "0" );
	RsSetInt( "fixedtime", clk.held );
}

static qboolean RsAdvance( int ms ) {
	if ( ms == clk.debt )	// daria fixedtime 0; no próximo quadro a dívida é outra
		return qfalse;
	RsFreeze( qfalse );
	trap->Cvar_Set( "timescale", clk.ejk ? "1" : "0" );	// no EternalJK, timescale 0 também para a demo
	RsSetInt( "fixedtime", ms - clk.debt );
	clk.debt = clk.held = 0;
	return qtrue;
}

// anda primeiro pelo que já passou; devolve quanto sobra para o motor andar
static int RsSpendBack( int ms ) {
	if ( ms <= clk.back ) {
		clk.back -= ms;
		return 0;
	}
	ms -= clk.back;
	clk.back = 0;
	return ms;
}

int CG_RsClockBack( void ) {
	return clk.back;
}

// quantos ms de cena o próximo quadro vale, pelo tempo de verdade
static int RsPlayMs( void ) {
	const int	now = trap->Milliseconds();
	int			real = now - clk.lastReal, ms;
	float		want;

	clk.lastReal = now;
	if ( real < 0 ) real = 0;
	if ( real > RS_CLK_MAXSTEP ) real = RS_CLK_MAXSTEP;
	want = real * clk.rate + clk.frac;
	ms = (int)want;
	clk.frac = want - ms;
	return ms > 4 * RS_CLK_MAXSTEP ? 4 * RS_CLK_MAXSTEP : ms;
}

void CG_RsClockBegin( rsClock_t mode ) {
	if ( mode == RS_CLOCK_DEMO && clk.mode == RS_CLOCK_CATCHUP ) {	// reabriu ainda no passado: segue de onde está
		clk.mode = mode;
		clk.playing = qfalse;
		return;
	}
	memset( &clk, 0, sizeof( clk ) );
	clk.mode = mode;
	clk.rate = 1.0f;
	clk.lastReal = trap->Milliseconds();
	{
		char buf[16];
		trap->Cvar_VariableStringBuffer( "com_renderfps", buf, sizeof( buf ) );	// só o EternalJK tem
		clk.ejk = buf[0] ? qtrue : qfalse;
	}
	if ( mode == RS_CLOCK_DEMO )
		RsHold();
	else if ( mode == RS_CLOCK_LOCAL )
		trap->Cvar_Set( "cl_paused", "1" );
	if ( mode != RS_CLOCK_OFF )
		trap->Cvar_Set( "rs_photoClock", "1" );
}

// solta o tempo: a cena continua do instante em que está
void CG_RsClockEnd( void ) {
	if ( clk.mode == RS_CLOCK_DEMO && clk.back > 0 ) {	// saiu no passado: a cena segue sozinha até alcançar o motor
		clk.mode = RS_CLOCK_CATCHUP;
		clk.rate = 1.0f;
		clk.frac = 0.0f;
		clk.step = 0;
		clk.lastReal = trap->Milliseconds();
		return;
	}
	if ( clk.mode == RS_CLOCK_DEMO || clk.mode == RS_CLOCK_CATCHUP ) {
		RsFreeze( qfalse );
		trap->Cvar_Set( "timescale", "1" );
		// um único quadro desconta a dívida; o CG_RsClockFrame do próximo devolve o fixedtime a 0
		RsSetInt( "fixedtime", clk.debt ? -clk.debt : 0 );
		clk.mode = RS_CLOCK_LEAVING;
		return;
	}
	if ( clk.mode == RS_CLOCK_LOCAL ) {
		trap->Cvar_Set( "cl_paused", "0" );
		trap->Cvar_Set( "fixedtime", "0" );
		trap->Cvar_Set( "rs_photoClock", "0" );
		clk.mode = RS_CLOCK_OFF;
	}
}

// começo de mapa e saída do cgame: nada nosso pode ficar para trás
void CG_RsClockInit( void ) {
	char buf[8];

	trap->Cvar_VariableStringBuffer( "rs_photoClock", buf, sizeof( buf ) );
	if ( atoi( buf ) ) {
		trap->Cvar_Set( "cl_freezeDemo", "0" );
		trap->Cvar_Set( "cl_paused", "0" );
		trap->Cvar_Set( "timescale", "1" );
		trap->Cvar_Set( "fixedtime", "0" );
		trap->Cvar_Set( "rs_photoClock", "0" );
	}
	memset( &clk, 0, sizeof( clk ) );
}

void CG_RsClockPlay( qboolean on ) {
	clk.playing = on;
	clk.frac = 0.0f;
	clk.lastReal = trap->Milliseconds();
	if ( clk.mode == RS_CLOCK_LOCAL ) {
		clk.stepEnd = clk.step = 0;
		RsSetInt( "cl_paused", !on );
	}
}

qboolean CG_RsClockPlaying( void ) {
	return clk.playing;
}

void CG_RsClockRate( float rate ) {
	clk.rate = rate;
	clk.frac = 0.0f;
}

// anda ms de cena e para. Negativo volta (demo; quem chama confere até onde dá)
void CG_RsClockStep( int ms ) {
	if ( clk.recFps > 0.0f || clk.recClose || !ms || ( ms < 0 && clk.mode != RS_CLOCK_DEMO ) )
		return;
	clk.playing = qfalse;
	clk.step = ms;
}

// um passo pedido ainda não apareceu na tela
qboolean CG_RsClockBusy( void ) {
	return ( clk.step || clk.stepEnd || clk.recClose ) ? qtrue : qfalse;
}

/*
Gravando do passado, a cena alcançou o motor. No OpenJK o relógio dele correu
durante a gravação e só pode ser acertado com o AVI fechado: o gravador fecha o
trecho e abre outro.
*/
qboolean CG_RsClockNeedSplit( void ) {
	return ( clk.recFps > 0.0f && clk.recLive && !clk.back && clk.debt > 1 ) ? qtrue : qfalse;
}

// fps > 0: os próximos quadros são gravados; live = a cena anda. fps 0: terminou, a cena para aqui.
void CG_RsClockRecord( float fps, qboolean live ) {
	if ( fps > 0.0f ) {
		clk.recFps = fps;
		clk.recLive = live;
		clk.recFrac = clk.recHeld = 0.0f;
		if ( clk.mode == RS_CLOCK_LOCAL && live )
			trap->Cvar_Set( "cl_paused", "0" );
		return;
	}
	if ( clk.recFps <= 0.0f )
		return;
	clk.playing = qfalse;
	if ( clk.mode == RS_CLOCK_DEMO ) {
		// O "stopvideo" só roda no começo do próximo quadro. Até lá o timescale não pode ser 0:
		// o motor divide por ele enquanto o AVI está aberto.
		RsFreeze( qtrue );
		trap->Cvar_Set( "fixedtime", "1" );
		clk.held = !clk.ejk;
		clk.recClose = 2;
	} else if ( clk.mode == RS_CLOCK_LOCAL ) {
		trap->Cvar_Set( "cl_paused", "1" );
		trap->Cvar_Set( "fixedtime", "0" );
	}
	clk.recFps = 0.0f;
}

static void RsDemoFrame( void ) {
	clk.debt += clk.held;
	clk.held = 0;

	if ( clk.recFps > 0.0f ) {
		const float		per = 1000.0f / clk.recFps * clk.rate;
		const qboolean	hold = ( !clk.recLive || clk.back > 0 || clk.debt > 1 ) ? qtrue : qfalse;	// o motor não anda: cena parada, ou no passado

		if ( clk.recLive && clk.back > 0 ) {
			int ms;
			clk.recFrac += per;
			ms = (int)clk.recFrac;
			clk.recFrac -= ms;
			RsSpendBack( ms );
		}
		RsFreeze( hold );
		trap->Cvar_Set( "timescale", va( "%f", 1.0f / clk.rate ) );
		trap->Cvar_Set( "fixedtime", "0" );
		if ( !hold )
			clk.debt = 0;	// no máximo 1 ms
		else if ( !clk.ejk ) {	// o motor soma o quadro do vídeo mesmo com a cena parada; arredonda para cima, que não faz mal
			clk.recHeld += per;
			clk.held = (int)ceilf( clk.recHeld );
			clk.recHeld -= clk.held;
		}
		return;
	}
	if ( clk.recClose ) {
		clk.held = !clk.ejk;
		if ( --clk.recClose == 0 )
			RsHold();
		return;
	}
	if ( clk.step < 0 ) {
		clk.back -= clk.step;
		clk.step = 0;
	}
	if ( clk.step )
		clk.step = RsSpendBack( clk.step );
	if ( clk.step ) {
		if ( RsAdvance( clk.step ) )
			clk.step = 0;
		else
			RsHold();
		return;
	}
	if ( clk.playing || clk.mode == RS_CLOCK_CATCHUP ) {
		const int ms = RsSpendBack( RsPlayMs() );

		if ( ms > 0 && RsAdvance( ms ) )
			return;
		clk.frac += ms;
	}
	RsHold();
}

static void RsLocalFrame( void ) {
	if ( clk.recFps > 0.0f ) {
		int ms;

		if ( !clk.recLive )
			return;
		clk.recFrac += 1000.0f / clk.recFps * clk.rate;
		ms = (int)clk.recFrac;
		if ( ms < 1 ) ms = 1;
		clk.recFrac -= ms;
		RsSetInt( "fixedtime", ms );
		return;
	}
	if ( clk.step ) {
		clk.stepEnd = cg.time + clk.step;
		clk.stepTries = 0;
		clk.step = 0;
		trap->Cvar_Set( "cl_paused", "0" );
	}
	if ( clk.stepEnd ) {
		const int left = clk.stepEnd - cg.time;

		if ( left > 0 && left < 5000 && ++clk.stepTries < 60 ) {
			RsSetInt( "fixedtime", left > 16 ? 16 : left );
			return;
		}
		clk.stepEnd = 0;
		trap->Cvar_Set( "cl_paused", "1" );
		trap->Cvar_Set( "fixedtime", "0" );
		return;
	}
	if ( clk.playing && clk.rate != 1.0f ) {
		const int ms = RsPlayMs();

		RsSetInt( "fixedtime", ms > 0 ? ms : 1 );
		if ( ms <= 0 )
			clk.frac -= 1 - ms;
	} else {
		trap->Cvar_Set( "fixedtime", "0" );
	}
}

// uma vez por quadro, com o Photo mode aberto ou não
void CG_RsClockFrame( void ) {
	switch ( clk.mode ) {
	case RS_CLOCK_DEMO:		RsDemoFrame(); break;
	case RS_CLOCK_CATCHUP:
		if ( clk.back > 0 )
			RsDemoFrame();
		else
			CG_RsClockEnd();
		break;
	case RS_CLOCK_LOCAL:	RsLocalFrame(); break;
	case RS_CLOCK_LEAVING:
		trap->Cvar_Set( "fixedtime", "0" );
		trap->Cvar_Set( "rs_photoClock", "0" );
		clk.mode = RS_CLOCK_OFF;
		break;
	default: break;
	}
}
