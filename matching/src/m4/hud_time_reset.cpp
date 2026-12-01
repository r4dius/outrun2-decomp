// Race HUD: time record reset.
#include "matching.h"
#include <string.h>

struct Time_4ba690
{
    unsigned int total;
    unsigned short h;
    unsigned short m;
    unsigned short s;
    unsigned short ms;
    char neg;
    char pad[3];
};

extern Time_4ba690 g_8446b0;
extern Time_4ba690 g_8446d4;
extern int g_844894[5];
extern Time_4ba690 g_844780[2];
extern int g_84481c[9];
extern short g_844840;
extern Time_4ba690 g_844710[2];
extern Time_4ba690 g_844848[4];
extern float g_8448ac;

// NONMATCHING: store scheduling across the zero registers
void FUN_4ba690()
{
    memset(g_844780, 0, sizeof(g_844780));
    memset(g_84481c, 0, sizeof(g_84481c));
    memset(g_844710, 0, sizeof(g_844710));
    memset(&g_8446b0, 0, sizeof(g_8446b0));
    memset(&g_8446d4, 0, sizeof(g_8446d4));
    memset(g_844894, 0, sizeof(g_844894));
    memset(g_844848, 0, sizeof(g_844848));
    g_844840 = 0;
    g_8448ac = 0.0f;
}
