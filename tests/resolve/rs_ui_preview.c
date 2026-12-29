/*
RESOLVE — prévia dos menus novos fora do jogo.

Carrega os .menu de verdade com o leitor de menus do jogo (ui_shared.c) e desenha com
o código de verdade (ui_rs_paint.c e rs_draw.c). O "motor" daqui é falso: grava cada
imagem desenhada, e tests/resolve/draw_view.py monta a tela com as imagens do pk3.

Uso: rs_ui_preview <pasta do pk3> <saída.dump> <largura> <altura> <idioma> <arquivo.menu> <menu> [item em foco] [mostrar grupo...]
*/
#include "ui/ui_local.h"
#include "ui/ui_rs.h"

extern displayContextDef_t *DC;
void Menu_New( int handle );
void Init_Display( displayContextDef_t *dc );
menuDef_t *Menus_FindByName( const char *p );
void Menus_Activate( menuDef_t *menu );
void Menu_Paint( menuDef_t *menu, qboolean forcePaint );
void Menu_HandleMouseMove( menuDef_t *menu, float x, float y );
void Menu_ShowItemByName( menuDef_t *menu, const char *p, qboolean bShow );
void String_Init( void );
void Controls_GetConfig( void );

stringID_table_t animTable[MAX_ANIMATIONS + 1];	// vazia: a prévia não anima modelos 3D
static const char *pk3;
static FILE *dump;
static int W = 1920, H = 1080;
static const char *lang = "en";
static vec4_t curColor = { 1, 1, 1, 1 };

#include "rs_fake_engine.inc"

// teclas
static const char *keyNames[256];
static char binds[256][64];
static void KeyName( int k, char *b, int sz ) { Q_strncpyz( b, ( k >= 0 && k < 256 && keyNames[k] ) ? keyNames[k] : va( "KEY%d", k ), sz ); }
static void GetBinding( int k, char *b, int sz ) { Q_strncpyz( b, ( k >= 0 && k < 256 ) ? binds[k] : "", sz ); }

// textos: o gancho de tradução do ui_rs.c chama este quando a tabela não tem
static qboolean SE_Get( const char *ref, char *b, int sz ) { Q_strncpyz( b, ref, sz ); return qfalse; }

// leitor de tokens simples (os menus gerados não usam #define nem #include)
static char *src;
static int srcPos, srcLen;

