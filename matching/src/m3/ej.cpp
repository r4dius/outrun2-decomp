// Game functions of the m3 share (batch ej).
#include "matching.h"

extern "C" __declspec(dllimport) unsigned short __stdcall htons(unsigned short);

struct Info_m3ej
{
    char pad[8];
    int kind;
};

struct Unit_m3ej
{
    char pad[0x240];
    char ready;
};

struct Game_m3ej
{
    char pad[7];
    char b7;
    char pad8[0xc];
    int count;
    Unit_m3ej *units[17];
    Info_m3ej *info;
};

struct Peer_m3ej
{
    int id;
    char pad[0x1c];
};

extern int g_850b10;
extern int g_850b14;
extern unsigned int g_850b18;
extern Peer_m3ej *g_850b1c_m3ej;
extern char g_850b24;
extern char g_850b2c;
extern int g_850b34;
extern char g_850b04;
extern int g_6aa334;
extern Game_m3ej *g_7d68ac;
Game_m3ej **g_7d68ac_addr_ej = &g_7d68ac;

void *keep_m3_g_7d68ac_ej = &g_7d68ac;

int FUN_43fa00();
void FUN_455d30(int);
void FUN_4f55d0();
void FUN_516440();
void FUN_516550();

void FUN_4f5680()
{
    Game_m3ej *g = g_7d68ac;
    if (g_850b10 != 0 && g_850b10 != 1 && (!g || !g->info))
    {
        g_850b10 = 1;
        g_850b2c = 0;
        g_850b24 = 0;
    }
    switch (g_850b10)
    {
    case 2:
        if (g->info->kind == 7)
        {
            g_850b14 = 0x3c000;
            g_850b10 = 11;
            return;
        }
        g_850b2c = 0;
        if (g->b7)
        {
            g_850b10 = 10;
            g_850b14 = 0x78;
            int i;
            for (i = 0; i < g_7d68ac->count; i++)
                g_7d68ac->units[i]->ready = 0;
            g_7d68ac->units[0]->ready = 1;
            return;
        }
        g_850b14 = 0x3c000;
        g_850b24 = 0;
        g_850b10 = 11;
        return;
    case 10:
    {
        int n;
        for (n = 0; n < g_850b34; n++)
        {
            int id = g_850b1c_m3ej[n].id;
            int j;
            for (j = 0; j < g->count; j++)
                if (id == *(unsigned short *)g->units[j])
                    break;
            if (j != g->count && !g->units[j]->ready)
                return;
        }
        FUN_516440();
        g_850b10 = 7;
        return;
    }
    case 11:
        FUN_516550();
        if (g_7d68ac->info->kind != 7 && !g_850b24)
            return;
        g_850b10 = 9;
    case 7:
        g_850b14 -= FUN_43fa00();
        if (g_850b14 > 0)
            return;
        g_850b18 = 1 - g_850b14;
        FUN_455d30(g_850b18);
        g_850b10 = 0;
        g_850b04 = 1;
        return;
    case 9:
        htons(0xa1f1);
        g_6aa334--;
        if (g_850b18 % 6 == 0)
            FUN_4f55d0();
        g_850b14 += -FUN_43fa00() << 11;
        if (g_850b14 >= 0x400)
            return;
        g_850b04 = 1;
        g_850b10 = 0;
        g_850b18 = 1 - g_850b14 / 2048;
        FUN_455d30(g_850b18);
        return;
    }
}
KEEP_FUNCTION(FUN_4f5680)
