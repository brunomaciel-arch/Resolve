/*
RESOLVE 1.3.3: resolve.cfg — as opções do Resolve num arquivo só.

O motor lê e grava o arquivo dele (openjk.cfg ou eternaljk.cfg), antes de qualquer módulo do mod
existir, e nisso não se mexe. Quem junta os dois é o Resolve.exe:

  ao abrir:  resolve.cfg  ->  arquivo do motor   (RS_CfgToEngine)
  ao fechar: arquivo do motor  ->  resolve.cfg   (RS_CfgFromEngine)

Vale sempre o que mudou por último, pela data dos arquivos (resolve_launcher.c). Aqui é só texto
entrando e saindo, para dar para testar fora do Windows (tests/resolve/rs_cfg_test.c).

Regras:
- Teclas: se o resolve.cfg tem alguma, são as dele todas; se não tem nenhuma, ficam as do motor.
- Opções do Resolve (rs_*, ui_rs*): só as do resolve.cfg. O mod não salva o que está no padrão, então
  a que não está lá é porque voltou ao padrão.
- As outras: vale a do resolve.cfg; a que só o motor tem fica.
- Algumas são de cada motor (rsOwn) e as senhas nunca vão para o resolve.cfg, que as pessoas
  mandam umas para as outras.
*/
#ifndef RESOLVE_CFG_H
#define RESOLVE_CFG_H

#include <stdlib.h>
#include <string.h>

typedef struct { char *s; size_t len, max; int bad; } rsText_t;
typedef struct { const char *s; int len; int kind; const char *name; int nameLen; } rsLine_t;
enum { RSL_OTHER, RSL_BIND, RSL_MOD, RSL_VIDEO, RSL_SOUND, RSL_GAME, RSL_NUM };

/* mesmo nome, mas outro valor de fábrica ou outro sentido em cada motor */
static const char *rsOwn[] = {
	"cl_renderer", "cl_ratioFix", "con_ratioFix", "cl_allowDownload", "cl_cdkey", "com_ansiColor", "com_renderfps",
	"r_DynamicGlowWidth", "r_DynamicGlowHeight", "r_gammaShaders", "r_centerWindow", "vid_xpos", "vid_ypos",
	"sv_snapsMin", "sv_snapsMax", "sv_snapsPolicy", "sv_clientRate", "sv_lanForceRate", "sv_filterCommands",
	"sv_legacyFixes", NULL
};

static int RS_Low( int c ) { return ( c >= 'A' && c <= 'Z' ) ? c + 32 : c; }

static int RS_Starts( const char *s, int len, const char *word ) {
	int i;
	for ( i = 0; word[i]; i++ )
		if ( i >= len || RS_Low( (unsigned char)s[i] ) != RS_Low( (unsigned char)word[i] ) )
			return 0;
	return 1;
}

static int RS_SameName( const char *a, int alen, const char *b, int blen ) {
	int i;
	if ( alen != blen )
		return 0;
	for ( i = 0; i < alen; i++ )
		if ( RS_Low( (unsigned char)a[i] ) != RS_Low( (unsigned char)b[i] ) )
			return 0;
	return 1;
}

static int RS_IsOwn( const char *name, int len ) {
	int i;
	if ( RS_Starts( name, len, "fs_" ) )
		return 1;
	for ( i = 0; rsOwn[i]; i++ )
		if ( RS_SameName( name, len, rsOwn[i], (int)strlen( rsOwn[i] ) ) )
			return 1;
	for ( i = 0; i + 8 <= len; i++ )
		if ( RS_Starts( name + i, len - i, "password" ) )
			return 1;
	return 0;
}

static void RS_Put( rsText_t *t, const char *s, size_t n ) {
	if ( t->bad )
		return;
	if ( t->len + n + 1 > t->max ) {
		size_t max = ( t->len + n + 1 ) * 2;
		char *p = (char *)realloc( t->s, max );
		if ( !p ) {
			t->bad = 1;
			return;
		}
		t->s = p;
		t->max = max;
	}
	memcpy( t->s + t->len, s, n );
	t->len += n;
	t->s[t->len] = 0;
}

static void RS_PutLine( rsText_t *t, const char *s, size_t n ) {
	RS_Put( t, s, n );
	RS_Put( t, "\r\n", 2 );
}

static int RS_Blank( int c ) { return c == ' ' || c == '\t'; }

/* a próxima linha do texto, sem o fim de linha; 0 = acabou */
static int RS_NextLine( const char **p, rsLine_t *l ) {
	const char *s = *p, *e, *q;

	if ( !*s )
		return 0;
	for ( e = s; *e && *e != '\n'; e++ )
		;
	*p = *e ? e + 1 : e;
	while ( s < e && RS_Blank( *s ) )
		s++;
	while ( e > s && ( RS_Blank( e[-1] ) || e[-1] == '\r' ) )
		e--;
	memset( l, 0, sizeof( *l ) );
	l->s = s;
	l->len = (int)( e - s );
	l->kind = RSL_OTHER;
	for ( q = s; q < e && !RS_Blank( *q ); q++ )
		;
	if ( RS_SameName( s, (int)( q - s ), "bind", 4 ) ) {
		l->kind = RSL_BIND;
		return 1;
	}
	if ( RS_SameName( s, (int)( q - s ), "seta", 4 ) || RS_SameName( s, (int)( q - s ), "set", 3 ) ) {
		int quoted;
		while ( q < e && RS_Blank( *q ) )
			q++;
		quoted = q < e && *q == '"';
		if ( quoted )
			q++;
		l->name = q;
		while ( q < e && !RS_Blank( *q ) && *q != '"' )
			q++;
		l->nameLen = (int)( q - l->name );
		if ( !l->nameLen )
			return 1;
		if ( RS_Starts( l->name, l->nameLen, "rs_" ) || RS_Starts( l->name, l->nameLen, "ui_rs" ) )
			l->kind = RSL_MOD;
		else if ( RS_Starts( l->name, l->nameLen, "r_" ) )
			l->kind = RSL_VIDEO;
		else if ( RS_Starts( l->name, l->nameLen, "s_" ) || RS_Starts( l->name, l->nameLen, "snd_" ) )
			l->kind = RSL_SOUND;
		else
			l->kind = RSL_GAME;
	}
	return 1;
}

