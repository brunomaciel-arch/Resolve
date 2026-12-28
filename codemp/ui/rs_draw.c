// RESOLVE 1.3.3: desenho da HUD e da interface refinadas (ver rs_draw.h)

#ifdef UI_BUILD
	#include "ui/ui_local.h"
#else
	#include "cgame/cg_local.h"
#endif
#include "ui/rs_draw.h"
#include "ui/rs_fonts.h"
#include "qcommon/qfiles.h"

const vec4_t rsdInk		= { 0.043f, 0.059f, 0.078f, 1.0f };	// #0B0F14
const vec4_t rsdCyan	= { 0.247f, 0.878f, 1.000f, 1.0f };	// #3FE0FF
const vec4_t rsdWhite	= { 0.949f, 0.965f, 0.980f, 1.0f };	// #F2F6FA
const vec4_t rsdAmber	= { 1.000f, 0.690f, 0.125f, 1.0f };	// #FFB020
const vec4_t rsdRed		= { 1.000f, 0.231f, 0.306f, 1.0f };	// #FF3B4E
const vec4_t rsdViolet	= { 0.741f, 0.522f, 1.000f, 1.0f };	// #BD85FF
const vec4_t rsdOrange	= { 1.000f, 0.478f, 0.161f, 1.0f };	// #FF7A29
const vec4_t rsdBlue	= { 0.298f, 0.553f, 1.000f, 1.0f };	// #4C8DFF
// as cores que os jogadores usam nos nomes (^0 a ^9): as mesmas, num tom que se lê sobre qualquer cena
static const vec4_t rsdCodes[10] = {
	{ 0.420f, 0.455f, 0.500f, 1.0f }, { 1.000f, 0.260f, 0.300f, 1.0f }, { 0.340f, 0.900f, 0.480f, 1.0f }, { 1.000f, 0.850f, 0.260f, 1.0f }, { 0.360f, 0.560f, 1.000f, 1.0f },
	{ 0.247f, 0.878f, 1.000f, 1.0f }, { 1.000f, 0.420f, 0.860f, 1.0f }, { 0.949f, 0.965f, 0.980f, 1.0f }, { 1.000f, 0.560f, 0.200f, 1.0f }, { 0.660f, 0.690f, 0.730f, 1.0f },
};
const vec4_t rsdBlack	= { 0.020f, 0.031f, 0.047f, 1.0f };	// #05080C (véu, contorno)

rsdImages_t rsdImg;

/*
===========================================================================
Medidas
===========================================================================
*/

static float	rsdW = 1920.0f, rsdH = 1080.0f;		// tela, em pixels
static float	rsdVx = 640.0f / 1920.0f, rsdVy = 480.0f / 1080.0f;	// pixel -> tela virtual do motor
static float	rsdBaseK = 1.0f;					// pixels por unidade, com escala 1
static float	rsdKs = 1.0f, rsdOx, rsdOy;			// pixel = medida * rsdKs + rsdO
static int		rsdKeyW, rsdKeyH;

static void RSD_LoadImages( void );

void RSD_View( rsdAlign_t ax, rsdAlign_t ay, float scale, float dx, float dy ) {
	const float refX = ax == RSD_LEFT ? 0.0f : ax == RSD_MID ? 960.0f : 1920.0f;
	const float refY = ay == RSD_LEFT ? 0.0f : ay == RSD_MID ? 540.0f : 1080.0f;

	rsdKs = rsdBaseK * scale;
	rsdOx = ( ax == RSD_LEFT ? 0.0f : ax == RSD_MID ? rsdW * 0.5f : rsdW ) + dx * rsdBaseK - refX * rsdKs;
	rsdOy = ( ay == RSD_LEFT ? 0.0f : ay == RSD_MID ? rsdH * 0.5f : rsdH ) + dy * rsdBaseK - refY * rsdKs;
}

/*
Telas inteiras (menus, carregamento): o desenho de 1920x1080 sempre cabe todo na tela, no
centro e na maior escala possível. Em 4:3 sobra em cima e embaixo; em 21:9, dos lados.
*/
void RSD_Page( void ) {
	rsdKs = rsdW / 1920.0f < rsdH / 1080.0f ? rsdW / 1920.0f : rsdH / 1080.0f;
	rsdOx = floorf( ( rsdW - 1920.0f * rsdKs ) * 0.5f );
	rsdOy = floorf( ( rsdH - 1080.0f * rsdKs ) * 0.5f );
}

// a mesma escala, para o RSD_View de telas presas nos cantos
float RSD_PageScale( void ) {
	const float k = rsdW / 1920.0f < rsdH / 1080.0f ? rsdW / 1920.0f : rsdH / 1080.0f;

	return k / rsdBaseK;
}

void RSD_Zoom( float cx, float cy, float zoom ) {
	const float px = cx * rsdKs + rsdOx, py = cy * rsdKs + rsdOy;

	rsdKs *= zoom;
	rsdOx = px - cx * rsdKs;
	rsdOy = py - cy * rsdKs;
}