// #define do menudef.h (o jogo carrega como definições globais)
static char defName[512][64], defVal[512][32];
static int defCount;
static void LoadDefines( const char *path ) {
	FILE *f = fopen( path, "r" );
	char line[512], n[64], v[32];
	if ( !f ) return;
	while ( fgets( line, sizeof( line ), f ) && defCount < 512 ) {
		if ( sscanf( line, " #define %63s %31s", n, v ) == 2 ) {
			strcpy( defName[defCount], n ); strcpy( defVal[defCount], v ); defCount++;
		}
	}
	fclose( f );
}
static int PCLoad( const char *name, const char *dir ) {
	FILE *f = fopen( name, "rb" );
	if ( !f ) return 0;
	fseek( f, 0, SEEK_END ); srcLen = ftell( f ); fseek( f, 0, SEEK_SET );
	src = malloc( srcLen + 1 );
	srcLen = fread( src, 1, srcLen, f ); src[srcLen] = 0;
	fclose( f );
	{	// modelos 3D ficam de fora da prévia (precisam do Ghoul2 do motor): apaga asset_model, model_g2anim, isSaber e isCharacter
		static const char *drop[] = { "asset_model", "model_g2anim", "isSaber", "isCharacter" };
		int d;
		for ( d = 0; d < 4; d++ ) {
			char *p = src;
			while ( ( p = strstr( p, drop[d] ) ) ) {
				while ( *p && *p != '\n' )
					*p++ = ' ';
			}
		}
	}
	srcPos = 0;
	return 1;
}
static qboolean PCRead( int h, pc_token_t *t ) {
	char *p;
	int n = 0;
	memset( t, 0, sizeof( *t ) );
	for ( ;; ) {
		while ( srcPos < srcLen && isspace( (unsigned char)src[srcPos] ) ) srcPos++;
		if ( srcPos + 1 < srcLen && src[srcPos] == '/' && src[srcPos + 1] == '/' ) { while ( srcPos < srcLen && src[srcPos] != '\n' ) srcPos++; continue; }
		break;
	}
	if ( srcPos >= srcLen ) return qfalse;
	p = src + srcPos;
	if ( *p == '/' && src[srcPos + 1] == '*' ) {
		srcPos += 2;
		while ( srcPos + 1 < srcLen && !( src[srcPos] == '*' && src[srcPos + 1] == '/' ) ) srcPos++;
		srcPos += 2;
		return PCRead( h, t );
	}
	if ( *p == '"' ) {
		srcPos++;
		while ( srcPos < srcLen && src[srcPos] != '"' && n < MAX_TOKENLENGTH - 1 ) t->string[n++] = src[srcPos++];
		srcPos++;
		t->type = TT_STRING;
		{	// como o leitor do jogo (l_precomp.cpp): duas strings seguidas viram uma só
			int save = srcPos;
			pc_token_t nt;
			if ( PCRead( h, &nt ) && nt.type == TT_STRING ) {
				Q_strcat( t->string, MAX_TOKENLENGTH, nt.string );
			} else {
				srcPos = save;
			}
		}
		return qtrue;
	}
	// como o leitor do jogo: o sinal de menos é um token separado
	if ( isdigit( (unsigned char)*p ) || ( *p == '.' && isdigit( (unsigned char)p[1] ) ) ) {
		while ( srcPos < srcLen && ( isdigit( (unsigned char)src[srcPos] ) || src[srcPos] == '.' ) && n < 60 ) t->string[n++] = src[srcPos++];
		t->type = TT_NUMBER;
		t->floatvalue = atof( t->string );
		t->intvalue = atoi( t->string );
		return qtrue;
	}
	if ( *p == '#' ) {	// #include e afins: ignora a linha
		while ( srcPos < srcLen && src[srcPos] != '\n' ) srcPos++;
		return PCRead( h, t );
	}
	if ( isalpha( (unsigned char)*p ) || *p == '_' || *p == '@' ) {	// o leitor do jogo aceita @ nos nomes
		int d;
		while ( srcPos < srcLen && ( isalnum( (unsigned char)src[srcPos] ) || src[srcPos] == '_' || src[srcPos] == '@' ) && n < MAX_TOKENLENGTH - 1 ) t->string[n++] = src[srcPos++];
		t->type = TT_NAME;
		for ( d = 0; d < defCount; d++ ) {
			if ( !strcmp( defName[d], t->string ) ) {
				strcpy( t->string, defVal[d] );
				t->type = TT_NUMBER;
				t->floatvalue = atof( t->string );
				t->intvalue = atoi( t->string );
				break;
			}
		}
		return qtrue;
	}
	t->string[0] = src[srcPos++];
	t->type = TT_PUNCTUATION;
	return qtrue;
}
static qboolean PCFree( int h ) { return qtrue; }
static qboolean PCLine( int h, char *f, int *l ) { strcpy( f, "menu" ); *l = 0; return qtrue; }
static int Ms( void ) { return 100000; }
static int GetConfigString( int idx, char *b, int sz ) {
	if ( idx == CS_SERVERINFO )
		Q_strncpyz( b, "\\sv_hostname\\^5Yavin ^7Saber Club\\mapname\\mp/ffa3\\g_gametype\\3\\sv_maxclients\\16", sz );
	else if ( idx != CS_SYSTEMINFO ) {	// jogadores: 9; nenhuma votação
		static const char *who[] = { "^5Peregrino", "^1Sith^7Lord", "Kael", "Desann", "Tavion", "Mestre Yan", "xX_Lamer_Xx", "Old Ben", "Rosh" };
		Q_strncpyz( b, idx >= CS_PLAYERS && idx < CS_PLAYERS + 9 ? va( "n\\%s\\t\\0", who[idx - CS_PLAYERS] ) : "", sz );
		return b[0] ? 1 : 0;
	} else
		Q_strncpyz( b, "\\rs_enable\\1\\rs_pbWindow\\150\\rs_blockNormalMax\\2000\\rs_postureDecay\\5\\rs_breakTime\\1500", sz );
	return 1;
}
static void PrintImpl( const char *fmt, ... ) { va_list a; if ( strstr( fmt, "neither name or group" ) ) return; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); }
static NORETURN void ErrorImpl( int level, const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); exit( 3 ); }
void (*Com_Printf)( const char *msg, ... ) = PrintImpl;
NORETURN_PTR void (*Com_Error)( int level, const char *error, ... ) = ErrorImpl;
static void Print( const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); }
static NORETURN void Err( int lvl, const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); exit( 2 ); }
static void Noop( void ) {}
static int Zero( void ) { return 0; }

static qboolean NotFavorite( int flags ) { return ( flags & 0x4 ) ? qfalse : qtrue; }	// a lista da internet: Favoritar aparece, Desfavoritar não
static int One( void ) { return 1; }
static const char *Empty( void ) { return ""; }

// navegador de servidores: dados falsos (no jogo vêm do ui_main.c)
static const char *fakeServers[][5] = {
	{ "^5Yavin ^7Saber Club | Resolve", "mp/ffa3", "9 (16)", "Duel", "38" },
	{ "^1Crimson ^7Duel Academy", "mp/duel1", "4 (8)", "Duel", "52" },
	{ "Bespin Nights ^3RPG", "mp/ffa1", "21 (32)", "FFA", "64" },
	{ "Old Masters FFA", "mp/ffa5", "12 (24)", "FFA", "71" },
	{ "^2Dagobah^7 Training Grounds", "mp/duel6", "2 (10)", "Duel", "88" },
	{ "Clan [SDG] Private", "mp/duel4", "6 (12)", "Duel", "93" },
	{ "Outer Rim Siege League", "mb2_dotf", "28 (32)", "Siege", "104" },
	{ "Classic CTF 24/7", "mp/ctf3", "16 (20)", "CTF", "119" },
	{ "Hoth Siege Weekly", "mp/siege_hoth", "18 (24)", "Siege", "132" },
	{ "Power Duel Arena", "mp/duel9", "3 (3)", "PowerDuel", "141" },
	{ "Korriban Temple | No Force", "mp/ffa4", "0 (16)", "FFA", "155" },
	{ "Old Republic Academy", "mp/ffa2", "7 (16)", "Team FFA", "168" },
	{ "Rancor Pit Duels", "mp/duel7", "1 (8)", "Duel", "181" },
	{ "Tatooine Cantina", "mp/duel3", "5 (12)", "Duel", "199" },
};
static const char *fakeMaps[] = { "Bespin Courtyard", "Bespin Exhaust Shafts", "Deathstar", "Tatooine Palace", "Hoth Wasteland",
	"Korriban Tombs", "Rift Sanctuary", "Taspir Landing", "Vjun Sentinel", "Yavin Training Grounds", "Kamino Platform", "Ord Mantell Canyon" };
