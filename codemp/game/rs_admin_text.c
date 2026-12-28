/*
===========================================================================
RESOLVE 1.3.4 — monta os textos da administração (game e cgame)

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "qcommon/q_shared.h"
#include "rs_public.h"

typedef struct rsAdmText_s {
	const char *code, *pt, *en;
} rsAdmText_t;

static const rsAdmText_t rsAdmText[] = {
	#define RS_ADM( code, pt, en ) { code, pt, en },
		#include "rs_admin_text.h"
	#undef RS_ADM
};

// 90 -> "1 min 30 s"; 0 = sem prazo
const char *RS_AdmDuration( int sec, qboolean pt ) {
	static char	buf[2][48];
	static int	n;
	char		*b = buf[n ^= 1];

	if ( sec <= 0 )
		return pt ? "sem prazo" : "with no end date";
	if ( sec < 60 )
		Com_sprintf( b, sizeof( buf[0] ), "%d s", sec );
	else if ( sec < 3600 ) {
		if ( sec % 60 )
			Com_sprintf( b, sizeof( buf[0] ), "%d min %d s", sec / 60, sec % 60 );
		else
			Com_sprintf( b, sizeof( buf[0] ), "%d min", sec / 60 );
	}
	else if ( sec < 86400 ) {
		if ( sec / 60 % 60 )
			Com_sprintf( b, sizeof( buf[0] ), "%d h %d min", sec / 3600, sec / 60 % 60 );
		else
			Com_sprintf( b, sizeof( buf[0] ), "%d h", sec / 3600 );
	}
	else {
		const int days = sec / 86400;

		Com_sprintf( b, sizeof( buf[0] ), "%d %s", days, days == 1 ? ( pt ? "dia" : "day" ) : ( pt ? "dias" : "days" ) );
	}
	return b;
}

const char *RS_AdmLevel( int level, qboolean pt ) {
	switch ( level ) {
	case RS_LV_MOD:		return pt ? "moderador" : "moderator";
	case RS_LV_ADMIN:	return "admin";
	case RS_LV_OWNER:
	case RS_LV_HOST:	return pt ? "dono" : "owner";
	default:			return pt ? "jogador" : "player";
	}
}

/*
Monta o texto "code" com os argumentos. qfalse se o código não existe (servidor
de outra versão). O texto sai em UTF-8, menos o que veio nos argumentos.
*/
qboolean RS_AdmFormat( const char *code, qboolean pt, int argc, const char *const *argv, char *out, int size ) {
	const char	*s = NULL;
	int			i, n = 0;
	qboolean	inside = qfalse;

	out[0] = 0;
	for ( i = 0; i < (int)ARRAY_LEN( rsAdmText ); i++ ) {
		if ( !strcmp( rsAdmText[i].code, code ) ) {
			s = pt ? rsAdmText[i].pt : rsAdmText[i].en;
			break;
		}
	}
	if ( !s )
		return qfalse;
	for ( ; *s && n < size - 1; s++ ) {
		if ( *s == '{' && s[1] >= '1' && s[1] <= '4' ) {
			const int a = s[1] - '1';

			if ( a >= argc || !argv[a][0] ) {	// não veio: pula o trecho
				while ( *s && *s != '}' )
					s++;
				if ( !*s )
					break;
				continue;
			}
			inside = qtrue;
			s += ( s[2] == ' ' ) ? 2 : 1;
			continue;
		}
		if ( *s == '}' && inside ) {
			inside = qfalse;
			continue;
		}
		if ( *s == '%' && s[1] ) {
			const char	kind = ( s[1] == 'd' || s[1] == 'l' ) ? s[1] : 0;
			const int	a = s[kind ? 2 : 1] - '1';
			const char	*v = ( a >= 0 && a < argc ) ? argv[a] : "";

			if ( a >= 0 && a < 4 ) {
				if ( kind == 'd' )
					v = RS_AdmDuration( atoi( v ), pt );
				else if ( kind == 'l' )
					v = RS_AdmLevel( atoi( v ), pt );
				while ( *v && n < size - 1 )
					out[n++] = *v++;
				s += kind ? 2 : 1;
				continue;
			}
		}
		out[n++] = *s;
	}
	out[n] = 0;
	return qtrue;
}