void RSD_Screen( int width, int height, qboolean reload ) {
	if ( width <= 0 || height <= 0 )
		return;
	if ( width != rsdKeyW || height != rsdKeyH || reload || !rsdImg.white ) {
		rsdKeyW = width;
		rsdKeyH = height;
		rsdW = (float)width;
		rsdH = (float)height;
		rsdVx = 640.0f / rsdW;
		rsdVy = 480.0f / rsdH;
		rsdBaseK = rsdH / 1080.0f;
		if ( rsdW / rsdBaseK < 1600.0f )	// 4:3 e 5:4: encolhe um pouco para os cantos não baterem no centro
			rsdBaseK = rsdW / 1600.0f;
		RSD_LoadImages();
	}
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
}

float RSD_K( void ) { return rsdKs; }
float RSD_Left( void ) { return -rsdOx / rsdKs; }
float RSD_RightEdge( void ) { return ( rsdW - rsdOx ) / rsdKs; }
float RSD_Top( void ) { return -rsdOy / rsdKs; }
float RSD_Bottom( void ) { return ( rsdH - rsdOy ) / rsdKs; }

void RSD_ToScreen( float *x, float *y ) {
	*x = *x * rsdKs + rsdOx;
	*y = *y * rsdKs + rsdOy;
}

void RSD_FromVirtual( float *x, float *y ) {
	*x = ( *x / rsdVx - rsdOx ) / rsdKs;
	*y = ( *y / rsdVy - rsdOy ) / rsdKs;
}

void RSD_ToVirtual( float *x, float *y ) {
	*x = ( *x * rsdKs + rsdOx ) * rsdVx;
	*y = ( *y * rsdKs + rsdOy ) * rsdVy;
}

/*
===========================================================================
Formas
===========================================================================
*/

static void RSD_LoadImages( void ) {
	memset( &rsdImg, 0, sizeof( rsdImg ) );
	#define RSD_IMG( field, name ) rsdImg.field = trap->R_RegisterShaderNoMip( "gfx/rs/" name )
	RSD_IMG( dia, "rsd_dia" );		RSD_IMG( cap, "rsd_cap" );		RSD_IMG( cap2, "rsd_cap2" );
	RSD_IMG( disc, "rsd_disc" );	RSD_IMG( tri, "rsd_tri" );		RSD_IMG( ship, "rsd_ship" );	RSD_IMG( triR, "rsd_trir" );
	RSD_IMG( veil, "rsd_veil" );	RSD_IMG( plate, "rsd_plate" );	RSD_IMG( edge, "rsd_edge" );
	RSD_IMG( tint, "rsd_tint" );	RSD_IMG( gradH, "rsd_gradh" );	RSD_IMG( gradV, "rsd_gradv" );
	RSD_IMG( beam, "rsd_beam" );	RSD_IMG( line, "rsd_line" );	RSD_IMG( lineV, "rsd_linev" );
	#undef RSD_IMG
	rsdImg.white = trap->R_RegisterShaderNoMip( "white" );
}

static qboolean RSD_Color( const vec4_t color, float alpha ) {
	vec4_t c;

	c[3] = color[3] * alpha;
	if ( c[3] < 0.004f )
		return qfalse;
	if ( c[3] > 1.0f )
		c[3] = 1.0f;
	c[0] = color[0];
	c[1] = color[1];
	c[2] = color[2];
	trap->R_SetColor( c );
	return qtrue;
}

// daqui para baixo, em pixels da tela
static void RSD_Px( float x, float y, float w, float h, float s1, float t1, float s2, float t2, qhandle_t image ) {
	if ( w > 0.0f && h > 0.0f )
		trap->R_DrawStretchPic( x * rsdVx, y * rsdVy, w * rsdVx, h * rsdVy, s1, t1, s2, t2, image );
}

#define RSD_SNAP( v )	floorf( ( v ) + 0.5f )

// lado esquerdo e direito em pixels inteiros, com pelo menos 1 pixel
static void RSD_SnapSpan( float a, float b, float *pa, float *pb ) {
	*pa = RSD_SNAP( a );
	*pb = RSD_SNAP( b );
	if ( *pb <= *pa && b > a )
		*pb = *pa + 1.0f;
}

void RSD_Rect( float x, float y, float w, float h, const vec4_t color, float alpha ) {
	float x0, x1, y0, y1;

	if ( w <= 0.0f || h <= 0.0f || !RSD_Color( color, alpha ) )
		return;
	RSD_SnapSpan( x * rsdKs + rsdOx, ( x + w ) * rsdKs + rsdOx, &x0, &x1 );
	RSD_SnapSpan( y * rsdKs + rsdOy, ( y + h ) * rsdKs + rsdOy, &y0, &y1 );
	RSD_Px( x0, y0, x1 - x0, y1 - y0, 0, 0, 1, 1, rsdImg.white );
	trap->R_SetColor( NULL );
}

