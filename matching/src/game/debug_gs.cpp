// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS
// Modules built with buffer security checks.
#include "matching.h"
#include <stdio.h>
#include <stdarg.h>

void FUN_4021b0(const char *format, ...)
{
    char text[256];
    va_list args;
    va_start(args, format);
    _vsnprintf(text, sizeof(text), format, args);
}
KEEP_FUNCTION(FUN_4021b0)

const char *FUN_406b70();
extern "C" __declspec(dllimport) int __stdcall DeleteFileA(const char *);

int FUN_406bd0(const char *name)
{
    char path[0x400];
    const char *dir = FUN_406b70();
    if (!dir)
        return 0x12;
    sprintf(path, "%s%s", dir, name);
    return DeleteFileA(path) ? 0 : 0x12;
}
KEEP_FUNCTION(FUN_406bd0)
