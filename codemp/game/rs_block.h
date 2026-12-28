/*
===========================================================================
RESOLVE — regra do bloqueio por tempo de guarda (funções puras)

Nada aqui toca no jogo: recebe números e devolve números. Por isso dá
para testar fora do jogo (tests/resolve/rs_block_test.c).

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: cabeçalho da regra de bloqueio
#pragma once

#include "rs_public.h"

#define RS_PASS_ALL		1000	// o dano inteiro

// O que acontece com cada lado depois de um golpe resolvido.
typedef struct rsBlockOutcome_s {
	rsBlockResult_t		result;
	int					damagePass;			// quanto do dano passa, em décimos de por cento (0 a 1000)
	int					defenderPosture;	// postura que o defensor ganha
	int					attackerPosture;	// postura que o atacante ganha
	int					attackerStaggerMs;	// atraso extra para o atacante atacar de novo
	qboolean			attackerBounce;		// o golpe do atacante quica no sabre
	qboolean			defenderParry;		// o defensor faz a animação de aparar
} rsBlockOutcome_t;

/*
RS_ResolveBlock

guardMs     ms desde que o defensor apertou o bloqueio; negativo = sem guarda
mashLocked  qtrue se esta pressão veio rápido demais depois de soltar (anti-spam)
p           parâmetros (cvars rs_*)

Regras (padrões):
  sem guarda                       -> NONE
  t <= 150 e sem anti-spam         -> PERFECT
  t <= 150 com anti-spam           -> NORMAL
  150 < t <= 2000                  -> NORMAL
  t > 2000                         -> POOR
*/
rsBlockResult_t		RS_ResolveBlock( int guardMs, qboolean mashLocked, const rsParams_t *p );

// Transforma o resultado nos efeitos para cada lado.
rsBlockOutcome_t	RS_BlockOutcome( rsBlockResult_t result, const rsParams_t *p );

// Limita um valor de porcentagem a 0..100.
int					RS_ClampPercent( int v );

/*
RS_PostureDecay

Quanto a postura cai (em milésimos de ponto) em msec milissegundos.
heavy    guarda pesada (andando devagar ou parado)
moving   correndo ou atacando
health   vida atual; maxHealth: vida máxima
*/
int					RS_PostureDecay( int msec, qboolean heavy, qboolean moving, int health, int maxHealth, const rsParams_t *p );
