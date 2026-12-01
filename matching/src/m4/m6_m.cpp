// Car reset, message table loading and replay selection.
#include "matching.h"
#include <stdlib.h>

struct Vec3_475e80
{
    float x;
    float y;
    float z;
};

struct Car_475e80
{
    int id;
    unsigned int flags;
    char pad8[0xc];
    Vec3_475e80 pos;
    char pad20[0xb62 - 0x20];
    short fb62;
    short fb64;
    char padb66[6];
    char bb6c;
    char bb6d;
    char padb6e[0xc5c - 0xb6e];
    unsigned int fc5c;
    char padc60[0x30];
    char mat_c90[0x40];
    char mat_cd0[0x58];
    Vec3_475e80 start;
    char padd34[0xdbc - 0xd34];
    float fdbc;
    float fdc0;
    float fdc4;
    char paddc8[0x10];
    float fdd8;
    float fddc;
};

extern int g_780258;
void FUN_46f350_c(Car_475e80 *c);
void FUN_40a060(void *m);
void FUN_440bd0(int, int);

// NONMATCHING: the EXE computes the g_780258 compare before the zero stores; scheduling
void FUN_475e80(Car_475e80 *c)
{
    FUN_46f350_c(c);
    c->flags = (c->flags & 0xffffff9e) | 0x82;
    c->fb62 = 0x3c;
    c->fb64 = 0;
    c->bb6c = 0;
    c->bb6d = 0;
    c->fb62 = g_780258 == 4 ? 0 : 0x3c;
    c->fc5c &= ~1;
    FUN_40a060(c->mat_c90);
    FUN_40a060(c->mat_cd0);
    c->start = c->pos;
    c->fdd8 = 1.5f;
    c->fddc = 1.5f;
    c->fdbc = 1.0f;
    c->fdc0 = 1.0f;
    c->fdc4 = 1.0f;
    FUN_440bd0(c->id, 0x40);
}
KEEP_FUNCTION(FUN_475e80)

extern int g_7f1938;

struct Info_459c30
{
    unsigned short id;
    short pad2;
    int f4;
    int kind;
};

struct Entry_459c30
{
    Info_459c30 *info;
    int id;
    char pad8[0x24];
    unsigned int time;
    int replay;
    unsigned int score;
    char pad38[0x1c];
    int stamp;
    char pad58[0x14];
};

int FUN_459bb0();
bool FUN_4f53b0();

struct Replays_459c30
{
    unsigned int count;
    Entry_459c30 entries[8];
    int best;
    unsigned int score;

    void FUN_459c30();
};

void Replays_459c30::FUN_459c30()
{
    int id = best;
    unsigned int top = score;
    int limit = FUN_459bb0();
    unsigned int low = limit;
    unsigned int i;
    for (i = 0; i < count; i++)
    {
        int age = g_7f1938 - entries[i].stamp;
        if (!FUN_4f53b0())
            age = 0;
        if (entries[i].info->id == entries[i].id && (entries[i].info->kind == 3 || entries[i].info->kind == 4) && age < 0xff
            && entries[i].time <= (unsigned int)limit && entries[i].score > top && entries[i].time <= low)
        {
            low = entries[i].time;
            id = entries[i].replay;
            top = entries[i].score;
        }
    }
    score = top;
    best = id;
}
KEEP_METHOD(void, Replays_459c30, FUN_459c30, ())

extern int g_7f8d78;
extern char *g_7f8d70;
extern char **g_7f8d74;
extern int g_64b91c[];
extern char g_62563c[];
int FUN_4493c0();
void *FUN_4239c0(const char *, const char *);
int FUN_423f10_v(void *f);
int FUN_423cb0(int a, int b, int c, int d);
void FUN_423bd0(void *);

// NONMATCHING: loop register allocation differs (string table conversion)
void FUN_465df0()
{
    void *f;
    int size;
    char **tab;
    g_7f8d78 = 0;
    f = FUN_4239c0((const char *)g_64b91c[FUN_4493c0()], g_62563c);
    if (!f)
        return;
    size = FUN_423f10_v(f);
    if (g_7f8d70)
        free(g_7f8d70);
    g_7f8d70 = (char *)malloc(size);
    FUN_423cb0((int)g_7f8d70, 1, size, (int)f);
    FUN_423bd0(f);
    tab = (char **)(g_7f8d70 + 8);
    g_7f8d74 = tab;
    if (*tab)
    {
        int n = g_7f8d78;
        do
        {
            short *src;
            char *dst;
            *tab = g_7f8d70 + (int)*tab;
            src = (short *)*tab;
            dst = *tab;
            while (*src)
            {
                *dst = (char)*src;
                src++;
                dst++;
            }
            *dst = 0;
            tab++;
            n++;
        } while (*tab);
        g_7f8d78 = n;
    }
}
