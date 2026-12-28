/*
===========================================================================
RESOLVE — contas de giro e de osso, usadas pelo braço da pistola
(cg_resolve_pistol.c, de onde vieram) e pelo contato das lâminas
(cg_resolve_contact.c)
===========================================================================
*/

// RESOLVE: arquivo novo do mod
#pragma once

typedef float rsMat_t[3][3];	// [linha][coluna]; a coluna é o eixo

static inline void RsMul( const rsMat_t a, const rsMat_t b, rsMat_t out ) {
	int i, k;

	for ( i = 0; i < 3; i++ )
		for ( k = 0; k < 3; k++ )
			out[i][k] = a[i][0] * b[0][k] + a[i][1] * b[1][k] + a[i][2] * b[2][k];
}

static inline void RsMulT( const rsMat_t a, const rsMat_t b, rsMat_t out ) {	// a * b transposta
	int i, k;

	for ( i = 0; i < 3; i++ )
		for ( k = 0; k < 3; k++ )
			out[i][k] = a[i][0] * b[k][0] + a[i][1] * b[k][1] + a[i][2] * b[k][2];
}

static inline void RsTurn( const rsMat_t m, const vec3_t v, vec3_t out ) {
	int i;

	for ( i = 0; i < 3; i++ )
		out[i] = m[i][0] * v[0] + m[i][1] * v[1] + m[i][2] * v[2];
}

static inline void RsColumns( const vec3_t x, const vec3_t y, const vec3_t z, rsMat_t out ) {
	int i;

	for ( i = 0; i < 3; i++ ) {
		out[i][0] = x[i];
		out[i][1] = y[i];
		out[i][2] = z[i];
	}
}

// O menor giro que leva "from" a "to" (os dois de tamanho 1)
static inline void RsArc( const vec3_t from, const vec3_t to, rsMat_t out ) {
	const float	c = DotProduct( from, to );
	vec3_t		v;
	float		k;

	CrossProduct( from, to, v );
	k = c > -0.999f ? 1.0f / ( 1.0f + c ) : 0.0f;
	out[0][0] = c + k * v[0] * v[0];		out[0][1] = k * v[0] * v[1] - v[2];	out[0][2] = k * v[0] * v[2] + v[1];
	out[1][0] = k * v[0] * v[1] + v[2];	out[1][1] = c + k * v[1] * v[1];		out[1][2] = k * v[1] * v[2] - v[0];
	out[2][0] = k * v[0] * v[2] - v[1];	out[2][1] = k * v[1] * v[2] + v[0];	out[2][2] = c + k * v[2] * v[2];
}

// Entre dois giros, sem deformar
static inline void RsBetween( const rsMat_t a, const rsMat_t b, float f, rsMat_t out ) {
	vec3_t	x, y, z;
	int		i;

	for ( i = 0; i < 3; i++ ) {
		x[i] = a[i][0] + ( b[i][0] - a[i][0] ) * f;
		y[i] = a[i][1] + ( b[i][1] - a[i][1] ) * f;
	}
	if ( VectorNormalize( x ) < 0.05f ) {
		memcpy( out, b, sizeof( rsMat_t ) );
		return;
	}
	VectorMA( y, -DotProduct( x, y ), x, y );
	if ( VectorNormalize( y ) < 0.05f ) {
		memcpy( out, b, sizeof( rsMat_t ) );
		return;
	}
	CrossProduct( x, y, z );
	RsColumns( x, y, z, out );
}

/*
Fixa a direção de um osso, em relação ao corpo todo e não ao osso de cima
(BONE_ANGLES_REPLACE). O +180 que o motor soma com POSITIVE_Y sai aqui.
*/
static inline void RsBoneSet( void *g2, const char *bone, const rsMat_t m ) {
	vec3_t angles;

	angles[YAW] = RAD2DEG( atan2f( m[1][0], m[0][0] ) );
	angles[PITCH] = RAD2DEG( asinf( Com_Clamp( -1.0f, 1.0f, -m[2][0] ) ) ) - 180.0f;
	angles[ROLL] = RAD2DEG( atan2f( m[2][1], m[2][2] ) );
	trap->G2API_SetBoneAngles( g2, 0, bone, angles, BONE_ANGLES_REPLACE, POSITIVE_Z, POSITIVE_Y, POSITIVE_X, NULL, 0, cg.time );
}

static inline void RsBoneFree( void *g2, const char *bone ) {
	trap->G2API_SetBoneAngles( g2, 0, bone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
}

// Onde o osso (ou a marca) está, no espaço do corpo. O G2API_GetBoltMatrix devolve
// os dois primeiros eixos trocados (é o que o código do jogo espera): aqui eles voltam.
static inline qboolean RsBoneGet( const centity_t *cent, int bolt, vec3_t org, rsMat_t m ) {
	mdxaBone_t	b;
	vec3_t		scale;
	int			i;

	VectorCopy( cent->modelScale, scale );
	if ( bolt < 0 || !trap->G2API_GetBoltMatrix( cent->ghoul2, 0, bolt, &b, vec3_origin, vec3_origin, cg.time, cgs.gameModels, scale ) )
		return qfalse;
	for ( i = 0; i < 3; i++ ) {
		org[i] = b.matrix[i][3];
		m[i][0] = b.matrix[i][1];
		m[i][1] = -b.matrix[i][0];
		m[i][2] = b.matrix[i][2];
	}
	return qtrue;
}

static inline void RsToBody( const matrix3_t axis, const vec3_t in, vec3_t out ) {
	int i;

	for ( i = 0; i < 3; i++ )
		out[i] = DotProduct( in, axis[i] );
}

static inline void RsToWorld( const matrix3_t axis, const vec3_t in, vec3_t out ) {
	int i;

	for ( i = 0; i < 3; i++ )
		out[i] = in[0] * axis[0][i] + in[1] * axis[1][i] + in[2] * axis[2][i];
}