void RSD_Frame( float x, float y, float w, float h, float t, const vec4_t color, float alpha ) {
	RSD_Rect( x, y, w, t, color, alpha );
	RSD_Rect( x, y + h - t, w, t, color, alpha );
	RSD_Rect( x, y + t, t, h - 2.0f * t, color, alpha );
	RSD_Rect( x + w - t, y + t, t, h - 2.0f * t, color, alpha );
}

void RSD_Full( qhandle_t image, const vec4_t color, float alpha ) {
	if ( !RSD_Color( color, alpha ) )
		return;
	trap->R_DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1, image );
	trap->R_SetColor( NULL );
}

void RSD_PicST( float x, float y, float w, float h, float s1, float t1, float s2, float t2, qhandle_t image, const vec4_t color, float alpha ) {
	if ( !image || !RSD_Color( color ? color : colorWhite, alpha ) )
		return;
	RSD_Px( x * rsdKs + rsdOx, y * rsdKs + rsdOy, w * rsdKs, h * rsdKs, s1, t1, s2, t2, image );
	trap->R_SetColor( NULL );
}

void RSD_Pic( float x, float y, float w, float h, qhandle_t image, const vec4_t color, float alpha ) {
	RSD_PicST( x, y, w, h, 0, 0, 1, 1, image, color, alpha );
}

void RSD_Para( float x, float y, float w, float h, float slant, const vec4_t color, float alpha ) {
	const qboolean	back = slant < 0.0f ? qtrue : qfalse;
	float			s = fabsf( slant ), x0, x1, y0, y1, c, over;

	if ( w <= 0.0f || h <= 0.0f || !RSD_Color( color, alpha ) )
		return;
	RSD_SnapSpan( y * rsdKs + rsdOy, ( y + h ) * rsdKs + rsdOy, &y0, &y1 );
	x0 = x * rsdKs + rsdOx;
	x1 = ( x + w ) * rsdKs + rsdOx;
	c = s * rsdKs;
	if ( c < 0.75f ) {
		RSD_SnapSpan( x0, x1, &x0, &x1 );
		RSD_Px( x0, y0, x1 - x0, y1 - y0, 0, 0, 1, 1, rsdImg.white );
		trap->R_SetColor( NULL );
		return;
	}
	if ( x1 - x0 < 2.0f * c ) {		// mais estreita que as duas pontas: uma sobe pela outra
		over = ( x1 - x0 ) - c;
		if ( over < 0.5f )
			over = 0.5f;
		// corpo de largura "over" inclinado = traço grosso
		RSD_Line( ( ( back ? x0 : x1 ) - ( back ? -over : over ) * 0.5f - rsdOx ) / rsdKs, y,
			( ( back ? x1 : x0 ) + ( back ? -over : over ) * 0.5f - rsdOx ) / rsdKs, y + h,
			over * h / sqrtf( s * s + h * h ) / rsdKs, color, alpha );
		return;
	}
	// as emendas entre pontas e corpo caem em pixels inteiros: nem fresta, nem linha dobrada
	{
		const float a = RSD_SNAP( x0 + c ), b = RSD_SNAP( x1 - c );

		if ( back ) {
			RSD_Px( x0, y0, a - x0, y1 - y0, 1, 0, 0, 1, rsdImg.cap2 );
			RSD_Px( b, y0, x1 - b, y1 - y0, 1, 0, 0, 1, rsdImg.cap );
		} else {
			RSD_Px( x0, y0, a - x0, y1 - y0, 0, 0, 1, 1, rsdImg.cap );
			RSD_Px( b, y0, x1 - b, y1 - y0, 0, 0, 1, 1, rsdImg.cap2 );
		}
		RSD_Px( a, y0, b - a, y1 - y0, 0, 0, 1, 1, rsdImg.white );
	}
	trap->R_SetColor( NULL );
}

/*
Um retângulo de (x0,y0) a (x1,y1), com th pixels de espessura, girado. O motor gira na
tela virtual de 640x480 e só depois estica para a tela de verdade: ângulo e medidas são
calculados ao contrário, para o traço sair com a direção e a espessura pedidas.
*/
#ifndef UI_BUILD
static void RSD_Rotated( float x0, float y0, float x1, float y1, float th, float s1, float t1, float s2, float t2, qhandle_t image ) {
	const float	dx = x1 - x0, dy = y1 - y0, vx = dx * rsdVx, vy = dy * rsdVy;
	const float	len = sqrtf( dx * dx + dy * dy ), w = sqrtf( vx * vx + vy * vy ), r = rsdVy / rsdVx;	// r = Sx / Sy
	float		h;

	if ( len < 0.01f )
		return;
	h = th * w * len / ( r * dy * dy + dx * dx / r );
	trap->R_DrawRotatePic2( ( x0 + x1 ) * 0.5f * rsdVx, ( y0 + y1 ) * 0.5f * rsdVy, w, h, s1, t1, s2, t2,
		atan2f( vy, vx ) * ( 180.0f / (float)M_PI ), image );
}
#endif

