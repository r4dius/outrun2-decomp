// Game functions from 0x482f20 upwards: callees with register conventions and their callers.
#include "matching.h"

extern unsigned char *g_659928;

struct Name_48fd90
{
    unsigned char c[0x11];

    int FUN_48fd90(char *dst, int max);
};

// NONMATCHING: LTCG convention: the EXE passes this in ecx, dst in edi and max on the stack; ours moves max to ebx
int Name_48fd90::FUN_48fd90(char *dst, int max)
{
    const unsigned char *s = c;
    int n = 0;
    char sp = 0;
    if (*s)
    {
        do
        {
            if (n >= max)
                break;
            unsigned char c = *s;
            if (c >= 0x20)
            {
                c = g_659928[c - 0x20];
                if (c != '.')
                {
                    if (c == ' ')
                    {
                        if (sp)
                            continue;
                        sp = 1;
                    }
                    dst[n++] = c;
                }
            }
        } while (*++s);
    }
    dst[n] = 0;
    return n;
}

bool FUN_48fdf0(char *, int);

// NONMATCHING: follows FUN_48fd90's convention (max pushed on the stack)
bool __stdcall FUN_48fea0(Name_48fd90 *name)
{
    char buf[0x14];
    if (FUN_48fdf0(buf, name->FUN_48fd90(buf, 0x11)))
        return false;
    return !FUN_48fdf0(buf, name->FUN_48fd90(buf, 0x11));
}
KEEP_FUNCTION(FUN_48fea0)

