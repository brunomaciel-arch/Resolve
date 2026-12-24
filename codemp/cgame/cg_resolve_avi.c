/*
===========================================================================
RESOLVE 1.2.0 — montagem do vídeo do Photo mode

O gravador do motor não tem pausa: cada "video"..."stopvideo" é um arquivo.
O Photo mode grava um trecho por vez em videos/resolve_tmp/ e, no fim, este
módulo junta os trechos num AVI só (Motion JPEG, com o som dos trechos).
Contra bots, onde o motor não grava AVI, os trechos são quadros JPG em
screenshots/resolve_tmp/ e o AVI é montado do zero, sem som.

O trabalho é feito em fatias de poucos ms por quadro, para o jogo não travar.
Acima de ~1,9 GB continua em <nome>_2.avi, <nome>_3.avi... O cgame não tem
como apagar arquivos: os temporários ficam com 0 bytes e são reaproveitados.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

#define RS_AVI_BLOCK	( 64 * 1024 )
#define RS_AVI_HEAD		4096
#define RS_AVI_MAXOUT	1900000000.0
#define RS_AVI_MAXPARTS	256

typedef struct {
	char	name[MAX_QPATH];
	int		frames, samples, moviBytes, maxFrame, idxBytes;
} rsAviPart_t;

static struct {
	qboolean		busy;
	char			out[MAX_QPATH];
	int				outN;				// 1, 2, 3... arquivos de saída
	qboolean		jpg;
	int				fps, w, h;

	rsAviPart_t		part[RS_AVI_MAXPARTS];
	int				partN, cur, groupEnd;	// quadros, quando jpg
	int				*jpgSize;
	int				frameN;

	fileHandle_t	in, of;
	int				inLeft;				// bytes de movi ainda não lidos do trecho
	int				chunkLeft;			// bytes do pedaço atual ainda não copiados
	byte			*idx;
	int				idxN, idxMax;
	int				moviPos;			// posição do próximo pedaço, contada do "movi"
	double			total, done;
	qboolean		failed;
	byte			buf[RS_AVI_BLOCK];
} avi;

const char *CG_RsAviPartName( int part, qboolean second ) {
	return va( "videos/resolve_tmp/p%03i.avi%s", part, second ? "_" : "" );	// "_": o motor abriu outro ao chegar a 2 GB
}

const char *CG_RsAviFrameName( int frame ) {
	return va( "screenshots/resolve_tmp/%06i.jpg", frame );
}

static int RsGet4( const byte *p ) {
	return (int)( (unsigned)p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24 );
}

static void RsPut4( byte *p, int v ) {
	p[0] = v & 255; p[1] = ( v >> 8 ) & 255; p[2] = ( v >> 16 ) & 255; p[3] = ( v >> 24 ) & 255;
}

static void RsWrite( const void *data, int len ) {
	if ( len > 0 && !avi.failed && trap->FS_Write( data, len, avi.of ) != len )
		avi.failed = qtrue;		// disco cheio
}

// esvazia um temporário, se ele existir
void CG_RsAviEmpty( const char *name ) {
	fileHandle_t f = 0;
	const int len = trap->FS_Open( name, &f, FS_READ );

	if ( f )
		trap->FS_Close( f );
	if ( len <= 0 )
		return;
	f = 0;
	trap->FS_Open( name, &f, FS_WRITE );
	if ( f )
		trap->FS_Close( f );
}

// acha avih, os dois strh e o movi no cabeçalho. Devolve onde começam os pedaços, ou 0.
static int RsParseHead( const byte *h, int len, int *avih, int *vids, int *auds, int *movi ) {
	int pos = 12;

	*avih = *vids = *auds = *movi = 0;
	if ( len < 64 || memcmp( h, "RIFF", 4 ) || memcmp( h + 8, "AVI ", 4 ) )
		return 0;
	while ( pos + 12 <= len ) {
		const int size = RsGet4( h + pos + 4 );

		if ( !memcmp( h + pos, "LIST", 4 ) ) {
			if ( !memcmp( h + pos + 8, "movi", 4 ) ) {
				*movi = pos;
				return ( *avih && *vids ) ? pos + 12 : 0;
			}
			pos += 12;
			continue;
		}
		if ( !memcmp( h + pos, "avih", 4 ) )
			*avih = pos + 8;
		else if ( !memcmp( h + pos, "strh", 4 ) ) {
			if ( !memcmp( h + pos + 8, "vids", 4 ) ) *vids = pos + 8;
			else if ( !memcmp( h + pos + 8, "auds", 4 ) ) *auds = pos + 8;
		}
		if ( size < 0 || size > len )
			return 0;
		pos += 8 + size + ( size & 1 );
	}
	return 0;
}

static qboolean RsAddPart( const char *name ) {
	byte			head[RS_AVI_HEAD];
	fileHandle_t	f = 0;
	const int		size = trap->FS_Open( name, &f, FS_READ );
	int				len = size, avih, vids, auds, movi, start;
	rsAviPart_t		*p = &avi.part[avi.partN];

	if ( !f )
		return qfalse;
	if ( len < 128 || avi.partN >= RS_AVI_MAXPARTS ) {
		trap->FS_Close( f );
		return qfalse;
	}
	if ( len > RS_AVI_HEAD ) len = RS_AVI_HEAD;
	trap->FS_Read( head, len, f );
	trap->FS_Close( f );
	start = RsParseHead( head, len, &avih, &vids, &auds, &movi );
	if ( !start || RsGet4( head + avih + 16 ) <= 0 )
		return qfalse;	// sem nenhum quadro
	Q_strncpyz( p->name, name, sizeof( p->name ) );
	p->frames = RsGet4( head + avih + 16 );
	p->samples = auds ? RsGet4( head + auds + 32 ) : 0;
	p->maxFrame = RsGet4( head + avih + 28 );
	p->moviBytes = RsGet4( head + movi + 4 ) - 4;
	p->idxBytes = size - start - p->moviBytes - 8;
	avi.total += p->moviBytes;
	avi.frameN += p->frames;
	avi.partN++;
	return qtrue;
}

static void RsIndex( const byte *id, int flags, int size ) {
	byte *e;

	if ( avi.idxN >= avi.idxMax ) {
		byte *bigger = (byte *)realloc( avi.idx, ( avi.idxMax + 4096 ) * 16 );
		if ( !bigger ) {
			avi.failed = qtrue;
			return;
		}
		avi.idx = bigger;
		avi.idxMax += 4096;
	}
	e = avi.idx + avi.idxN++ * 16;
	memcpy( e, id, 4 );
	RsPut4( e + 4, flags );
	RsPut4( e + 8, avi.moviPos );
	RsPut4( e + 12, size );
	avi.moviPos += 8 + size + ( size & 1 );
}

static const char *RsOutName( void ) {
	return avi.outN > 1 ? va( "videos/%s_%i.avi", avi.out, avi.outN ) : va( "videos/%s.avi", avi.out );
}

static qboolean RsOpenOut( const byte *head, int len ) {
	avi.outN++;
	avi.idxN = 0;
	avi.moviPos = 4;
	avi.of = 0;
	trap->FS_Open( RsOutName(), &avi.of, FS_WRITE );
	if ( !avi.of )
		return qfalse;
	RsWrite( head, len );
	return qtrue;
}

static void RsCloseOut( void ) {
	byte h[8];

	memcpy( h, "idx1", 4 );
	RsPut4( h + 4, avi.idxN * 16 );
	RsWrite( h, 8 );
	RsWrite( avi.idx, avi.idxN * 16 );
	trap->FS_Close( avi.of );
	avi.of = 0;
}

// quantos trechos (ou quadros) cabem no próximo arquivo de saída
static void RsGroup( double *bytes, int *frames, int *samples, int *maxFrame, int *idxBytes ) {
	*bytes = 0; *idxBytes = *frames = *samples = *maxFrame = 0;
	for ( avi.groupEnd = avi.cur; avi.groupEnd < ( avi.jpg ? avi.frameN : avi.partN ); avi.groupEnd++ ) {
		const double add = avi.jpg ? 8.0 + avi.jpgSize[avi.groupEnd] + ( avi.jpgSize[avi.groupEnd] & 1 ) : (double)avi.part[avi.groupEnd].moviBytes;

		if ( avi.groupEnd > avi.cur && *bytes + add > RS_AVI_MAXOUT )
			break;
		*bytes += add;
		if ( avi.jpg ) {
			(*frames)++;
			*idxBytes += 16;
			if ( avi.jpgSize[avi.groupEnd] > *maxFrame ) *maxFrame = avi.jpgSize[avi.groupEnd];
		} else {
			const rsAviPart_t *p = &avi.part[avi.groupEnd];
			*frames += p->frames;
			*samples += p->samples;
			*idxBytes += p->idxBytes;
			if ( p->maxFrame > *maxFrame ) *maxFrame = p->maxFrame;
		}
	}
}

// cabeçalho de um AVI Motion JPEG sem som
static int RsJpgHead( byte *h ) {
	int n = 0;
	#define S( s )	( memcpy( h + n, s, 4 ), n += 4 )
	#define D( v )	( RsPut4( h + n, v ), n += 4 )
	S( "RIFF" ); D( 0 ); S( "AVI " );
	S( "LIST" ); D( 4 + 64 + 124 ); S( "hdrl" );
	S( "avih" ); D( 56 ); D( 1000000 / avi.fps ); D( 0 ); D( 0 ); D( 0x110 ); D( 0 ); D( 0 ); D( 1 ); D( 0 ); D( avi.w ); D( avi.h ); D( 0 ); D( 0 ); D( 0 ); D( 0 );
	S( "LIST" ); D( 116 ); S( "strl" );
	S( "strh" ); D( 56 ); S( "vids" ); S( "MJPG" ); D( 0 ); D( 0 ); D( 0 ); D( 1 ); D( avi.fps ); D( 0 ); D( 0 ); D( 0 ); D( -1 ); D( 0 ); D( 0 ); D( avi.w | avi.h << 16 );
	S( "strf" ); D( 40 ); D( 40 ); D( avi.w ); D( avi.h ); D( 1 | 24 << 16 ); S( "MJPG" ); D( avi.w * avi.h ); D( 0 ); D( 0 ); D( 0 ); D( 0 );
	S( "LIST" ); D( 0 ); S( "movi" );
	#undef S
	#undef D
	return n;
}

static qboolean RsBeginGroup( void ) {
	byte	head[RS_AVI_HEAD];
	double	bytes;
	int		frames, samples, maxFrame, len, avih, vids, auds, movi, start, idxBytes;

	RsGroup( &bytes, &frames, &samples, &maxFrame, &idxBytes );
	if ( avi.jpg ) {
		len = RsJpgHead( head );
	} else {
		fileHandle_t f = 0;

		len = trap->FS_Open( avi.part[avi.cur].name, &f, FS_READ );
		if ( !f )
			return qfalse;
		if ( len > RS_AVI_HEAD ) len = RS_AVI_HEAD;
		trap->FS_Read( head, len, f );
		trap->FS_Close( f );
	}
	start = RsParseHead( head, len, &avih, &vids, &auds, &movi );
	if ( !start )
		return qfalse;
	RsPut4( head + avih + 4, maxFrame > INT_MAX / avi.fps ? 0 : maxFrame * avi.fps );
	RsPut4( head + avih + 16, frames );
	RsPut4( head + avih + 28, maxFrame );
	RsPut4( head + vids + 32, frames );
	RsPut4( head + vids + 36, maxFrame );
	if ( auds )
		RsPut4( head + auds + 32, samples );
	RsPut4( head + movi + 4, 4 + (int)bytes );
	RsPut4( head + 4, start - 8 + (int)bytes + 8 + idxBytes );
	return RsOpenOut( head, start );
}

/*
Começa a montagem. AVI: trechos 1 a count. JPG: quadros 1 a count.
Devolve quantos quadros o vídeo tem, ou 0 se não havia nada para juntar.
*/
int CG_RsAviStart( const char *out, int fps, int w, int h, qboolean jpg, int count ) {
	int i;

	CG_RsAviStop();
	memset( &avi, 0, sizeof( avi ) );
	Q_strncpyz( avi.out, out, sizeof( avi.out ) );
	avi.fps = fps > 0 ? fps : 30;
	avi.w = w;
	avi.h = h;
	avi.jpg = jpg;
	if ( jpg ) {
		avi.jpgSize = (int *)calloc( count + 1, sizeof( int ) );
		if ( !avi.jpgSize )
			return 0;
		for ( i = 1; i <= count; i++ ) {
			fileHandle_t f = 0;
			const int len = trap->FS_Open( CG_RsAviFrameName( i ), &f, FS_READ );

			if ( f )
				trap->FS_Close( f );
			if ( len < 4 )
				break;
			avi.jpgSize[avi.frameN++] = len;
			avi.total += len;
		}
	} else {
		for ( i = 1; i <= count; i++ ) {
			if ( RsAddPart( CG_RsAviPartName( i, qfalse ) ) )
				RsAddPart( CG_RsAviPartName( i, qtrue ) );
		}
	}
	if ( !avi.frameN || !RsBeginGroup() ) {
		CG_RsAviStop();
		return 0;
	}
	avi.busy = qtrue;
	return avi.frameN;
}

