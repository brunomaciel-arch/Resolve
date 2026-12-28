/*
===========================================================================
RESOLVE 1.3.2 — o que fica salvo na configuração de cada um

Incluído por um arquivo de cada módulo: rs_main.c (game), cg_resolve.c (cgame)
e ui_rs.c (ui). Cuida de três coisas:

1. Valor igual ao padrão não é salvo (CVAR_NODEFAULT, do próprio motor). A
   configuração guarda só o que a pessoa mudou, e um padrão novo chega sempre.
   Configurações de antes tinham todos os valores salvos: ver RS_DropOldDefaults.
2. Ao entrar no servidor de outra pessoa, o motor grava as regras dela por cima
   das nossas. As nossas ficam guardadas em rs_mine1..3 e voltam na saída.
3. Se os arquivos instalados não são todos do mesmo pacote, avisa.
===========================================================================
*/

#ifndef RS_SAVED_H
#define RS_SAVED_H

#if defined( __has_include ) && !defined( RS_BUILD )
	#if __has_include( "game/rs_build.h" )
		#include "game/rs_build.h"	// gerado por resolve-assets/build.sh, fora do git
	#endif
#endif
#ifndef RS_BUILD
	#define RS_BUILD ""			// compilado à mão: sem conferência
#endif

typedef struct rsSavedCvar_s {
	const char	*name, *def;
	uint32_t	flags;
} rsSavedCvar_t;

typedef struct rsOldDefault_s {
	const char	*name, *def;
} rsOldDefault_t;

#define RS_NODEF( flags )	( ( ( flags ) & CVAR_ARCHIVE ) ? ( flags ) | CVAR_NODEFAULT : ( flags ) )
#define RS_MINE_VARS	3
#define RS_MINE_LEN		900		// o motor não salva cvar com mais de ~1000 letras

#ifndef _CGAME
static qboolean RS_SameValue( const char *a, const char *b ) {
	if ( !strcmp( a, b ) )
		return qtrue;
	// "3.000000" e "3": o mesmo número
	if ( !a[0] || !b[0] || strspn( a, "0123456789.-" ) != strlen( a ) || strspn( b, "0123456789.-" ) != strlen( b ) )
		return qfalse;
	return ( fabs( atof( a ) - atof( b ) ) < 0.00001 ) ? qtrue : qfalse;
}

// Número igual ao padrão escrito de outro jeito passa a ser o padrão, para não ser salvo à toa.
// Com "old", quem ainda tem o padrão antigo salvo passa para o de agora. Devolve quantos mudou.
static int RS_DropOldDefaults( const rsSavedCvar_t *list, const rsOldDefault_t *old ) {
	char	value[256];
	int		count = 0;

	for ( ; list->name; list++ ) {
		const rsOldDefault_t *o;

		if ( !( list->flags & CVAR_ARCHIVE ) )
			continue;
		trap->Cvar_VariableStringBuffer( list->name, value, sizeof( value ) );
		if ( !strcmp( value, list->def ) )
			continue;
		if ( RS_SameValue( value, list->def ) ) {
			trap->Cvar_Set( list->name, list->def );
			continue;
		}
		for ( o = old; o && o->name; o++ ) {
			if ( !strcmp( o->name, list->name ) && RS_SameValue( value, o->def ) ) {
				trap->Cvar_Set( list->name, list->def );
				count++;
				break;
			}
		}
	}
	return count;
}

static void RS_RegisterMine( void ) {
	vmCvar_t	c;
	int			i;

	for ( i = 1; i <= RS_MINE_VARS; i++ )
		trap->Cvar_Register( &c, va( "rs_mine%d", i ), "", CVAR_ARCHIVE|CVAR_NODEFAULT );
	trap->Cvar_Register( &c, "rs_mineAway", "0", CVAR_ARCHIVE|CVAR_NODEFAULT );
}

static qboolean RS_MineAway( void ) {
	char value[16];

	trap->Cvar_VariableStringBuffer( "rs_mineAway", value, sizeof( value ) );
	return atoi( value ) ? qtrue : qfalse;
}