static const char *fakeDemos[] = { "duelo_desann_01", "treino_perfeito", "ffa3_sabers_0412", "ctf_bespin_final" };
static const char *fakeHilts[] = { "Katarn", "Reborn", "Dark Knight", "Prodigal Son", "Arbiter", "Stinger", "Mace", "Firebird" };
static int gridN = -1;	// teste da grade (RS_GRID): quantos itens a lista tem
static int FeederCount( float f ) {
	if ( gridN >= 0 ) return gridN;
	switch ( (int)f ) {
	case 2: return ARRAY_LEN( fakeServers );
	case 4: return ARRAY_LEN( fakeMaps );
	case 7: return 6;
	case 10: return ARRAY_LEN( fakeDemos );
	case 12: return 22;
	case 20: case 21: case 22: return 7;
	case 23: return 9;
	case 0x60: return 26;	// miras
	case 0x61: case 0x62: case 0x63: case 0x64: return UI_RsServerCount( (int)f );	// 1.3.4
	case 0x2b: case 0x2c: return ARRAY_LEN( fakeHilts );
	default: return 0;
	}
}
static const char *FeederText( float f, int i, int col, qhandle_t *h1, qhandle_t *h2, qhandle_t *h3 ) {
	static const char *players[] = { "^5Peregrino", "Desann", "Tavion", "Kyle", "Luke", "^1Sith^7Lord" };
	*h1 = *h2 = *h3 = -1;
	switch ( (int)f ) {
	case 2: return ( i >= 0 && i < (int)ARRAY_LEN( fakeServers ) && col >= 0 && col <= 4 ) ? fakeServers[i][col] : "";
	case 4: return ( i >= 0 && i < (int)ARRAY_LEN( fakeMaps ) ) ? fakeMaps[i] : "";
	case 7: return ( i >= 0 && i < 6 ) ? players[i] : "";
	case 10: return ( i >= 0 && i < (int)ARRAY_LEN( fakeDemos ) ) ? fakeDemos[i] : "";
	case 0x2b: case 0x2c: return ( i >= 0 && i < (int)ARRAY_LEN( fakeHilts ) ) ? fakeHilts[i] : "";
	case 0x61: case 0x62: case 0x63: case 0x64: return UI_RsServerText( (int)f, i, col );
	default: return "";
	}
}
static qhandle_t FeederImage( float f, int i ) {
	static const char *cross[] = { "01_dot", "02_cross", "03_gap", "04_gap_dot", "05_tee", "06_tee_dot", "07_circle", "08_circle_dot", "09_arcs", "10_scope", "11_x", "12_chevron", "13_chevron_dot", "14_diamond", "15_brackets", "16_guard" };
	if ( gridN >= 0 ) return Sh( va( "cell_%d", i ) );
	if ( f == 0x60 ) return i == 0 ? Sh( "gfx/rs/crosshair_none" ) : i < 10 ? Sh( va( "gfx/2d/crosshair%c", 'a' + i - 1 ) ) : Sh( va( "gfx/rs/crosshair/%s", cross[i - 10] ) );
	return Sh( va( "fake/icon_%d", i % 5 ) );
}
qhandle_t UI_RsCrosshairImage( int i ) { return FeederImage( 0x60, i ); }
const char *UI_RsOwnerDrawInfo( int od, int *num ) {
	static const char *bots[] = { "Desann", "Tavion", "Kyle", "Luke", "Jan", "Rosh" };
	*num = 0;
	if ( od == 245 || od == 260 ) { *num = 3; return NULL; }
	if ( od == 207 ) { *num = 3; return NULL; }
	if ( od == 287 ) { *num = 0; return NULL; }
	if ( od == 236 ) return "Bespin Courtyard";
	if ( ( od >= 210 && od <= 219 ) || ( od >= 280 && od <= 285 ) ) {
		int k = od >= 280 ? od - 270 : od - 210;
		if ( k == 0 ) { *num = 1; return NULL; }
		if ( k > 7 ) { *num = -1; return NULL; }
		*num = 2;
		return bots[k % 6];
	}
	return NULL;
}
int UI_RsServerMarks( int row ) { return ( row == 0 || row == 4 || row == 5 ? 1 : 0 ) | ( row == 5 ? 2 : 0 ); }
qboolean UI_RsServerRules( const char *a, char *p, int ps, char *b, int bs ) { Q_strncpyz( p, "150 ms", ps ); Q_strncpyz( b, lang[0] == 'p' ? "Cavaleiro" : "Knight", bs ); return qtrue; }
qboolean UI_RsCrosshairIsOwn( int i ) { return i == 1 && !getenv( "RS_GRID" ); }
qhandle_t UI_RsCrosshairImage( int i );
int UI_RsCrosshairIndex( void ) { return 1; }
uiInfo_t uiInfo;	// o ui_shared.c lê a lista de espécies daqui: vazia
int UI_RsFeederCurrent( int f ) { return gridN >= 0 ? -2 : f == 0x60 ? 5 : f >= 0x61 && f <= 0x64 ? UI_RsServerCurrent( f ) : -2; }
const char *UI_RsVoteMap( void ) { return "mp/duel1"; }
int UI_RsVoteGametype( void ) { return 3; }
const char *UI_RsHeadLabel( int index ) { return getenv( "RS_NOICON" ) && index == atoi( getenv( "RS_NOICON" ) ) ? "darth_revan" : NULL; }	// personagem sem ícone
qboolean UI_RsCurrentMap( char *name, int size, qhandle_t *shot ) {
	Q_strncpyz( name, "Bespin Courtyard", size );
	*shot = Sh( "levelshots/mp/duel1" );
	return qtrue;
}
int UI_RsNetSource( int *num ) { *num = 1; return 1; }
const char *UI_RsNetFilter( void ) { return NULL; }
int UI_RsJoinGametype( void ) { return 3; }
int UI_RsServerSort( qboolean *d ) { *d = qfalse; return 4; }
qboolean UI_RsServerRefresh( int *shown, int *total, char *date, int size ) {
	*shown = ARRAY_LEN( fakeServers ); *total = 212; Q_strncpyz( date, "Dec 18 13:40", size ); return qfalse;
}
qboolean UI_RsCurrentServer( char *info, int size, qhandle_t *preview ) {
	Q_strncpyz( info, "\\hostname\\^5Yavin ^7Saber Club | Resolve\\mapname\\mp/ffa3\\clients\\9\\sv_maxclients\\16\\gametype\\3"
		"\\ping\\38\\wdisable\\65531\\fdisable\\0\\needpass\\1\\addr\\45.12.88.3:29070", size );
	*preview = Sh( "levelshots/mp/ffa3" );
	return qtrue;
}
qboolean UI_RsForceDisabledAll( int f ) { return qfalse; }

