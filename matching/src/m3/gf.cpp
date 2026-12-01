#include "matching.h"

struct Car_m3gf
{
    char pad0[0x10];
    unsigned char lane;
    char pad11;
    char active;
};

struct Track_m3gf
{
    int a0;
    int a4;
    short s8;
    short sa;
    float fc;
    int i10;
    int lane0;
    int lane1;
    int i1c;
    int hist[15];
    int last[15];
    int i98;
    int i9c;
    int ia0;
    int ia4;
    int ia8;
    int iac;
    int ib0;
    int ib4;
    char padb8[8];
    int ic0;
    char padc4[4];
    int ic8;
    char padcc[4];
    int id0;
    char padd4[4];
    int id8;
    char paddc[0x25c - 0xdc];
    float f25c;
    float f260;
    float f264;
    float f268;
    float f26c;
    float f270;
    float f274;
};

extern Car_m3gf *g_799d18;
extern Car_m3gf *g_799d54;
extern Car_m3gf *g_799d90;
extern Car_m3gf *g_799dcc;
extern Car_m3gf *g_799e08;
extern Car_m3gf *g_799e44;
extern unsigned char g_79fb51;
extern unsigned char g_79fb52;
extern unsigned char g_79fb53;
extern unsigned char g_79fb54;
extern unsigned char g_79fb55;
extern Track_m3gf g_842c18[6];
extern int g_8447a8;
extern int g_844890;
extern int g_8446cc;
extern float g_84470c;
extern int g_844704;
extern int g_842a9c;

unsigned char FUN_45a2b0(int);
void FUN_4ba850();

void FUN_4bc5b0()
{
    Car_m3gf *cars[6];
    cars[0] = g_799d18;
    cars[1] = g_799d54;
    cars[2] = g_799d90;
    cars[3] = g_799dcc;
    cars[4] = g_799e08;
    cars[5] = g_799e44;
    short mask = 1;
    if ((g_79fb51 & 3) == 2 && cars[1]->active)
        mask |= 2;
    if ((g_79fb52 & 3) == 2 && cars[2]->active)
        mask |= 4;
    if ((g_79fb53 & 3) == 2 && cars[3]->active)
        mask |= 8;
    if ((g_79fb54 & 3) == 2 && cars[4]->active)
        mask |= 0x10;
    if ((g_79fb55 & 3) == 2 && cars[5]->active)
        mask |= 0x20;
    for (int i = 0; i < 6; i++)
    {
        if (!(mask & (1 << i)))
            continue;
        Car_m3gf *car = cars[i];
        g_842c18[i].a0 = 0;
        g_842c18[i].a4 = 0;
        g_842c18[i].s8 = 0;
        g_842c18[i].sa = 0;
        g_842c18[i].fc = 0.0f;
        g_842c18[i].i10 = 0;
        g_842c18[i].lane0 = FUN_45a2b0(car->lane);
        g_842c18[i].lane1 = FUN_45a2b0(car->lane);
        g_842c18[i].i1c = 0;
        for (int j = 0; j < 15; j++)
        {
            g_842c18[i].hist[j] = 0;
            g_842c18[i].last[j] = -1;
        }
        g_842c18[i].f25c = 0.0f;
        g_842c18[i].f260 = 0.0f;
        g_842c18[i].f264 = 0.0f;
        g_842c18[i].f268 = 0.0f;
        g_842c18[i].f270 = 0.0f;
        g_842c18[i].f26c = 0.0f;
        g_842c18[i].i98 = 0;
        g_842c18[i].i9c = 0;
        g_842c18[i].ia0 = -1;
        g_842c18[i].ia4 = 0;
        g_842c18[i].ia8 = 0;
        g_842c18[i].iac = 0;
        g_842c18[i].ib0 = -1;
        g_842c18[i].ib4 = 0;
        g_842c18[i].ic0 = 0;
        g_842c18[i].ic8 = 0;
        g_842c18[i].id0 = 0;
        g_842c18[i].id8 = 0;
        g_842c18[i].f274 = -45.0f;
    }
    g_8447a8 = -1;
    g_844890 = 0;
    g_8446cc = -1;
    g_84470c = 200.0f;
    g_844704 = -1;
    g_842a9c = -1;
    FUN_4ba850();
}

KEEP_FUNCTION(FUN_4bc5b0)
