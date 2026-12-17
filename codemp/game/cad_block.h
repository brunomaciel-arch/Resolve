/*
===========================================================================
CADENCE — regra do bloqueio por tempo de guarda (funções puras)

Nada aqui toca no jogo: recebe números e devolve números. Por isso dá
para testar fora do jogo (tests/cadence/cad_block_test.c).

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: cabeçalho da regra de bloqueio
#pragma once

#include "cad_public.h"

// O que acontece com cada lado depois de um golpe resolvido.
typedef struct cadBlockOutcome_s {
	cadBlockResult_t	result;
	int					damagePercent;		// quanto do dano passa (0 a 100)
	int					defenderStamina;	// soma à stamina do defensor (negativo = gasta)
	int					attackerStamina;	// soma à stamina do atacante (negativo = perde)
	int					attackerStaggerMs;	// atraso extra para o atacante atacar de novo
	qboolean			attackerBounce;		// o golpe do atacante quica no sabre
	qboolean			defenderParry;		// o defensor faz a animação de aparar
	qboolean			guardBreak;			// começa a guarda quebrada
} cadBlockOutcome_t;

/*
CAD_ResolveBlock

guardMs     ms desde que o defensor apertou o bloqueio; negativo = tecla solta
stamina     stamina atual do defensor
mashLocked  qtrue se esta pressão veio rápido demais depois de soltar (anti-spam)
p           parâmetros (cvars cad_*)

Regras (padrões):
  tecla solta                      -> NONE
  stamina zerada                   -> BROKEN
  t <= 150 e sem anti-spam         -> PERFECT
  t <= 150 com anti-spam           -> NORMAL
  150 < t <= 2000                  -> NORMAL
  t > 2000                         -> POOR
  NORMAL ou POOR que zeram a stamina viram BROKEN
*/
cadBlockResult_t	CAD_ResolveBlock( int guardMs, int stamina, qboolean mashLocked, const cadParams_t *p );

// Transforma o resultado nos efeitos para cada lado.
cadBlockOutcome_t	CAD_BlockOutcome( cadBlockResult_t result, const cadParams_t *p );

// Limita um valor de porcentagem a 0..100.
int					CAD_ClampPercent( int v );
