/*
===========================================================================
CADENCE — mod de combate de sabre para OpenJK (um projeto SDG)

Este arquivo é compartilhado entre o servidor (game) e o cliente (cgame).
Tudo o que os dois lados precisam combinar fica aqui: versão, botão de
bloqueio e os índices de ps.stats[] usados pelo mod.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: cabeçalho público do mod (game + cgame)
#pragma once

#define CAD_NAME				"CADENCE"
#define CAD_VERSION				"0.1.0-fase1"

// CADENCE: botão de bloqueio.
// O cliente do OpenJK envia 16 bits de botões (+button0 a +button15).
// Os bits 0-11 já são usados pelo jogo base; o 12 está livre.
// O comando +cad_block (criado no cgame) aperta este botão.
#define CAD_BLOCK_BUTTON_INDEX	12
#define BUTTON_CAD_BLOCK		(1 << CAD_BLOCK_BUTTON_INDEX)	// 4096

// CADENCE: limites de valores guardados em ps.stats[].
// ps.stats[] viaja pela rede como short (16 bits com sinal), então
// nenhum valor pode passar de 32767.
#define CAD_STAT_MAXVALUE		32000

// CADENCE: utilidades compartilhadas (cad_shared.c)
void CAD_ToAscii( char *s );
