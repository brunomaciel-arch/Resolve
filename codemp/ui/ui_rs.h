/*
===========================================================================
RESOLVE — interface nova dos menus (sistema de design no módulo ui)

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: interface dos menus (ui_rs.c)
#pragma once

// fontes da interface nova (palavra-chave "font" dos menus)
#define RS_FONT_DISP		5	// Rajdhani SemiBold: navegação, títulos médios
#define RS_FONT_DISPB		6	// Rajdhani Bold: títulos
#define RS_FONT_TEXT		7	// Inter: texto
#define RS_FONT_TEXTB		8	// Inter SemiBold: texto de destaque
#define RS_FONT_MONO		9	// JetBrains Mono: números e teclas
#define RS_FONT_CAPS		10	// Rajdhani SemiBold espaçada: rótulos em maiúsculas
#define RS_FONT_FIRST		RS_FONT_DISP
#define RS_FONT_LAST		RS_FONT_CAPS

// componentes (palavra-chave "rsStyle" dos itens)
typedef enum {
	RSS_NONE,
	RSS_NAV,		// 1  item grande de navegação (menu principal, menu do jogo)
	RSS_TAB,		// 2  aba em maiúsculas
	RSS_ROW,		// 3  linha de ajuste: tecla, sim/não, lista, deslizante, campo, botão
	RSS_PRIMARY,	// 4  botão principal (lâmina ciano)
	RSS_GHOST,		// 5  botão com contorno fino
	RSS_SECTION,	// 6  título de seção com linha
	RSS_TEXT,		// 7  texto simples
	RSS_PANEL,		// 8  painel escuro com linha de destaque em cima
	RSS_LINE,		// 9  linha de 1 pixel
	RSS_DIAMOND,	// 10 losango
	RSS_EMBLEM,		// 11 emblema do Resolve
	RSS_BG,			// 12 fundo: imagem de mapa com movimento lento e sombras
	RSS_HINTS,		// 13 dicas de tecla no rodapé
	RSS_CAT,		// 14 categoria da coluna da esquerda
	RSS_UNUSED15,
	RSS_CARD,		// 16 cartão selecionável (preset)
	RSS_SEGMENT,	// 17 opção de um grupo de opções
	RSS_DETAIL,		// 18 painel de detalhe do item em foco
	RSS_CAPTION,	// 19 descrição do item em foco, em linha
	RSS_SCRIM,		// 20 sombras sobre o jogo ao vivo (menus dentro do jogo)
	RSS_KV,			// 21 rótulo e valor (só leitura)
	RSS_WORDMARK,	// 22 marca: STAR WARS / JEDI ACADEMY / RESOLVE
	RSS_PLAYERCARD,	// 23 cartão do jogador
	RSS_SERVERINFO,	// 24 servidor, mapa, modo e regras do Resolve (dentro do jogo)
	RSS_TITLE,		// 25 cabeçalho de tela: [Esc] voltar + título
	RSS_LIST,		// 26 lista com colunas (feeder): linhas, seleção, barra de rolagem fina
	RSS_COLHEAD,	// 27 cabeçalho de coluna que ordena a lista de servidores (rsSel = coluna)
	RSS_BROWSERINFO,// 28 cartão do servidor escolhido: foto do mapa, jogadores, modo, regras
	RSS_STATUS,		// 29 estado da lista de servidores (atualizando / quantos / quando)
	RSS_IMAGELIST,	// 30 grade de imagens (feeder): cabeças, cores, partes do corpo
	RSS_SWATCH,		// 31 cor de lâmina escolhível (rsColor; rsSel = cvar e valor)
	RSS_MAPCARD,	// 32 foto e nome do mapa escolhido na lista de mapas
	RSS_CHOICE,		// 33 opção grande de painel (equipe, votação): faixa de cor + texto + seta
	RSS_DROP,		// 34 filtro em botão: o valor e a seta para baixo
	RSS_VOTE,		// 35 votação aberta, com os votos
	RSS_FIELD,		// 36 campo de texto grande, sem rótulo
	RSS_SIEGEGOALS,	// 37 Cerco: objetivos de uma equipe (rsUnit: hold = a escolhida, mine = a minha)
	RSS_SIEGEMAP,	// 38 Cerco: mapa da missão, com os objetivos
	RSS_COUNT
} rsStyle_t;

struct itemDef_s;
struct menuDef_s;

void		RS_UI_Init( void );
void		RS_UI_DrawConnect( const struct uiClientState_s *cs, qboolean downloading );
void		RS_UI_ConsoleRemap( void );

// navegador de servidores (ui_main.c)
int			UI_RsNetSource( int *num );
// RESOLVE 1.1.1: lista de personagens (ui_rs_models.c)
int			UI_RsModelDirs( char *list, int size );
void		UI_RsBuildHeads( void );
qboolean	UI_RsHeadForTeam( const char *name, int team );
int			UI_RsHeadIndex( int team, qboolean sameModel );
qboolean	UI_RsHeadNoIcon( int actual );
const char	*UI_RsHeadLabel( int index );
int			UI_RsFeederCurrent( int feeder );
// RESOLVE 1.3.4: menu do servidor e regras de um servidor dos outros (ui_rs_server.c)
void		RS_UI_ServerInit( void );
void		RS_UI_ServerFrame( void );
int			RS_UI_RuleState( const char *name );	// 0 cvar comum, 1 regra oculta, 2 só ver, 3 editar
void		RS_UI_GetCvarString( const char *name, char *out, int size );
float		RS_UI_GetCvarValue( const char *name );
void		RS_UI_SetCvar( const char *name, const char *value );
qboolean	RS_UI_RemotePreset( int preset );
int			UI_RsServerCount( int feeder );
int			UI_RsServerCurrent( int feeder );
const char	*UI_RsServerText( int feeder, int row, int col );
void		UI_RsServerSelect( int feeder, int row );
void		UI_RsServerAct( const char *act );
const char	*UI_RsVoteMap( void );		// ui_main.c: o mapa e o modo escolhidos nas listas do menu
int			UI_RsVoteGametype( void );
// RESOLVE 1.1.1: miras (ui_rs_crosshair.c)
void		UI_RsBuildCrosshairs( void );
int			UI_RsCrosshairCount( void );
qhandle_t	UI_RsCrosshairImage( int index );
int			UI_RsCrosshairIndex( void );
void		UI_RsCrosshairSelect( int index );
const char	*UI_RsNetFilter( void );
int			UI_RsJoinGametype( void );
int			UI_RsServerSort( qboolean *descending );
qboolean	UI_RsServerRefresh( int *shown, int *total, char *date, int size );
qboolean	UI_RsCurrentServer( char *info, int size, qhandle_t *preview );
qboolean	UI_RsForceDisabledAll( int fdisable );
const char	*UI_RsOwnerDrawInfo( int ownerDraw, int *num );
qboolean	UI_RsCurrentMap( char *name, int size, qhandle_t *shot );
void		RS_UI_Frame( void );
// RESOLVE 1.0.4: cor livre das lâminas
void RS_UI_SliderRGB( int n, vec3_t rgb );
qboolean RS_UI_BladeRGB( int n, vec3_t rgb );
void RS_UI_LoadRGB( void );
const char *RS_UI_ApplyRGB( int n, const char *color );
const char *RS_UI_NearestColor( const vec3_t rgb );
const char	*RS_UI_MenuSet( qboolean ingame );

void		RS_UI_MenuPostParse( struct menuDef_s *menu );
void		RS_UI_DrawScrim( void );
// ui_rs_paint.c
void		RS_UI_Page( void );				// medidas de 1920x1080 cabendo na tela
void		RS_UI_FindShots( void );
void		RS_UI_Emblem( float cx, float cy, float r, float a );
void		RS_UI_Cross( float cx, float cy, float size, const vec4_t color, float a );
qboolean	RS_UI_MenuKey( struct menuDef_s *menu, int key );	// Q e E trocam de aba
qboolean	RS_UI_OverPrevious( const struct itemDef_s *item );	// cursor na seta "anterior" de uma opção
int			UI_RsServerMarks( int row );	// 1 usa o Resolve, 2 pede senha
qboolean	UI_RsServerRules( const char *addr, char *perfect, int perfectSize, char *bots, int botsSize );
qboolean	UI_RsCrosshairIsOwn( int index );
#define		RS_MAX_FLOW	7
void		RS_UI_Flow( struct menuDef_s *menu );
void		RS_UI_MenuActivated( struct menuDef_s *menu );
qboolean	RS_UI_ItemPaint( struct itemDef_s *item );
qboolean	RS_UI_SliderGeom( struct itemDef_s *item, float *x, float *w );
// 1.2.1: grade de imagens; as quatro devolvem qfalse quando o item não é uma grade nova
qboolean	RS_UI_GridMax( struct itemDef_s *item, int *max );
qboolean	RS_UI_GridOver( struct itemDef_s *item, float x, float y, int *flags );
qboolean	RS_UI_GridMouse( struct itemDef_s *item, float x, float y );
qboolean	RS_UI_GridKey( struct itemDef_s *item, int key, int *lastClick, qboolean *used );
qboolean	RS_UI_DrawCursor( void );

// acesso ao estado interno de ui_shared.c (teclas e edição)
void		RS_GetBindKeys( const char *command, int *k1, int *k2 );
qboolean	RS_IsBinding( struct itemDef_s *item );
qboolean	RS_IsEditing( struct itemDef_s *item );

// RESOLVE 1.1.0: OpenJK e EternalJK (ui_rs_engine.c)
int			RS_UI_ProbeShift( uiImport_t *import );
uiImport_t	*RS_UI_EngineTable( uiImport_t *import );
uiExport_t	*RS_UI_EngineExport( const uiExport_t *exports );
