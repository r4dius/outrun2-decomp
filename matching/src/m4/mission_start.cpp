#include "matching.h"
#include <stdio.h>
// Coast 2 Coast mission start: picks the next mission from the result of the
// previous one, then loads its course, models, sounds and messages step by
// step.

struct Info_44e590
{
    int f0;
    int f4;
    char pad8[0x4];
    int fc;
    char pad10[0x10];
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;
    int f34;
    int f38;
    int f3c;
    char pad40[0x4];
    int f44;
    char pad48[0x18];
    int f60;
    int f64;
    int f68;
    int f6c;
    char pad70[0x8];
    int f78;
};

struct Mission_44e590
{
    char pad0[0x4];
    int id;
    char pad8[0xc];
    Info_44e590 *info;
    char pad18[0xc];
    int next[16];
    int f64;
    char pad68[0x10];
};

struct Pose_44e590
{
    float pos[3];
    float rx;
    float ry;
    float rz;
};

struct Matrix_44e590
{
    float m[16];
};

struct Menu_44e590
{
    int FUN_55a930();
};

extern Mission_44e590 *g_7d3188;
extern Mission_44e590 *g_7d31dc;
extern Mission_44e590 *g_7d33bc;
extern int g_7d2e80;
extern int g_7d3060;
extern int g_7d31e4;
extern int g_7d2e58;
extern int g_7d3120;
extern int g_780258;
extern int g_78024c;
extern int g_7d2e5c;
extern int g_7d2d80;
extern Matrix_44e590 g_7d2da0;
extern Matrix_44e590 g_7d3130;
extern char g_7d3190[];
extern char g_7d3124[];
extern int g_7d2e7c;
extern Pose_44e590 g_636048;
extern Pose_44e590 g_636060;
extern int g_7d33c8;
extern int g_7d33cc;
extern int g_7d33b4;
extern int g_7d2e8c;
extern int g_7d2e90;
extern int g_7d3064;
extern char g_7d3450[];
extern const char g_5a4380[];
extern int g_7d31d4;
extern float g_7d3184;
extern float g_7d2e6c;
extern int g_7f95a8;
extern Menu_44e590 g_7f9460;

void FUN_448990(int id);
void FUN_4af550();
void FUN_43de50(int i);
void FUN_44c3d0();
void FUN_44a1a0();
void FUN_4f11b0(int i);
void FUN_4f0600(int i);
void FUN_46fc30(int);
void FUN_4ef860();
void FUN_4ef850();
void FUN_4299c0(int v);
void FUN_42dfb0(int v);
void FUN_46c4c0();
void FUN_46c260();
void FUN_46c2c0(int v);
void FUN_4f21c0(int id);
void FUN_4401d0(int id);
int FUN_46c240();
void FUN_409f90(const void *m);
void FUN_40a2d0(const float *v);
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a440(float angle);
void FUN_40a0d0(void *m);
void FUN_449640(void *out, void *m);
void FUN_40a010();
int FUN_43dba0(int name, int v);
int FUN_44c310(int id, int v);
int FUN_46fe50(int player, int arg);
void FUN_448ad0(int id, int v);
int FUN_448980();
int FUN_44aa80(int a, int b, int c);
void FUN_44c4b0();
int FUN_451e90();
void FUN_4103a0(int a, int b);
int FUN_44c530();
void FUN_44bd50();
int FUN_45dfb0(int id);
int FUN_45e000(int id);
int FUN_427700(int id);
int FUN_46c250();
int FUN_45c470(int id);
int FUN_4f10d0(int start, int idx);
int FUN_46c4d0();
int FUN_4f0430(int file, int slot);
void FUN_4f0d10(int i);
int FUN_44dc50(int id);
void FUN_42deb0(int a, int b);
void FUN_429920(int a, int b);
int FUN_46c380(int *out);
void FUN_4f03a0(int *key, int v);
void FUN_4efb50(int v);
void FUN_4efaf0(int v);
void FUN_4efd20(int a, int b);
int FUN_42df90();
int FUN_4299a0();
void FUN_440d90();
int FUN_4502c0();
int FUN_450380(int v);
int FUN_44c940(int key);
int FUN_451350(int id);
void FUN_4502d0();
int FUN_46c500();
void FUN_451dd0();

