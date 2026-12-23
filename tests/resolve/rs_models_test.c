/* RESOLVE 1.1.1 — lista de personagens. ui_rs_models.c de verdade, com um sistema de arquivos falso
   que lista como o motor (FS_ListFilteredFiles: pastas de pk3 só se tiverem entrada própria). */
#include <stdio.h>
#include "ui/ui_local.h"
#include "ui/ui_rs.h"

static int checks, fails;
#define CHECK( c, ... ) do { checks++; if ( !( c ) ) { fails++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

static void T_Print( const char *f, ... ) { (void)f; fails++; printf( "FALHOU: aviso do motor: %s", f ); }
void (*Com_Printf)( const char *msg, ... ) = T_Print;
uiInfo_t	uiInfo;
uiImport_t	*trap;
static uiImport_t fake;
static const char *files[4096];
static int	numFiles, openIx;
static char	model[64];

static void add( const char *fmt, ... ) { char b[256]; va_list ap; va_start( ap, fmt ); vsnprintf( b, sizeof( b ), fmt, ap ); va_end( ap ); files[numFiles++] = strdup( b ); }
static int depth( const char *s ) { int n = 0; for ( ; *s; s++ ) n += ( *s == '/' ); return n; }
static int F_List( const char *path, const char *ext, char *buf, int size ) {
	int i, n = 0, used = 0, pl = strlen( path ), el = strlen( ext );
	for ( i = 0; i < numFiles; i++ ) {
		const char *f = files[i], *r; int l = strlen( f );
		if ( depth( f ) - depth( path ) > 2 || Q_stricmpn( f, path, pl ) || l < el || l <= pl || Q_stricmp( f + l - el, ext ) ) continue;
		r = f + pl + 1;
		if ( used + (int)strlen( r ) + 2 >= size ) break;
		strcpy( buf + used, r ); used += strlen( r ) + 1; n++;
	}
	return n;
}
static int F_Open( const char *p, fileHandle_t *f, fsMode_t m ) { int i; (void)m; *f = 0; for ( i = 0; i < numFiles; i++ ) if ( !Q_stricmp( files[i], p ) ) { *f = i + 1; openIx = i; return 200; } return -1; }
static int F_Read( void *b, int len, fileHandle_t f ) { char *c = b; (void)f; memset( c, 0, len ); memcpy( c, "2LGM", 4 ); strcpy( c + 72, strstr( files[openIx], "bicho" ) ? "models/players/rancor/rancor" : "models/players/_humanoid/_humanoid" ); return len; }
static void F_Close( fileHandle_t f ) { (void)f; }
static void F_Var( const char *n, char *b, int s ) { Q_strncpyz( b, !strcmp( n, "model" ) ? model : "", s ); }

static void pack( const char *dir, qboolean folderEntry, const char *skins, const char *icons ) {
	char b[256], *t;
	if ( folderEntry ) add( "models/players/%s/", dir );
	add( "models/players/%s/model.glm", dir );
	strcpy( b, skins ); for ( t = strtok( b, " " ); t; t = strtok( NULL, " " ) ) add( "models/players/%s/%s.skin", dir, t );
	strcpy( b, icons ); for ( t = strtok( b, " " ); t; t = strtok( NULL, " " ) ) add( "models/players/%s/icon_%s", dir, t );
}
static int find( const char *name ) { int i; for ( i = 0; i < uiInfo.q3HeadCount; i++ ) if ( !Q_stricmp( uiInfo.q3HeadNames[i], name ) ) return i; return -1; }

