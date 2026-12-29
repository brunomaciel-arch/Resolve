/*
===========================================================================
RESOLVE — mod de combate de sabre para OpenJK (um projeto SDG)

Este arquivo é compartilhado entre o servidor (game) e o cliente (cgame).
Tudo o que os dois lados precisam combinar fica aqui: versão, botões,
parâmetros de combate e o significado dos valores em ps.stats[].

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: cabeçalho público do mod (game + cgame)
#pragma once

#define RS_NAME				"Resolve"
#define RS_VERSION		"1.3.5"
// 1.3.5: a versão em que as regras que viajam pela rede (RS_WIRE) mudaram pela última vez. Servidor e
// jogador só precisam ter esta igual: uma versão que não mexe no multiplayer continua jogando com a
// anterior. Mudou uma regra RS_RULE, mude aqui também (tests/resolve/net_version.py confere).
#define RS_NET_VERSION		"1.3.4"

// RESOLVE 1.1.0: motor em que o cliente roda (o menu descobre e avisa o cgame por esta cvar)
#define RS_ENGINE_CVAR		"rs_engine"
#define RS_ENGINE_OPENJK		0
#define RS_ENGINE_ETERNALJK	1	// oficial (eternalcodes)
#define RS_ENGINE_JOF			2	// Jedi of Freedom

// RESOLVE: botões.
// O cliente do OpenJK envia 16 bits de botões (+button0 a +button15).
// Os bits 0-11 já são usados pelo jogo base.
//  - bit 12: bloqueio. O comando +rs_block (cgame) aperta este botão.
//  - bit 13: finta. O cgame dá um toque neste botão quando o jogador usa
//            a tecla de ligar/desligar o sabre no meio de um golpe.
#define RS_BLOCK_BUTTON_INDEX	12
#define BUTTON_RS_BLOCK		(1 << RS_BLOCK_BUTTON_INDEX)	// 4096
#define RS_FEINT_BUTTON_INDEX	13
#define BUTTON_RS_FEINT		(1 << RS_FEINT_BUTTON_INDEX)	// 8192
//  - bit 14: gancho (1.3.0). O comando +rs_grapple (cgame) aperta este botão.
#define RS_GRAPPLE_BUTTON_INDEX	14
#define BUTTON_RS_GRAPPLE	(1 << RS_GRAPPLE_BUTTON_INDEX)	// 16384
//  - bit 15: chute (1.3.2). O comando +rs_kick (cgame) aperta este botão. É o último: ações
//            novas daqui em diante vão por comando ou por generic_cmd, não por botão.
#define RS_KICK_BUTTON_INDEX	15
#define BUTTON_RS_KICK		(1 << RS_KICK_BUTTON_INDEX)		// 32768
#define RS_HOOK_MARK		77		// entityState_t.generic1 da entidade do gancho

// RESOLVE: limites de valores guardados em ps.stats[].
// ps.stats[] viaja pela rede como short (16 bits com sinal), então
// nenhum valor pode passar de 32767.
#define RS_STAT_MAXVALUE		32000

/*
Significado dos slots de ps.stats[] (enum em bg_public.h):

  STAT_RS_POSTURE  0 a rs_postureMax. Nasce em 0; enche com os bloqueios e
                   os especiais; no máximo, a postura quebra.
  STAT_RS_GUARD    > 0: bloqueio pressionado; valor = 1 + ms de guarda.
                    <= 0: solto; valor = -(1 + ms desde que soltou).
                    Um só número guarda o tempo de guarda e o tempo para o
                    anti-spam, porque os dois nunca valem ao mesmo tempo.
  STAT_RS_BREAK    ms que faltam da postura quebrada ou da abertura de um
                   especial (0 = livre). Nesse tempo não há guarda.
  STAT_RS_FLAGS    bits RS_FLAG_* abaixo.
  STAT_RS_SWING    > 0: golpe em andamento; valor = 1 + ms desde o início.
                    < 0: golpe acabou; faltam -valor ms de postura de prontidão.
                    0: parado, sabre relaxado.
  STAT_RS_FLAGS2   bits RS_FLAG2_* abaixo (1.0.3; os 16 bits de STAT_RS_FLAGS
                   acabaram, e o bit 0x8000 viraria sinal na rede).
  STAT_RS_MEMO     memória curta da 1.3.2, em pedaços: use RS_MemoGet e
                   RS_MemoSet, nunca o valor direto.
*/