// faixa da imagem das linhas para um traço de t pixels; devolve a altura a desenhar
static float RSD_LineStrip( float t, float *t1, float *t2 ) {
	int n = (int)( t + 2.5f );

	n = n < 3 ? 3 : n > 30 ? 30 : n;
	*t1 = ( n * ( n - 1 ) / 2 - 1 ) / 512.0f;
	*t2 = *t1 + n / 512.0f;
	return t * n / ( n - 2.0f );
}

static void RSD_LinePx( float x0, float y0, float x1, float y1, float t, const vec4_t color, float alpha ) {
	float t1, t2, h;

	if ( t < 1.0f ) {	// mais fino que um pixel: um pixel mais fraco
		alpha *= t < 0.15f ? 0.15f : t;
		t = 1.0f;
	}
	if ( !RSD_Color( color, alpha ) )
		return;
#ifndef UI_BUILD
	h = RSD_LineStrip( t, &t1, &t2 );
	RSD_Rotated( x0, y0, x1, y1, h, 0, t1, 1, t2, rsdImg.line );
#else
	{	// o módulo ui não tem como girar imagens: o traço sai pixel a pixel no lado mais comprido
		const float	dx = x1 - x0, dy = y1 - y0, len = sqrtf( dx * dx + dy * dy );
		const qboolean rows = fabsf( dy ) >= fabsf( dx ) ? qtrue : qfalse;
		const float	a = rows ? ( y0 < y1 ? y0 : y1 ) : ( x0 < x1 ? x0 : x1 ), b = rows ? ( y0 < y1 ? y1 : y0 ) : ( x0 < x1 ? x1 : x0 );
		float		at;

		if ( len < 0.01f )
			return;
		h = RSD_LineStrip( t * len / fabsf( rows ? dy : dx ), &t1, &t2 );
		for ( at = RSD_SNAP( a ); at < RSD_SNAP( b ); at += 1.0f ) {
			if ( rows )
				RSD_Px( x0 + dx * ( at + 0.5f - y0 ) / dy - h * 0.5f, at, h, 1.0f, t1, 0, t2, 1, rsdImg.lineV );
			else
				RSD_Px( at, y0 + dy * ( at + 0.5f - x0 ) / dx - h * 0.5f, 1.0f, h, 0, t1, 1, t2, rsdImg.line );
		}
	}
#endif
	trap->R_SetColor( NULL );
}

void RSD_Line( float x1, float y1, float x2, float y2, float t, const vec4_t color, float alpha ) {
	// reta: no pixel, sem borda
	if ( x1 == x2 ) {
		RSD_Rect( x1 - t * 0.5f, y1 < y2 ? y1 : y2, t, fabsf( y2 - y1 ), color, alpha );
		return;
	}
	if ( y1 == y2 ) {
		RSD_Rect( x1 < x2 ? x1 : x2, y1 - t * 0.5f, fabsf( x2 - x1 ), t, color, alpha );
		return;
	}
	RSD_LinePx( x1 * rsdKs + rsdOx, y1 * rsdKs + rsdOy, x2 * rsdKs + rsdOx, y2 * rsdKs + rsdOy, t * rsdKs, color, alpha );
}

void RSD_Dash( float x1, float y1, float x2, float y2, float t, float on, float off, const vec4_t color, float alpha ) {
	const float	dx = x2 - x1, dy = y2 - y1, len = sqrtf( dx * dx + dy * dy );
	float		at;

	if ( len <= 0.0f || on + off <= 0.0f || len / ( on + off ) > 200.0f )
		return;
	for ( at = 0.0f; at < len; at += on + off ) {
		const float a = at / len, b = ( at + on > len ? len : at + on ) / len;
		RSD_LinePx( ( x1 + dx * a ) * rsdKs + rsdOx, ( y1 + dy * a ) * rsdKs + rsdOy,
			( x1 + dx * b ) * rsdKs + rsdOx, ( y1 + dy * b ) * rsdKs + rsdOy, t * rsdKs, color, alpha );
	}
}

void RSD_ParaLine( float x, float y, float w, float h, float slant, float t, const vec4_t color, float alpha ) {
	const float s = fabsf( slant ), lt = slant > 0.0f ? s : 0.0f, rt = slant > 0.0f ? 0.0f : s, lb = slant > 0.0f ? 0.0f : s, rb = slant > 0.0f ? s : 0.0f;

	RSD_Rect( x + lt, y, w - lt - rt, t, color, alpha );
	RSD_Rect( x + lb, y + h - t, w - lb - rb, t, color, alpha );
	RSD_Line( x + lt + t * 0.5f, y, x + lb + t * 0.5f, y + h, t, color, alpha );
	RSD_Line( x + w - rt - t * 0.5f, y, x + w - rb - t * 0.5f, y + h, t, color, alpha );
}