// NONMATCHING: 0.928: the EXE places the state 0 key load after the state 21 block; also load scheduling in state 16 and register choice in state 17
void FUN_44e590()
{
    int key;
    int k;
    Info_44e590 *info = g_7d3188->info;
    switch (g_7d2e80)
    {
    case 2:
        FUN_448990(g_7d3060);
        g_7d2e80 = 3;
        return;
    case 3:
        FUN_448990(g_7d31e4);
        g_7d2e80 = 4;
        return;
    case 4:
        FUN_4af550();
        g_7d3120 = g_7d2e58;
        g_7d2e80 = 5;
        return;
    case 5:
        FUN_43de50(0);
        FUN_44c3d0();
        FUN_44a1a0();
        FUN_4f11b0(0);
        FUN_4f0600(0);
        FUN_46fc30(0);
        FUN_4ef860();
        FUN_4ef850();
        FUN_4299c0(0x3c);
        FUN_42dfb0(0x3c);
        g_7d2e80 = 6;
        return;
    case 6:
        g_7d2e80 = 7;
        if (g_780258 == 5)
        {
            FUN_46c4c0();
            FUN_46c260();
            FUN_46c2c0(1);
        }
        if (g_7d2e5c)
            return;
        if (g_78024c == 1 || g_78024c == 3)
            FUN_448990(0xc3);
        else
            FUN_448990(0x12b);
        FUN_4f21c0(0x17);
        FUN_4f21c0(0x21);
        FUN_4401d0(0x16c);
        return;
    case 7:
        if (g_780258 == 5 && !FUN_46c240())
            return;
        if (g_7d2d80 == 1 || g_7d2d80 == 2 || g_7d2d80 == 14)
            return;
        g_7d3130 = g_7d2da0;
        FUN_409f90(g_7d3190);
        switch (g_7d2e7c)
        {
        case 0:
            FUN_40a2d0(g_636048.pos);
            FUN_40a410(g_636048.ry);
            FUN_40a3e0(g_636048.rx);
            FUN_40a440(g_636048.rz);
            break;
        case 1:
            FUN_40a2d0(g_636060.pos);
            FUN_40a410(g_636060.ry);
            FUN_40a3e0(g_636060.rx);
            FUN_40a440(g_636060.rz);
            break;
        }
        FUN_40a0d0(&g_7d2da0);
        FUN_449640(g_7d3124, &g_7d2da0);
        FUN_40a010();
        g_7d2e80 = 8;
    case 8:
        if (FUN_43dba0(info->fc, 0))
            return;
        g_7d2e80 = 9;
    case 9:
        if (FUN_44c310(info->f20, 0))
            return;
        if (FUN_44c310(info->f64, 1))
            return;
        if (FUN_46fe50(0, info->f0))
            return;
        g_7d33cc = g_7d33c8 != 0;
        if (!g_7d33b4)
        {
            int id = info->f44;
            g_7d2e58 = id;
            FUN_448ad0(id, 10);
        }
        g_7d2e80 = 10;
    case 10:
        if (!FUN_448980())
            return;
        if (FUN_44aa80(info->f24, info->f28, info->f2c))
            return;
        FUN_44c4b0();
        g_7d2e80 = 16;
        return;
    case 16:
        FUN_451e90();
        FUN_4103a0(1, info->f3c);
        g_7d2e8c = info->f0;
        g_7d2e90 = info->f4;
        g_7d3060 = info->f38;
        g_7d31e4 = info->f60;
        FUN_448ad0(g_7d2e90, 9);
        FUN_448ad0(g_7d3060, 9);
        g_7d2e80 = 11;
        return;
    case 11:
        FUN_451e90();
        if (!FUN_448980())
            return;
        FUN_448ad0(g_7d31e4, 9);
        g_7d3064 = 1;
        g_7d2e80 = 12;
        return;
    case 12:
        FUN_451e90();
        FUN_44c530();
        if (!FUN_448980())
            return;
        g_7d2e80 = 13;
        return;
    case 13:
        FUN_451e90();
        FUN_44c530();
        FUN_44bd50();
        if (g_780258 == 2)
        {
            if (g_78024c == 1)
            {
                if (FUN_427700(FUN_45dfb0(g_7d3188->id)))
                    return;
            }
            else if (FUN_427700(FUN_45e000(g_7d3188->id)))
                return;
        }
        else if (g_780258 == 5)
        {
            if (FUN_46c250())
                return;
        }
        g_7d2e80 = 14;
    case 14:
        FUN_451e90();
        FUN_44c530();
        if (g_780258 == 2)
        {
            int n = FUN_45c470(g_7d3188->id);
            if (!n)
            {
                if (FUN_4f10d0(info->f30, n))
                    return;
            }
            else
            {
                sprintf(g_7d3450, g_5a4380, n);
                if (FUN_4f10d0((int)g_7d3450, 0))
                    return;
            }
        }
        else
        {
            if (FUN_4f10d0(info->f30, 0))
                return;
            if (!FUN_46c4d0())
                return;
        }
        {
            int r = FUN_4f0430(info->f34, 0);
            if (r)
                return;
            FUN_4f0d10(r);
        }
        if (FUN_44dc50(g_7d3188->id) == 0x1c)
        {
            FUN_42deb0(0x3c, 9);
            FUN_429920(0x3c, 9);
        }
        if (g_780258 == 5)
        {
            int r = FUN_46c380(&key);
            if (r)
                return;
            FUN_4f03a0(&key, r);
        }
        g_7d2e80 = 15;
        return;
    case 15:
        FUN_451e90();
        FUN_44c530();
        FUN_4efb50(info->f68);
        FUN_4efaf0(info->f6c);
        if (g_7d3188->f64)
            FUN_4efd20(g_7d3188->f64, 0);
        if (!FUN_42df90())
            return;
        if (!FUN_4299a0())
            return;
        g_7d2e80 = 17;
        return;
    case 17:
        FUN_451e90();
        if (FUN_44c530())
            return;
        if (FUN_451e90())
            return;
        if (!g_7d33b4)
            FUN_448990(g_7d3120);
        {
            int v = info->f78;
            g_7d2e80 = 20;
            g_7d31d4 = v;
        }
        FUN_440d90();
        return;
    case 22:
        if (FUN_427700(0x206))
            return;
        if (g_78024c == 1)
        {
            if (FUN_427700(0x8443))
                return;
        }
        else if (FUN_427700(0x841a))
            return;
        g_7d2e80 = 20;
        return;
    case 23:
        if (FUN_427700(0x206))
            return;
        if (FUN_46c250())
            return;
        g_7d2e80 = 20;
        return;
    case 25:
        if (FUN_427700(0x206))
            return;
        if (FUN_427700(0x879d))
            return;
        g_7d2e80 = 20;
        return;
    case 24:
        if (FUN_427700(0x206))
            return;
        g_7d2e80 = 20;
        return;
    default:
        if (!FUN_4502c0())
            return;
        g_7d2e80 = 21;
    case 21:
        if (g_780258 == 4 && FUN_451350(FUN_44c940(FUN_450380(8))) == 2)
            return;
        FUN_4502d0();
        k = FUN_450380(8);
        if (!g_7d33b4 && g_7d2e5c == FUN_44c940(k))
            return;
        g_7d3184 = 0.0f;
        g_7d2e80 = 0;
        g_7d2e6c = -1.0f;
        g_7d33c8 = 0;
        g_7d33cc = 0;
        goto pick;
    case 0:
        k = key;
    pick:
    {
        g_7d2e5c = FUN_44c940(k);
        int n0 = FUN_451350(g_7d2e5c);
        g_7d31dc = g_7d3188;
        g_7d2e7c = n0;
        if (g_7f9460.FUN_55a930() && g_7f95a8 && FUN_46c500())
            g_7d3188 = &g_7d33bc[g_7d3188->next[0]];
        else
        {
            int n = g_7d3188->next[g_7d2e7c];
            if (n != -1)
                g_7d3188 = &g_7d33bc[n];
        }
        g_7d33b4 = g_7d31dc->info->f0 == g_7d3188->info->f0;
        FUN_451dd0();
        g_7d33c8 = 0;
        g_7d2e80 = 1;
    }
    case 1:
        FUN_448990(g_7d2e90);
        g_7d2e80 = 2;
        return;
    }
}
KEEP_FUNCTION(FUN_44e590)