/*
RESOLVE 1.3.2: memória de rede em pedaços

Regras como "quantas fintas seguidas" e "quanto falta para o próximo chute"
precisam do mesmo número no servidor e na previsão do cliente. Em vez de um
slot inteiro para cada uma, dividem 28 bits: os 16 de STAT_RS_MEMO e 12 campos
de 1 bit do playerState feitos para mods (userInt1 a userVec2[2]), que o motor
já envia e ninguém usava. Continua valendo com qualquer motor do JKA.

Horas são guardadas como marca do relógio do jogador (cmd.serverTime), em
unidades tiradas da própria cvar, e apagadas quando vencem: não há contagem
para ser feita quadro a quadro, e nenhum valor de cvar estoura o espaço.
*/
typedef enum rsMemo_e {
	RS_MEMO_HELD,		// 8 bits: quanto a guarda solta agora há pouco ficou erguida
	RS_MEMO_DEFENDED,	// 1 bit: ela defendeu um golpe de sabre (o próximo aperto é livre)
	RS_MEMO_CHAINED,	// 1 bit: o golpe atual já começou no ataque (encadeado ou ataque rápido)
	RS_MEMO_FEINTS,		// 4 bits: fintas seguidas
	RS_MEMO_FEINTAT,	// 5 bits: hora da última
	RS_MEMO_KICKON,		// 1 bit: esperando para chutar de novo
	RS_MEMO_KICKAT,		// 6 bits: hora do último chute
	RS_MEMO_NUM
} rsMemo_t;
#define RS_FLAG_MASHLOCK		0x0001	// esta pressão do bloqueio não pode dar perfeito (anti-spam)
#define RS_FLAG_BTN_BLOCK		0x0002	// botão de bloqueio estava apertado no quadro anterior
#define RS_FLAG_BTN_FEINT		0x0004	// botão de finta estava apertado no quadro anterior
#define RS_FLAG_STAGGER		0x0008	// bloqueio perfeito pendente: somar rs_pbStagger ao weaponTime
#define RS_FLAG_FEINTED		0x0010	// acabou de fintar (o servidor lê e limpa, para o rs_debug)
#define RS_FLAG_OPENING		0x0020	// golpe especial acabou: aplicar a abertura no próximo quadro
#define RS_FLAG_EXPOSED		0x0040	// o STAT_RS_BREAK atual é a abertura de um especial
#define RS_FLAG_HEAVY			0x0080	// guarda pesada: andando devagar ou parado, no chão
#define RS_FLAG_BROKEN		0x0100	// o STAT_RS_BREAK atual é uma postura quebrada
#define RS_FLAG_BREAKNEW		0x0200	// a postura acabou de quebrar (o servidor aplica a queda e avisa)
#define RS_FLAG_DECISIVE		0x0400	// o golpe decisivo desta quebra já foi usado
#define RS_FLAG_BREAKPOSE		0x0800	// a pose de postura quebrada (sabre jogado para cima) já foi posta
#define RS_FLAG_QUICKARMED	0x1000	// ataque rápido carregado: bloqueio e ataque seguros juntos
#define RS_FLAG_QUICKGO		0x2000	// soltou o bloqueio: o ataque rápido sai neste quadro
#define RS_FLAG_QUICKCUT		0x4000	// o ataque rápido começou: cortar a preparação no próximo quadro