static int RS_CountKind( const char *text, int kind ) {
	rsLine_t l;
	int n = 0;
	while ( RS_NextLine( &text, &l ) )
		n += kind < 0 ? l.kind != RSL_OTHER : l.kind == kind;
	return n;
}

static int RS_HasVar( const char *text, const char *name, int len ) {
	rsLine_t l;
	while ( RS_NextLine( &text, &l ) )
		if ( l.kind > RSL_BIND && RS_SameName( l.name, l.nameLen, name, len ) )
			return 1;
	return 0;
}

/* o motor escreve o arquivo inteiro de cada vez; se o PC desligou no meio, ele fica cortado */
static int RS_EngineCfgOk( const char *text ) {
	size_t n = strlen( text );
	const char *p = text;
	rsLine_t l;
	int unbind = 0;

	if ( !n || text[n - 1] != '\n' )
		return 0;
	while ( RS_NextLine( &p, &l ) )
		unbind |= RS_SameName( l.s, l.len, "unbindall", 9 );
	return unbind && RS_CountKind( text, RSL_BIND ) >= 1 && RS_CountKind( text, -1 ) >= 40;
}

static int RS_ResolveCfgOk( const char *text ) {
	return RS_CountKind( text, -1 ) > 0;
}

/* arquivo do motor -> resolve.cfg, arrumado por assunto. Devolve texto novo (free) ou NULL */
static char *RS_CfgFromEngine( const char *engine ) {
	static const char *title[RSL_NUM] = { NULL,
		"// ---------- TECLAS / KEYS ----------",
		"// ---------- RESOLVE ----------",
		"// ---------- VIDEO ----------",
		"// ---------- SOM / SOUND ----------",
		"// ---------- JOGO / GAME ----------" };
	static const char *head[] = {
		"// RESOLVE: teclas, video, som e opcoes do mod, no OpenJK e no EternalJK.",
		"// Vale ao abrir pelo Resolve.exe. Edite com o jogo fechado. Para o mod voltar ao padrao, apague",
		"// so as linhas da parte RESOLVE. Senhas ficam fora daqui.",
		"//",
		"// RESOLVE: keys, video, sound and mod options, for both OpenJK and EternalJK.",
		"// Used when you start with Resolve.exe. Edit it with the game closed. To put the mod back to its",
		"// defaults, delete only the lines of the RESOLVE part. Passwords are left out.", NULL };
	static const int order[] = { RSL_MOD, RSL_BIND, RSL_VIDEO, RSL_SOUND, RSL_GAME };
	rsText_t out = { NULL, 0, 0, 0 };
	size_t i;

	for ( i = 0; head[i]; i++ )
		RS_PutLine( &out, head[i], strlen( head[i] ) );
	for ( i = 0; i < sizeof( order ) / sizeof( order[0] ); i++ ) {
		const char *p = engine;
		rsLine_t l;
		RS_PutLine( &out, "", 0 );
		RS_PutLine( &out, title[order[i]], strlen( title[order[i]] ) );
		if ( order[i] == RSL_BIND )
			RS_PutLine( &out, "unbindall", 9 );
		while ( RS_NextLine( &p, &l ) )
			if ( l.kind == order[i] && !( l.name && RS_IsOwn( l.name, l.nameLen ) ) )
				RS_PutLine( &out, l.s, (size_t)l.len );
	}
	if ( out.bad ) {
		free( out.s );
		return NULL;
	}
	return out.s;
}

/* resolve.cfg por cima do arquivo do motor (engine NULL = não existe ainda) */
static char *RS_CfgToEngine( const char *resolve, const char *engine ) {
	const int binds = RS_CountKind( resolve, RSL_BIND ) > 0;
	const char *p;
	rsText_t out = { NULL, 0, 0, 0 };
	rsLine_t l;

	if ( !engine )
		engine = "";
	RS_PutLine( &out, "// resolve.cfg", 14 );
	if ( binds || RS_CountKind( engine, RSL_BIND ) > 0 )
		RS_PutLine( &out, "unbindall", 9 );
	for ( p = binds ? resolve : engine; RS_NextLine( &p, &l ); )
		if ( l.kind == RSL_BIND )
			RS_PutLine( &out, l.s, (size_t)l.len );
	for ( p = engine; RS_NextLine( &p, &l ); ) {
		if ( l.kind <= RSL_BIND || l.kind == RSL_MOD )
			continue;
		if ( RS_IsOwn( l.name, l.nameLen ) || !RS_HasVar( resolve, l.name, l.nameLen ) )
			RS_PutLine( &out, l.s, (size_t)l.len );
	}
	for ( p = resolve; RS_NextLine( &p, &l ); )
		if ( l.kind > RSL_BIND && !RS_IsOwn( l.name, l.nameLen ) )
			RS_PutLine( &out, l.s, (size_t)l.len );
	if ( out.bad ) {
		free( out.s );
		return NULL;
	}
	return out.s;
}

#endif
