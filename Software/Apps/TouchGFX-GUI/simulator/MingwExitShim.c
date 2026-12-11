/*
 * TouchGFX Designer builds the simulator with a 32-bit MinGW that links the
 * old msvcrt runtime, which has no _Exit. The UNA SDK's simulator automation
 * (SDK/Simulator/Automation/Options.hpp) calls std::_Exit, so without this the
 * linker pulls in libmingw32's UCRT-only exit wrapper and fails with
 * "undefined reference to _imp___Exit / _imp__quick_exit".
 *
 * Defining _Exit here satisfies the reference before the libraries are
 * searched. Other toolchains (Linux, UCRT MinGW, MSVC) compile this to nothing.
 */
#if defined(__MINGW32__) && !defined(_UCRT)
#include <stdlib.h>

void _Exit(int status)
{
    _exit(status);
}
#endif