// RESOLVE 1.0.3: STAT_RS_FLAGS2
#define RS_FLAG2_SWINGBLOCK	0x0001	// swingblock (como no MB2): bloqueio seguro durante o próprio golpe, no chão; a guarda sobe sozinha quando o golpe acaba, e chutes e socos não entram
#define RS_FLAG2_GUNAIM		0x0004	// 1.2.0: arma de fogo na mira (bloqueio seguro, ou terminando um tiro carregado)
#define RS_FLAG2_GUNPUNCH	0x0008	// 1.2.0: neste quadro, soco com a arma de fogo na mão
#define RS_FLAG2_GUNKICK	0x0010	// 1.2.0: neste quadro, chute com a arma de fogo na mão
#define RS_FLAG2_GUNHELD	0x0020	// 1.2.0: soltou a mira com o gatilho apertado: não vira soco até soltar
// 1.2.2: sabre e pistola (Tavion e Desann)
#define RS_FLAG2_PISTOL		0x0040	// o jogador escolheu o estilo Saber & Blaster Pistol (posto pelo servidor, a partir do userinfo)
#define RS_FLAG2_PISTOLAIM	0x0080	// pistola na mão esquerda, mirando (ataque alternativo seguro)
#define RS_FLAG2_PISTOLPOSE2	0x0100	// pose da mira: 0 = pose 1 (raios da Força), 1 = pose 2 (provocação)
#define RS_FLAG2_PISTOLHELD	0x0200	// soltou a mira com o ataque apertado: não vira golpe até soltar
#define RS_FLAG2_GHOST		0x1000	// 1.3.0: acabou de sair de um duelo e ainda encosta em alguém: os dois se atravessam
#define RS_DIMTAG_WORLD		33		// 1.3.0: etiqueta de camada de NPCs e das coisas deles
#define RS_FLAG2_GUARDWAIT	0x2000	// 1.3.0: apertou o bloqueio desequilibrado por um perfeito e ainda segura: a guarda sobe quando o braço volta
#define RS_FLAG2_GRAPPLE	0x4000	// 1.3.0: gancho preso: puxado até ps.lastHitLoc (bg_grapple.c)
#define RS_FLAG2_HOOKFLY	0x0800	// 1.3.1: no ar por causa do gancho, puxado ou já solto: pose de voo até tocar o chão
#define RS_FLAG2_GUARDWALK	0x0002	// correndo na guarda (ou na mira, 1.2.0): o movimento foi reduzido ao de andar (sem a guarda pesada)

// modos da postura quebrada (rs_breakMode)
#define RS_BREAK_OPEN			0	// sabre jogado para cima, braços abertos, parado
#define RS_BREAK_DISARM		1	// o sabre voa da mão, e fica aberto do mesmo jeito
#define RS_BREAK_KNOCKDOWN	2	// queda do JKA

// animação da postura quebrada: o cgame a desacelera para durar rs_breakTime
// 1.2.2: poses do tronco com a pistola na mão esquerda (o cgame congela no quadro indicado)
#define RS_STYLE_PISTOL		6	// rs_styleMain: o estilo Saber & Blaster Pistol (a base, Desann ou Tavion, é rs_pistolStyle)
#define RS_PISTOL_ANIM1			BOTH_FORCELIGHTNING_HOLD	// pose 1: sabre recolhido atrás
#define RS_PISTOL_FRAME1		3
#define RS_PISTOL_ANIM2			BOTH_ENGAGETAUNT			// pose 2: sabre baixo ao lado
#define RS_PISTOL_FRAME2		18

#define RS_BREAK_SABERMOVE	LS_H1_B_			// "sabre jogado para cima por cima da cabeça"
#define RS_BREAK_ANIM			BOTH_H1_S1_B_

/*
===========================================================================
Parâmetros de combate

Uma struct com um campo int para cada cvar de rs_cvars.h, com o mesmo
nome. O servidor preenche a partir das cvars; o cliente preenche a partir
da configstring que o servidor envia (CS_RS_RULES). Assim o código bg_*
(previsão de movimento) usa os mesmos números nos dois lados.
===========================================================================
*/

// Tudo inteiro, na unidade da cvar. Só rs_blockPoorDamage e rs_heavyPoorDamage ficam em décimos (125 = 12,5%).
typedef struct rsParams_s {
	#define RS_CVAR( name, defVal, flags, desc ) int name;
		#include "rs_cvars.h"
	#undef RS_CVAR
} rsParams_t;

extern rsParams_t rsParams;

// 1.3.4: regra que vai para os clientes (rs_cvars.h). É só nosso: sai com RS_FLAGS antes de chegar ao motor.
#define RS_WIRE				0x20000000u
#define RS_FLAGS( flags )	( ( flags ) & ~RS_WIRE )

// RESOLVE: resultado de um golpe contra quem está (ou não) na guarda
typedef enum rsBlockResult_e {
	RS_BLOCK_NONE,			// sem bloqueio: dano inteiro
	RS_BLOCK_PERFECT,		// perfeito: sem dano; a postura do atacante sobe forte, a do defensor quase nada
	RS_BLOCK_NORMAL,		// normal: sem dano; a postura do defensor sobe
	RS_BLOCK_POOR,			// ruim: parte do dano passa; a postura do defensor sobe muito
	RS_BLOCK_NUM
} rsBlockResult_t;

