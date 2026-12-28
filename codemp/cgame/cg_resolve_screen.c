/*
===========================================================================
RESOLVE 1.3.3 — o resto da tela de jogo

Tudo que o Jedi Academy desenhava por cima da cena e que não é de sabre nem de
veículo: placar de cima, tempo, equipe, avisos, votação, chat, itens, poderes
ativos, conexão, barras de vida embaixo da mira, Siege. Medidas de 1920x1080,
desenho de ui/rs_draw.c e ícones de gen_icons.py.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"
#include "ui/keycodes.h"
#include "ui/rs_draw.h"
#include "ui/rs_icons.h"

// idioma do menu (ui_rsLang)
qboolean CG_RsPT( void ) {
	static int		checked = -1;
	static qboolean	pt = qfalse;
	char			lang[8] = "";

	if ( checked != cg.time ) {
		checked = cg.time;
		trap->Cvar_VariableStringBuffer( "ui_rsLang", lang, sizeof( lang ) );
		pt = !Q_stricmpn( lang, "pt", 2 ) ? qtrue : qfalse;
	}
	return pt;
}
#define SC_L( pt, en )	( CG_RsPT() ? ( pt ) : ( en ) )

// nome curto de uma tecla, como está escrito nela
const char *CG_RsKeyName( int key ) {
	static char	one[2];
	static const struct { int key; const char *pt, *en; } names[] = {
		{ A_SPACE, "ESPAÇO", "SPACE" }, { A_ENTER, "ENTER", "ENTER" }, { A_TAB, "TAB", "TAB" }, { A_SHIFT, "SHIFT", "SHIFT" }, { A_CTRL, "CTRL", "CTRL" },
		{ A_ALT, "ALT", "ALT" }, { A_CAPSLOCK, "CAPS", "CAPS" }, { A_BACKSPACE, "BACKSPACE", "BACKSPACE" }, { A_INSERT, "INSERT", "INSERT" }, { A_DELETE, "DEL", "DEL" },
		{ A_HOME, "HOME", "HOME" }, { A_END, "END", "END" }, { A_PAGE_UP, "PGUP", "PGUP" }, { A_PAGE_DOWN, "PGDN", "PGDN" }, { A_ESCAPE, "ESC", "ESC" },
		{ A_CURSOR_UP, "SETA CIMA", "UP" }, { A_CURSOR_DOWN, "SETA BAIXO", "DOWN" }, { A_CURSOR_LEFT, "SETA ESQ.", "LEFT" }, { A_CURSOR_RIGHT, "SETA DIR.", "RIGHT" },
		{ A_MOUSE1, "MOUSE 1", "MOUSE 1" }, { A_MOUSE2, "MOUSE 2", "MOUSE 2" }, { A_MOUSE3, "MOUSE 3", "MOUSE 3" }, { A_MOUSE4, "MOUSE 4", "MOUSE 4" }, { A_MOUSE5, "MOUSE 5", "MOUSE 5" },
		{ A_MWHEELUP, "RODA CIMA", "WHEEL UP" }, { A_MWHEELDOWN, "RODA BAIXO", "WHEEL DOWN" },
		{ A_F1, "F1", "F1" }, { A_F2, "F2", "F2" }, { A_F3, "F3", "F3" }, { A_F4, "F4", "F4" }, { A_F5, "F5", "F5" }, { A_F6, "F6", "F6" }, { A_F7, "F7", "F7" }, { A_F8, "F8", "F8" },
		{ A_F9, "F9", "F9" }, { A_F10, "F10", "F10" }, { A_F11, "F11", "F11" }, { A_F12, "F12", "F12" },
		{ A_KP_0, "NUM 0", "NUM 0" }, { A_KP_1, "NUM 1", "NUM 1" }, { A_KP_2, "NUM 2", "NUM 2" }, { A_KP_3, "NUM 3", "NUM 3" }, { A_KP_4, "NUM 4", "NUM 4" },
		{ A_KP_5, "NUM 5", "NUM 5" }, { A_KP_6, "NUM 6", "NUM 6" }, { A_KP_7, "NUM 7", "NUM 7" }, { A_KP_8, "NUM 8", "NUM 8" }, { A_KP_9, "NUM 9", "NUM 9" },
		{ A_KP_PLUS, "NUM +", "NUM +" }, { A_KP_MINUS, "NUM -", "NUM -" }, { A_KP_ENTER, "NUM ENTER", "NUM ENTER" }, { A_KP_PERIOD, "NUM .", "NUM ." },
	};
	size_t i;

	for ( i = 0; i < ARRAY_LEN( names ); i++ )
		if ( names[i].key == key )
			return SC_L( names[i].pt, names[i].en );
	if ( key > ' ' && key < 127 ) {
		one[0] = (char)toupper( key );
		return one;
	}
	return key > 0 ? "?" : "";
}
