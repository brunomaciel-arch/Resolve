# CADENCE — histórico de versões

## 0.1.0-fase1 — 16/12/2026
Fundação. O combate ainda é o do JKA original.

- Todas as cvars `cad_*` da especificação registradas, com valor padrão e descrição em português.
- Stamina guardada no jogador (`STAT_CAD_STAMINA`), cheia ao nascer. Ainda não é gasta nem aparece na tela.
- Botão de bloqueio `+cad_block` (envia o botão 12 do cliente). Ainda não bloqueia nada.
- Comando `/cad_info`: mostra a versão do cliente e do servidor e os valores atuais.
  `/cad_info tudo` mostra as descrições; `/cad_info <cvar>` mostra uma só.
- Arquivo `cadence_teclas.cfg` no pk3: `exec cadence_teclas` põe o bloqueio no botão direito.
- Testes fora do jogo para as listas de cvars, os limites de rede e o `/cad_info`.

## 0.0.0 — Fase 0
Build limpo do OpenJK (módulos game, cgame e ui) para Windows 64 bits e Linux 64 bits.