void RSD_Dia( float cx, float cy, float rx, float ry, const vec4_t color, float alpha ) {
	if ( rx <= 0.0f || ry <= 0.0f || !RSD_Color( color, alpha ) )
		return;
	RSD_Px( ( cx - rx ) * rsdKs + rsdOx, ( cy - ry ) * rsdKs + rsdOy, rx * 2.0f * rsdKs, ry * 2.0f * rsdKs, 0, 0, 1, 1, rsdImg.dia );
	trap->R_SetColor( NULL );
}

void RSD_DiaLine( float cx, float cy, float rx, float ry, float t, const vec4_t color, float alpha ) {
	RSD_Line( cx, cy - ry, cx + rx, cy, t, color, alpha );
	RSD_Line( cx + rx, cy, cx, cy + ry, t, color, alpha );
	RSD_Line( cx, cy + ry, cx - rx, cy, t, color, alpha );
	RSD_Line( cx - rx, cy, cx, cy - ry, t, color, alpha );
	if ( t * rsdKs > 2.2f && rx > 0.0f && ry > 0.0f ) {	// a reta termina cortada: linha grossa ganha as pontas
		const float half = sqrtf( rx * rx + ry * ry ) * t * 0.5f, ex = half / ry, ey = half / rx;

		RSD_Dia( cx, cy - ry, ex, ey, color, alpha );
		RSD_Dia( cx, cy + ry, ex, ey, color, alpha );
		RSD_Dia( cx - rx, cy, ex, ey, color, alpha );
		RSD_Dia( cx + rx, cy, ex, ey, color, alpha );
	}
}

void RSD_Disc( float cx, float cy, float r, const vec4_t color, float alpha ) {
	if ( r <= 0.0f || !RSD_Color( color, alpha ) )
		return;
	RSD_Px( ( cx - r ) * rsdKs + rsdOx, ( cy - r ) * rsdKs + rsdOy, r * 2.0f * rsdKs, r * 2.0f * rsdKs, 0, 0, 1, 1, rsdImg.disc );
	trap->R_SetColor( NULL );
}

#ifndef UI_BUILD
void RSD_Arc( float cx, float cy, float r, float a0, float a1, float t, const vec4_t color, float alpha ) {
	const float	px = cx * rsdKs + rsdOx, py = cy * rsdKs + rsdOy, pr = r * rsdKs, span = a1 - a0;
	float		t1, t2, h, lx, ly, over;
	int			i, n;

	t *= rsdKs;
	if ( t < 1.0f ) {
		alpha *= t < 0.15f ? 0.15f : t;
		t = 1.0f;
	}
	if ( span <= 0.0f || pr <= 0.0f || !RSD_Color( color, alpha ) )
		return;
	// corda com erro abaixo de 1/12 de pixel
	n = (int)ceilf( span / ( 2.0f * acosf( 1.0f - ( pr > 0.5f ? 0.085f / pr : 0.17f ) ) ) );
	n = n < 1 ? 1 : n > 160 ? 160 : n;
	h = RSD_LineStrip( t, &t1, &t2 );
	lx = px + sinf( a0 ) * pr;
	ly = py - cosf( a0 ) * pr;
	// os pedaços se cobrem o bastante para fechar a emenda do lado de fora do arco
	over = h * 0.5f * tanf( span / n * 0.5f ) + ( color[3] * alpha > 0.9f ? 0.35f : 0.05f );
	for ( i = 1; i <= n; i++ ) {
		const float a = a0 + span * i / n, x = px + sinf( a ) * pr, y = py - cosf( a ) * pr;
		const float len = sqrtf( ( x - lx ) * ( x - lx ) + ( y - ly ) * ( y - ly ) ), k = n > 1 && len > 0.01f ? over / len : 0.0f;
		const float ux = ( x - lx ) * k, uy = ( y - ly ) * k;

		RSD_Rotated( i > 1 ? lx - ux : lx, i > 1 ? ly - uy : ly, i < n ? x + ux : x, i < n ? y + uy : y, h, 0, t1, 1, t2, rsdImg.line );
		lx = x;
		ly = y;
	}
	trap->R_SetColor( NULL );
}

void RSD_Circle( float cx, float cy, float r, float t, const vec4_t color, float alpha ) {
	RSD_Arc( cx, cy, r, 0.0f, 2.0f * (float)M_PI, t, color, alpha );
}