/*
RESOLVE: evento de combate (EV_RS_COMBAT), enviado como entidade temporária
para todos que estão perto. Campos:
  eventParm        rsEventKind_t
  otherEntityNum   quem recebeu o efeito (o defensor, ou quem quebrou/foi desarmado)
  otherEntityNum2  o outro lado (o atacante), ou ENTITYNUM_NONE
  time2            tempo de guarda em ms (bloqueios)
  generic1         postura que "otherEntityNum" ganhou (0 a 255)
  weapon           postura que "otherEntityNum2" ganhou (0 a 255)
  constantLight    bits RS_EVF_*
*/
typedef enum rsEventKind_e {
	RS_EV_NONE,
	RS_EV_PERFECT,		// bloqueio perfeito
	RS_EV_NORMAL,		// bloqueio normal
	RS_EV_POOR,			// bloqueio ruim
	RS_EV_BREAK,		// postura quebrada
	RS_EV_DISARM,		// sabre arrancado da mão
	RS_EV_CLASH,		// dois golpes se chocaram e se cancelaram
	RS_EV_DECISIVE,		// golpe decisivo em quem estava com a postura quebrada
	RS_EV_SHOTHIT,		// 1.3.1: um tiro devolvido pelo sabre acertou alguém
	RS_EV_KICK,			// 1.3.2: um chute acertou
	RS_EV_NUM
} rsEventKind_t;

#define RS_EVF_HEAVY		0x0001	// o bloqueio foi na guarda pesada
#define RS_EVF_MASHLOCK		0x0002	// o perfeito virou normal por causa do anti-spam
#define RS_EVF_COUNTER		0x0004	// o golpe foi um contra-ataque
#define RS_EVF_AIMED		0x0010	// 1.3.1: o tiro voltou para a mira de quem defendeu
#define RS_EVF_FELL			0x0020	// 1.3.2: o chute derrubou
#define RS_EVF_SHOT			0x0008	// 1.2.0: tiro defendido (1.3.0: qualquer resultado, custa Postura)

/*
RESOLVE 1.3.4: quem administra o servidor. Cada nível pode o que os de baixo podem.
RS_LV_HOST: quem abriu a partida no próprio PC, e o console do servidor. Ninguém age sobre ele.
*/
typedef enum rsLevel_e {
	RS_LV_NONE,
	RS_LV_MOD,
	RS_LV_ADMIN,
	RS_LV_OWNER,
	RS_LV_HOST
} rsLevel_t;

// situação de um jogador, na lista mandada a quem administra
#define RS_ST_MUTE			0x01
#define RS_ST_FREEZE		0x02
#define RS_ST_NODUEL		0x04
#define RS_LOAD_PHOTOS		64	// quantas fotos de carregamento cabem (gfx/rs/load/photo1...)

#define RS_ST_GOD			0x10	// invencível (rs_admin god)
#define RS_ST_VANISH		0x20	// invisível a quem não administra (rs_admin vanish)
#define RS_ST_NOMOD			0x08	// sem o Resolve, ou com outra versão

const char	*RS_AdmDuration( int sec, qboolean pt );	// rs_admin_text.c
const char	*RS_AdmLevel( int level, qboolean pt );
qboolean	RS_AdmFormat( const char *code, qboolean pt, int argc, const char *const *argv, char *out, int size );

// RESOLVE: utilidades compartilhadas (rs_shared.c)
void		RS_ToAscii( char *s );
qboolean	RS_ValidRGB( const char *hex );	// RESOLVE 1.0.4: exatamente RRGGBB
int			RS_ParamValue( const char *name, const char *string );	// o valor de uma cvar como vai em rsParams_t
void		RS_ParamsDefault( rsParams_t *p );
void		RS_ParamsFromInfo( rsParams_t *p, const char *systemInfo );	// servidores e demos até a 1.3.3
void		RS_ParamsPack( const rsParams_t *p, char *out, int size );	// 1.3.4: configstring CS_RS_RULES
qboolean	RS_ParamsUnpack( rsParams_t *p, const char *text );
const char	*RS_ResultName( rsBlockResult_t result );

