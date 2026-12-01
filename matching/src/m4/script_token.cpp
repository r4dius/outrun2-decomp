// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS
// Script text tokenizer.
#include "matching.h"
#include <string.h>

extern char g_95a558[];
extern int g_95a54c;
extern int g_95b260;
char FUN_4304d0();

const char *FUN_4303f0()
{
    char delims[6] = {' ', '\t', '\n', '\r', '\n', 0};
    if (g_95a54c == g_95b260 && !FUN_4304d0())
        return 0;
    char *p = &g_95a558[g_95a54c];
    if (*p == (char)0xff)
        return 0;
    char *t = strtok(p, delims);
    if (t)
        g_95a54c = t + strlen(t) + 1 - g_95a558;
    else
        g_95a54c = g_95b260;
    return t;
}