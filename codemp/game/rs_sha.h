/*
===========================================================================
RESOLVE 1.3.4 — SHA-256 e a conta da senha (login de moderadores, admins e donos)

Usado pelos dois lados: game (rs_admin.c) e cgame (cg_resolve_admin.c).

A senha nunca viaja nem fica guardada. O cliente faz a chave a partir dela e do
"sal" da conta; o servidor guarda só o resumo da chave. No login, o servidor manda
um número sorteado e o cliente devolve a chave misturada com ele (a mesma ideia
do SCRAM, RFC 5802):

  chave   = SHA256 repetido RS_SHA_ROUNDS vezes sobre (sal | senha)
  guardado = SHA256( chave )
  prova   = chave XOR SHA256( guardado | sorteado )

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod
#ifndef RS_SHA_H
#define RS_SHA_H

#define RS_SHA_BYTES	32
#define RS_SHA_HEX		65		// com o zero do fim
#define RS_SHA_ROUNDS	20000	// custa uns milissegundos a quem entra e muito a quem tenta adivinhar

typedef struct rsSha_s {
	uint32_t	h[8], len;
	byte		buf[64];
	int			n;
} rsSha_t;

static uint32_t RS_ShaRot( uint32_t x, int n ) {
	return ( x >> n ) | ( x << ( 32 - n ) );
}

static void RS_ShaBlock( rsSha_t *s, const byte *p ) {
	static const uint32_t k[64] = {
		0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
		0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
		0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
		0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
		0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
		0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
		0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
		0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
	uint32_t	w[64], v[8], a, b;
	int			i;

	for ( i = 0; i < 16; i++ )
		w[i] = ( (uint32_t)p[i * 4] << 24 ) | ( (uint32_t)p[i * 4 + 1] << 16 ) | ( (uint32_t)p[i * 4 + 2] << 8 ) | p[i * 4 + 3];
	for ( ; i < 64; i++ )
		w[i] = w[i - 16] + ( RS_ShaRot( w[i - 15], 7 ) ^ RS_ShaRot( w[i - 15], 18 ) ^ ( w[i - 15] >> 3 ) )
			+ w[i - 7] + ( RS_ShaRot( w[i - 2], 17 ) ^ RS_ShaRot( w[i - 2], 19 ) ^ ( w[i - 2] >> 10 ) );
	memcpy( v, s->h, sizeof( v ) );
	for ( i = 0; i < 64; i++ ) {
		a = v[7] + ( RS_ShaRot( v[4], 6 ) ^ RS_ShaRot( v[4], 11 ) ^ RS_ShaRot( v[4], 25 ) ) + ( ( v[4] & v[5] ) ^ ( ~v[4] & v[6] ) ) + k[i] + w[i];
		b = ( RS_ShaRot( v[0], 2 ) ^ RS_ShaRot( v[0], 13 ) ^ RS_ShaRot( v[0], 22 ) ) + ( ( v[0] & v[1] ) ^ ( v[0] & v[2] ) ^ ( v[1] & v[2] ) );
		v[7] = v[6]; v[6] = v[5]; v[5] = v[4]; v[4] = v[3] + a;
		v[3] = v[2]; v[2] = v[1]; v[1] = v[0]; v[0] = a + b;
	}
	for ( i = 0; i < 8; i++ )
		s->h[i] += v[i];
}

static void RS_ShaInit( rsSha_t *s ) {
	static const uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };

	memset( s, 0, sizeof( *s ) );
	memcpy( s->h, h, sizeof( h ) );
}

static void RS_ShaAdd( rsSha_t *s, const void *data, int len ) {
	const byte *p = (const byte *)data;

	s->len += (uint32_t)len;
	while ( len-- > 0 ) {
		s->buf[s->n++] = *p++;
		if ( s->n == 64 ) {
			RS_ShaBlock( s, s->buf );
			s->n = 0;
		}
	}
}

static void RS_ShaDone( rsSha_t *s, byte out[RS_SHA_BYTES] ) {
	const uint32_t	bits = s->len * 8;
	int				i;

	s->buf[s->n++] = 0x80;
	if ( s->n > 56 ) {
		memset( s->buf + s->n, 0, 64 - s->n );
		RS_ShaBlock( s, s->buf );
		s->n = 0;
	}
	memset( s->buf + s->n, 0, 64 - s->n );
	for ( i = 0; i < 4; i++ )
		s->buf[60 + i] = (byte)( bits >> ( 24 - i * 8 ) );
	RS_ShaBlock( s, s->buf );
	for ( i = 0; i < RS_SHA_BYTES; i++ )
		out[i] = (byte)( s->h[i / 4] >> ( 24 - ( i % 4 ) * 8 ) );
}

static void RS_ShaHex( const byte *in, int n, char *out ) {
	static const char digit[] = "0123456789abcdef";
	int i;

	for ( i = 0; i < n; i++ ) {
		out[i * 2] = digit[in[i] >> 4];
		out[i * 2 + 1] = digit[in[i] & 15];
	}
	out[n * 2] = 0;
}

static qboolean RS_ShaUnhex( const char *in, byte out[RS_SHA_BYTES] ) {
	int i;

	if ( !in || strlen( in ) != RS_SHA_BYTES * 2 || strspn( in, "0123456789abcdef" ) != RS_SHA_BYTES * 2 )
		return qfalse;
	for ( i = 0; i < RS_SHA_BYTES * 2; i++ ) {
		const int v = in[i] <= '9' ? in[i] - '0' : in[i] - 'a' + 10;

		out[i / 2] = (byte)( ( i & 1 ) ? ( out[i / 2] | v ) : ( v << 4 ) );
	}
	return qtrue;
}

// resumo de dois pedaços de texto, com um separador que não aparece em nenhum deles
static void RS_ShaText( const char *a, const char *b, char hex[RS_SHA_HEX] ) {
	rsSha_t	s;
	byte	d[RS_SHA_BYTES];

	RS_ShaInit( &s );
	RS_ShaAdd( &s, a, (int)strlen( a ) );
	RS_ShaAdd( &s, "\n", 1 );
	RS_ShaAdd( &s, b, (int)strlen( b ) );
	RS_ShaDone( &s, d );
	RS_ShaHex( d, RS_SHA_BYTES, hex );
}
#if defined( _CGAME ) || defined( RS_ADMIN_TEST )
// a chave de uma conta, a partir da senha
static void RS_PassKey( const char *salt, const char *password, char key[RS_SHA_HEX] ) {
	byte	d[RS_SHA_BYTES];
	rsSha_t	s;
	int		i;

	RS_ShaInit( &s );
	RS_ShaAdd( &s, salt, (int)strlen( salt ) );
	RS_ShaAdd( &s, "\n", 1 );
	RS_ShaAdd( &s, password, (int)strlen( password ) );
	RS_ShaDone( &s, d );
	for ( i = 1; i < RS_SHA_ROUNDS; i++ ) {
		RS_ShaInit( &s );
		RS_ShaAdd( &s, d, sizeof( d ) );
		RS_ShaAdd( &s, salt, (int)strlen( salt ) );
		RS_ShaDone( &s, d );
	}
	RS_ShaHex( d, RS_SHA_BYTES, key );
}
#endif

static void RS_KeyStored( const char *key, char stored[RS_SHA_HEX] ) {
	RS_ShaText( "resolve", key, stored );
}

// chave XOR SHA256( guardado | sorteado ): a mesma conta faz a prova e a desfaz
static qboolean RS_KeyMask( const char *in, const char *stored, const char *nonce, char out[RS_SHA_HEX] ) {
	byte	a[RS_SHA_BYTES], b[RS_SHA_BYTES];
	char	mask[RS_SHA_HEX];
	int		i;

	RS_ShaText( stored, nonce, mask );
	if ( !RS_ShaUnhex( in, a ) || !RS_ShaUnhex( mask, b ) )
		return qfalse;
	for ( i = 0; i < RS_SHA_BYTES; i++ )
		a[i] ^= b[i];
	RS_ShaHex( a, RS_SHA_BYTES, out );
	return qtrue;
}

#endif