#else
void RSD_Arc( float cx, float cy, float r, float a0, float a1, float t, const vec4_t color, float alpha ) {
	const int	n = 1 + (int)( ( a1 - a0 ) * r * rsdKs / 8.0f );
	int			i;

	for ( i = 0; i < n; i++ ) {
		const float a = a0 + ( a1 - a0 ) * i / n, b = a0 + ( a1 - a0 ) * ( i + 1 ) / n;
		RSD_LinePx( ( cx + sinf( a ) * r ) * rsdKs + rsdOx, ( cy - cosf( a ) * r ) * rsdKs + rsdOy,
			( cx + sinf( b ) * r ) * rsdKs + rsdOx, ( cy - cosf( b ) * r ) * rsdKs + rsdOy, t * rsdKs, color, alpha );
	}
}

void RSD_Circle( float cx, float cy, float r, float t, const vec4_t color, float alpha ) {
	RSD_Arc( cx, cy, r, 0.0f, 2.0f * (float)M_PI, t, color, alpha );
}
#endif

void RSD_Sprite( float cx, float cy, float w, float h, float angle, qhandle_t image, const vec4_t color, float alpha ) {
	const float px = cx * rsdKs + rsdOx, py = cy * rsdKs + rsdOy;

	if ( !image || !RSD_Color( color ? color : colorWhite, alpha ) )
		return;
#ifdef UI_BUILD
	angle = 0.0f;
#endif
	if ( angle == 0.0f )
		RSD_Px( px - w * 0.5f * rsdKs, py - h * 0.5f * rsdKs, w * rsdKs, h * rsdKs, 0, 0, 1, 1, image );
#ifndef UI_BUILD
	else {
		const float ux = cosf( angle ) * w * 0.5f * rsdKs, uy = sinf( angle ) * w * 0.5f * rsdKs;
		RSD_Rotated( px - ux, py - uy, px + ux, py + uy, h * rsdKs, 0, 0, 1, 1, image );
	}
#endif
	trap->R_SetColor( NULL );
}

/*
Seta de base w e altura h. Nos quatro lados sai da imagem, sem girar. Em outros ângulos
(borda do radar) sai de traços: girar uma imagem no motor a entorta em tela larga.
*/
void RSD_Tri( float cx, float cy, float w, float h, float angle, const vec4_t color, float alpha ) {
	const float	turns = angle / ( (float)M_PI * 0.5f ), side = floorf( turns + 0.5f );
	const int	dir = ( (int)side % 4 + 4 ) % 4;
	int			i, n;

	if ( fabsf( turns - side ) < 0.02f ) {
		if ( dir == 0 )
			RSD_Pic( cx - w * 0.5f, cy - h * 0.5f, w, h, rsdImg.tri, color, alpha );
		else if ( dir == 2 )
			RSD_PicST( cx - w * 0.5f, cy - h * 0.5f, w, h, 0, 1, 1, 0, rsdImg.tri, color, alpha );
		else if ( dir == 1 )
			RSD_Pic( cx - h * 0.5f, cy - w * 0.5f, h, w, rsdImg.triR, color, alpha );
		else
			RSD_PicST( cx - h * 0.5f, cy - w * 0.5f, h, w, 1, 0, 0, 1, rsdImg.triR, color, alpha );
		return;
	}
	n = 2 + (int)( w * rsdKs / 2.0f );
	for ( i = 0; i <= n; i++ ) {
		const float	s = sinf( angle ), c = cosf( angle ), b = ( (float)i / n - 0.5f ) * ( w - 1.6f );
		RSD_Line( cx + s * h * 0.5f, cy - c * h * 0.5f, cx - s * h * 0.5f + c * b, cy + c * h * 0.5f + s * b, 2.0f, color, alpha );
	}
}

void RSD_Veil( float cx, float cy, float rx, float ry, float alpha ) {
	RSD_Pic( cx - rx, cy - ry, rx * 2.0f, ry * 2.0f, rsdImg.veil, rsdBlack, alpha );
}

void RSD_Plate( float cx, float cy, float rx, float ry, float alpha ) {
	RSD_Pic( cx - rx, cy - ry, rx * 2.0f, ry * 2.0f, rsdImg.plate, rsdBlack, alpha );
}

/*
===========================================================================
Letras
===========================================================================
*/

#ifdef RSD_TEST
void RSD_Trace( const char *text );
void RSD_Stretched( const char *font, float px );	// letra ampliada: o mod não pode deixar
	// os testes leem o que foi escrito (tests/resolve/rs_draw_fake.inc)
#endif

#define RSD_FONTS	5
#define RSD_ATLAS	RS_GLYPH_SIZES

typedef struct {
	qboolean	tried;
	qhandle_t	image;
	short		w[224], h[224], off[224], base[224];
	float		s[224], t[224], s2[224], t2[224];
} rsdGlyphs_t;

static rsdGlyphs_t	rsdGlyphs[RSD_FONTS][RSD_ATLAS];
static int			rsdGlyphKey[2];

