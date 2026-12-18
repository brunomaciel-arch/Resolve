/*
RESOLVE — prévia dos menus novos fora do jogo.

Carrega os .menu de verdade com o leitor de menus do jogo (ui_shared.c) e desenha com
o código de verdade (ui_rs.c). O "motor" daqui é falso, mas faz o texto como o
renderizador do OpenJK (codemp/rd-common/tr_font.cpp): lê os .fontdat, escolhe a
variante _sharpN pela altura da tela e grava cada letra como um retângulo com as
coordenadas da imagem. tests/resolve/ui_preview.py desenha esses retângulos com as
imagens reais do pk3.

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

static const char *pk3;
static FILE *dump;
static int W = 1920, H = 1080;
static const char *lang = "en";
static vec4_t curColor = { 1, 1, 1, 1 };

// ---------------------------------------------------------------- nomes de shader
#define MAX_SH 512
static char shNames[MAX_SH][64];
static int shCount = 1;
static qhandle_t Sh( const char *name ) {
	int i;
	for ( i = 1; i < shCount; i++ )
		if ( !Q_stricmp( shNames[i], name ) )
			return i;
	Q_strncpyz( shNames[shCount], name, 64 );
	return shCount++;
}

// ---------------------------------------------------------------- fontes (como tr_font.cpp)
typedef struct { short width, height, horizAdvance, horizOffset; int baseline; float s, t, s2, t2; } glyph_t;
typedef struct { glyph_t g[256]; short point, height, asc, desc, korean; } fontdat_t;
typedef struct font_s { char name[64]; fontdat_t d; qhandle_t sh; struct font_s *var[8]; int nvar; } font_t;
static font_t fonts[64];
static int fontCount = 1;

static qboolean LoadFontdat( const char *name, fontdat_t *d ) {
	char path[512];
	FILE *f;
	size_t n;
	Com_sprintf( path, sizeof( path ), "%s/fonts/%s.fontdat", pk3, name );
	f = fopen( path, "rb" );
	if ( !f )
		return qfalse;
	n = fread( d, 1, sizeof( *d ), f );
	fclose( f );
	return n >= 7178;
}

static qhandle_t RegisterFont( const char *name ) {
	font_t *f = &fonts[fontCount];
	int i;
	if ( !LoadFontdat( name, &f->d ) )
		return 0;	// fonte do jogo original: fora da prévia
	Q_strncpyz( f->name, name, sizeof( f->name ) );
	f->sh = Sh( va( "fonts/%s", name ) );
	fontCount++;
	for ( i = 0; i < 8; i++ ) {
		font_t *v = &fonts[fontCount];
		char vn[64];
		Com_sprintf( vn, sizeof( vn ), "%s_sharp%d", name, i + 1 );
		if ( !LoadFontdat( vn, &v->d ) )
			break;
		Q_strncpyz( v->name, vn, sizeof( v->name ) );
		v->sh = Sh( va( "fonts/%s", vn ) );
		f->var[f->nvar++] = v;
		fontCount++;
	}
	return f - fonts;
}

static font_t *Variant( font_t *f, float *scale ) {
	int req = f->d.point * *scale * 1.0f * ( H / 480.0f ), i;
	font_t *v = NULL;
	if ( !f->nvar || req <= f->d.point )
		return f;
	for ( i = 0; i < f->nvar; i++ ) {
		v = f->var[i];
		if ( req <= v->d.point )
			break;
	}
	*scale *= (float)f->d.point / v->d.point;
	return v;
}

static float StrLen( const char *s, int h, float scale ) {
	font_t *f = &fonts[h & 0xffffff];
	float w = 0, mx = 0;
	if ( !h || !f->name[0] )
		return strlen( s ) * 8 * scale;
	f = Variant( f, &scale );
	for ( ; *s; s++ ) {
		unsigned char c = *s;
		if ( c == '^' && s[1] >= '0' && s[1] <= '9' ) { s++; continue; }
		if ( c == '\n' ) { w = 0; continue; }
		w += f->d.g[c].horizAdvance * scale;
		if ( w > mx ) mx = w;
	}
	return mx;
}
static int StrLenI( const char *s, const int h, const float scale ) { return (int)ceilf( StrLen( s, h, scale ) ); }
static float StrLenF( const char *s, const int h, const float scale ) { return StrLen( s, h, scale ); }
static int HeightPixels( const int h, const float scale ) {
	float sc = scale;
	font_t *f = &fonts[h & 0xffffff];
	if ( !f->name[0] ) return 18 * scale;
	f = Variant( f, &sc );
	return f->d.point * sc;
}

static void Quad( float x, float y, float w, float h, float s0, float t0, float s1, float t1, qhandle_t sh, const float *c ) {
	fprintf( dump, "Q %.4f %.4f %.4f %.4f %.5f %.5f %.5f %.5f %.4f %.4f %.4f %.4f %s\n", x, y, w, h, s0, t0, s1, t1,
		c[0], c[1], c[2], c[3], shNames[sh] );
}

static void DrawString( int ox, int oy, const char *s, const float *rgba, const int iFont, int limit, const float scaleIn ) {
	float scale = scaleIn, fx, foy;
	font_t *f = &fonts[iFont & 0xffffff];
	vec4_t col;
	if ( !f->name[0] ) return;
	f = Variant( f, &scale );
	{
		int i;
		for ( i = 0; i < 4; i++ )
			col[i] = rgba ? rgba[i] : 1.0f;
	}
	fx = ox;
	foy = oy + ( f->d.height - ( f->d.desc >> 1 ) ) * scale;
	for ( ; *s; s++ ) {
		unsigned char c = *s;
		const glyph_t *g;
		if ( c == '^' && s[1] >= '0' && s[1] <= '9' ) { s++; continue; }
		if ( c == ' ' ) { fx += f->d.g[' '].horizAdvance * scale; continue; }
		g = &f->d.g[c];
		if ( !g->width ) g = &f->d.g['.'];
		Quad( fx + g->horizOffset * scale, foy - g->baseline * scale, g->width * scale, g->height * scale,
			g->s, g->t, g->s2, g->t2, f->sh, col );
		fx += g->horizAdvance * scale;
	}
}

// ---------------------------------------------------------------- motor falso
static void SetColor( const float *c ) {
	int i;
	for ( i = 0; i < 4; i++ )
		curColor[i] = c ? c[i] : 1.0f;
}
static void StretchPic( float x, float y, float w, float h, float s0, float t0, float s1, float t1, qhandle_t sh ) {
	Quad( x, y, w, h, s0, t0, s1, t1, sh, curColor );
}
static void DrawHandlePic( float x, float y, float w, float h, qhandle_t sh ) { StretchPic( x, y, w, h, 0, 0, 1, 1, sh ); }
static void FillRect( float x, float y, float w, float h, const float *c ) { SetColor( c ); StretchPic( x, y, w, h, 0, 0, 0, 0, Sh( "white" ) ); SetColor( NULL ); }
static qhandle_t RegShader( const char *n ) { return Sh( n ); }

// cvars
typedef struct { char name[64], value[256]; } cv_t;
static cv_t cvars[256];
static int cvCount;
static cv_t *CvFind( const char *n, qboolean create ) {
	int i;
	for ( i = 0; i < cvCount; i++ ) if ( !Q_stricmp( cvars[i].name, n ) ) return &cvars[i];
	if ( !create ) return NULL;
	Q_strncpyz( cvars[cvCount].name, n, 64 );
	return &cvars[cvCount++];
}
static void CvSet( const char *n, const char *v ) { Q_strncpyz( CvFind( n, qtrue )->value, v, 256 ); }
static void CvGetStr( const char *n, char *b, int sz ) { cv_t *c = CvFind( n, qfalse ); Q_strncpyz( b, c ? c->value : "", sz ); }
static float CvGetVal( const char *n ) { cv_t *c = CvFind( n, qfalse ); return c ? atof( c->value ) : 0; }
static void CvRegister( vmCvar_t *vc, const char *n, const char *def, uint32_t flags ) {
	cv_t *c = CvFind( n, qfalse );
	if ( !c ) { CvSet( n, def ); c = CvFind( n, qfalse ); }
	Q_strncpyz( vc->string, c->value, sizeof( vc->string ) );
	vc->integer = atoi( c->value );
	vc->value = atof( c->value );
	vc->handle = c - cvars;
}
static void CvUpdate( vmCvar_t *vc ) {
	cv_t *c = &cvars[vc->handle];
	Q_strncpyz( vc->string, c->value, sizeof( vc->string ) );
	vc->integer = atoi( c->value );
	vc->value = atof( c->value );
}

// teclas
static const char *keyNames[256];
static char binds[256][64];
static void KeyName( int k, char *b, int sz ) { Q_strncpyz( b, ( k >= 0 && k < 256 && keyNames[k] ) ? keyNames[k] : va( "KEY%d", k ), sz ); }
static void GetBinding( int k, char *b, int sz ) { Q_strncpyz( b, ( k >= 0 && k < 256 ) ? binds[k] : "", sz ); }

// textos: o gancho de tradução do ui_rs.c chama este quando a tabela não tem
static qboolean SE_Get( const char *ref, char *b, int sz ) { Q_strncpyz( b, ref, sz ); return qfalse; }

// arquivos (só os do pk3)
static FILE *files[16];
static int FSOpen( const char *qpath, fileHandle_t *fh, fsMode_t mode ) {
	char path[512];
	FILE *f;
	int i;
	Com_sprintf( path, sizeof( path ), "%s/%s", pk3, qpath );
	f = fopen( path, "rb" );
	*fh = 0;
	if ( !f ) {
		if ( strstr( qpath, "levelshots/mp/ffa" ) ) return 1;	// finge que há fotos de mapa
		return -1;
	}
	for ( i = 1; i < 16; i++ ) if ( !files[i] ) { files[i] = f; *fh = i; break; }
	fseek( f, 0, SEEK_END ); i = ftell( f ); fseek( f, 0, SEEK_SET );
	return i;
}
static int FSRead( void *b, int len, fileHandle_t f ) { return files[f] ? fread( b, 1, len, files[f] ) : 0; }
static void FSClose( fileHandle_t f ) { if ( files[f] ) fclose( files[f] ); files[f] = NULL; }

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
		Q_strncpyz( b, "\\sv_hostname\\^5Yavin ^7Saber Club\\mapname\\mp/ffa3\\g_gametype\\3", sz );
	else
		Q_strncpyz( b, "\\rs_enable\\1\\rs_pbWindow\\100\\rs_blockNormalMax\\1500\\rs_postureDecay\\2\\rs_breakTime\\3000", sz );
	return 1;
}
static void PrintImpl( const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); }
static NORETURN void ErrorImpl( int level, const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); exit( 3 ); }
void (*Com_Printf)( const char *msg, ... ) = PrintImpl;
NORETURN_PTR void (*Com_Error)( int level, const char *error, ... ) = ErrorImpl;
static void Print( const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); }
static NORETURN void Err( int lvl, const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); exit( 2 ); }
static void Noop( void ) {}
static int Zero( void ) { return 0; }

// texto dos menus originais: como Text_Paint do ui_main.c, com a troca de fontes do tema
static int FontFor( int iMenuFont, float *scale ) { int h = RS_UI_FontHandle( iMenuFont, scale ); return h ? h : 0; }
static void DrawText( float x, float y, float scale, vec4_t color, const char *text, float adjust, int limit, int style, int iMenuFont ) {
	int h = FontFor( iMenuFont, &scale );
	char buf[1024];
	if ( text && text[0] == '@' ) { trap->SE_GetStringTextString( text + 1, buf, sizeof( buf ) ); text = buf; }
	DrawString( x, y, text, color, h, limit, scale );
}
static int TextWidth( const char *text, float scale, int iMenuFont ) { int h = FontFor( iMenuFont, &scale ); return StrLenI( text, h, scale ); }
static int TextHeight( const char *text, float scale, int iMenuFont ) { int h = FontFor( iMenuFont, &scale ); return HeightPixels( h, scale ); }
static int One( void ) { return 1; }
static const char *Empty( void ) { return ""; }

static uiImport_t imp;
uiImport_t *trap;
static displayContextDef_t dc;

int main( int argc, char **argv ) {
	const char *menuFile, *menuName, *focus = NULL;
	menuDef_t *menu;
	pc_token_t tok;
	int i, frame;

	if ( argc < 8 ) { fprintf( stderr, "uso: pk3 dump w h idioma arquivo menu [foco] [grupos...]\n" ); return 1; }
	pk3 = argv[1];
	dump = fopen( argv[2], "w" );
	W = atoi( argv[3] ); H = atoi( argv[4] );
	lang = argv[5];
	menuFile = argv[6];
	menuName = argv[7];
	if ( argc > 8 && strcmp( argv[8], "-" ) ) focus = argv[8];

	imp.Print = Print;
	imp.Error = Err;
	imp.Milliseconds = Ms;
	imp.Cvar_Register = CvRegister;
	imp.Cvar_Update = CvUpdate;
	imp.Cvar_Set = CvSet;
	imp.Cvar_VariableStringBuffer = CvGetStr;
	imp.Cvar_VariableValue = CvGetVal;
	imp.R_RegisterFont = RegisterFont;
	imp.R_Font_StrLenPixels = StrLenI;
	imp.ext.R_Font_StrLenPixels = StrLenF;
	imp.R_Font_HeightPixels = HeightPixels;
	imp.R_Font_DrawString = DrawString;
	imp.R_SetColor = SetColor;
	imp.R_DrawStretchPic = StretchPic;
	imp.R_RegisterShaderNoMip = RegShader;
	imp.FS_Open = FSOpen;
	imp.FS_Read = FSRead;
	imp.FS_Close = FSClose;
	imp.SE_GetStringTextString = SE_Get;
	imp.PC_LoadSource = PCLoad;
	imp.PC_ReadToken = PCRead;
	imp.PC_FreeSource = PCFree;
	imp.PC_SourceFileAndLine = PCLine;
	imp.GetConfigString = GetConfigString;
	trap = &imp;

	dc.registerShaderNoMip = RegShader;
	dc.setColor = SetColor;
	dc.drawHandlePic = DrawHandlePic;
	dc.drawStretchPic = StretchPic;
	dc.fillRect = FillRect;
	dc.getCVarString = CvGetStr;
	dc.getCVarValue = CvGetVal;
	dc.setCVar = CvSet;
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
	dc.feederCount = (void *)Zero;
	dc.setOverstrikeMode = (void *)Noop;
	dc.getOverstrikeMode = (void *)Zero;
	dc.textWidth = TextWidth;
	dc.textHeight = TextHeight;
	dc.drawText = DrawText;
	dc.stopCinematic = (void *)Noop;
	dc.playCinematic = (void *)Zero;
	dc.drawCinematic = (void *)Noop;
	dc.runCinematicFrame = (void *)Noop;
	dc.ownerDrawItem = (void *)Noop;
	dc.ownerDrawVisible = (void *)One;
	dc.getValue = (void *)Zero;
	dc.feederItemText = (void *)Empty;
	dc.feederItemImage = (void *)Zero;
	dc.feederSelection = (void *)Zero;
	dc.registerModel = (void *)Zero;
	dc.modelBounds = (void *)Noop;
	dc.drawRect = (void *)Noop;
	dc.startLocalSound = (void *)Noop;
	dc.glconfig.vidWidth = W;
	dc.glconfig.vidHeight = H;
	dc.whiteShader = Sh( "white" );
	dc.realTime = 1000;
	dc.frameTime = 16;
	Init_Display( &dc );
	String_Init();

	// cvars da prévia
	CvSet( "ui_rsTheme", "1" );
	CvSet( "ui_rsLang", lang );
	CvSet( "name", "^1Sol^7Vulpes" );
	CvSet( "model", "kyle/default" );
	CvSet( "rs_pbWindow", "150" ); CvSet( "rs_botSkill", "0" ); CvSet( "rs_hudStyle", "2" ); CvSet( "ui_rsPreset", "2" );
	CvSet( "rs_blockNormalMax", "2000" ); CvSet( "rs_postureDecay", "3" ); CvSet( "rs_breakDamageBonus", "50" );
	CvSet( "rs_hudRing", "1" ); CvSet( "rs_hudPosture", "1" ); CvSet( "rs_hudEnemy", "1" ); CvSet( "rs_hudText", "1" );
	CvSet( "rs_hudScale", "1" ); CvSet( "r_mode", "-2" ); CvSet( "r_fullscreen", "1" ); CvSet( "com_maxfps", "125" );
	CvSet( "cg_fov", "97" ); CvSet( "r_gamma", "1.2" ); CvSet( "s_volume", "0.8" ); CvSet( "s_musicvolume", "0.25" );
	CvSet( "sensitivity", "6" ); CvSet( "cl_run", "1" ); CvSet( "g_gametype", "3" ); CvSet( "sv_running", "1" );
	CvSet( "r_ext_texture_filter_anisotropic", "16" ); CvSet( "r_textureMode", "GL_LINEAR_MIPMAP_LINEAR" );
	keyNames[200] = "MOUSE1"; keyNames[201] = "MOUSE2"; keyNames[202] = "MOUSE3"; keyNames['w'] = "W"; keyNames['s'] = "S";
	keyNames['a'] = "A"; keyNames['d'] = "D"; keyNames[' '] = "SPACE"; keyNames['c'] = "C"; keyNames['1'] = "1"; keyNames['l'] = "L";
	keyNames[150] = "F7"; keyNames['e'] = "E"; keyNames['f'] = "F";
	strcpy( binds[201], "+rs_block" ); strcpy( binds[202], "+altattack" ); strcpy( binds[150], "rs_menu" );
	strcpy( binds['1'], "weapon 1" ); strcpy( binds['l'], "saberAttackCycle" ); strcpy( binds[200], "+attack" );
	strcpy( binds['w'], "+forward" ); strcpy( binds['s'], "+back" ); strcpy( binds['a'], "+moveleft" ); strcpy( binds['d'], "+moveright" );
	strcpy( binds[' '], "+moveup" ); strcpy( binds['c'], "+movedown" ); strcpy( binds['e'], "+use" ); strcpy( binds['f'], "force_throw" );

	RS_UI_Init();
	LoadDefines( va( "%s/../../codemp/ui/menudef.h", pk3 ) );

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
	Controls_GetConfig();
	Menus_Activate( menu );
	for ( i = 9; i < argc; i++ ) {
		int j;
		for ( j = 0; j < menu->itemCount; j++ ) {
			itemDef_t *it = menu->items[j];
			if ( it->window.group && !Q_stricmp( it->window.group, argv[i] ) )
				it->window.flags |= WINDOW_VISIBLE;
			else if ( it->window.group && !Q_stricmpn( argv[i], "-", 1 ) && !Q_stricmp( it->window.group, argv[i] + 1 ) )
				it->window.flags &= ~WINDOW_VISIBLE;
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
	// vários quadros: termina a entrada e a animação de foco; só o último vai para o arquivo
	for ( frame = 0; frame < 60; frame++ ) {
		FILE *real = dump;
		dc.realTime += 33;
		dc.frameTime = 33;
		if ( frame < 59 ) dump = fopen( "/dev/null", "w" );
		Menu_Paint( menu, qtrue );
		if ( frame < 59 ) { fclose( dump ); dump = real; }
	}
	if ( focus )
		RS_UI_DrawCursor();
	fclose( dump );
	return 0;
}
