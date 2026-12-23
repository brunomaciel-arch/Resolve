/*
===========================================================================
RESOLVE 1.1.1 — lista de personagens

Todo personagem instalado aparece no menu. O JKA deixava de fora:

  - pk3 sem o registro das pastas. O motor só acha uma pasta dentro do pk3 se
    ela tiver uma entrada própria no zip, e muitos programas não gravam essa
    entrada. O personagem funciona (/model nome), mas não aparece;
  - o que passasse de 2048 letras somando o nome de todas as pastas;
  - personagem sem ícone (icon_default), que aqui ganha uma silhueta e o nome;
  - variações: só model_default entrava. Agora entra todo model_*.skin com
    ícone, menos red e blue, que continuam só nas equipes.
===========================================================================
*/

#include <stdlib.h>
#include "ui_local.h"
#include "ui_rs.h"

#define RS_DIRLIST	65536
#define RS_SKINLIST	16384

static qboolean	rsHeadNoIcon[MAX_Q3PLAYERMODELS];

/*
Personagens do próprio jogo. Só importa para quem não tem ícone: no jogo
original são criaturas, naves e NPCs sem retrato, que continuam escondidos.
*/
static const char *const rsStockModels[] = {
	"_humanoid", "alora", "alora2", "assassin_droid", "atst", "bartender", "bespin_cop", "boba_fett", "chewbacca", "chiss",
	"cultist", "desann", "galak", "galak_mech", "glider", "gonk", "gran", "hazardtrooper", "howler", "human_merc", "imperial",
	"imperial_worker", "interrogator", "jan", "jawa", "jedi", "jedi_hf", "jedi_hm", "jedi_kdm", "jedi_rm", "jedi_tf", "jedi_zf",
	"jedi_spanki", "jeditrainer", "kyle", "lambdashuttle", "lando", "luke", "mark1", "mark2", "marka_ragnos", "minemonster",
	"moff", "monmothma", "morgan", "mouse", "mutant_rancor", "noghri", "player_swoop", "prisoner", "probe", "protocol", "r2d2",
	"r5d2", "ragnos", "rancor", "rax_joris", "rebel", "rebel_pilot", "reborn", "reborn_new", "reborn_twin", "reelo", "remote",
	"rockettrooper", "rodian", "rosh_penin", "saber_droid", "saboteur", "sand_creature", "sentry", "seeker", "shadowtrooper",
	"snowtrooper", "stormpilot", "stormtrooper", "swamptrooper", "swoop", "tauntaun", "tavion", "tavion_new", "tie_bomber",
	"tie_fighter", "trandoshan", "tusken", "ugnaught", "wampa", "weequay", "x-wing", "yt-1300", "z-95",
};

static qboolean RS_StockModel( const char *dir ) {
	size_t i;

	for ( i = 0; i < ARRAY_LEN( rsStockModels ); i++ ) {
		if ( !Q_stricmp( dir, rsStockModels[i] ) )
			return qtrue;
	}
	return qfalse;
}

static qboolean RS_FileExists( const char *path ) {
	fileHandle_t f = 0;

	trap->FS_Open( path, &f, FS_READ );
	if ( !f )
		return qfalse;
	trap->FS_Close( f );
	return qtrue;
}

static qboolean RS_HasIcon( const char *dir, const char *skin ) {
	static const char *const ext[] = { "jpg", "png", "tga" };	// os do motor
	char	path[MAX_QPATH];
	size_t	i;

	for ( i = 0; i < ARRAY_LEN( ext ); i++ ) {
		Com_sprintf( path, sizeof( path ), "models/players/%s/icon_%s.%s", dir, skin, ext[i] );
		if ( RS_FileExists( path ) )
			return qtrue;
	}
	return qfalse;
}

// Usa o esqueleto de gente? (cabeçalho do .glm: id, versão, nome[64], animação[64])
static qboolean RS_IsHumanoid( const char *dir ) {
	char			head[4 + 4 + MAX_QPATH + MAX_QPATH + 1];
	fileHandle_t	f = 0;
	int				len;

	len = trap->FS_Open( va( "models/players/%s/model.glm", dir ), &f, FS_READ );
	if ( !f )
		return qfalse;
	memset( head, 0, sizeof( head ) );
	if ( len >= (int)sizeof( head ) - 1 )
		trap->FS_Read( head, sizeof( head ) - 1, f );
	trap->FS_Close( f );
	return ( !memcmp( head, "2LGM", 4 ) && Q_stristr( head + 4 + 4 + MAX_QPATH, "_humanoid" ) ) ? qtrue : qfalse;
}