// RESOLVE: estado do jogador (rs_shared.c). Funcionam no servidor e na previsão.
int			RS_GuardMs( const playerState_t *ps );			// ms de guarda, ou -1 se solto
int			RS_MsSinceRelease( const playerState_t *ps );	// ms desde que soltou o bloqueio
qboolean	RS_IsGuarding( const playerState_t *ps );		// guarda erguida e não quebrada
qboolean	RS_OffBalance( const playerState_t *ps );		// 1.3.0: levou um perfeito: braço jogado para trás, sem poder bloquear
qboolean	RS_DuelPreparing( const playerState_t *ps, int time );	// 1.3.0: duelo aceito, contagem antes de começar
qboolean	RS_Grappling( const playerState_t *ps );		// 1.3.0: gancho preso (bg_grapple.c)
void		RS_GrappleSlow( playerState_t *ps, float max );
qboolean	RS_InSwingMove( int saberMove );				// início, golpe, transição ou especial
qboolean	RS_IsSpecialMove( int saberMove );				// golpe especial de sabre (chute não conta)
qboolean	RS_SaberRelaxed( const playerState_t *ps );	// sabre abaixado (pose de desarmado)
qboolean	RS_CanFeint( const playerState_t *ps );		// pode cancelar o golpe agora
int			RS_MemoGet( const playerState_t *ps, rsMemo_t field );	// 1.3.2: memória de rede em pedaços
void		RS_MemoSet( playerState_t *ps, rsMemo_t field, int value );
void		RS_MemoClear( playerState_t *ps );
void		RS_MemoExpire( playerState_t *ps, int now );	// apaga as horas vencidas
int			RS_HeldMs( const playerState_t *ps );			// ms da guarda solta agora há pouco (0 = nada a continuar)
void		RS_SetHeld( playerState_t *ps, int ms );
int			RS_ImpactMs( int style, qboolean chained );		// do começo do golpe até a lâmina chegar
int			RS_FeintLimit( const playerState_t *ps );		// até quantos ms do golpe atual dá para fintar
int			RS_FeintCost( const playerState_t *ps );		// Postura que a próxima finta custa
void		RS_FeintNote( playerState_t *ps, int now );
qboolean	RS_KickRule( const playerState_t *ps );			// a tecla de chute vale para este jogador
int			RS_KickWaitMs( const playerState_t *ps, int now );	// ms até poder chutar de novo (0 = já pode)
void		RS_KickNote( playerState_t *ps, int now );
qboolean	RS_FreeSpecial( int saberMove );				// golpe em quem está caído: sem custo nem abertura
int			RS_PostureMax( void );							// rs_postureMax dentro dos limites
qboolean	RS_AddPosture( playerState_t *ps, int delta );	// soma, limita e quebra a postura no máximo (devolve qtrue se quebrou agora)
qboolean	RS_PostureBroken( const playerState_t *ps );	// está no tempo de postura quebrada
void		RS_PackPosture( entityState_t *s, const playerState_t *ps );	// postura nos 7 bits user* do entityState
void RS_PackDimTag( entityState_t *s, int tag );
int RS_UnpackDimTag( const entityState_t *s );
qboolean RS_EntityGhost( const entityState_t *s );
float		RS_UnpackPosture( const entityState_t *s );						// postura de outro jogador, 0..1
int			RS_ScaleCost( int cost, qboolean heavy );		// postura com o desconto da guarda pesada
qboolean	RS_IsFirearm( int weapon );						// 1.2.0: arma de fogo da regra da mira (granadas, minas e fixas não)
qboolean	RS_GunRule( const playerState_t *ps );			// a regra da mira vale para este jogador agora
qboolean	RS_GunAiming( const playerState_t *ps );		// está mirando com a arma de fogo
qboolean	RS_GunSteady( const playerState_t *ps );		// parado ou andando devagar, no chão: tiro sem dispersão extra
int			RS_GunTorsoAnim( const playerState_t *ps );		// pose do tronco com a arma: pronta ou abaixada
// 1.2.2: sabre e pistola
qboolean	RS_PistolForm( const playerState_t *ps );		// está na forma sabre + pistola (Tavion ou Desann, um sabre)
qboolean	RS_PistolAiming( const playerState_t *ps );		// pistola na mão esquerda, mirando
void		RS_PistolLine( const vec3_t origin, float viewheight, const vec3_t viewangles, vec3_t start, vec3_t dir );	// de onde o tiro sai e para onde vai
void		RS_UnpackPistol( const entityState_t *s, qboolean *form, qboolean *aiming, qboolean *pose2 );	// o mesmo, de qualquer jogador
void		RS_HeavyParams( rsParams_t *p );				// troca os limites pelos da guarda pesada
