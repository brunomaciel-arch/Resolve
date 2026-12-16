/*
===========================================================================
CADENCE — utilidades compiladas tanto no servidor (game) quanto no
cliente (cgame).

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: arquivo novo do mod

#include "qcommon/q_shared.h"
#include "bg_public.h"

/*
CAD_ToAscii

O console do JKA não desenha UTF-8: "ç" ou "ã" viram lixo na tela.
As descrições do mod são escritas em português correto no código e
convertidas aqui, no momento de imprimir, para letras sem acento.
Funciona no próprio buffer (o texto só diminui).
*/
void CAD_ToAscii( char *s ) {
	const unsigned char	*in = (const unsigned char *)s;
	char				*out = s;

	while ( *in ) {
		unsigned char c = *in;

		if ( c < 0x80 ) {
			*out++ = (char)c;
			in++;
			continue;
		}

		// Latin-1 em UTF-8: 0xC3 seguido de um byte
		if ( c == 0xC3 && in[1] ) {
			unsigned char d = in[1];
			char r = '?';

			if      ( d >= 0xA0 && d <= 0xA5 ) r = 'a';
			else if ( d == 0xA7 )              r = 'c';
			else if ( d >= 0xA8 && d <= 0xAB ) r = 'e';
			else if ( d >= 0xAC && d <= 0xAF ) r = 'i';
			else if ( d == 0xB1 )              r = 'n';
			else if ( d >= 0xB2 && d <= 0xB6 ) r = 'o';
			else if ( d >= 0xB9 && d <= 0xBC ) r = 'u';
			else if ( d >= 0x80 && d <= 0x85 ) r = 'A';
			else if ( d == 0x87 )              r = 'C';
			else if ( d >= 0x88 && d <= 0x8B ) r = 'E';
			else if ( d >= 0x8C && d <= 0x8F ) r = 'I';
			else if ( d == 0x91 )              r = 'N';
			else if ( d >= 0x92 && d <= 0x96 ) r = 'O';
			else if ( d >= 0x99 && d <= 0x9C ) r = 'U';

			*out++ = r;
			in += 2;
			continue;
		}

		// travessão e sinal de menos tipográfico (E2 80 93/94, E2 88 92) viram '-'
		if ( c == 0xE2 && in[1] && in[2] ) {
			if ( ( in[1] == 0x80 && ( in[2] == 0x93 || in[2] == 0x94 ) ) || ( in[1] == 0x88 && in[2] == 0x92 ) )
				*out++ = '-';
			else
				*out++ = '?';
			in += 3;
			continue;
		}

		// qualquer outro caractere multibyte: pula o caractere inteiro
		in++;
		while ( ( *in & 0xC0 ) == 0x80 )
			in++;
		*out++ = '?';
	}

	*out = '\0';
}