static int RS_AddDir( char *list, int size, int *used, int count, const char *name, int len ) {
	const char	*s;
	int			i;

	if ( len <= 0 || len >= MAX_QPATH || name[0] == '.' || memchr( name, '/', len ) )
		return count;
	for ( i = 0, s = list; i < count; i++, s += strlen( s ) + 1 ) {
		if ( (int)strlen( s ) == len && !Q_stricmpn( s, name, len ) )
			return count;
	}
	if ( *used + len + 1 > size )
		return count;
	memcpy( list + *used, name, len );
	list[*used + len] = 0;
	*used += len + 1;
	return count + 1;
}

/*
Nomes das pastas de models/players, um depois do outro, sem repetir e sem "/".
Primeiro as que só aparecem pelo model.glm (pk3 sem registro das pastas):
são sempre personagens instalados, e assim ficam no começo da lista.
*/
int UI_RsModelDirs( char *list, int size ) {
	char		*dirs = (char *)malloc( RS_DIRLIST ), *glms = (char *)malloc( RS_DIRLIST );
	const char	*s, *d;
	int			nDirs, nGlms, i, j, len, count = 0, used = 0;

	if ( !dirs || !glms ) {
		free( dirs );
		free( glms );
		return 0;
	}
	nDirs = trap->FS_GetFileList( "models/players", "/", dirs, RS_DIRLIST );
	// a "extensão" é só o fim do nome, então isto devolve "pasta/model.glm"
	nGlms = trap->FS_GetFileList( "models/players", "/model.glm", glms, RS_DIRLIST );

	for ( i = 0, s = glms; i < nGlms; i++, s += strlen( s ) + 1 ) {
		len = (int)strlen( s ) - (int)strlen( "/model.glm" );
		for ( j = 0, d = dirs; j < nDirs; j++, d += strlen( d ) + 1 ) {
			if ( len > 0 && !Q_stricmpn( s, d, len ) && ( d[len] == 0 || d[len] == '/' ) )
				break;
		}
		if ( j == nDirs )
			count = RS_AddDir( list, size, &used, count, s, len );
	}
	for ( j = 0, d = dirs; j < nDirs; j++, d += strlen( d ) + 1 ) {
		len = (int)strlen( d );
		if ( len && d[len - 1] == '/' )
			len--;
		count = RS_AddDir( list, size, &used, count, d, len );
	}
	free( dirs );
	free( glms );
	return count;
}

static void RS_AddHead( const char *dir, const char *skin, qboolean noIcon ) {
	char	name[sizeof( uiInfo.q3HeadNames[0] )];
	int		i;

	if ( uiInfo.q3HeadCount >= MAX_Q3PLAYERMODELS || strlen( dir ) + 1 + strlen( skin ) >= sizeof( name ) )
		return;
	Com_sprintf( name, sizeof( name ), "%s/%s", dir, skin );
	for ( i = 0; i < uiInfo.q3HeadCount; i++ ) {
		if ( !Q_stricmp( name, uiInfo.q3HeadNames[i] ) )
			return;
	}
	i = uiInfo.q3HeadCount++;
	Q_strncpyz( uiInfo.q3HeadNames[i], name, sizeof( uiInfo.q3HeadNames[i] ) );
	uiInfo.q3HeadIcons[i] = 0;	// carregado ao desenhar
	rsHeadNoIcon[i] = noIcon;
}

