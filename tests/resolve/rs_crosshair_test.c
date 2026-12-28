/* RESOLVE 1.1.1 — lista de miras. ui_rs_crosshair.c de verdade com arquivos e imagens falsos. */
#include <stdio.h>
#include "ui/ui_local.h"
#include "ui/ui_rs.h"

static int checks, fails;
#define CHECK( c, ... ) do { checks++; if ( !( c ) ) { fails++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

uiInfo_t	uiInfo;
uiImport_t	*trap;
static uiImport_t fake;
static const char *files[] = {
	"gfx/2d/crosshaira.tga", "gfx/2d/crosshairb.tga", "gfx/2d/crosshairc.tga", "gfx/2d/crosshaird.jpg", "gfx/2d/crosshaire.tga", "gfx/2d/crosshairf.tga",
	"gfx/2d/crosshairg.tga", "gfx/2d/crosshairh.tga", "gfx/2d/crosshairi.tga", "gfx/2d/crosshairj.tga" /* MB2 */, "gfx/2d/crosshair_vehicle.tga", "gfx/2d/charsgrid_med.png",
	"gfx/crosshairs/ponto.png", "gfx/crosshairs/pacote/x.tga", "gfx/crosshairs/quebrada.png", "gfx/rs/crosshair/01_dot.png", "gfx/rs/crosshair/02_cross.png",
};
static char seen[64][64]; static int numSeen, warned;
static char draw[16] = "1", choice[64];
static int F_List( const char *path, const char *ext, char *buf, int size ) {
	int i, n = 0, pl = strlen( path ); (void)size;
	for ( i = 0; i < (int)ARRAY_LEN( files ); i++ ) {
		const char *f = files[i];
		if ( strncmp( f, path, pl ) || f[pl] != '/' || strcmp( f + strlen( f ) - strlen( ext ), ext ) ) continue;
		strcpy( buf, f + pl + 1 ); buf += strlen( buf ) + 1; n++;
	}
	return n;
}
static qhandle_t F_Shader( const char *name ) {
	int i, l = strlen( name );
	if ( !strcmp( name, "gfx/rs/crosshair_none" ) ) return 999;
	if ( strstr( name, "quebrada" ) ) return 0;	/* lado que não é potência de dois */
	for ( i = 0; i < (int)ARRAY_LEN( files ); i++ ) if ( !strncmp( files[i], name, l ) && files[i][l] == '.' ) { strcpy( seen[++numSeen], name ); return numSeen; }
	return 0;
}
static void F_Print( const char *f, ... ) { (void)f; warned++; }
static void F_Set( const char *n, const char *v ) { Q_strncpyz( !strcmp( n, "rs_crosshair" ) ? choice : draw, v, !strcmp( n, "rs_crosshair" ) ? sizeof( choice ) : sizeof( draw ) ); }
static float F_Val( const char *n ) { return !strcmp( n, "cg_drawCrosshair" ) ? atof( draw ) : 0; }
static void F_Buf( const char *n, char *b, int s ) { Q_strncpyz( b, !strcmp( n, "rs_crosshair" ) ? choice : draw, s ); }
static int find( const char *p ) { int i; for ( i = 0; i < UI_RsCrosshairCount(); i++ ) { int h = UI_RsCrosshairImage( i ); if ( h != 999 && !strcmp( seen[h], p ) ) return i; } return -1; }

int main( void ) {
	int i;
	trap = &fake;
	fake.FS_GetFileList = F_List; fake.R_RegisterShaderNoMip = F_Shader; fake.Print = F_Print;
	fake.Cvar_Set = F_Set; fake.Cvar_VariableValue = F_Val; fake.Cvar_VariableStringBuffer = F_Buf;
	UI_RsBuildCrosshairs();
	CHECK( UI_RsCrosshairCount() == 1 + 2 + 9 + 1 + 2, "total %d", UI_RsCrosshairCount() );
	CHECK( find( "gfx/crosshairs/ponto" ) == 2 || find( "gfx/crosshairs/ponto" ) == 3, "as do jogador depois da do Resolve" );
	CHECK( UI_RsCrosshairIsOwn( 1 ) && !UI_RsCrosshairIsOwn( 0 ) && !UI_RsCrosshairIsOwn( 2 ), "a segunda é a do Resolve" );
	CHECK( find( "gfx/crosshairs/pacote/x" ) > 0, "pasta dentro da pasta" );
	CHECK( find( "gfx/2d/crosshairj" ) > 0, "letra a mais de outro mod" );
	CHECK( find( "gfx/2d/crosshair_vehicle" ) < 0, "mira de veículo fica de fora" );
	CHECK( warned == 1, "imagem que não carrega avisa e não entra (%d)", warned );

	CHECK( UI_RsCrosshairIndex() == 1 && find( "gfx/2d/crosshaira" ) < 0, "cg_drawCrosshair 1 = a do Resolve, no lugar da primeira do jogo" );
	UI_RsCrosshairSelect( find( "gfx/2d/crosshairc" ) );
	CHECK( !strcmp( draw, "3" ) && !choice[0], "as do jogo continuam em cg_drawCrosshair" );
	UI_RsCrosshairSelect( find( "gfx/rs/crosshair/01_dot" ) );
	CHECK( !strcmp( draw, "3" ) && !strcmp( choice, "gfx/rs/crosshair/01_dot" ) && UI_RsCrosshairIndex() == find( "gfx/rs/crosshair/01_dot" ), "mira do Resolve" );
	UI_RsCrosshairSelect( 0 ); CHECK( !strcmp( draw, "0" ) && UI_RsCrosshairIndex() == 0, "sem mira" );
	UI_RsCrosshairSelect( find( "gfx/crosshairs/ponto" ) ); CHECK( strcmp( draw, "0" ) && UI_RsCrosshairIndex() == find( "gfx/crosshairs/ponto" ), "escolher mostra de novo" );
	strcpy( choice, "ponto" ); CHECK( UI_RsCrosshairIndex() == find( "gfx/crosshairs/ponto" ), "nome curto no console" );
	strcpy( choice, "sumiu" ); CHECK( UI_RsCrosshairIndex() == -1, "pacote removido: nenhuma marcada" );
	for ( i = 0; i < UI_RsCrosshairCount(); i++ ) CHECK( UI_RsCrosshairImage( i ), "sem imagem: %d", i );
	CHECK( !UI_RsCrosshairImage( 99 ), "fora da lista" );
	printf( "miras: %d verificações, %d falhas\n", checks, fails );
	return fails ? 1 : 0;
}
