// RESOLVE 1.3.4: os módulos do Linux abrem também em sistemas mais antigos (Debian 11 e 12, Ubuntu 20.04 e 22.04).
// O glibc 2.38 trouxe uma versão nova de fmod e fmodf; compilados num sistema novo, os módulos passavam a exigi-la e
// o jogo nem os abria nos outros. O CMake inclui este arquivo antes de cada fonte. O package.sh confere o resultado.
#pragma once
#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__)
	__asm__( ".symver fmod,fmod@GLIBC_2.2.5" );
	__asm__( ".symver fmodf,fmodf@GLIBC_2.2.5" );
#endif