static void RsFinishItem( void ) {
	const qboolean last = ( ++avi.cur >= ( avi.jpg ? avi.frameN : avi.partN ) ) ? qtrue : qfalse;

	if ( avi.in ) {
		trap->FS_Close( avi.in );
		avi.in = 0;
	}
	if ( avi.cur >= avi.groupEnd ) {
		RsCloseOut();
		if ( last )
			avi.busy = qfalse;
		else if ( !RsBeginGroup() )
			avi.failed = qtrue;
	}
}

// um bloco de trabalho
static void RsWork( void ) {
	byte	h[8];
	int		n;

	if ( !avi.in ) {
		if ( avi.jpg ) {
			trap->FS_Open( CG_RsAviFrameName( avi.cur + 1 ), &avi.in, FS_READ );
			if ( !avi.in ) { avi.failed = qtrue; return; }
			avi.chunkLeft = avi.jpgSize[avi.cur];
			memcpy( h, "00dc", 4 );
			RsPut4( h + 4, avi.chunkLeft );
			RsWrite( h, 8 );
			RsIndex( h, 0x10, avi.chunkLeft );
		} else {
			int avih, vids, auds, movi, len = trap->FS_Open( avi.part[avi.cur].name, &avi.in, FS_READ ), start;

			if ( !avi.in ) { avi.failed = qtrue; return; }
			if ( len > RS_AVI_HEAD ) len = RS_AVI_HEAD;
			trap->FS_Read( avi.buf, len, avi.in );
			start = RsParseHead( avi.buf, len, &avih, &vids, &auds, &movi );
			// volta ao começo dos pedaços: o cgame não tem "seek", então reabre e lê só o cabeçalho
			trap->FS_Close( avi.in );
			avi.in = 0;
			trap->FS_Open( avi.part[avi.cur].name, &avi.in, FS_READ );
			if ( !avi.in || !start ) { avi.failed = qtrue; return; }
			trap->FS_Read( avi.buf, start, avi.in );
			avi.inLeft = avi.part[avi.cur].moviBytes;
			avi.chunkLeft = 0;
		}
	}
	if ( !avi.jpg && !avi.chunkLeft ) {
		int size;

		if ( avi.inLeft < 8 ) {
			RsFinishItem();
			return;
		}
		trap->FS_Read( h, 8, avi.in );
		size = RsGet4( h + 4 );
		avi.inLeft -= 8;
		if ( size < 0 || size > avi.inLeft ) { avi.failed = qtrue; return; }
		RsWrite( h, 8 );
		RsIndex( h, h[2] == 'd' ? 0x10 : 0, size );
		avi.chunkLeft = size + ( size & 1 );
		avi.done += 8;
		if ( !avi.chunkLeft )
			return;
	}
	n = avi.chunkLeft > RS_AVI_BLOCK ? RS_AVI_BLOCK : avi.chunkLeft;
	trap->FS_Read( avi.buf, n, avi.in );
	RsWrite( avi.buf, n );
	avi.chunkLeft -= n;
	avi.inLeft -= n;
	avi.done += n;
	if ( avi.jpg && !avi.chunkLeft ) {
		if ( avi.jpgSize[avi.cur] & 1 )
			RsWrite( "", 1 );
		RsFinishItem();
	}
}

