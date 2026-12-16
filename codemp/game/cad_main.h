/*
===========================================================================
CADENCE — funções do servidor usadas pelos arquivos do jogo base
===========================================================================
*/

// CADENCE: cabeçalho do servidor (só game)
#pragma once

void	CAD_Init( void );
void	CAD_ClientSpawn( gentity_t *ent );
int		CAD_StaminaMax( void );

void	Cmd_CadInfo_f( gentity_t *ent );
void	Svcmd_CadInfo_f( void );
