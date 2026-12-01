// Rival position markers drawn above the cars close to the player.
#include "matching.h"

struct Vec3_m3rv
{
    float x;
    float y;
    float z;
};

struct Car_m3rv
{
    char pad0[0x8];
    unsigned int flags;
    char padc[0xb0 - 0xc];
    float mat[16];
    char padf0[0x260 - 0xf0];
    unsigned short lap;
    char pad262[0xc36 - 0x262];
    unsigned char pos;
};

struct Slot_m3rv
{
    Car_m3rv *car;
    char pad4[0x3c - 0x4];
};

struct Cam_m3rv
{
    char pad0[0xb0];
    int fb0;
    int fb4;
    char padb8[0x140 - 0xb8];
    float m140[16];
};

int FUN_46c810();
int FUN_46c830();
int FUN_4774a0();
int FUN_440a50(int);
void FUN_409f90(const float *m);
void FUN_40a7d0(Vec3_m3rv *out, Vec3_m3rv *in);
void FUN_40a170(const float *m);
float FUN_449940(int a, int b, Vec3_m3rv *out, Vec3_m3rv *in);
void FUN_40a010();
int FUN_4ba0e0(Car_m3rv *car);
int FUN_4493c0();
char FUN_4957f0();
int FUN_495b20();
void FUN_429580(int id, float x, float y, int a, int b, float scale);
void FUN_42d280(int id, int x, int y, int a, int b, unsigned int color);

extern Cam_m3rv *g_79f574;
extern int g_680ad4;
extern unsigned char g_79fb51[];
extern Slot_m3rv g_799d54[];
extern int g_78026c;
extern const int g_688d68[];
extern const unsigned int g_5c6d98[];
extern const int g_5c6d70[];
extern const signed char g_5c6f74[];
extern const signed char g_5c6f80[];
extern const int g_5c6c78[];
extern const float g_62806c;

int FUN_46c830_o();
// NONMATCHING: register allocation (count kept in memory, scratch registers swapped); compare order in the y clamp
void FUN_4bad20(Car_m3rv *me)
{
    Cam_m3rv *cam = g_79f574;
    int lap = me->lap;
    int div = 0xffffff;
    int mylap = lap;
    if (FUN_46c810() > 1)
    {
        div = FUN_46c830_o();
        mylap = (unsigned short)lap % div;
    }
    if (FUN_4774a0() <= 1)
        return;
    int n = 0;
    int list[8];
    int i = 0;
    if (g_680ad4 - 1 <= 0)
        return;
    Slot_m3rv *s = g_799d54;
    do
    {
        if ((g_79fb51[i] & 3) == 2 && !FUN_440a50(i + 9) && !(s->car->flags & 0x20000000))
            list[n++] = i;
        i++;
        s++;
    } while (i < g_680ad4 - 1);
    if (!n)
        return;
    int sorted;
    do
    {
        sorted = 1;
        for (i = 1; i < n; i++)
        {
            int a = list[i];
            int b = list[i - 1];
            if (g_799d54[a].car->pos < g_799d54[b].car->pos)
            {
                list[i - 1] = a;
                list[i] = b;
                sorted = 0;
            }
        }
    } while (!sorted);
    for (int k = 0; k < n; k++)
    {
        Car_m3rv *o = g_799d54[list[k]].car;
        int d = me->pos - o->pos;
        if (d > 3)
            continue;
        if (d < 0)
            return;
        int olap = o->lap % div;
        float scale = g_62806c;
        Vec3_m3rv v;
        v.x = 0.0f;
        v.y = g_62806c;
        v.z = 0.0f;
        FUN_409f90(o->mat);
        FUN_40a7d0(&v, &v);
        FUN_40a170(cam->m140);
        FUN_449940(cam->fb0, cam->fb4, &v, &v);
        FUN_40a010();
        int ld = (unsigned short)olap - (unsigned short)mylap;
        float y = v.y;
        if (y > 2e+02f || (-5e+02f) > y || ld > 0x7f || ld < -0x1a)
            continue;
        if (g_78026c != 0xd && g_78026c != 0xf)
        {
            float s1, x, lo;
            if (y > 0.0f)
            {
                s1 = g_62806c - y * 0.005f;
                x = 0.0f - v.x;
                lo = (-2.2e+02f);
                v.x = x;
                v.y = lo;
            }
            else
            {
                s1 = g_62806c - y * (-0.002f);
                lo = (-2.2e+02f);
                x = v.x;
            }
            float f = (float)ld;
            if (ld < 0)
                f *= (-0.03846154f);
            else
                f *= 0.007874016f;
            float s2 = g_62806c - f;
            scale = s1;
            if (s1 > s2)
                scale = s2;
            if (lo > v.y)
                v.y = lo;
            if ((-2.9e+02f) > x)
                v.x = (-2.9e+02f);
            else if (x > 2.9e+02f)
                v.x = 2.9e+02f;
        }
        if (!FUN_4ba0e0(o))
            continue;
        unsigned char p = o->pos;
        int sx = (int)v.x + 0x140;
        int sy = (int)(2.4e+02f - v.y - 32.0f);
        int place = (unsigned char)(p + 1);
        int h = 0x18;
        int dx = 0;
        int suffix = 3;
        if (FUN_4493c0())
        {
            if (place == 1)
                suffix = 0;
        }
        else if (place / 10 != 1)
            suffix = g_688d68[place % 10];
        int xoff = 0;
        int ones = place % 10;
        int tens = place / 10;
        if (FUN_4957f0() && (FUN_495b20() == 3 || FUN_495b20() == 2 || FUN_495b20() == 6))
            FUN_429580(0x2c00cb, (float)sx, (float)(sy - 12), 0, 0, scale);
        else if (p == 0)
            FUN_429580(0x2b0047, (float)sx, (float)(sy - 12), 0, 0, scale);
        else if (p == 1)
            FUN_429580(0x2b0048, (float)sx, (float)(sy - 12), 0, 0, scale);
        else if (p == 2)
            FUN_429580(0x2b0049, (float)sx, (float)(sy - 12), 0, 0, scale);
        else
        {
            unsigned int color = p < 3 ? (int)(scale * 224.0f) << 24 | g_5c6d98[p] : (int)(scale * 224.0f) << 24 | 0xffffff;
            if ((unsigned char)tens > 0)
            {
                FUN_42d280(g_5c6d70[(unsigned char)tens], g_5c6f80[(unsigned char)ones] + (g_5c6f74[(unsigned char)tens] + sx) - 0x24, sy - 0x18, 0, 0, color);
                FUN_42d280(g_5c6d70[(unsigned char)ones], g_5c6f80[(unsigned char)ones] + sx - 0x12, sy - 0x18, 0, 0, color);
            }
            else
            {
                FUN_42d280(g_5c6d70[(unsigned char)ones], g_5c6f80[(unsigned char)ones] + sx - 0x1a, sy - 0x18, 0, 0, color);
                xoff = -8;
            }
            int m = FUN_4493c0();
            if (m == 4 || m == 3)
            {
                h = 0x1c;
                dx = 2;
            }
            FUN_42d280(g_5c6c78[suffix], xoff + dx + sx, sy - h + 1, 0, 0, color);
            FUN_42d280(0x2b0095, sx - 12, sy, 0, 0, color);
        }
    }
}
