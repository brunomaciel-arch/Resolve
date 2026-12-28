/*
RESOLVE 1.3.3 — desenho 2D falso para os testes: conta o que o código manda
desenhar (pics), junta os textos (allText) e, com dump aberto, grava tudo para
tests/resolve/draw_view.py montar a tela pixel a pixel com as imagens do pk3.
Precisa de -DRSD_TEST e da pasta do pk3 em RS_PK3 (padrão: resolve-assets/pk3).
*/
static FILE *dump;
static int pics, texts;
static char allText[16384];
static float curColor[4] = { 1, 1, 1, 1 }, lastColor[4] = { 1, 1, 1, 1 };
static float minX, maxX, minY, maxY;	/* tela virtual 640x480 */
static char dfNames[512][64];
static int dfCount;
static FILE *dfFiles[16];

static void DF_Reset( void ) { pics = texts = 0; allText[0] = 0; minX = minY = 9999; maxX = maxY = -9999; }
static qhandle_t DF_Reg( const char *n ) {
	int i;
	for ( i = 0; i < dfCount; i++ ) if ( !strcmp( dfNames[i], n ) ) return i + 1;
	if ( dfCount == 512 ) return 0;
	Q_strncpyz( dfNames[dfCount], n, sizeof( dfNames[0] ) );
	return ++dfCount;
}
static void DF_Color( const float *c ) { if ( c ) memcpy( curColor, c, sizeof( curColor ) ); else curColor[0] = curColor[1] = curColor[2] = curColor[3] = 1; }
static void DF_Note( float x0, float y0, float x1, float y1, qhandle_t s ) {
	const char *n = s > 0 && s <= dfCount ? dfNames[s - 1] : "";
	pics++;
	memcpy( lastColor, curColor, sizeof( lastColor ) );
	/* véus, placas e clarões passam da borda de propósito */
	if ( strstr( n, "rsd_veil" ) || strstr( n, "rsd_plate" ) || strstr( n, "rsd_edge" ) || strstr( n, "rsd_tint" ) ) return;
	if ( x0 < minX ) minX = x0;
	if ( x1 > maxX ) maxX = x1;
	if ( y0 < minY ) minY = y0;
	if ( y1 > maxY ) maxY = y1;
}
static void DF_Pic( float x, float y, float w, float h, float s1, float t1, float s2, float t2, qhandle_t s ) {
	DF_Note( x, y, x + w, y + h, s );
	if ( dump && s > 0 ) fprintf( dump, "S %.4f %.4f %.4f %.4f %.6f %.6f %.6f %.6f %.4f %.4f %.4f %.4f %s\n", x, y, w, h, s1, t1, s2, t2, curColor[0], curColor[1], curColor[2], curColor[3], dfNames[s - 1] );
}
static void DF_Rot( float x, float y, float w, float h, float s1, float t1, float s2, float t2, float a, qhandle_t s ) {
	DF_Note( x, y, x, y, s );
	if ( dump && s > 0 ) fprintf( dump, "R %.4f %.4f %.4f %.4f %.6f %.6f %.6f %.6f %.5f %.4f %.4f %.4f %.4f %s\n", x, y, w, h, s1, t1, s2, t2, a, curColor[0], curColor[1], curColor[2], curColor[3], dfNames[s - 1] );
}
void RSD_Trace( const char *t ) { texts++; Q_strcat( allText, sizeof( allText ), t ); Q_strcat( allText, sizeof( allText ), "|" ); }

void RSD_Stretched( const char *font, float px ) { printf( "FALHOU: letra ampliada (%s em %.0f px)\n", font, px ); exit( 1 ); }

static int DF_Open( const char *n, fileHandle_t *f, fsMode_t mode ) {
	char path[1024];
	const char *root = getenv( "RS_PK3" );
	int i;
	*f = 0;
	if ( mode != FS_READ ) return -1;
	snprintf( path, sizeof( path ), "%s/%s", root ? root : "resolve-assets/pk3", n );
	for ( i = 1; i < 16 && dfFiles[i]; i++ ) ;
	if ( i == 16 || !( dfFiles[i] = fopen( path, "rb" ) ) ) return -1;
	*f = i;
	fseek( dfFiles[i], 0, SEEK_END ); i = (int)ftell( dfFiles[*f] ); fseek( dfFiles[*f], 0, SEEK_SET );
	return i;
}
static void DF_Read( void *b, int len, fileHandle_t f ) { if ( f > 0 && f < 16 && dfFiles[f] && fread( b, 1, len, dfFiles[f] ) != (size_t)len ) memset( b, 0, len ); }
static void DF_Close( fileHandle_t f ) { if ( f > 0 && f < 16 && dfFiles[f] ) { fclose( dfFiles[f] ); dfFiles[f] = NULL; } }

#define DF_INSTALL( t ) do { \
	(t).R_RegisterShaderNoMip = (void *)DF_Reg; (t).R_SetColor = (void *)DF_Color; (t).R_DrawStretchPic = (void *)DF_Pic; (t).R_DrawRotatePic2 = (void *)DF_Rot; \
	(t).FS_Open = (void *)DF_Open; (t).FS_Read = (void *)DF_Read; (t).FS_Close = (void *)DF_Close; } while ( 0 )