static rsdGlyphs_t *RSD_GlyphLoad( int font, int size ) {
	const rsGlyphInfo_t	*fi = &rsGlyphInfo[font];
	rsdGlyphs_t			*g = &rsdGlyphs[font][size];
	static dfontdat_t	raw;
	fileHandle_t		f;
	char				name[64];
	int					i, len;

	if ( g->tried )
		return g->image ? g : NULL;
	g->tried = qtrue;
	Com_sprintf( name, sizeof( name ), "fonts/rs/%s_%d", fi->name, fi->px[size] );
	len = trap->FS_Open( va( "%s.fontdat", name ), &f, FS_READ );
	if ( !f )
		return NULL;
	if ( len < (int)sizeof( raw ) ) {
		trap->FS_Close( f );
		return NULL;
	}
	trap->FS_Read( &raw, sizeof( raw ), f );
	trap->FS_Close( f );
	for ( i = 0; i < 224; i++ ) {
		const glyphInfo_t *q = &raw.mGlyphs[i + 32];
		g->w[i] = q->width;
		g->h[i] = q->height;
		g->off[i] = q->horizOffset;
		g->base[i] = q->baseline;
		g->s[i] = q->s;
		g->t[i] = q->t;
		g->s2[i] = q->s2;
		g->t2[i] = q->t2;
	}
	g->image = trap->R_RegisterShaderNoMip( name );
	return g->image ? g : NULL;
}

static int RSD_FontIndex( rsdFont_t font ) {
	return font < RSF_CAPS || font >= RSF_NUM ? 0 : (int)font;
}

// a menor imagem do tamanho pedido ou maior: sempre um pouco reduzida, nunca ampliada
static rsdGlyphs_t *RSD_GlyphPick( int font, float px, float *scale ) {
	const rsGlyphInfo_t	*fi = &rsGlyphInfo[font];
	rsdGlyphs_t			*g;
	int					i;

	if ( rsdGlyphKey[0] != rsdKeyW || rsdGlyphKey[1] != rsdKeyH ) {	// vídeo reiniciado: as imagens mudaram de número
		memset( rsdGlyphs, 0, sizeof( rsdGlyphs ) );
		rsdGlyphKey[0] = rsdKeyW;
		rsdGlyphKey[1] = rsdKeyH;
	}
	for ( i = 0; i < fi->num - 1 && fi->px[i] < px - 0.35f; i++ )
		;
	for ( ; i >= 0; i-- ) {
		g = RSD_GlyphLoad( font, i );
		if ( g ) {
			*scale = px / fi->px[i];
#ifdef RSD_TEST
			if ( *scale > 1.06f )
				RSD_Stretched( fi->name, px );
#endif
			return g;
		}
	}
	return NULL;
}

// próxima letra em Latin-1; aceita UTF-8 (os textos do código) e as cores ^1
static int RSD_Next( const char **p, int flags, int *colorIndex ) {
	const unsigned char *s = (const unsigned char *)*p;
	int c;

	if ( ( flags & ( RSD_COLORS | RSD_STRIP ) ) ) {
		while ( s[0] == '^' && s[1] >= '0' && s[1] <= '9' ) {
			*colorIndex = s[1] - '0';
			s += 2;
		}
	}
	if ( !*s ) {
		*p = (const char *)s;
		return 0;
	}
	if ( ( s[0] == 0xC2 || s[0] == 0xC3 ) && s[1] >= 0x80 && s[1] <= 0xBF ) {
		c = ( ( s[0] & 3 ) << 6 ) | ( s[1] & 0x3F );
		s += 2;
	}
	else
		c = *s++;
	if ( ( flags & RSD_UPPER ) && ( ( c >= 'a' && c <= 'z' ) || ( c >= 0xE0 && c <= 0xFE && c != 0xF7 ) ) )
		c -= 32;
	*p = (const char *)s;
	return c < 32 ? 32 : c;
}

float RSD_TextWidth( rsdFont_t font, float size, float track, int flags, const char *text ) {
	const rsGlyphInfo_t	*fi = &rsGlyphInfo[RSD_FontIndex( font )];
	float				w = 0.0f;
	int					c, col = -1;

	if ( !text )
		return 0.0f;
	while ( ( c = RSD_Next( &text, flags, &col ) ) != 0 )
		w += fi->adv[c - 32] * 0.001f + track;
	return w > 0.0f ? ( w - track ) * size : 0.0f;
}

float RSD_CapHeight( rsdFont_t font, float size ) {
	return rsGlyphInfo[RSD_FontIndex( font )].cap * 0.001f * size;
}

const char *RSD_Fit( rsdFont_t font, float size, float track, int flags, const char *text, float width ) {
	static char	buf[4][256];
	static int	at;
	char		*out;
	int			n;

	if ( !text )
		return "";
	if ( RSD_TextWidth( font, size, track, flags, text ) <= width )
		return text;
	out = buf[at = ( at + 1 ) & 3];
	Q_strncpyz( out, text, sizeof( buf[0] ) - 4 );
	for ( n = (int)strlen( out ); n > 0; n-- ) {
		out[n] = 0;
		if ( ( (unsigned char)out[n - 1] & 0xFE ) == 0xC2 || out[n - 1] == '^' || out[n - 1] == ' ' )	// não corta no meio
			continue;
		strcpy( out + n, "..." );
		if ( RSD_TextWidth( font, size, track, flags, out ) <= width )
			return out;
	}
	return "";
}