// trabalha até budgetMs (0 = até o fim). 0 a 100 = andamento; 101 = pronto; -1 = falhou.
int CG_RsAviStep( int budgetMs ) {
	const int start = trap->Milliseconds();
	int i;

	if ( !avi.busy )
		return -1;
	do {
		for ( i = 0; i < 8 && avi.busy && !avi.failed; i++ )
			RsWork();
	} while ( avi.busy && !avi.failed && ( budgetMs <= 0 || trap->Milliseconds() - start < budgetMs ) );
	if ( avi.failed ) {
		CG_RsAviStop();
		return -1;
	}
	if ( !avi.busy ) {	// pronto: esvazia os temporários
		const int n = avi.jpg ? avi.frameN : avi.partN;
		for ( i = 0; i < n; i++ )
			CG_RsAviEmpty( avi.jpg ? CG_RsAviFrameName( i + 1 ) : avi.part[i].name );
		CG_RsAviStop();
		return 101;
	}
	return avi.total > 0.0 ? (int)( avi.done / avi.total * 100.0 ) : 0;
}

void CG_RsAviStop( void ) {
	if ( avi.in ) trap->FS_Close( avi.in );
	if ( avi.of ) trap->FS_Close( avi.of );
	free( avi.idx );
	free( avi.jpgSize );
	avi.idx = NULL;
	avi.jpgSize = NULL;
	avi.idxMax = avi.idxN = 0;
	avi.in = avi.of = 0;
	avi.busy = qfalse;
}
