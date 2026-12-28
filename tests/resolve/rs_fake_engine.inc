/*
RESOLVE — motor falso das prévias: retângulos gravados num arquivo (tests/resolve/draw_view.py monta a imagem), cvars e arquivos do pk3. Incluído por rs_ui_preview.c e rs_photo_test.c, que
declaram antes: pk3, dump, W, H e curColor.
*/
#include <dirent.h>
#include <sys/stat.h>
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

// o desenho das letras é do próprio mod (ui/rs_draw.c); aqui só se confere se alguma saiu ampliada
static int stretched;	// letras desenhadas maiores do que foram feitas (borradas): o mod não pode deixar
void RSD_Trace( const char *text ) {}
void RSD_Stretched( const char *font, float px ) {
	if ( !stretched++ )
		fprintf( stderr, "letra ampliada: %s em %.1f px\n", font, px );
}

static void Quad( float x, float y, float w, float h, float s0, float t0, float s1, float t1, qhandle_t sh, const float *c ) {
	fprintf( dump, "S %.4f %.4f %.4f %.4f %.5f %.5f %.5f %.5f %.4f %.4f %.4f %.4f %s\n", x, y, w, h, s0, t0, s1, t1,
		c[0], c[1], c[2], c[3], shNames[sh] );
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
typedef struct { char name[64], value[4096]; } cv_t;
static cv_t cvars[2048];
static int cvCount;
static cv_t *CvFind( const char *n, qboolean create ) {
	int i;
	for ( i = 0; i < cvCount; i++ ) if ( !Q_stricmp( cvars[i].name, n ) ) return &cvars[i];
	if ( !create ) return NULL;
	Q_strncpyz( cvars[cvCount].name, n, 64 );
	return &cvars[cvCount++];
}
static void CvSet( const char *n, const char *v ) { Q_strncpyz( CvFind( n, qtrue )->value, v, 4096 ); }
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

// arquivos: RS_FAKE_HOME (pasta do mod do usuário, maior prioridade; é onde se grava), o pk3,
// e RS_FAKE_BASE (o jogo base, menor prioridade)
static FILE *files[16];
static const char *FakeDir( int which ) {
	const char *d = which == 0 ? getenv( "RS_FAKE_HOME" ) : which == 1 ? pk3 : getenv( "RS_FAKE_BASE" );
	return d && d[0] ? d : NULL;
}
static void MkDirs( char *path ) {
	char *p;
	for ( p = path + 1; *p; p++ ) {
		if ( *p == '/' ) {
			*p = 0;
			mkdir( path, 0755 );
			*p = '/';
		}
	}
}
static int FSOpen( const char *qpath, fileHandle_t *fh, fsMode_t mode ) {
	char path[512];
	FILE *f = NULL;
	int i, w;
	*fh = 0;
	if ( mode == FS_WRITE ) {
		if ( !FakeDir( 0 ) ) return -1;
		Com_sprintf( path, sizeof( path ), "%s/%s", FakeDir( 0 ), qpath );
		MkDirs( path );
		f = fopen( path, "wb" );
		if ( !f ) return -1;
		for ( i = 1; i < 16; i++ ) if ( !files[i] ) { files[i] = f; *fh = i; break; }
		return 0;
	}
	for ( w = 0; w < 3 && !f; w++ ) {
		if ( !FakeDir( w ) ) continue;
		Com_sprintf( path, sizeof( path ), "%s/%s", FakeDir( w ), qpath );
		f = fopen( path, "rb" );
	}
	if ( !f ) {
		if ( strstr( qpath, "levelshots/mp/ffa" ) ) return 1;	// finge que há fotos de mapa
		return -1;
	}
	for ( i = 1; i < 16; i++ ) if ( !files[i] ) { files[i] = f; *fh = i; break; }
	fseek( f, 0, SEEK_END ); i = ftell( f ); fseek( f, 0, SEEK_SET );
	return i;
}
static int FSWrite( const void *b, int len, fileHandle_t f ) { return files[f] ? fwrite( b, 1, len, files[f] ) : 0; }
static int FSGetFileList( const char *dir, const char *ext, char *buf, int size ) {
	int w, n = 0, used = 0;
	buf[0] = 0;
	for ( w = 0; w < 3; w++ ) {
		char path[512];
		DIR *d;
		struct dirent *e;
		if ( !FakeDir( w ) ) continue;
		Com_sprintf( path, sizeof( path ), "%s/%s", FakeDir( w ), dir );
		d = opendir( path );
		if ( !d ) continue;
		while ( ( e = readdir( d ) ) ) {
			const char *p;
			int len = strlen( e->d_name ), dup = 0;
			if ( len <= (int)strlen( ext ) || Q_stricmp( e->d_name + len - strlen( ext ), ext ) ) continue;
			for ( p = buf; p < buf + used; p += strlen( p ) + 1 )
				if ( !Q_stricmp( p, e->d_name ) ) dup = 1;
			if ( dup || used + len + 1 >= size ) continue;
			strcpy( buf + used, e->d_name );
			used += len + 1;
			n++;
		}
		closedir( d );
	}
	return n;
}
static int FSRead( void *b, int len, fileHandle_t f ) { return files[f] ? fread( b, 1, len, files[f] ) : 0; }
static void FSClose( fileHandle_t f ) { if ( files[f] ) fclose( files[f] ); files[f] = NULL; }

