// Game functions of the m7 share (fourth batch: race HUD lap counters).
#include "matching.h"

struct Car_4bc7d0
{
    int id;
    char pad4[0xc];
    unsigned char course;
    char pad11;
    char racing;
    char pad13[0x55];
    int lapKey;
    char pad6c[0x102c - 0x6c];
    float lapFrac;
};

struct Rec_4bc7d0
{
    Car_4bc7d0 *car;
    char pad[0x38];
};

struct Hud_4bc7d0
{
    int lap;
    int f4;
    float progress;
    int fc;
    int course;
    char pad[0x278 - 0x14];
};

struct Opt_4bcc40
{
    char pad[0x74];
    int lapCount;
};

extern Rec_4bc7d0 g_799d18_recs[];
extern unsigned char g_79fb48[];
extern Hud_4bc7d0 g_842c1c[];
extern int g_78024c;
extern int g_780258;
extern int g_78026c;
extern int g_844844;
extern int g_84488c;
extern int g_8447ac[];
extern int g_844730;
extern Opt_4bcc40 *g_7d3188;

int FUN_44c940(int);
unsigned char FUN_45a2b0(int);
int FUN_450380(int);
void FUN_4b93e0();
void FUN_464d20();
int FUN_450670();
void FUN_4ba3a0();
void FUN_424940(int);
char FUN_4962a0();
void FUN_4ba790();
void FUN_4b9cd0();
char FUN_4957f0();
int FUN_495b20();
void FUN_4ba8c0(Car_4bc7d0 *);
void FUN_4b99e0(Car_4bc7d0 *);
void FUN_4bea70(Car_4bc7d0 *);

void FUN_4bc7d0(Car_4bc7d0 *player)
{
    Car_4bc7d0 *cars[6];
    cars[0] = player;
    cars[1] = g_799d18_recs[1].car;
    cars[2] = g_799d18_recs[2].car;
    cars[3] = g_799d18_recs[3].car;
    cars[4] = g_799d18_recs[4].car;
    cars[5] = g_799d18_recs[5].car;
    int mask = 1;
    if ((g_79fb48[9] & 3) == 2 && cars[1]->racing)
        mask = 3;
    if ((g_79fb48[10] & 3) == 2 && cars[2]->racing)
        mask |= 4;
    if ((g_79fb48[11] & 3) == 2 && cars[3]->racing)
        mask |= 8;
    if ((g_79fb48[12] & 3) == 2 && cars[4]->racing)
        mask |= 0x10;
    if ((g_79fb48[13] & 3) == 2 && cars[5]->racing)
        mask |= 0x20;
    short m = mask;
    for (unsigned int i = 0; i < 6; i++)
    {
        if (!(m & (1 << i)))
            continue;
        Car_4bc7d0 *c = cars[i];
        g_842c1c[i].fc = 0;
        if (g_842c1c[i].lap != FUN_44c940(c->lapKey))
            g_842c1c[i].lap = FUN_44c940(c->lapKey);
        if (g_842c1c[i].course != FUN_45a2b0(c->course))
            g_842c1c[i].course = FUN_45a2b0(c->course);
        switch (g_78024c)
        {
        case 0:
        case 1:
        case 4:
            g_842c1c[i].progress = ((float)g_842c1c[i].lap + c->lapFrac) * 36.0f;
            break;
        case 2:
        case 3:
            g_842c1c[i].progress = ((float)g_842c1c[i].lap + c->lapFrac) * 12.0f;
            break;
        }
    }
}

void FUN_4bcc40()
{
    Car_4bc7d0 *p = g_799d18_recs[0].car;
    int v = FUN_450380(p->id);
    if (g_844844 != v)
    {
        int k = FUN_44c940(v);
        if (g_7d3188->lapCount == 0)
            g_8447ac[k] = v;
        else
            g_8447ac[k] = g_7d3188->lapCount - 1;
        g_84488c = g_8447ac[k];
        g_844844 = v;
    }
    int variant = g_780258;
    if (g_78026c == 0x10)
    {
        FUN_4b93e0();
        switch (variant)
        {
        case 2:
            FUN_464d20();
            break;
        case 0:
        case 7:
            if (FUN_450670() == 300)
            {
                FUN_4ba3a0();
                FUN_424940(0x5d);
            }
            break;
        case 6:
            if (FUN_4962a0())
                FUN_4ba790();
            break;
        }
        FUN_4b9cd0();
    }
    if (FUN_4957f0() && (FUN_495b20() == 1 || FUN_495b20() == 6))
        FUN_4ba8c0(p);
    if (variant == 3 || variant == 4)
        FUN_4bc7d0(p);
}
KEEP_FUNCTION(FUN_4bcc40)

void FUN_4bead0()
{
    Car_4bc7d0 *p = g_799d18_recs[0].car;
    FUN_4b99e0(p);
    FUN_4bc7d0(p);
    FUN_4bea70(p);
    g_844730++;
}
KEEP_FUNCTION(FUN_4bead0)
