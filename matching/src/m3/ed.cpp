// Game functions of the m3 share (hundred-and-thirty-fourth batch).
#include "matching.h"

struct Table_m3ed_15
{
    int v[15];
};

struct Table_m3ed_20
{
    int v[20];
};

struct Table_m3ed_25
{
    int v[25];
};

struct Table_m3ed_30
{
    int v[30];
};

struct Table_m3ed_40
{
    int v[40];
};

struct Table_m3ed_50
{
    int v[50];
};

struct Table_m3ed_55
{
    int v[55];
};

struct Table_m3ed_65
{
    int v[65];
};

struct Table_m3ed_70
{
    int v[70];
};

struct Table_m3ed_95
{
    int v[95];
};

extern Table_m3ed_20 g_84c380;
extern Table_m3ed_20 g_6a5df8;
extern Table_m3ed_70 g_84cd50;
extern Table_m3ed_70 g_6a5e48;
extern Table_m3ed_95 g_84c500;
extern Table_m3ed_95 g_6a5f60;
extern Table_m3ed_25 g_84ca50;
extern Table_m3ed_25 g_6a60e0;
extern Table_m3ed_65 g_84c948;
extern Table_m3ed_65 g_6a6148;
extern Table_m3ed_20 g_84c7f8;
extern Table_m3ed_20 g_6a6250;
extern Table_m3ed_20 g_84c0c0;
extern Table_m3ed_20 g_6a62a0;
extern Table_m3ed_15 g_84cb10;
extern Table_m3ed_15 g_6a62f0;
extern Table_m3ed_25 g_84bd68;
extern Table_m3ed_25 g_6a6330;
extern Table_m3ed_30 g_84c680;
extern Table_m3ed_30 g_6a6398;
extern Table_m3ed_25 g_84cc20;
extern Table_m3ed_25 g_6a6410;
extern Table_m3ed_50 g_84cc88;
extern Table_m3ed_50 g_6a6478;
extern Table_m3ed_20 g_84c848;
extern Table_m3ed_20 g_6a6540;
extern Table_m3ed_20 g_84c1b0;
extern Table_m3ed_20 g_6a6590;
extern Table_m3ed_20 g_84bec0;
extern Table_m3ed_20 g_6a65e0;
extern Table_m3ed_20 g_84c7a8;
extern Table_m3ed_20 g_6a6630;
extern Table_m3ed_20 g_84cac0;
extern Table_m3ed_20 g_6a6680;
extern Table_m3ed_30 g_84cb50;
extern Table_m3ed_30 g_6a66d0;
extern Table_m3ed_50 g_84c3d0;
extern Table_m3ed_50 g_6a6748;
extern Table_m3ed_40 g_84bdd0;
extern Table_m3ed_40 g_6a6810;
extern Table_m3ed_20 g_84bf10;
extern Table_m3ed_20 g_6a68b0;
extern Table_m3ed_55 g_84c250;
extern Table_m3ed_55 g_6a6900;
extern Table_m3ed_20 g_84c200;
extern Table_m3ed_20 g_6a69e0;
extern Table_m3ed_20 g_84cbc8;
extern Table_m3ed_20 g_6a6a30;
extern Table_m3ed_40 g_84c110;
extern Table_m3ed_40 g_6a6a80;
extern Table_m3ed_20 g_84c898;
extern Table_m3ed_20 g_6a6b20;
extern Table_m3ed_25 g_84c498;
extern Table_m3ed_25 g_6a6b70;
extern Table_m3ed_20 g_84c330;
extern Table_m3ed_20 g_6a6bd8;
extern Table_m3ed_20 g_84be70;
extern Table_m3ed_20 g_6a6c28;
extern Table_m3ed_25 g_84c740;
extern Table_m3ed_25 g_6a6c78;

struct Rec_m3ed
{
    int id;
    char pad4[4];
    unsigned short pos;
    unsigned char bank;
    char padb[6];
    unsigned char used;
    char pad12[2];
};

extern Rec_m3ed *g_6a6ce0[];
unsigned short FUN_44c990(int);

void FUN_4ef890()
{
    g_84c380 = g_6a5df8;
    g_84cd50 = g_6a5e48;
    g_84c500 = g_6a5f60;
    g_84ca50 = g_6a60e0;
    g_84c948 = g_6a6148;
    g_84c7f8 = g_6a6250;
    g_84c0c0 = g_6a62a0;
    g_84cb10 = g_6a62f0;
    g_84bd68 = g_6a6330;
    g_84c680 = g_6a6398;
    g_84cc20 = g_6a6410;
    g_84cc88 = g_6a6478;
    g_84c848 = g_6a6540;
    g_84c1b0 = g_6a6590;
    g_84bec0 = g_6a65e0;
    g_84c7a8 = g_6a6630;
    g_84cac0 = g_6a6680;
    g_84cb50 = g_6a66d0;
    g_84c3d0 = g_6a6748;
    g_84bdd0 = g_6a6810;
    g_84bf10 = g_6a68b0;
    g_84c250 = g_6a6900;
    g_84c200 = g_6a69e0;
    g_84cbc8 = g_6a6a30;
    g_84c110 = g_6a6a80;
    g_84c898 = g_6a6b20;
    g_84c498 = g_6a6b70;
    g_84c330 = g_6a6bd8;
    g_84be70 = g_6a6c28;
    g_84c740 = g_6a6c78;
    for (int i = 0; i < 0x42; i++)
    {
        unsigned short v = FUN_44c990(i);
        for (Rec_m3ed *r = g_6a6ce0[i]; r->id < 0x42; r++)
        {
            r->used = 0;
            if (i < 60 && i >= 30)
            {
                r->pos = v - r->pos + 1;
                r->bank = 5 - r->bank;
            }
        }
    }
}
KEEP_FUNCTION(FUN_4ef890)