int main( void ) {
	int i, ix;
	trap = &fake;
	fake.FS_GetFileList = F_List; fake.FS_Open = F_Open; fake.FS_Read = F_Read; fake.FS_Close = F_Close; fake.Cvar_VariableStringBuffer = F_Var;

	pack( "serath", qfalse, "model_blue model_default model_red", "blue.jpg default.jpg red.jpg" );	// o pk3 do Bruno
	add( "models/players/" );
	pack( "kyle", qtrue, "model_default model_red model_blue model_fpls", "default.jpg red.jpg blue.jpg" );
	pack( "reborn", qtrue, "model_default model_boss", "default.jpg boss.jpg" );
	pack( "bartender", qtrue, "model_default", "" );			// NPC do jogo, sem ícone
	pack( "semicone", qtrue, "model_default model_red", "" );
	pack( "bicho", qtrue, "model_default", "" );				// criatura, sem ícone
	pack( "sodark", qfalse, "model_dark", "dark.png" );			// sem model_default
	pack( "vermelho", qfalse, "model_redrobe", "redrobe.tga" );	// "/red" no começo do nome
	pack( "jedi_novo", qtrue, "head_a1 torso_a1 lower_a1", "head_a1.jpg torso_a1.jpg lower_a1.jpg" );
	add( "models/players/jedi_novo/PlayerChoice.txt" );
	for ( i = 0; i < 150; i++ ) { char d[64]; sprintf( d, "personagem_nome_comprido_%03d", i ); pack( d, i & 1, "model_default", "default.jpg" ); }
	pack( "zz_ultimo", qtrue, "model_default", "default.jpg" );

	UI_RsBuildHeads();
	CHECK( find( "serath/default" ) >= 0 && find( "serath/red" ) >= 0 && find( "serath/blue" ) >= 0, "pk3 sem registro das pastas aparece" );
	CHECK( find( "serath/default" ) < find( "kyle/default" ), "instalados no começo" );
	CHECK( !UI_RsHeadNoIcon( find( "serath/default" ) ), "Serath tem ícone" );
	CHECK( find( "kyle/default" ) >= 0 && find( "kyle/fpls" ) < 0, "variação sem ícone do jogo fica de fora" );
	CHECK( find( "reborn/boss" ) >= 0, "variação com ícone entra" );
	CHECK( find( "bartender/default" ) < 0 && find( "bicho/default" ) < 0, "NPC do jogo e criatura sem ícone ficam de fora" );
	ix = find( "semicone/default" );
	CHECK( ix >= 0 && UI_RsHeadNoIcon( ix ) && find( "semicone/red" ) >= 0, "personagem sem ícone aparece" );
	CHECK( find( "sodark/dark" ) >= 0, "sem model_default aparece" );
	CHECK( find( "jedi_novo/a1" ) < 0 && find( "jedi_novo/default" ) < 0, "feito de partes fica na tela própria" );
	CHECK( find( "zz_ultimo/default" ) >= 0 && find( "personagem_nome_comprido_149/default" ) >= 0, "mais de 2048 letras de nomes" );
	for ( i = 0; i < uiInfo.q3HeadCount; i++ ) CHECK( find( uiInfo.q3HeadNames[i] ) == i && uiInfo.q3HeadNames[i][0] != '/', "repetido: %s", uiInfo.q3HeadNames[i] );

	CHECK( UI_RsHeadForTeam( "vermelho/redrobe", TEAM_FREE ) && !UI_RsHeadForTeam( "vermelho/redrobe", TEAM_RED ), "redrobe não é a skin da equipe vermelha" );
	CHECK( !UI_RsHeadForTeam( "kyle/red", TEAM_FREE ) && UI_RsHeadForTeam( "kyle/red", TEAM_RED ) && UI_RsHeadForTeam( "kyle/blue", TEAM_BLUE ), "red e blue só nas equipes" );

	strcpy( model, "kyle/default" ); ix = UI_RsHeadIndex( TEAM_FREE, qfalse );
	CHECK( ix > 0, "acha o personagem em uso" );
	numFiles = 0; pack( "novo", qfalse, "model_default", "default.jpg" ); pack( "serath", qfalse, "model_default model_red", "default.jpg red.jpg" ); pack( "kyle", qtrue, "model_default model_red", "default.jpg red.jpg" );
	UI_RsBuildHeads();
	CHECK( UI_RsHeadIndex( TEAM_FREE, qfalse ) == 2, "instalar outro não troca o escolhido" );
	strcpy( model, "Kyle" ); CHECK( UI_RsHeadIndex( TEAM_FREE, qfalse ) == 2, "nome sem skin vale default" );
	strcpy( model, "kyle/default" );
	CHECK( UI_RsHeadIndex( TEAM_RED, qfalse ) == -1 && UI_RsHeadIndex( TEAM_RED, qtrue ) == 1, "mudar a cor da equipe mantém o personagem" );
	strcpy( model, "jedi_hm/head_a1|torso_a1|lower_a1" ); CHECK( UI_RsHeadIndex( TEAM_FREE, qtrue ) == -1, "personagem próprio não está na lista" );
	printf( "personagens: %d verificações, %d falhas\n", checks, fails );
	return fails ? 1 : 0;
}