void UI_RsBuildHeads( void ) {
	char	*dirs = (char *)malloc( RS_DIRLIST ), *files = (char *)malloc( RS_SKINLIST );
	char	*dir, *file, skin[MAX_QPATH], first[MAX_QPATH];
	int		numDirs, numFiles, i, j;

	uiInfo.q3HeadCount = 0;
	if ( !dirs || !files ) {
		free( dirs );
		free( files );
		return;
	}
	numDirs = UI_RsModelDirs( dirs, RS_DIRLIST );
	for ( i = 0, dir = dirs; i < numDirs; i++, dir += strlen( dir ) + 1 ) {
		qboolean	hasDefault = qfalse, hasRed = qfalse, hasBlue = qfalse, listed = qfalse, listedDefault = qfalse;

		first[0] = 0;
		numFiles = trap->FS_GetFileList( va( "models/players/%s", dir ), "skin", files, RS_SKINLIST );
		for ( j = 0, file = files; j < numFiles; j++, file += strlen( file ) + 1 ) {
			if ( Q_stricmpn( file, "model_", 6 ) || strchr( file, '/' ) )
				continue;	// head_, torso_ e lower_ são da tela "Personagem próprio"
			COM_StripExtension( file + 6, skin, sizeof( skin ) );
			if ( !skin[0] )
				continue;
			if ( !Q_stricmp( skin, "default" ) )	hasDefault = qtrue;
			else if ( !Q_stricmp( skin, "red" ) )	hasRed = qtrue;
			else if ( !Q_stricmp( skin, "blue" ) )	hasBlue = qtrue;
			else if ( !first[0] )					Q_strncpyz( first, skin, sizeof( first ) );

			if ( RS_HasIcon( dir, skin ) ) {
				RS_AddHead( dir, skin, qfalse );
				if ( Q_stricmp( skin, "red" ) && Q_stricmp( skin, "blue" ) )
					listed = qtrue;
				if ( !Q_stricmp( skin, "default" ) )
					listedDefault = qtrue;
			}
		}

		// sem ícone: só personagem instalado, com esqueleto de gente e que não seja feito de partes
		if ( listedDefault || ( !hasDefault && ( listed || !first[0] ) ) )
			continue;
		if ( RS_StockModel( dir ) || !RS_IsHumanoid( dir ) || RS_FileExists( va( "models/players/%s/PlayerChoice.txt", dir ) ) )
			continue;
		RS_AddHead( dir, hasDefault ? "default" : first, qtrue );
		if ( hasRed )
			RS_AddHead( dir, "red", qtrue );
		if ( hasBlue )
			RS_AddHead( dir, "blue", qtrue );
	}
	free( dirs );
	free( files );
}

// Entra na lista desta equipe? (sem equipe: tudo, menos as skins de equipe)
qboolean UI_RsHeadForTeam( const char *name, int team ) {
	const char *skin = strrchr( name, '/' );

	if ( !skin )
		return qfalse;
	skin++;
	if ( team == TEAM_RED )
		return !Q_stricmp( skin, "red" ) ? qtrue : qfalse;
	if ( team == TEAM_BLUE )
		return !Q_stricmp( skin, "blue" ) ? qtrue : qfalse;
	return ( Q_stricmp( skin, "red" ) && Q_stricmp( skin, "blue" ) ) ? qtrue : qfalse;
}

/*
Posição do personagem em uso (cvar model) na lista desta equipe, -1 se não
está nela. O jogo guardava a posição em ui_selectedModelIndex; instalar ou
tirar um personagem mudava a ordem, e abrir o menu trocava o escolhido.
sameModel: aceita outra skin do mesmo personagem (ao mudar a cor da equipe).
*/
int UI_RsHeadIndex( int team, qboolean sameModel ) {
	char	model[MAX_QPATH];
	char	*slash;
	int		i, c = 0, same = -1, dirLen;

	trap->Cvar_VariableStringBuffer( "model", model, sizeof( model ) );
	slash = strchr( model, '/' );
	dirLen = slash ? (int)( slash - model ) : (int)strlen( model );
	if ( !dirLen )
		return -1;
	if ( !slash )
		Q_strcat( model, sizeof( model ), "/default" );

	for ( i = 0; i < uiInfo.q3HeadCount; i++ ) {
		if ( !UI_RsHeadForTeam( uiInfo.q3HeadNames[i], team ) )
			continue;
		if ( !Q_stricmp( uiInfo.q3HeadNames[i], model ) )
			return c;
		if ( same < 0 && !Q_stricmpn( uiInfo.q3HeadNames[i], model, dirLen + 1 ) )
			same = c;
		c++;
	}
	return sameModel ? same : -1;
}

// Sem ícone: imagem e nome no lugar do retrato
qboolean UI_RsHeadNoIcon( int actual ) {
	return ( actual >= 0 && actual < uiInfo.q3HeadCount ) ? rsHeadNoIcon[actual] : qfalse;
}