static uiImport_t imp;
uiImport_t *trap;
static displayContextDef_t dc;

// prévia 3D do sabre: só no jogo
void UI_SaberDrawBlades( itemDef_t *item, vec3_t origin, vec3_t angles ) { (void)item; (void)origin; (void)angles; }

/*
RS_GRID: a grade de imagens com o mouse de verdade. Para cada tamanho de lista e cada ponto da
rolagem, varre o retângulo inteiro: a imagem desenhada debaixo do cursor tem de ser a única
acesa e a que o clique escolhe; fora das imagens, o clique não escolhe nada; e todos os itens
têm de ser alcançáveis, pelo mouse e pelo teclado.
*/
static float gridX, gridY;
static int gridUnder, gridLit, gridSel, gridDrawn[512];
static void GridPic( float x, float y, float w, float h, float s0, float t0, float s1, float t1, qhandle_t sh ) {
	static float cx, cy, cw, ch;
	int i;
	if ( sscanf( shNames[sh], "cell_%d", &i ) != 1 ) {	// o quadro da célula vem logo antes da imagem
		cx = x; cy = y; cw = w; ch = h;
		return;
	}
	gridDrawn[i] = 1;
	x = cx; y = cy; w = cw; h = ch;
	if ( gridX > x && gridX < x + w && gridY > y && gridY < y + h ) gridUnder = i;
	else if ( gridX > x - 2.5f && gridX < x + w + 2.5f && gridY > y - 2.5f && gridY < y + h + 2.5f && gridUnder == -1 ) gridUnder = -2;	// na beirada da célula: basta acender e escolher o mesmo
	if ( curColor[3] > 0.95f ) gridLit = gridLit == -1 ? i : -3;
}
static qboolean GridSelect( float f, int i, itemDef_t *it ) { gridSel = i; return qtrue; }
static void GridPaint( menuDef_t *menu, itemDef_t *it ) {
	int k = it->cursorPos;
	memset( gridDrawn, 0, sizeof( gridDrawn ) );
	gridUnder = gridLit = -1;
	it->cursorPos = -1;	// sem escolhido, só o que está debaixo do mouse acende
	RS_UI_ItemPaint( it );
	it->cursorPos = k;
}
static int GridTest( menuDef_t *menu, itemDef_t *it ) {
	static const int sizes[] = { 0, 1, 9, 10, 26, 31, 64 };
	rectDef_t *r = &it->window.rect;
	int s, i, bad = 0, points = 0;

	dc.realTime += 100000;
	it->window.flags |= WINDOW_VISIBLE;
	trap->R_DrawStretchPic = GridPic;	// o ui troca a tabela do motor por uma cópia (RS_SE_Hook)
	dc.drawStretchPic = GridPic;
	dc.feederSelection = GridSelect;
	for ( s = 0; s < (int)ARRAY_LEN( sizes ); s++ ) {
		int reach[512] = { 0 }, step = 0, prev = -1;
		gridN = sizes[s];
		it->cursorPos = 0;
		it->typeData.listbox->startPos = it->typeData.listbox->cursorPos = 0;
		for ( ; step < 300 && it->typeData.listbox->startPos != prev; step++ ) {
			prev = it->typeData.listbox->startPos;
			for ( gridY = r->y + 0.7f; gridY < r->y + r->h; gridY += 5.3f ) {
				for ( gridX = r->x + 0.7f; gridX < r->x + r->w; gridX += 4.1f ) {
					int under;
					dc.cursorx = gridX; dc.cursory = gridY;	// inteiros, como no jogo
					gridX = dc.cursorx; gridY = dc.cursory;
					it->typeData.listbox->startPos = prev;
					Menu_HandleMouseMove( menu, gridX, gridY );
					GridPaint( menu, it );
					under = gridUnder;
					if ( under == -2 ) under = gridLit;
					points++;
					if ( gridLit != under && bad++ < 4 )
						printf( "FALHOU: %s, %d itens, rolagem %d: o mouse em %.0f,%.0f está sobre %d e acende %d\n", it->window.name, gridN, prev, gridX, gridY, under, gridLit );
					gridSel = -1;
					dc.realTime += 1000;
					Menu_HandleKey( menu, A_MOUSE1, qtrue );
					Menu_HandleKey( menu, A_MOUSE1, qfalse );
					if ( gridSel != under && bad++ < 4 )
						printf( "FALHOU: %s, %d itens, rolagem %d: o clique em %.0f,%.0f está sobre %d e escolhe %d\n", it->window.name, gridN, prev, gridX, gridY, under, gridSel );
					if ( gridSel >= 0 && gridSel < gridN ) reach[gridSel] = 1;
				}
			}
			it->typeData.listbox->startPos = prev;
			dc.cursorx = gridX = r->x + 20; dc.cursory = gridY = r->y + 20;
			Menu_HandleMouseMove( menu, gridX, gridY );
			Menu_HandleKey( menu, A_MWHEELDOWN, qtrue );
			GridPaint( menu, it );	// acerta o começo
		}
		for ( i = 0; i < gridN; i++ )
			if ( !reach[i] && bad++ < 4 ) printf( "FALHOU: %s, %d itens: não dá para clicar no %d\n", it->window.name, gridN, i );
		// teclado: do primeiro ao último, sempre à vista
		it->cursorPos = 0;
		it->typeData.listbox->startPos = 0;
		Menu_ClearFocus( menu );
		it->window.flags |= WINDOW_HASFOCUS;
		for ( i = 1; i < gridN; i++ ) {
			gridSel = -1;
			Item_HandleKey( it, A_CURSOR_RIGHT, qtrue );
			GridPaint( menu, it );
			if ( ( gridSel != i || !gridDrawn[i] ) && bad++ < 4 ) printf( "FALHOU: %s, %d itens: seta para a direita %d, escolheu %d, à vista %d\n", it->window.name, gridN, i, gridSel, gridDrawn[i] );
		}
		if ( gridN > 1 && Item_HandleKey( it, A_CURSOR_RIGHT, qtrue ) && bad++ < 4 ) printf( "FALHOU: no fim, a seta não sai da lista\n" );
	}
	if ( bad ) { printf( "FALHOU: %s em %dx%d: %d erros em %d pontos\n", it->window.name, W, H, bad, points ); return 1; }
	return 0;
}
static void ClientState( uiClientState_t *cs ) { memset( cs, 0, sizeof( *cs ) ); cs->connState = getenv( "RS_REMOTE" ) ? CA_ACTIVE : CA_DISCONNECTED; }	// no servidor de outra pessoa
int main( int argc, char **argv ) {
	const char *overlayName = NULL;
	const char *menuFile, *menuName, *focus = NULL;
	menuDef_t *menu;
	pc_token_t tok;
	int i, frame;

	if ( argc < 8 ) { fprintf( stderr, "uso: pk3 dump w h idioma arquivo menu [foco] [grupos...]\n" ); return 1; }
	pk3 = argv[1];
	dump = fopen( argv[2], "w" );
	W = atoi( argv[3] ); H = atoi( argv[4] );
	lang = argv[5];
	{
		const char *base = strrchr( argv[2], '/' );
		char name[64];
		Q_strncpyz( name, base ? base + 1 : argv[2], sizeof( name ) );
		if ( strrchr( name, '.' ) ) *strrchr( name, '.' ) = 0;
		fprintf( dump, "SCENE %s %d %d\nFRAME\n", name, W, H );
	}
	menuFile = argv[6];
	menuName = argv[7];
	if ( argc > 8 && strcmp( argv[8], "-" ) ) focus = argv[8];

	imp.Print = Print;
	imp.Error = Err;
	imp.Milliseconds = Ms;
	imp.Cvar_Register = CvRegister;
	imp.Cvar_Update = CvUpdate;
	imp.Cvar_Set = CvSet;
	imp.Cvar_VariableValue = CvGetVal;
	imp.Cvar_VariableStringBuffer = CvGetStr;
	imp.Cvar_VariableValue = CvGetVal;
	imp.R_SetColor = SetColor;
	imp.R_DrawStretchPic = StretchPic;
	imp.R_RegisterShaderNoMip = RegShader;
	imp.FS_Open = FSOpen;
	imp.FS_Read = FSRead;
	imp.FS_Close = FSClose;
	imp.FS_Write = FSWrite;
	imp.FS_GetFileList = FSGetFileList;
	imp.SE_GetStringTextString = SE_Get;
	imp.PC_LoadSource = PCLoad;
	imp.PC_ReadToken = PCRead;
	imp.PC_FreeSource = PCFree;
	imp.PC_SourceFileAndLine = PCLine;
	imp.GetConfigString = GetConfigString;
	imp.R_RemapShader = (void *)Noop;
	imp.GetClientState = ClientState;
	{	// o resto do motor (modelos 3D, som, cinemáticas...) responde zero
		void **fp = (void **)&imp;
		size_t k;
		for ( k = 0; k < sizeof( imp ) / sizeof( void * ); k++ )
			if ( !fp[k] )
				fp[k] = (void *)Zero;
	}
	trap = &imp;

	dc.registerShaderNoMip = RegShader;
	dc.setColor = SetColor;
	dc.drawHandlePic = DrawHandlePic;
	dc.drawStretchPic = StretchPic;
	dc.fillRect = FillRect;
	dc.getCVarString = RS_UI_GetCvarString;
	dc.getCVarValue = RS_UI_GetCvarValue;
	dc.setCVar = RS_UI_SetCvar;
	dc.keynumToStringBuf = KeyName;
	dc.getBindingBuf = GetBinding;
	dc.Print = Print;
	dc.Error = Err;
	dc.registerSound = (void *)Zero;
	dc.executeText = (void *)Noop;
	dc.runScript = (void *)Noop;
	dc.deferScript = (void *)Zero;
	dc.startBackgroundTrack = (void *)Noop;
	dc.stopBackgroundTrack = (void *)Noop;
	dc.feederCount = FeederCount;
	dc.setOverstrikeMode = (void *)Noop;
	dc.getOverstrikeMode = (void *)Zero;
	dc.stopCinematic = (void *)Noop;
	dc.playCinematic = (void *)Zero;
	dc.drawCinematic = (void *)Noop;
	dc.runCinematicFrame = (void *)Noop;
	dc.ownerDrawItem = (void *)Noop;
	dc.ownerDrawVisible = NotFavorite;
	dc.getValue = (void *)Zero;
	dc.feederItemText = FeederText;
	dc.feederItemImage = FeederImage;
	dc.feederSelection = (void *)Zero;
	dc.registerModel = (void *)Zero;
	dc.modelBounds = (void *)Noop;
	dc.drawRect = (void *)Noop;
	dc.clearScene = (void *)Noop;
	dc.renderScene = (void *)Noop;
	dc.addRefEntityToScene = (void *)Noop;
	dc.startLocalSound = (void *)Noop;
	dc.glconfig.vidWidth = W;
	dc.glconfig.vidHeight = H;
	dc.whiteShader = Sh( "white" );
	dc.realTime = 1000;
	dc.frameTime = 16;
	Init_Display( &dc );
	String_Init();

	// cvars da prévia
	CvSet( "ui_rsLang", lang );
	CvSet( "name", "^5Peregrino" );
	CvSet( "model", "kyle/default" );
	CvSet( "rs_pbWindow", "150" ); CvSet( "rs_botSkill", "0" ); CvSet( "rs_hudStyle", "2" ); CvSet( "ui_rsPreset", "2" );
	CvSet( "rs_blockNormalMax", "2000" ); CvSet( "rs_postureDecay", "5" ); CvSet( "rs_breakDamageBonus", "50" );
	CvSet( "rs_hudRing", "1" ); CvSet( "rs_hudPosture", "1" ); CvSet( "rs_hudEnemy", "1" ); CvSet( "rs_hudText", "1" );
	CvSet( "rs_hudScale", "1" ); CvSet( "rs_hudChatScale", "1" ); CvSet( "r_mode", "-2" ); CvSet( "r_fullscreen", "1" ); CvSet( "com_maxfps", "125" );
	CvSet( "cg_fov", "97" ); CvSet( "r_gamma", "1.2" ); CvSet( "s_volume", "0.8" ); CvSet( "s_musicvolume", "0.25" );
	CvSet( "sensitivity", "6" ); CvSet( "cl_run", "1" ); CvSet( "g_gametype", "3" ); CvSet( "sv_running", "1" );
	CvSet( "ui_saber_type", "single" ); CvSet( "ui_saber_color", "blue" ); CvSet( "ui_saber2_color", "red" ); CvSet( "ui_rsRgbShow", "0" );
	CvSet( "rs_trail", "2" ); CvSet( "rs_trailTime", "18" ); CvSet( "rs_bladeGlow", "1" ); CvSet( "rs_bladeCore", "1" );
	CvSet( "rs_dismemberView", "2" ); CvSet( "rs_ragdoll", "1" ); CvSet( "rs_ragdollPush", "1" );
	CvSet( "ui_rsR1", "0" ); CvSet( "ui_rsG1", "255" ); CvSet( "ui_rsB1", "200" ); CvSet( "ui_rsR2", "255" ); CvSet( "ui_rsG2", "60" ); CvSet( "ui_rsB2", "200" );
	CvSet( "r_ext_texture_filter_anisotropic", "16" ); CvSet( "r_textureMode", "GL_LINEAR_MIPMAP_LINEAR" );
	{	// RS_CVARS="nome=valor;nome=valor": outros valores para uma prévia
		static char ov[8192];
		char *t, *eq;
		Q_strncpyz( ov, getenv( "RS_CVARS" ) ? getenv( "RS_CVARS" ) : "", sizeof( ov ) );
		for ( t = strtok( ov, ";" ); t; t = strtok( NULL, ";" ) )
			if ( ( eq = strchr( t, '=' ) ) != NULL ) { *eq = 0; CvSet( t, eq + 1 ); }
	}
	keyNames[200] = "MOUSE1"; keyNames[201] = "MOUSE2"; keyNames[202] = "MOUSE3"; keyNames['w'] = "W"; keyNames['s'] = "S";
	keyNames['a'] = "A"; keyNames['d'] = "D"; keyNames[' '] = "SPACE"; keyNames['c'] = "C"; keyNames['1'] = "1"; keyNames['l'] = "L";
	keyNames[150] = "F7"; keyNames['e'] = "E"; keyNames['f'] = "F";
	strcpy( binds[201], "+rs_block" ); strcpy( binds[202], "+altattack" ); strcpy( binds[150], "rs_menu" );
	strcpy( binds['1'], "weapon 1" ); strcpy( binds['l'], "saberAttackCycle" ); strcpy( binds[200], "+attack" );
	strcpy( binds['w'], "+forward" ); strcpy( binds['s'], "+back" ); strcpy( binds['a'], "+moveleft" ); strcpy( binds['d'], "+moveright" );
	strcpy( binds[' '], "+moveup" ); strcpy( binds['c'], "+movedown" ); strcpy( binds['e'], "+use" ); strcpy( binds['f'], "force_throw" );

	RS_UI_Init();
	LoadDefines( va( "%s/../../codemp/ui/menudef.h", pk3 ) );

	// "@rgb": confere a cor livre das lâminas (carregar, aplicar, cor comum mais parecida)
	if ( !strcmp( menuName, "@rgb" ) ) {
		static const struct { float c[3]; const char *want; } near[] = {
			{ { 1, 0, 0 }, "red" }, { { 0, 1, 0 }, "green" }, { { 0, 0, 1 }, "blue" }, { { 0.5f, 0.45f, 0 }, "yellow" }, { { 1, 0.5f, 0 }, "orange" }, { { 0.4f, 0, 0.6f }, "purple" }, { { 0, 0, 0 }, "blue" } };
		char b[64]; vec3_t rgb; int bad = 0, k;
		for ( k = 0; k < 7; k++ ) if ( strcmp( RS_UI_NearestColor( near[k].c ), near[k].want ) ) { printf( "FALHOU: cor parecida %d: %s\n", k, RS_UI_NearestColor( near[k].c ) ); bad++; }
		CvSet( "rs_rgb1", "10ff80" ); CvSet( "rs_rgb2", "xyz" ); CvSet( "ui_saber_color", "blue" ); CvSet( "ui_saber2_color", "red" );
		RS_UI_LoadRGB();
		CvGetStr( "ui_saber_color", b, sizeof( b ) ); if ( strcmp( b, "rgb" ) || CvGetVal( "ui_rsR1" ) != 16 || CvGetVal( "ui_rsG1" ) != 255 || CvGetVal( "ui_rsB1" ) != 128 ) { printf( "FALHOU: carregar a cor livre\n" ); bad++; }
		CvGetStr( "ui_saber2_color", b, sizeof( b ) ); if ( strcmp( b, "red" ) || RS_UI_BladeRGB( 1, rgb ) ) { printf( "FALHOU: cor inválida virou cor livre\n" ); bad++; }
		CvSet( "ui_rsR1", "255" ); CvSet( "ui_rsG1", "7" ); CvSet( "ui_rsB1", "300" );
		if ( strcmp( RS_UI_ApplyRGB( 0, "rgb" ), "purple" ) ) { printf( "FALHOU: cor comum ao aplicar: %s\n", RS_UI_ApplyRGB( 0, "rgb" ) ); bad++; }
		CvGetStr( "rs_rgb1", b, sizeof( b ) ); if ( strcmp( b, "FF07FF" ) ) { printf( "FALHOU: rs_rgb1 = %s\n", b ); bad++; }
		if ( strcmp( RS_UI_ApplyRGB( 0, "green" ), "green" ) ) bad++;
		CvGetStr( "rs_rgb1", b, sizeof( b ) ); if ( b[0] ) { printf( "FALHOU: cor comum não apagou a cor livre\n" ); bad++; }
		CvSet( "ui_saber_type", "dual" ); CvSet( "ui_saber_color", "rgb" ); CvSet( "ui_saber2_color", "rgb" ); RS_UI_Frame(); CvGetStr( "ui_rsRgbShow", b, sizeof( b ) ); if ( strcmp( b, "d12" ) ) { printf( "FALHOU: barras %s\n", b ); bad++; }
		CvSet( "ui_saber_type", "staff" ); RS_UI_Frame(); CvGetStr( "ui_rsRgbShow", b, sizeof( b ) ); if ( strcmp( b, "s1" ) ) { printf( "FALHOU: barras do bastão %s\n", b ); bad++; }
		printf( "cor livre no menu: %s\n", bad ? "falhas" : "ok" );
		return bad ? 1 : 0;
	}

	// tela de conexão: "@connect" no lugar do menu
	if ( !strcmp( menuName, "@connect" ) ) {
		uiClientState_t cs;
		memset( &cs, 0, sizeof( cs ) );
		cs.connState = CA_CHALLENGING;
		cs.connectPacketCount = 3;
		Q_strncpyz( cs.servername, "saberclub.net:29070", sizeof( cs.servername ) );
		Info_SetValueForKey( cs.updateInfoString, "motd", "Welcome to OpenJK" );
		{	// primeiro quadro (começa a contar o tempo da tela) fora do arquivo; depois, 9 s adiante
			FILE *real = dump;
			int k;
			dump = fopen( "/dev/null", "w" );
			dc.realTime = 1000 + 7000 * ( lang[0] == 'p' ? 1 : 0 );
			for ( k = 0; k < 9; k++, dc.realTime += 1000 )
				RS_UI_DrawConnect( &cs, qfalse );
			fclose( dump );
			dump = real;
		}
		RS_UI_DrawConnect( &cs, qfalse );
		fclose( dump );
		return 0;
	}

	if ( !PCLoad( menuFile, NULL ) ) { fprintf( stderr, "sem %s\n", menuFile ); return 1; }
	while ( PCRead( 1, &tok ) ) {
		if ( !Q_stricmp( tok.string, "menudef" ) )
			Menu_New( 1 );
		else if ( !Q_stricmp( tok.string, "assetGlobalDef" ) ) {
			int depth = 0;
			while ( PCRead( 1, &tok ) ) {
				if ( tok.string[0] == '{' ) depth++;
				if ( tok.string[0] == '}' && --depth == 0 ) break;
			}
		}
	}
	menu = Menus_FindByName( menuName );
	if ( !menu ) { fprintf( stderr, "menu %s não achado\n", menuName ); return 1; }
	{	// RS_OVERLAY="arquivo.menu:nome": uma tela antiga aberta por cima (véu de Menu_PaintAll)
		const char *ov = getenv( "RS_OVERLAY" );
		if ( ov && strchr( ov, ':' ) ) {
			char of[1024];
			Q_strncpyz( of, ov, sizeof( of ) );
			*strchr( of, ':' ) = '\0';
			overlayName = strchr( ov, ':' ) + 1;
			if ( !PCLoad( of, NULL ) ) { fprintf( stderr, "sem %s\n", of ); return 1; }
			while ( PCRead( 1, &tok ) ) {
				if ( !Q_stricmp( tok.string, "menudef" ) )
					Menu_New( 1 );
			}
		}
	}
	Controls_GetConfig();
	Menus_Activate( menu );
	for ( i = 0; i < menu->itemCount; i++ ) {	// prévia: um servidor escolhido
		if ( menu->items[i]->type == ITEM_TYPE_LISTBOX && (int)menu->items[i]->special == 2 )
			menu->items[i]->cursorPos = 0;
	}
	for ( i = 9; i < argc; i++ ) {
		int j;
		for ( j = 0; j < menu->itemCount; j++ ) {
			itemDef_t *it = menu->items[j];
			const char *g = it->window.group, *n = it->window.name, *a = argv[i][0] == '-' ? argv[i] + 1 : argv[i];
			qboolean hit = ( g && !Q_stricmp( g, a ) ) || ( n && !Q_stricmp( n, a ) );	// grupo ou nome
			if ( hit && argv[i][0] == '-' ) {
				it->window.flags &= ~WINDOW_VISIBLE;
				it->cvarFlags &= ~( CVAR_SHOW | CVAR_HIDE );	// a prévia manda mais que as cvars
			} else if ( hit ) {
				it->window.flags |= WINDOW_VISIBLE;
			}
		}
	}
	if ( focus ) {
		for ( i = 0; i < menu->itemCount; i++ ) {
			itemDef_t *it = menu->items[i];
			if ( it->window.name && !Q_stricmp( it->window.name, focus ) ) {
				dc.cursorx = it->window.rect.x + it->window.rect.w * 0.3f;
				dc.cursory = it->window.rect.y + it->window.rect.h * 0.5f;
				Menu_HandleMouseMove( menu, dc.cursorx, dc.cursory );
				break;
			}
		}
	}
	if ( getenv( "RS_GRID" ) ) {
		int bad = 0, n = 0;
		for ( i = 0; i < menu->itemCount; i++ ) {
			itemDef_t *it = menu->items[i];
			if ( it->rsStyle == RSS_IMAGELIST && ( n++, 1 ) ) {
				int k, *vis = calloc( menu->itemCount, sizeof( int ) );
				for ( k = 0; k < menu->itemCount; k++ ) {	// só a lista na tela
					vis[k] = menu->items[k]->window.flags & WINDOW_VISIBLE;
					menu->items[k]->window.flags &= ~( WINDOW_VISIBLE | WINDOW_HASFOCUS );
				}
				bad |= GridTest( menu, it );
				for ( k = 0; k < menu->itemCount; k++ )
					menu->items[k]->window.flags = ( menu->items[k]->window.flags & ~WINDOW_VISIBLE ) | vis[k];
				free( vis );
			}
		}
		return bad || !n;
	}
	// vários quadros: termina a entrada e a animação de foco; só o último vai para o arquivo
	for ( frame = 0; frame < 60; frame++ ) {
		FILE *real = dump;
		dc.realTime += 33;
		dc.frameTime = 33;
		if ( frame < 59 ) dump = fopen( "/dev/null", "w" );
		if ( overlayName ) {
			if ( frame == 0 ) Menus_OpenByName( overlayName );
			Menu_PaintAll();
		} else
		Menu_Paint( menu, qtrue );
		if ( frame < 59 ) { fclose( dump ); dump = real; }
	}
	if ( focus )
		RS_UI_DrawCursor();
	fclose( dump );
	return stretched ? 3 : 0;	// letra esticada = borrada
}
