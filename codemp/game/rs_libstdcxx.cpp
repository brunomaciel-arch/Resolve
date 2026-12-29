/*
RESOLVE 1.3.5: os módulos para Linux abrem também com a libstdc++ de sistemas mais antigos.

Compilados com um GCC novo, eles passam a pedir duas funções que só a libstdc++ do GCC 11 e a do GCC 13 têm.
Até a 1.3.4, os do multiplayer pediam a do GCC 13 e não abriam no Debian 12 nem no Ubuntu 22.04, nem no
servidor. Elas são pequenas, e aqui vão dentro do módulo. O package.sh confere o resultado. GPLv2.
*/

// RESOLVE: arquivo novo do mod

#if defined(__linux__) && defined(__GNUC__) && !defined(__clang__)
#include <ios>
#include <cstdlib>

// GCC 11: pedido de memória com tamanho impossível
extern "C" __attribute__(( visibility( "hidden" ), noreturn )) void RS_BadArrayNewLength( void ) __asm__( "_ZSt28__throw_bad_array_new_lengthv" );
extern "C" void RS_BadArrayNewLength( void ) {
	abort();
}

// GCC 13: prepara std::cout e companhia. Antes dele, cada arquivo fazia isto por conta própria
extern "C" __attribute__(( visibility( "hidden" ) )) void RS_IosInit( void ) __asm__( "_ZSt21ios_base_library_initv" );
extern "C" void RS_IosInit( void ) {
}
static std::ios_base::Init rsIosInit;
#endif