// Guarda as regras que a pessoa mudou. Nunca chamar conectado ao servidor de outra pessoa.
static void RS_RememberRules( const rsSavedCvar_t *list ) {
	char	out[RS_MINE_VARS][RS_MINE_LEN], value[256], now[RS_MINE_LEN];
	int		n = 0, i;

	memset( out, 0, sizeof( out ) );
	for ( ; list->name; list++ ) {
		const char *item;

		if ( !( list->flags & CVAR_ARCHIVE ) )
			continue;
		trap->Cvar_VariableStringBuffer( list->name, value, sizeof( value ) );
		if ( !strcmp( value, list->def ) || strpbrk( value, " ;\"" ) )
			continue;
		item = va( "%s %s;", list->name, value );
		if ( strlen( out[n] ) + strlen( item ) >= RS_MINE_LEN && ++n >= RS_MINE_VARS )
			break;
		Q_strcat( out[n], RS_MINE_LEN, item );
	}
	for ( i = 0; i < RS_MINE_VARS; i++ ) {
		trap->Cvar_VariableStringBuffer( va( "rs_mine%d", i + 1 ), now, sizeof( now ) );
		if ( strcmp( now, out[i] ) )
			trap->Cvar_Set( va( "rs_mine%d", i + 1 ), out[i] );
	}
}

// De volta do servidor de outra pessoa: cada regra volta ao que era nosso.
static void RS_RestoreRules( const rsSavedCvar_t *list ) {
	char	mine[RS_MINE_VARS][RS_MINE_LEN], value[256], now[256];
	int		i;

	for ( i = 0; i < RS_MINE_VARS; i++ )
		trap->Cvar_VariableStringBuffer( va( "rs_mine%d", i + 1 ), mine[i], RS_MINE_LEN );
	for ( ; list->name; list++ ) {
		size_t len = strlen( list->name );

		if ( !( list->flags & CVAR_ARCHIVE ) )
			continue;
		Q_strncpyz( value, list->def, sizeof( value ) );
		for ( i = 0; i < RS_MINE_VARS; i++ ) {
			const char *s = mine[i];

			while ( s && *s ) {
				const char *end = strchr( s, ';' );

				if ( !end )
					break;
				if ( !strncmp( s, list->name, len ) && s[len] == ' ' ) {
					Q_strncpyz( value, s + len + 1, Q_min( (int)( end - s - len ), (int)sizeof( value ) ) );
					break;
				}
				s = end + 1;
			}
		}
		trap->Cvar_VariableStringBuffer( list->name, now, sizeof( now ) );
		if ( strpbrk( now, " ;\"" ) )
			continue;	// 1.3.4: texto (rs_welcome) não é regra: não foi guardado e nunca vem de outro servidor
		if ( strcmp( now, value ) )
			trap->Cvar_Set( list->name, value );
	}
	trap->Cvar_Set( "rs_mineAway", "0" );
}
#endif

// Módulo e pk3 do mesmo pacote? Copiar por cima com o jogo aberto pode deixar uma DLL velha para trás.
static qboolean RS_MixedFiles( const char *module ) {
	fileHandle_t	f = 0;
	char			text[32];
	int				len;

	if ( !RS_BUILD[0] )
		return qfalse;
	memset( text, 0, sizeof( text ) );
	len = trap->FS_Open( "rs_build.txt", &f, FS_READ );
	if ( f ) {
		if ( len > 0 )
			trap->FS_Read( text, Q_min( len, (int)sizeof( text ) - 1 ), f );
		trap->FS_Close( f );
	}
	if ( !strcmp( text, RS_BUILD ) )
		return qfalse;
	trap->Print( "^1RESOLVE: arquivos de pacotes diferentes (%s %s, zz_resolve.pk3 %s). Feche o jogo e copie a pasta resolve do zip de novo.\n",
		module, RS_BUILD, text[0] ? text : "antigo" );
	trap->Cvar_Set( "ui_rsMixed", "1" );
	return qtrue;
}

#endif