// quebra o texto em linhas de até width; a cor ^1 continua na linha seguinte
int RSD_Wrap( rsdFont_t font, float size, const char *text, float width, int maxLines, char out[][512] ) {
	char	line[512], color[3] = "";
	int		n = 0;

	while ( *text && n < maxLines ) {
		int		len = 0, space = -1, start;
		const char *s = text;

		line[0] = 0;
		if ( color[0] )
			Q_strncpyz( line, color, sizeof( line ) );
		len = start = (int)strlen( line );
		while ( *s && *s != '\n' && len < (int)sizeof( line ) - 2 ) {
			line[len++] = *s++;
			line[len] = 0;
			if ( s[-1] == ' ' )
				space = (int)( s - text );
			if ( RSD_TextWidth( font, size, 0.0f, RSD_COLORS, line ) > width && s - text > 1 ) {
				if ( space > 0 )
					s = text + space;
				else
					s--;
				line[start + ( s - text )] = 0;
				break;
			}
		}
		Q_strncpyz( out[n], line, sizeof( out[n] ) );
		for ( len = 0; line[len]; len++ )
			if ( line[len] == '^' && line[len + 1] >= '0' && line[len + 1] <= '9' ) {
				color[0] = '^';
				color[1] = line[len + 1];
				color[2] = 0;
			}
		n++;
		if ( *s == '\n' )
			s++;
		if ( s == text )	// nunca parado
			s++;
		text = s;
	}
	return n;
}

static void RSD_TextRun( int font, rsdGlyphs_t *g, float scale, float px, float x, float y, float track, const vec4_t color, float alpha, int flags, const char *text ) {
	const rsGlyphInfo_t	*fi = &rsGlyphInfo[font];
	int					c, col = -1, last = -1;

	if ( !RSD_Color( color, alpha ) )
		return;
	while ( ( c = RSD_Next( &text, flags, &col ) ) != 0 ) {
		if ( ( flags & RSD_COLORS ) && col != last ) {
			last = col;
			if ( col >= 0 )
				RSD_Color( rsdCodes[col >= 0 && col < 10 ? col : 7], alpha );
		}
		c -= 32;
		if ( c != 0 && c != 128 && g->h[c] )	// espaços não têm desenho
			RSD_Px( x + g->off[c] * scale, y - g->base[c] * scale, g->w[c] * scale, g->h[c] * scale, g->s[c], g->t[c], g->s2[c], g->t2[c], g->image );
		x += ( fi->adv[c] * 0.001f + track ) * px;
	}
}

void RSD_Text( rsdFont_t font, float size, float x, float y, rsdAlign_t align, float track, const vec4_t color, float alpha, int flags, const char *text ) {
	const int	f = RSD_FontIndex( font );
	const float	px = size * rsdKs;
	rsdGlyphs_t	*g;
	float		scale, bx, by;

	if ( !text || !text[0] || alpha * color[3] < 0.004f || px < 1.0f )
		return;
	g = RSD_GlyphPick( f, px, &scale );
	if ( !g )
		return;
#ifdef RSD_TEST
	RSD_Trace( text );
#endif
	if ( align != RSD_LEFT )
		x -= RSD_TextWidth( font, size, track, flags, text ) * ( align == RSD_MID ? 0.5f : 1.0f );
	bx = x * rsdKs + rsdOx;
	by = RSD_SNAP( y * rsdKs + rsdOy );		// a linha de base no pixel: letras com o pé firme
	if ( flags & RSD_SHADOW ) {
		const float	d = 1.15f * ( rsdKs > 1.0f ? rsdKs : 1.0f );
		const int	plain = ( flags & ~RSD_COLORS ) | ( ( flags & RSD_COLORS ) ? RSD_STRIP : 0 );

		RSD_TextRun( f, g, scale, px, bx - d, by - d, track, rsdBlack, alpha * color[3] * 0.30f, plain, text );
		RSD_TextRun( f, g, scale, px, bx + d, by - d, track, rsdBlack, alpha * color[3] * 0.30f, plain, text );
		RSD_TextRun( f, g, scale, px, bx - d, by + d, track, rsdBlack, alpha * color[3] * 0.30f, plain, text );
		RSD_TextRun( f, g, scale, px, bx + d, by + d, track, rsdBlack, alpha * color[3] * 0.42f, plain, text );
	}
	RSD_TextRun( f, g, scale, px, bx, by, track, color, alpha, flags, text );
	trap->R_SetColor( NULL );
}
