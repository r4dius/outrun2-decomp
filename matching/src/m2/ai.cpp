#include "matching.h"
#include <math.h>
#include <stdlib.h>
// Car AI cluster 47bc90: rival spawning, lane choice and steering.

struct Car_46c6e0;
struct Car_477f60;
struct Car_47e780;
struct Params_2b4;

struct Out_4718d0
{
    char flag;
    char slow;
    char pad2[0x2];
    float speed;
};

struct Vec3_ai
{
    float x;
    float y;
    float z;
};

struct Key_43d4d0
{
    int block;
    int kind;
    short line;
    signed char lane;
    unsigned char mask;
    int course;
};

struct Car_46c6e0
{
    int id;
    unsigned int f4;
    int f8;
    unsigned int fc;
    char pad10[0x1];
    signed char b11;
    char pad12[0x2];
    Vec3_ai pos;
    Vec3_ai vel;
    short rotX;
    short rotY;
    short rotZ;
    short w32;
    int f34;
    int f38;
    char pad3c[0x4];
    short w40;
    char pad42[0x2];
    short w44;
    char pad46[0x2];
    unsigned int f48;
    char pad4c[0x10];
    Key_43d4d0 spot;
    char pad6c[0xf4];
    short w160;
    short w162;
    char pad164[0x1a];
    short w17e;
    char pad180[0x4];
    int block2;
    char pad188[0x8];
    int f190;
    char pad194[0x2c];
    int f1c0;
    float speed;
    char pad1c8[0x2c];
    unsigned int speedUnits;
    char pad1f8[0xa];
    short w202;
    char pad204[0x4];
    unsigned int f208;
    char pad20c[0x24];
    int f230;
    char pad234[0x14];
    int f248;
    char pad24c[0x10];
    short w25c;
    short w25e;
    unsigned short w260;
    char pad262[0x2];
    float f264;
    float f268;
    char pad26c[0x14];
    signed char f280;
    char pad281[0x33];
    Params_2b4* params;
    char pad2b8[0x10];
    float f2c8;
    char pad2cc[0x1c];
    float f2e8;
    char pad2ec[0x4];
    unsigned int f2f0;
    char pad2f4[0xc];
    float f300;
    char pad304[0x10];
    Car_46c6e0* ahead;
    Car_46c6e0* f318;
    char pad31c[0x4];
    int f320;
    int kind;
    char pad328[0xd];
    unsigned char b335;
    char pad336[0x7ba];
    int faf0;
    Vec3_ai faf4;
    float fb00;
    float fb04;
    float fb08;
    char padb0c[0x4];
    float fb10;
    int fb14;
    int fb18;
    char padb1c[0x34];
    short wb50;
    char padb52[0x2];
    float fb54;
    int fb58;
    char padb5c[0x4];
    short wb60;
    short wb62;
    short wb64;
    char padb66[0x6];
    char bb6c;
    char padb6d[0x1];
    short wb6e;
    short wb70;
    char padb72[0x2];
    signed char bb74;
    char padb75[0x3];
    float fb78;
    float fb7c;
    float fb80;
    float fb84;
    float fb88;
    float fb8c;
    float fb90;
    float fb94;
    char padb98[0x1c];
    float fbb4;
    float fbb8;
    char padbbc[0x4];
    float fbc0;
    char padbc4[0x8];
    float fbcc;
    float fbd0;
    float fbd4;
    float fbd8;
    float fbdc;
    char padbe0[0x4];
    float fbe4;
    float fbe8;
    float fbec;
    char padbf0[0x18];
    float fc08[6];
    char padc20[0xc];
    short wc2c;
    char padc2e[0x2];
    signed char bc30;
    char padc31[0x1];
    signed char bc32;
    unsigned char bc33;
    char padc34[0x1];
    signed char bc35;
    unsigned char bc36;
    unsigned char bc37;
    signed char bc38;
    char padc39[0x3];
    int fc3c;
    char padc40[0x2];
    unsigned char bc42;
    char padc43[0x5];
    Vec3_ai* fc48;
    Vec3_ai fc4c;
    char padc58[0x4];
    unsigned int fc5c;
    char padc60[0x30];
    char fc90[0x40];
    char padcd0[0x50];
    unsigned char bd20;
    char padd21[0x1];
    signed char bd22;
    signed char bd23;
    float fd24;
    char padd28[0xac];
    int fdd4;
    char paddd8[0xcc];
    float histX[30];
    float histY[30];
    float histZ[30];
    char pad100c[0xc8];
    float* accel;
    Out_4718d0 out;
    float f10e0;
};

struct Slot_ai
{
    Car_46c6e0* car;
    char pad4[0x38];
};

struct Lim_47dc10
{
    char pad0[0x2];
    signed char count;
    signed char count2;
    short end;
    short near_;
    short far_;
    short start;
    short minSpeed;
    short base[7];
    short top[7];
    short lowk[7];
    short highk[7];
};

struct Info_43e6c0
{
    char pad0[0x54];
    float len;
};

struct Mask_46c7e0
{
    char pad0[4];
    signed char count;
    signed char gap;
    signed char w[5];
    unsigned char lanes;
};


struct Ghost_46cda0
{
    short magic;
    char pad2[0x1030 - 2];
};

struct Ghost2_46cda0
{
    short magic;
    char pad2[0x70c - 2];
};

extern Ghost_46cda0 g_804480[][6];
extern Ghost2_46cda0 g_80a670[][12];
extern short g_800d2c[6];
extern unsigned int g_803718[];
extern signed char g_800d38;
extern char g_803744;
extern Key_43d4d0 *g_803748;
int FUN_43e570(Info_43e6c0 *out, Key_43d4d0 *key, int hint);
int FUN_46efc0(int a, int b);

// NONMATCHING: register allocation and block order differ (0.43)
int FUN_46cda0(int group, int start, int kind)
{
    signed char c = (signed char)start;
    if (kind == 0)
    {
        do
        {
            if (c < 6 && g_804480[group][c].magic == 0x4f53)
                return c;
            c += 6;
            if (c >= 12)
                c -= 12;
        } while (c != start);
        c = -1;
        return c;
    }
    do
    {
        if (g_80a670[group][c].magic == 0x4f53)
            return c;
        c += 6;
        if (c >= 12)
            c -= 12;
    } while (c != start);
    c = -1;
    return c;
}

// NONMATCHING: register allocation and block order differ (0.55)
signed char FUN_478430(Mask_46c7e0 *sp, Key_43d4d0 *key)
{
    unsigned short sum[6];
    Info_43e6c0 info;
    short list[6];
    int i;
    *(int *)&sum[0] = 0;
    *(int *)&sum[2] = 0;
    *(int *)&sum[4] = 0;
    for (i = 0; i < 6; i++)
    {
        if (sp->lanes & (1 << i))
            g_800d2c[i] = 0x2a;
    }
    FUN_43e570(&info, key, -1);
    signed char n = (signed char)(int)(info.len * 0.25f);
    if (n < 1)
        n = 1;
    else if (n > 6)
        n = 6;
    for (i = 1; i <= 6; i++)
        sum[FUN_46efc0(n, i) - 1] += g_800d2c[i - 1];
    *(int *)&list[0] = -1;
    *(int *)&list[2] = -1;
    *(int *)&list[4] = -1;
    unsigned short count = 0;
    unsigned short low = 0xff;
    for (int j = 0; j < n; j++)
    {
        unsigned short v = sum[j];
        if (low < v)
            continue;
        if (low > v)
        {
            *(int *)&list[0] = -1;
            *(int *)&list[2] = -1;
            *(int *)&list[4] = -1;
            count = 0;
            low = v;
        }
        for (signed char d = 0; d < 6; d++)
        {
            if (FUN_46efc0(n, d + 1) - 1 == j)
                list[count++] = d;
        }
    }
    short best = -1;
    unsigned int high = 0;
    signed char k;
    for (k = 0; k < 6; k++)
    {
        short v = list[k];
        if (v == -1)
            break;
        if (g_803718[v] > high)
        {
            best = v;
            high = g_803718[v];
        }
    }
    short res = -1;
    unsigned int least = 0xffffffff;
    for (k = 0; k < 6; k++)
    {
        short v = list[k];
        if (v == -1)
            break;
        if (g_803718[v] < least && abs(best - v) > 1)
        {
            res = v;
            least = g_803718[v];
        }
    }
    if (res < 0)
    {
        least = 0xffffffff;
        for (k = 0; k < 6; k++)
        {
            short v = list[k];
            if (v == -1)
                break;
            if (g_803718[v] < least)
            {
                res = v;
                least = g_803718[v];
            }
        }
    }
    return (signed char)res;
}

// NONMATCHING: register allocation and block order differ (0.57)
int FUN_478640(Key_43d4d0 *key, Car_46c6e0 *pos, Mask_46c7e0 *sp, signed char group)
{
    g_803748 = key;
    if (!(key->block == 0))
    {
        key->lane = g_800d38;
        if (++g_800d38 >= 12)
            g_800d38 = 0;
        char t = ++g_803744;
        if (pos->spot.kind == 100)
        {
            signed char c = key->lane;
            if ((c >= 3 && c <= 5) || (c >= 9 && c <= 11))
                key->lane = c - 3;
            if ((t & 0xf) < 0xe && key->lane <= 2)
                key->lane += 6;
            switch (key->lane)
            {
            case 0:
                if (sp->lanes & 4)
                    key->lane = -1;
                break;
            case 1:
                if (sp->lanes & 2)
                    key->lane = -1;
                break;
            case 2:
                if (sp->lanes & 1)
                    key->lane = -1;
                break;
            case 6:
                if (sp->lanes & 0x20)
                    key->lane = -1;
                break;
            case 7:
                if (sp->lanes & 0x10)
                    key->lane = -1;
                break;
            case 8:
                if (sp->lanes & 8)
                    key->lane = -1;
                break;
            default:
                key->lane = -1;
                break;
            }
        }
        else if (pos->spot.kind == 0x65)
        {
            signed char c = key->lane;
            if ((c >= 0 && c <= 2) || (c >= 6 && c <= 8))
                key->lane = c + 3;
            if ((t & 0xf) < 0xe && key->lane <= 5)
                key->lane += 6;
            switch (key->lane)
            {
            case 3:
                if (sp->lanes & 1)
                    key->lane = -1;
                break;
            case 4:
                if (sp->lanes & 2)
                    key->lane = -1;
                break;
            case 5:
                if (sp->lanes & 4)
                    key->lane = -1;
                break;
            case 9:
                if (sp->lanes & 8)
                    key->lane = -1;
                break;
            case 10:
                if (sp->lanes & 0x10)
                    key->lane = -1;
                break;
            case 11:
                if (sp->lanes & 0x20)
                    key->lane = -1;
                break;
            default:
                key->lane = -1;
                break;
            }
        }
        else if (pos->spot.block != 0 || (sp->lanes & (1 << key->lane)))
            key->lane = -1;
        if (key->lane == -1)
            return 0;
    }
    else
    {
        key->lane = FUN_478430(sp, key);
    }
    signed char r = FUN_46cda0(group, key->lane, key->block);
    key->lane = r;
    return r != -1;
}

struct Net_7f9460
{
    int FUN_55a930();
};



extern Net_7f9460 g_7f9460;
extern int g_800d9c;
extern unsigned char g_80a668[5];
extern char g_800d3c[5];
extern int g_780258;
extern int g_78024c;
extern int g_80fb14;
extern Slot_ai g_799d18[];
extern int g_64e1b4[];
extern int g_64e198[];
int FUN_45c440();
int FUN_44dc50(int course);

// NONMATCHING: register allocation and block order differ (0.87)
int FUN_46ce30(Mask_46c7e0 *sp)
{
    int i;
    for (i = 0; i < 5; i++)
    {
        if (sp->w[i])
            break;
    }
    if (i == 5)
        g_800d9c = 4;
    else
    {
        for (;;)
        {
            g_80a668[g_800d9c] = g_80a668[g_800d9c] * 5 + 1;
            if (g_80a668[g_800d9c] * 100 / 255 < sp->w[g_800d9c])
                break;
            if (++g_800d9c >= 5)
                g_800d9c = 0;
        }
    }
    char *p = &g_800d3c[g_800d9c];
    ++*p;
    if ((g_780258 == 3 || g_780258 == 4) && g_800d9c >= 0 && g_800d9c <= 3)
        g_800d9c = 4;
    if (g_780258 == 2 && FUN_45c440() != 0x16 && g_800d9c == 0)
        g_800d9c = 4;
    switch (g_800d9c)
    {
    case 0:
        if (*p >= 2)
            *p = 0;
        if (g_78024c == 1 || g_78024c == 3)
            return (*p != 0) * 2 + 0x27;
        return (*p == 0) * 2 + 0x29;
    case 1:
    case 2:
    {
        int r = 0x2b;
        if (g_78024c == 1 || g_78024c == 3)
            r = 0x28;
        *p = 0;
        return r;
    }
    case 3:
        *p = 0;
        return 0x1f;
    case 4:
        if (g_78024c != 0 && g_78024c != 2 && !g_7f9460.FUN_55a930() && !g_80fb14)
        {
            char c = *p;
            if (c >= 6)
            {
                *p = 0;
                return 0x1e;
            }
            if (c == 0)
                return 0x1e;
            if (c == 1)
                return 0x20;
            if (c == 2)
                return 0x21;
            if (c == 3)
                return 0x22;
            return (c != 4) + 0x23;
        }
        if (FUN_44dc50(g_799d18[0].car->spot.course) == 0x1a)
        {
            *p = *p % 9;
            return g_64e1b4[*p];
        }
        *p = *p % 7;
        return g_64e198[*p];
    }
    return 0x21;
}




struct Setup_m3fy
{
    char pad0[0xc];
    short wc;
};

extern int g_800ab0;
extern short g_800d50;
extern signed char g_800d52;
extern unsigned char g_804358[];
extern unsigned char g_804450[];
extern Slot_ai g_799b38[];
int FUN_4b00d0();
int FUN_4b00e0();
void FUN_46c950();
float FUN_46cd60();
int FUN_46ef40();
unsigned short FUN_43d470(int block);
int FUN_46fe70(Key_43d4d0 *spot, short step);
int FUN_470240(Key_43d4d0 *spot, int target, Vec3_ai *out, Vec3_ai *dir, float *w);
int FUN_43eb60(int a, Vec3_ai *pos, int *outIdx, int *outIdx2, int *outMask);
void FUN_440110(int i, int k);
void FUN_46e830(Car_46c6e0 *car, int id, int model, unsigned char color, Vec3_ai pos, Vec3_ai dir, float w, Key_43d4d0 *spot, int z, unsigned short lane, int one);
Setup_m3fy *FUN_4f0030(Key_43d4d0 *spot, Mask_46c7e0 *sp);
void FUN_46d060(const float *ang, float s, Vec3_ai *out);

// NONMATCHING: register allocation and block order differ (0.58)
void FUN_4787e0(Car_477f60 *self, int arg)
{
    Car_46c6e0 *car = (Car_46c6e0 *)self;
    Mask_46c7e0 *sp = (Mask_46c7e0 *)arg;
    if (g_7f9460.FUN_55a930() && g_800ab0)
        return;
    if (FUN_4b00d0() && FUN_4b00e0())
        return;
    if (car->block2 != car->spot.block)
        FUN_46c950();
    int gap;
    if (sp->gap < 3)
        gap = 3;
    else if (sp->gap > 0x7f)
        gap = 0x7f;
    else
        gap = sp->gap;
    if (car->spot.line - g_800d50 < gap)
        return;
    if (g_800d52 >= 0x14)
        return;
    signed char count = sp->count;
    int max = (int)(FUN_46cd60() * (float)count);
    if (max < 0)
        max = 0;
    else if (max > 0x14)
        max = 0x14;
    if (count > 0 && max == 0)
        max = 1;
    if (g_800d52 >= max)
        return;
    int id = FUN_46ef40();
    if (id == 0x19a)
        return;
    if (g_780258 == 4)
        return;
    Key_43d4d0 spot = car->spot;
    short step = 0x32;
    if (spot.block && car->spot.line >= 0x78 && car->spot.line <= FUN_43d470(spot.block) - 0xf)
        step = 0x23;
    if (!FUN_46fe70(&spot, step))
        return;
    if (!FUN_478640(&spot, car, sp, 0))
        return;
    Vec3_ai pos;
    Vec3_ai dir;
    float w;
    if (!FUN_470240(&spot, 0, &pos, &dir, &w))
        return;
    Vec3_ai at = pos;
    int hit;
    FUN_43eb60(0x100, &at, 0, 0, &hit);
    if (hit == 1)
        return;
    int model = FUN_46ce30(sp);
    switch (model)
    {
    case 0x26:
        if (g_804358[model] >= 2)
            g_804358[model] = 0;
        break;
    case 0x2b:
        if (FUN_45c440() == 0x16)
        {
            g_804358[model] = 2;
            break;
        }
        if (g_804358[model] >= 2)
            g_804358[model] = 0;
        break;
    case 0x27:
    case 0x29:
        g_804358[model] = 0;
        break;
    default:
        if (g_804358[model] >= 3)
            g_804358[model] = 0;
        break;
    }
    unsigned char color = g_804358[model]++;
    FUN_440110(id, 0x59);
    Car_46c6e0 *nc = g_799b38[id].car;
    if (0.46142489f > car->speed)
        w = 0.0f;
    FUN_46e830(nc, id, model, color, pos, dir, w, &spot, 0, car->w260 + step, 1);
    nc->speed = FUN_4f0030(&nc->spot, sp)->wc * 0.0046142489f;
    nc->speedUnits = (unsigned int)(nc->speed * 216.72f);
    Vec3_ai vel;
    FUN_46d060(&dir.x, nc->speed, &vel);
    nc->vel = vel;
    if (spot.block == 0)
        g_803718[spot.lane]++;
    if (++g_800d9c >= 5)
        g_800d9c = 0;
    g_804450[model]++;
    g_800d50 = car->spot.line;
}


extern int g_804350;
float FUN_449390(float x);
int FUN_46f990(Key_43d4d0 *a, Key_43d4d0 *b);
char FUN_456d60();
int FUN_44f0f0(int type, unsigned short code);
void FUN_470ab0(Car_46c6e0 *car, int v, Mask_46c7e0 *m);
void FUN_470a30(Car_46c6e0 *car, int v, Mask_46c7e0 *m);
char FUN_4734c0(char n);
float FUN_40f140(const Vec3_ai *a, const Vec3_ai *b);
void FUN_47ad30(Car_46c6e0 *car);
int FUN_471010(Car_46c6e0 *car, signed char lane, Mask_46c7e0 *sp, Lim_47dc10 *lim);

__forceinline float LanePos_47dc10(Car_46c6e0 *car)
{
    float x = car->f268;
    if (car->spot.block && car->spot.lane >= 3 && 20.0f > car->f268 - car->f264)
        x += 12.0f;
    return x;
}

// NONMATCHING: register allocation and block order differ (0.93)
void FUN_473540(int dist, Lim_47dc10 *lim, Car_46c6e0 *car, Key_43d4d0 *key, Car_46c6e0 *lead, signed char lo, signed char hi)
{
    if (dist > lim->near_)
    {
        float k = 8.0f;
        if (car->id % 2)
            k = 4.0f;
        if (400.0f > FUN_449390(car->fb54))
        {
            if (0.0f > car->fb54 && car->f268 >= k)
            {
                key->lane--;
                return;
            }
            if (car->fb54 > 0.0f && 0.0f - k >= car->f264)
                key->lane++;
        }
        return;
    }
    if (car->f268 > lead->f268)
    {
        if (dist < 0 || !(((unsigned char *)&car->f4)[2] & 1))
        {
            if (car->spot.lane < hi)
                car->spot.lane++;
            else
                car->spot.lane--;
        }
        else
            key->lane++;
    }
    else
    {
        if (dist < 0 || !(((unsigned char *)&car->f4)[2] & 1))
        {
            if (car->spot.lane > lo)
                car->spot.lane--;
            else
                car->spot.lane++;
        }
        else
            key->lane--;
    }
}

// NONMATCHING: register allocation and block order differ (0.56)
signed char FUN_471590(Car_46c6e0 *car, Mask_46c7e0 *sp, signed char lo, signed char hi)
{
    signed char left = -1;
    signed char right = -1;
    signed char l = lo;
    signed char r = hi;
    if (car->spot.lane > lo)
        l = car->spot.lane - 1;
    if (car->spot.lane < hi)
        r = car->spot.lane + 1;
    while (l >= lo || r <= hi)
    {
        if ((g_80fb14 && (car->f4 & 0x20)) || !(sp->lanes & (1 << l)))
            left = l;
        if ((g_80fb14 && (car->f4 & 0x20)) || !(sp->lanes & (1 << r)))
            right = r;
        if (left >= 0 || right >= 0)
            break;
        if (l > lo)
            l--;
        if (r < hi)
            r++;
    }
    if (left >= 0 && right >= 0)
    {
        if (g_799d18[0].car->f268 > car->f268)
            return left;
        return right;
    }
    if (left >= 0)
        return left;
    if (right >= 0)
        return right;
    return l;
}

// NONMATCHING: register allocation and block order differ (0.65)
void FUN_47dc10(Car_46c6e0 *car, Mask_46c7e0 *sp, Lim_47dc10 *lim)
{
    Car_46c6e0 *lead = g_799d18[0].car;
    Key_43d4d0 key = car->spot;
    if (g_780258 == 2)
    {
        int m = FUN_45c440();
        if (m == 2 || m == 6 || m == 0xb)
            return;
    }
    int dist = FUN_46f990(&key, &lead->spot);
    if (dist < lim->near_ && (g_780258 == 3 || g_780258 == 4) && FUN_456d60() > 1)
        return;
    if (g_80fb14 && (car->f4 & 0x20))
    {
        if (car->fc & 0x4000000)
            return;
        FUN_47ad30(car);
        return;
    }
    signed char lo;
    signed char hi;
    if (key.block == 0)
    {
        if (!FUN_44f0f0(FUN_44dc50(car->spot.course), car->spot.line))
        {
            lo = 0;
            hi = 5;
        }
        else if (car->spot.lane >= 3)
        {
            lo = 3;
            hi = 5;
        }
        else
        {
            lo = 0;
            hi = 2;
        }
    }
    else if (car->spot.kind == 100)
    {
        lo = 0;
        hi = 2;
    }
    else
    {
        lo = 3;
        hi = 5;
    }
    if (!g_80fb14 || !(car->f4 & 0x20))
    {
        signed char lane = car->spot.lane;
        if (sp->lanes & (1 << lane))
        {
            if (!(lane < FUN_471590(car, sp, lo, hi)))
                FUN_470a30(car, 0xb4, sp);
            else
                FUN_470ab0(car, 0xb4, sp);
            return;
        }
    }
    signed char target;
    if (key.block == 0)
    {
        if (car->kind == 6)
            FUN_473540(dist, lim, car, &key, lead, lo, hi);
        else
        {
            Car_46c6e0 *o = car->f318;
            if (o && car->spot.line > 0xf && (o == lead || car->speed > o->speed) && (car->kind == 4 || car->kind == 3) && g_804350 > 0x3c && car->spot.lane >= 0)
            {
                signed char lane = car->spot.lane;
                char d = FUN_4734c0(lane);
                if (d > 0)
                {
                    if (lane < hi)
                    {
                        target = key.lane + 1;
                        goto clamp;
                    }
                }
                else if (d < 0 && lane > 0)
                {
                    target = key.lane - 1;
                    goto clamp;
                }
            }
        }
    }
    else if (car->spot.line > 0xf && car->spot.line < FUN_43d470(key.block) - 0xf && (car->kind == 0 || car->kind == 1 || car->kind == 2))
    {
        target = key.lane;
        if (target % 3 == 1)
        {
            Car_46c6e0 *o = car->f318;
            if (o && (o == lead || car->speed > o->speed))
                target = car->spot.kind == 100 ? 2 : 5;
        }
        goto clamp;
    }
    target = key.lane;
clamp:
    if (target < lo)
        target = lo;
    else if (target > hi)
        target = hi;
    float cur = LanePos_47dc10(car);
    float t = (float)target * 4.0f;
    if (!(fabs(cur - t) > 4.0f))
        return;
    int r = FUN_471010(car, target, sp, lim);
    Car_46c6e0 *ahead = car->ahead;
    float gap = 1000.0f;
    if (ahead)
    {
        float a = LanePos_47dc10(ahead);
        if ((int)(fabs(t - a) * 0.25f) == 0 && car->speed > ahead->speed)
            gap = FUN_40f140(&car->pos, &ahead->pos);
    }
    if (gap > (float)lim->far_ && r == 1)
    {
        float c = LanePos_47dc10(car);
        if (t > c && -4.0f > car->f264)
        {
            FUN_470ab0(car, 0xb4, sp);
            return;
        }
        if (c > t && car->f268 > 4.0f)
            FUN_470a30(car, 0xb4, sp);
    }
}

float FUN_46e250(Car_46c6e0 *target, Car_46c6e0 *car);

// NONMATCHING: register allocation and block order differ (0.67)
int FUN_471010(Car_46c6e0 *car, signed char target, Mask_46c7e0 *sp, Lim_47dc10 *lim)
{
    float t = (float)target * 4.0f;
    if (car->spot.block && car->spot.lane >= 3 && 20.0f > car->f268 - car->f264)
        t -= 12.0f;
    if ((!g_80fb14 || !(car->f4 & 0x20)) && (sp->lanes & (1 << car->spot.lane)))
    {
        signed char lo;
        signed char hi;
        if (car->spot.block)
        {
            if (car->spot.kind == 100)
            {
                lo = 0;
                hi = 2;
            }
            else
            {
                lo = 3;
                hi = 5;
            }
        }
        else if (!FUN_44f0f0(FUN_44dc50(car->spot.course), car->spot.line))
        {
            lo = 0;
            hi = 5;
        }
        else if (car->spot.lane >= 3)
        {
            lo = 3;
            hi = 5;
        }
        else
        {
            lo = 0;
            hi = 2;
        }
        signed char c;
        if (t > car->f268)
        {
            for (c = car->spot.lane + 1; c <= hi; c++)
            {
                if ((g_80fb14 && (car->f4 & 0x20)) || !(sp->lanes & (1 << c)))
                    return 1;
            }
        }
        else
        {
            for (c = car->spot.lane - 1; c >= lo; c--)
            {
                if ((g_80fb14 && (car->f4 & 0x20)) || !(sp->lanes & (1 << c)))
                    return 1;
            }
        }
        return 0;
    }
    if ((!g_80fb14 || !(car->f4 & 0x20)) && (sp->lanes & (1 << target)))
        return 0;
    float best = 1000.0f;
    Car_46c6e0 *lead = g_799d18[0].car;
    for (Car_46c6e0 *o = car->f318; o; o = o->f318)
    {
        if (car->spot.block && o->spot.lane * 2 / 6 != car->spot.lane * 2 / 6 && car->spot.line < FUN_43d470(car->spot.block) - 0xf)
            continue;
        char near_ = o == lead || car->kind == 0;
        if (fabs(t - o->f268) <= (float)near_ * 4.0f && fabs(car->f268 - o->f268) > fabs(t - o->f268))
        {
            float d = FUN_46e250(o, car);
            if (best > d && o->speed > car->speed)
                best = d;
        }
        if (o == lead && g_780258 != 3 && g_780258 != 4)
            break;
    }
    for (Car_46c6e0 *a = car->ahead; a; a = a->ahead)
    {
        if ((int)(fabs(t - a->f268) * 0.25f) == 0)
        {
            float d = FUN_46e250(car, a);
            if (d > (float)lim->far_)
                break;
            if (best > d && car->speed > a->speed)
                best = d;
        }
    }
    if (best > 4.0f && (float)lim->far_ > best)
        return 0;
    return 1;
}

char FUN_4714d0(Car_46c6e0 *other, Car_46c6e0 *car, char lo, char hi);

// NONMATCHING: register allocation and block order differ (0.67)
int FUN_471680(Car_46c6e0 *car, Car_46c6e0 *other, Mask_46c7e0 *sp, Lim_47dc10 *lim)
{
    if (g_780258 == 2)
    {
        int m = FUN_45c440();
        if (m == 2 || m == 6 || m == 0xb)
            return 0;
    }
    signed char lo;
    signed char hi;
    if (car->spot.block)
    {
        if (car->spot.kind == 100)
        {
            lo = 0;
            hi = 2;
        }
        else
        {
            lo = 3;
            hi = 5;
        }
    }
    else if (!FUN_44f0f0(FUN_44dc50(car->spot.course), car->spot.line))
    {
        lo = 0;
        hi = 5;
    }
    else if (car->spot.lane >= 3)
    {
        lo = 3;
        hi = 5;
    }
    else
    {
        lo = 0;
        hi = 2;
    }
    signed char tgt = FUN_4714d0(other, car, lo, hi);
    float t = (float)tgt * 4.0f;
    if (car->spot.block && car->spot.lane >= 3 && 20.0f > car->f268 - car->f264)
        t -= 12.0f;
    if (FUN_471010(car, tgt, sp, lim) == 1)
    {
        if (t > car->f268 && -4.0f > car->f264)
        {
            FUN_470ab0(car, 0xb4, sp);
            return 1;
        }
        if (car->f268 > t && car->f268 > 4.0f)
        {
            FUN_470a30(car, 0xb4, sp);
            return 1;
        }
    }
    if (t > car->f268 && car->spot.lane > lo)
        tgt = car->spot.lane - 1;
    else if (car->f268 > t && car->spot.lane < hi)
        tgt = car->spot.lane + 1;
    float t2 = (float)tgt * 4.0f;
    if (fabs(t2 - other->f268) <= fabs(car->f268 - other->f268))
        return 0;
    if (FUN_471010(car, tgt, sp, lim) != 1)
        return 0;
    {
        if (t2 > car->f268 && -4.0f > car->f264)
        {
            FUN_470ab0(car, 0xb4, sp);
            return 1;
        }
        if (car->f268 > t2 && car->f268 > 4.0f)
        {
            FUN_470a30(car, 0xb4, sp);
            return 1;
        }
    }
    return 0;
}

struct Car_471480;
extern float g_80434c;
extern float g_802af0[24][24];
int FUN_471480(Car_471480 *a, Car_471480 *b, float k);
int FUN_46c7e0(Car_46c6e0 *car, Mask_46c7e0 *m, char bit);

// NONMATCHING: register allocation and block order differ (0.34)
float FUN_470b30(Car_46c6e0 *car, int pos, Lim_47dc10 *lim, Car_46c6e0 *lead)
{
    int d = pos - lim->start;
    if (d < 0)
        d = 0;
    int range = lim->end - lim->start;
    float f = (float)(range - d) / (float)range;
    if (0.0f > f)
        f = 0.0f;
    int k = car->kind;
    float top;
    if (k == 0 || k == 1 || k == 2)
        top = (float)lim->top[k];
    else
        top = (float)lim->top[k] + g_80434c * f;
    float g = (1.1f - fabs(car->f268 - lead->f268) * 0.083333336f) * f;
    float lo = (float)lim->base[car->kind] * 0.0046142489f;
    float r1 = (top * 0.0046142489f - lo) * f + lo;
    float h = 0.0f;
    if (!(0.0f > g))
    {
        h = g;
        if (h > 1.0f)
            h = 1.0f;
    }
    float s = lead->speed;
    if ((car->f4 & 0x20) && g_80fb14)
        s = 2.0f;
    float a = (float)lim->lowk[car->kind] * s * 0.0099999998f;
    float r2 = ((float)lim->highk[car->kind] * s * 0.0099999998f - a) * h + a;
    if ((float)lim->base[car->kind] * 0.0046142489f > r2)
        r2 = (float)lim->base[k] * 0.0046142489f;
    if (r1 > r2)
        return r2;
    return r1;
}

// NONMATCHING: register allocation and block order differ (0.74)
void FUN_4718d0(Car_46c6e0 *car, Car_46c6e0 *other, int pos, Mask_46c7e0 *sp, Lim_47dc10 *lim, Out_4718d0 *out, float spd)
{
    out->speed = other->speed;
    float v = (float)lim->base[car->kind] * 0.0046142489f;
    if (v > other->speed)
        out->speed = v;
    float far_ = (float)lim->far_;
    float d = g_802af0[car->id][other->id];
    if (far_ > d)
        d = FUN_46e250(other, car);
    if (!(spd >= 0.0f))
        spd = FUN_470b30(car, pos, lim, g_799d18[0].car);
    if (g_780258 == 3 || g_780258 == 4)
        far_ *= 1.2f;
    signed char lo;
    signed char hi;
    if (other->spot.block)
    {
        if (other->spot.kind == 100)
        {
            lo = 0;
            hi = 2;
        }
        else
        {
            lo = 3;
            hi = 5;
        }
    }
    else if (!FUN_44f0f0(FUN_44dc50(other->spot.course), other->spot.line))
    {
        lo = 0;
        hi = 5;
    }
    else if (other->spot.lane >= 3)
    {
        lo = 3;
        hi = 5;
    }
    else
    {
        lo = 0;
        hi = 2;
    }
    char flag = 0;
    if (other->f4 & 0x20)
        flag = (other->f8 >> 30) & 1;
    if (d > 4.0f && far_ > d && other->speed > car->speed && (int)(fabs(car->f268 - other->f268) * 0.25f) == 0)
    {
        int n = FUN_471480((Car_471480 *)car, (Car_471480 *)other, d);
        if (n < 1)
            n = 1;
        car->speed = (other->speed * 1.05f - car->speed) / (float)n + car->speed;
        float cap = g_80434c * 0.0046142489f + 2.2148395f;
        if (car->speed > cap)
            car->speed = cap;
        if (car->speed > spd * 0.69999999f || flag)
        {
            if (other->fb14)
                return;
            if (!car->fb14)
            {
                FUN_471680(car, other, sp, lim);
                if (!flag)
                    return;
                unsigned int c = car->fc5c;
                if ((c & 0x200) && other->spot.lane < hi)
                {
                    FUN_470ab0(other, 0xb4, sp);
                    return;
                }
                if ((c & 0x400) && other->spot.lane > lo)
                    FUN_470a30(other, 0xb4, sp);
                return;
            }
            unsigned int c;
            if ((car->f268 > other->f268 && ((c = car->fc5c) & 0x200)) || (other->f268 > car->f268 && ((c = car->fc5c) & 0x400)))
            {
                int r = FUN_46c7e0(car, sp, car->spot.lane);
                if (!r)
                {
                    car->fc5c = c & 0xfffff9ff;
                    car->fb14 = r;
                    car->wb50 = (short)r;
                }
            }
        }
        return;
    }
    out->speed *= 1.05f;
    float w = (float)((car->kind == 0) + 1) * 4.0f;
    if (other->speed > out->speed || out->speed > spd * 0.69999999f || flag)
    {
        if ((int)(fabs(car->f268 - other->f268) * 0.25f) != 0)
        {
            if (!(car->f268 > other->f268 && w + other->f268 >= car->f268 && ((car->fc5c & 0x200) || (other->fc5c & 0x400))) &&
                !(other->f268 > car->f268 && car->f268 >= other->f268 - w && ((car->fc5c & 0x400) || (other->fc5c & 0x200))))
            {
                out->speed = spd;
                if (spd > other->speed * 1.05f)
                    out->speed = other->speed * 1.05f;
                out->flag = 1;
                goto done;
            }
        }
        if (!other->fb14)
        {
            if (!car->fb14)
            {
                if (FUN_471680(car, other, sp, lim) != 1)
                    out->speed = other->speed * 1.05f;
                else if (flag)
                {
                    unsigned int c = car->fc5c;
                    if ((c & 0x200) && other->spot.lane < hi)
                        FUN_470ab0(other, 0xb4, sp);
                    else if ((c & 0x400) && other->spot.lane > lo)
                        FUN_470a30(other, 0xb4, sp);
                }
            }
            else
            {
                unsigned int c;
                if ((car->f268 > other->f268 && ((c = car->fc5c) & 0x200)) || (other->f268 > car->f268 && ((c = car->fc5c) & 0x400)))
                {
                    int r = FUN_46c7e0(car, sp, car->spot.lane);
                    if (!r)
                    {
                        car->fb14 = r;
                        car->wb50 = (short)r;
                        car->fc5c = c & 0xfffff9ff;
                    }
                }
            }
        }
    }
done:
    if (car->f4 & 0x40000)
        car->f38 = 1;
    if (out->speed > car->speed)
        out->flag = 1;
}

extern float g_803714;
extern int g_80373c;
extern float g_800d54;

__forceinline bool OtherSide_ai(Car_46c6e0 *car, Car_46c6e0 *o)
{
    return car->spot.block && car->spot.lane * 2 / 6 != o->spot.lane * 2 / 6 && car->spot.line < FUN_43d470(car->spot.block) - 0xf;
}

// NONMATCHING: register allocation and block order differ (0.74)
Car_46c6e0 *FUN_470cb0(Car_46c6e0 *car, int pos, Lim_47dc10 *lim)
{
    Car_46c6e0 *lead = g_799d18[0].car;
    int n;
    if (car->kind == 0)
        n = 2;
    else
    {
        n = 1;
        if (!((g_803714 + 0.5f) * 0.25f > 3.0f))
            n = 0;
    }
    float spd = FUN_470b30(car, pos, lim, lead);
    for (int i = 0; i <= n; i++)
    {
        for (Car_46c6e0 *o = car->f318; o; o = o->f318)
        {
            if (o->fc5c & 1)
                continue;
            if (o->f4 & 1)
            {
                if (o != lead || g_780258 == 3)
                    continue;
                if (g_780258 != 4)
                    break;
                continue;
            }
            if (OtherSide_ai(car, o))
                continue;
            g_80373c = (int)(fabs(car->f268 - o->f268) * 0.25f);
            if (g_80373c > i)
                continue;
            if (!(o->speed > car->speed) && !(car->speed > spd * 0.69999999f))
                continue;
            float d = g_802af0[car->id][o->id];
            if (30.0f > d)
                d = FUN_46e250(o, car);
            g_800d54 = d;
            if (g_80373c && !(d > 4.0f))
                continue;
            if ((float)(pos / 50 + 1) * (float)lim->far_ > d)
                return o;
        }
    }
    return 0;
}

Car_46c6e0 *FUN_470ed0(Car_46c6e0 *car, Lim_47dc10 *lim, int pos)
{
    Car_46c6e0 *lead = g_799d18[0].car;
    if (pos < lim->end)
    {
        for (Car_46c6e0 *o = car->f318; o; o = o->f318)
        {
            if (o->fc5c & 1)
                continue;
            if (o->f4 & 1)
            {
                if (o != lead || g_780258 == 3 || g_780258 == 4)
                    continue;
                return 0;
            }
            if (OtherSide_ai(car, o))
                continue;
            if ((o->f4 & 0x20) && (o->f8 & 0x40000000))
                continue;
            int r = FUN_46f990(&car->spot, &o->spot);
            float d = g_802af0[car->id][o->id];
            if (30.0f > d)
                d = FUN_46e250(o, car);
            if (d > 4.0f && r <= 2)
                return o;
        }
    }
    return 0;
}

// NONMATCHING: register allocation and block order differ (0.69)
char FUN_472320(Car_46c6e0 *car, int pos, Mask_46c7e0 *sp, Lim_47dc10 *lim, Out_4718d0 *out)
{
    float spd = -1.0f;
    Car_46c6e0 *o = FUN_470cb0(car, pos, lim);
    if (!o)
    {
        o = FUN_470ed0(car, lim, pos);
        int same = car->kind == 0;
        if (!o)
            return 0;
        float d = g_802af0[car->id][o->id];
        if (30.0f > d)
            d = FUN_46e250(o, car);
        spd = FUN_470b30(car, pos, lim, g_799d18[0].car);
        if (4.0f > d)
            return 0;
        if ((int)(fabs(car->f268 - o->f268) * 0.25f) > same)
        {
            if (o->speed > car->speed)
                return 0;
            if (car->speed > spd * 0.69999999f)
                return 0;
        }
    }
    FUN_4718d0(car, o, pos, sp, lim, out, spd);
    return 1;
}

extern Car_46c6e0 *g_803750[];
extern float g_5b40c0[];
int FUN_44fdf0();

// NONMATCHING: register allocation and block order differ (0.50)
char FUN_471f90(Car_46c6e0 *car, Lim_47dc10 *lim, int dist, Out_4718d0 *out)
{
    int n = 0;
    for (int i = 0; i < lim->count2; i++)
    {
        Car_46c6e0 *c = g_803750[i];
        if (!c)
            break;
        if (c->f4 & 1)
            continue;
        if (car == c)
            break;
        n++;
    }
    Car_46c6e0 *lead = g_799d18[0].car;
    if ((n != lim->count2 || car == lead->f318 || (int)(fabs(car->f268 - lead->f268) * 0.25f) <= 1) && lead->f34 >= 0xcc)
        return 0;
    Car_46c6e0 *o = car->f318;
    if (o && o->speed > lead->speed)
        out->speed = o->speed * 1.05f;
    else
        out->speed = lead->speed * 1.05f;
    float s = FUN_470b30(car, dist, lim, lead);
    if (out->speed > s)
        out->speed = s;
    float b = (float)lim->base[car->kind] * 0.0046142489f;
    if (b > out->speed)
        out->speed = b;
    return 1;
}

// NONMATCHING: register allocation and block order differ (0.58)
void FUN_471e70(Car_46c6e0 *car, Lim_47dc10 *lim, int dist, Out_4718d0 *out)
{
    Car_46c6e0 *lead = g_799d18[0].car;
    int n = 0;
    for (int i = 0; i < lim->count; i++)
    {
        Car_46c6e0 *c = g_803750[i];
        if (!c || car == c)
            break;
        if (FUN_46f990(&car->spot, &lead->spot) >= lim->near_)
            n++;
    }
    if (n < lim->count)
    {
        float b = (float)lim->base[car->kind] * 0.0046142489f;
        if (lead->speed > b)
        {
            out->speed = (float)lim->end * b / (float)dist;
            float m = (float)lim->minSpeed * 0.0046142489f;
            if (m > out->speed)
                out->speed = m;
            if (out->speed > car->speed)
            {
                out->flag = 1;
                out->slow = 0;
            }
            else
            {
                out->flag = 0;
                out->slow = 1;
            }
            goto done;
        }
    }
    out->speed = (float)lim->base[car->kind] * 0.0046142489f;
    out->slow = 1;
done:
    if (car->kind == 5 && car->speed > out->speed)
        out->speed = car->speed;
}

inline void Accel_472090(Car_46c6e0 *car, float a, float k)
{
    if (g_80fb14 && (car->f4 & 0x20) && car->f208 > 0)
    {
        float m = 1.0f;
        if (FUN_44fdf0() < 0x5e1)
            m = car->fbcc;
        car->speed += g_5b40c0[car->f208] * m * k * 0.0020000001f;
    }
    else
        car->speed += a * k;
}

// NONMATCHING: register allocation and block order differ (0.40)
void FUN_472090(float *tbl, Car_46c6e0 *car, Out_4718d0 *out, float k)
{
    if (out->speed > car->speed * 1.2f || (out->speed > car->speed && out->flag == 1))
    {
        Accel_472090(car, tbl[3], k);
        if (car->speed > out->speed)
            car->speed = out->speed;
        return;
    }
    if (out->speed > car->speed)
    {
        Accel_472090(car, tbl[1], k);
        if (car->speed > out->speed)
            car->speed = out->speed;
        return;
    }
    if ((car->speed * 0.80000001f > out->speed && !out->slow) || out->flag == 1)
        car->speed -= tbl[4] * k;
    else
        car->speed -= tbl[2] * k;
    if (out->speed > car->speed)
        car->speed = out->speed;
}

struct Ai_46ca40;
struct Accel_5b3e08
{
    float a[5];
};

extern int g_800da0;
extern Out_4718d0 *g_8037c0;
extern unsigned char g_800d4d;
extern Accel_5b3e08 g_5b3e08[];
extern float *g_64df64;
Car_46c6e0 *FUN_4722c0();
bool FUN_46ca40(Car_46c6e0 *o);

// NONMATCHING: register allocation and block order differ (0.72)
void FUN_472450(Car_46c6e0 *car, Mask_46c7e0 *sp, Lim_47dc10 *lim)
{
    car->f10e0 = 0.0f;
    Car_46c6e0 *lead = g_799d18[0].car;
    char stop = 0;
    int dist = FUN_46f990(&car->spot, &lead->spot);
    Car_46c6e0 *tgt;
    char multi;
    if ((g_780258 == 3 || g_780258 == 4) && FUN_456d60() > 1)
    {
        tgt = FUN_4722c0();
        multi = 1;
    }
    else
    {
        tgt = lead;
        multi = 0;
    }
    g_800da0 = dist;
    g_8037c0 = (&car->out);
    car->out.speed = car->speed;
    car->out.slow = 0;
    car->out.flag = 0;
    car->f38 = 0;
    if (car->bb6c && car->wb60 <= 0 && car->kind != 0 && car->kind != 1 && car->kind != 2 && g_800d4d <= 1)
    {
        car->out.flag = 0;
        car->out.slow = 1;
        car->out.speed = 0.0f;
        stop = 1;
    }
    else
    {
        int boost = (car->f4 >> 5) & 1;
        if (boost && (car->f4 & 0x10000) && car->fdd4 == 8)
            car->out.speed = (float)lim->top[car->kind] * 0.0046142489f;
        else if (boost && (car->f8 & 0x40000000))
            car->out.speed = (float)(lim->top[car->kind] + 0x14) * 0.0046142489f;
        else if (!multi && (car == tgt->f318 || (dist >= 0 && dist < lim->near_ && (int)(fabs(car->f268 - lead->f268) * 0.25f) > 1)))
        {
            if (dist < 0 && boost && g_80fb14 && (int)(fabs(car->f268 - lead->f268) * 0.25f) > 1)
            {
                if (FUN_46ca40(car))
                    car->out.speed = (float)(lim->top[car->kind] + 0x14) * 0.0046142489f;
                else
                    car->out.speed = (float)lim->top[car->kind] * 0.0046142489f;
                dist = 3;
            }
            else
                car->out.speed = (float)lim->minSpeed * 0.0046142489f;
        }
        else if (lead->f2f0 & 2)
        {
            car->out.speed = (float)lim->top[car->kind] * 0.0046142489f;
            if (boost)
                car->f8 |= 0x40000000;
        }
        else if (dist < lim->end)
        {
            if (!FUN_472320(car, dist, sp, lim, (&car->out)) && !FUN_471f90(car, lim, dist, (&car->out)))
                car->out.speed = 0.0f;
            float s = FUN_470b30(car, dist, lim, g_799d18[0].car);
            car->out.slow = 1;
            car->out.flag = 0;
            float m = (float)lim->minSpeed * 0.0046142489f;
            if (m > car->out.speed)
                car->out.speed = m;
            if (s > car->out.speed)
                car->out.speed = s;
        }
        else if (!FUN_472320(car, dist, sp, lim, (&car->out)))
            FUN_471e70(car, lim, dist, (&car->out));
    }
    car->accel = g_5b3e08[car->kind].a;
    if (dist > lim->end || stop)
        car->f10e0 = 1.0f;
    else if (dist >= 0 && dist <= 3 && car->out.speed > car->speed)
    {
        float v = (float)dist * 0.2f / (float)lim->end + 0.80000001f;
        car->f10e0 = v;
        car->f10e0 = (1.1f - fabs(car->f268 - lead->f268) * 0.083333336f) * v;
        if (0.0f > car->f10e0)
            car->f10e0 = 0.0f;
        if (car->f10e0 > 1.0f)
            car->f10e0 = 1.0f;
    }
    else if (dist < lim->near_ && dist > 0 && car->speed > car->out.speed && !multi)
        car->f10e0 = 1.0f;
    if (dist <= lim->end && 0.25f > car->f10e0)
    {
        float b = (float)lim->base[car->kind] * 0.0046142489f;
        if (b > car->speed && car->out.speed > car->speed)
        {
            float r = car->speed / b;
            car->f10e0 = r * r;
        }
        else
            car->f10e0 = 1.0f;
        if (dist < 0)
            dist = 0;
        car->f10e0 = ((float)dist * 0.75f / (float)lim->end + 0.25f) * car->f10e0;
    }
    if ((int)(fabs(car->f268 - lead->f268) * 0.25f) < 1 && car->speed > car->out.speed && dist >= 0 && dist <= 3)
    {
        car->out.slow = 1;
        car->out.flag = 0;
        car->f10e0 = 0.050000001f;
    }
    if (g_80fb14 && !(car->f4 & 0x20))
        car->out.speed = g_64df64[6] * car->out.speed;
    FUN_472090(car->accel, car, &car->out, car->f10e0);
    if ((g_780258 == 3 || g_780258 == 4) && FUN_456d60() > 1 && 0.92284977f > car->speed)
        car->speed = 0.92284977f;
}

void FUN_46d0c0(Car_46c6e0 *car, char *mode, char *next);

char FUN_473b90(Car_46c6e0 *car)
{
    float best = 100.0f;
    Car_46c6e0 *pick = 0;
    float d;
    if (car->ahead)
    {
        d = g_802af0[car->id][car->ahead->id];
        if (30.0f > d)
            d = FUN_46e250(car, car->ahead);
        if (0.0f > d)
            d *= -1.0f;
        pick = car->ahead;
        best = d;
    }
    if (car->f318)
    {
        d = g_802af0[car->id][car->f318->id];
        if (30.0f > d)
            d = FUN_46e250(car->f318, car);
        if (0.0f > d)
            d *= -1.0f;
        if (best > d)
            pick = car->f318;
    }
    if (pick && 4.0f > d && 2.0f > fabs(car->f268 - pick->f268))
    {
        if (car->f268 > pick->f268)
        {
            if (1.0f > car->fb08)
                car->fb08 += 0.050000001f;
        }
        else if (car->fb08 > -1.0f)
            car->fb08 -= 0.050000001f;
        return 1;
    }
    return 0;
}

// NONMATCHING: register allocation and block order differ (0.53)
void FUN_473d10(Car_46c6e0 *car, Car_46c6e0 *lead, Lim_47dc10 *lim)
{
    if (FUN_46f990(&car->spot, &lead->spot) >= lim->end)
        return;
    float d = FUN_46e250(lead, car) - (float)lim->far_;
    if (0.0f > d)
        d = 0.0f;
    else if (d > 200.0f)
        return;
    float w = (200.0f - d) * 0.0049999999f;
    float dx = fabs(car->f268 - lead->f268);
    float m = 1.0f;
    if (!(dx > 1.0f))
        m = dx;
    w *= m;
    if ((car->spot.block && car->spot.line <= 0xf) || (!car->spot.block && car->spot.line >= FUN_43d470(0) - 0xf) || car->f280 < 0)
    {
        car->fb08 *= 0.995f;
        return;
    }
    char lo;
    char hi;
    FUN_46d0c0(car, &lo, &hi);
    if (car->f268 > lead->f268)
    {
        if (car->fb08 > -0.050000001f && ((car->spot.lane < hi && w > car->fb08) || w * 0.5f > car->fb08))
            car->fb08 += 0.050000001f;
        else
            car->fb08 *= 0.995f;
    }
    if (lead->f268 > car->f268)
    {
        if (0.050000001f > car->fb08 && ((car->spot.lane > lo && car->fb08 > 0.0f - w) || car->fb08 > w * -0.5f))
        {
            car->fb08 -= 0.050000001f;
            return;
        }
        car->fb08 *= 0.995f;
    }
}

void FUN_4736d0(Car_46c6e0 *car, Mask_46c7e0 *sp, Lim_47dc10 *lim);

__forceinline void Approach_47e110(Car_46c6e0 *car, float q)
{
    if (q != car->fbec)
    {
        if (q > car->fbec)
        {
            car->fbec = car->fbe8 * 0.0099999998f + car->fbec;
            if (car->fbec > q)
                car->fbec = q;
        }
        else
        {
            car->fbec = car->fbec - car->fbe8 * 0.0099999998f;
            if (q > car->fbec)
                car->fbec = q;
        }
    }
}

// NONMATCHING: register allocation and block order differ (0.96)
void FUN_47e110(Car_46c6e0 *car, Mask_46c7e0 *sp, Lim_47dc10 *lim)
{
    Car_46c6e0 *lead = g_799d18[0].car;
    float keep = car->fb08;
    signed char lane = car->spot.lane;
    if (car->fb14 > 0)
    {
        FUN_4736d0(car, sp, lim);
        if (!(car->fc & 0x4000000))
            FUN_473b90(car);
    }
    else if (!(car->fc & 0x4000000))
    {
        FUN_47dc10(car, sp, lim);
        if (!FUN_473b90(car))
            FUN_473d10(car, lead, lim);
    }
    if (g_80fb14 && !(car->f4 & 0x20))
    {
        if (1.0f > car->f268)
            car->fb08 += 1.0f - car->f268;
        else if (car->f264 > -1.0f)
            car->fb08 -= car->f264 + 1.0f;
    }
    if ((car->f4 & 0x20) && g_80fb14)
    {
        if (lane != car->spot.lane || car->fb14 > 0)
            return;
        float s = car->fbe4 + car->fb10;
        car->fb10 = s;
        if (s != 0.0f)
        {
            float r = (100000.0f - fabs(car->fb54)) * 9.9999997e-06f * 0.1f;
            if (0.045f > r)
                r = 0.045f;
            else if (r > 1.0f)
                r = 1.0f;
            Approach_47e110(car, fabs(car->fb08 - s) * r * car->fbe8);
            if (car->fbec > 0.5f)
                car->fbec = 0.5f;
            if (s != car->fb08)
            {
                if (s > car->fb08)
                {
                    car->fb08 += car->fbec;
                    if (car->fb08 > s)
                        car->fb08 = s;
                }
                else
                {
                    car->fb08 -= car->fbec;
                    if (s > car->fb08)
                        car->fb08 = s;
                }
            }
            return;
        }
        Approach_47e110(car, 0.0f);
        float x = 0.991f / car->fbe8;
        if (x > 0.99989998f)
            x = 0.99989998f;
        car->fb08 = x * keep;
        return;
    }
    if (lane != car->spot.lane || car->f280 < 0)
        return;
    if (keep > 0.0f && keep - 0.02f > car->fb08)
        car->fb08 = keep - 0.02f;
    if (0.0f > keep && car->fb08 > keep + 0.02f)
        car->fb08 = keep + 0.02f;
}

struct Table_473460;
extern int g_7f95fc;
Mask_46c7e0 *FUN_4efb90(Key_43d4d0 *spot);
void FUN_474d30(Car_46c6e0 *car);
int FUN_46c3c0();
void FUN_473460(Table_473460 *t, Car_46c6e0 *car);
void FUN_4739f0(Car_46c6e0 *car, Lim_47dc10 *lim, Mask_46c7e0 *sp);
void FUN_473f30(Car_46c6e0 *car);
void FUN_47a7c0(Car_46c6e0 *car, Lim_47dc10 *lim);
void FUN_472fe0(Car_46c6e0 *car, Lim_47dc10 *lim);

// NONMATCHING: register allocation and block order differ (0.87)
void FUN_47e4a0(Car_47e780 *self)
{
    Car_46c6e0 *car = (Car_46c6e0 *)self;
    if (g_780258 == 4)
        return;
    Car_46c6e0 *lead = g_799d18[0].car;
    lead->spot.lane = lead->f280;
    if (lead->spot.block && lead->spot.kind == 0x65 && 20.0f > lead->f268 - lead->f264)
        lead->spot.lane = lead->f280 + 3;
    int mode;
    if (g_780258 == 2)
        mode = FUN_45c440();
    else
        mode = 0x1a;
    Mask_46c7e0 *sp = FUN_4efb90(&car->spot);
    Lim_47dc10 *lim = (Lim_47dc10 *)FUN_4f0030(&car->spot, sp);
    if (g_80fb14 && (car->f4 & 0x20))
        FUN_474d30(car);
    if (mode == 0x14 || (g_7f9460.FUN_55a930() && FUN_46c3c0()))
    {
        FUN_4739f0(car, lim, sp);
        return;
    }
    if (mode == 0x16 || mode == 9 || (g_7f95fc && !(car->f4 & 0x84000000) && !car->bb6c))
    {
        FUN_473460((Table_473460 *)lim, car);
        if (car->bb6c)
            FUN_473f30(car);
        return;
    }
    if (g_80fb14 && (car->f4 & 0x20))
    {
        if ((car->fc & 0x4000000) && car->f10e0 >= 0.0f)
            FUN_472090(car->accel, car, &car->out, car->f10e0);
        else
            FUN_47a7c0(car, lim);
    }
    else if (car->kind == 6)
    {
        if ((car->fc & 0x4000000) && car->f10e0 >= 0.0f)
            FUN_472090(car->accel, car, &car->out, car->f10e0);
        else
            FUN_472fe0(car, lim);
    }
    else if ((car->fc & 0x4000000) && car->f10e0 >= 0.0f)
        FUN_472090(car->accel, car, &car->out, car->f10e0);
    else
        FUN_472450(car, sp, lim);
    if (car->bb6c)
    {
        FUN_473f30(car);
        return;
    }
    FUN_47e110(car, sp, lim);
}

struct Out_470120;
struct D3DXMATRIX;
struct D3DXVECTOR3;
struct Gap_471380;
bool FUN_470120(int set, int a, int b, int index, Out_470120 *out);
char *FUN_44bed0(int sel);
void FUN_409f90(const D3DXMATRIX *m);
void FUN_40a7d0(D3DXVECTOR3 *out, const D3DXVECTOR3 *v);
void FUN_40a010();
void FUN_40efa0(Vec3_ai *out, const Vec3_ai *a, const Vec3_ai *b);
void FUN_409f30();
void FUN_40a410(float angle);
float __fastcall FUN_4493a0(int v);
int FUN_46c3e0();
int FUN_471380(Car_46c6e0 *car, char lane, Gap_471380 *g);

// NONMATCHING: register allocation and block order differ (0.85)
float FUN_473620(Car_46c6e0 *car)
{
    Vec3_ai d;
    Vec3_ai a;
    if (!FUN_470120(car->spot.block, car->bd20, car->spot.lane, car->spot.line, (Out_470120 *)&a))
        return 0.0f;
    FUN_409f90((const D3DXMATRIX *)FUN_44bed0(car->spot.block));
    FUN_40a7d0((D3DXVECTOR3 *)&a, (const D3DXVECTOR3 *)&a);
    FUN_40a010();
    FUN_40efa0(&d, &car->pos, &a);
    FUN_409f30();
    FUN_40a410(FUN_4493a0(-(car->wc2c + car->rotY)) * 9.58738e-05f);
    FUN_40a7d0((D3DXVECTOR3 *)&d, (const D3DXVECTOR3 *)&d);
    FUN_40a010();
    return d.x;
}

inline void EndShift_4736d0(Car_46c6e0 *car)
{
    car->fb14 = 0;
    car->wb50 = 0;
    car->fc5c &= 0xfffff9ff;
}

// NONMATCHING: register allocation and block order differ (0.87)
void FUN_4736d0(Car_46c6e0 *car, Mask_46c7e0 *sp, Lim_47dc10 *lim)
{
    if (g_780258 == 2)
    {
        int m = FUN_45c440();
        if (m == 2 || m == 6 || m == 0xb)
        {
            EndShift_4736d0(car);
            return;
        }
    }
    else if (g_7f9460.FUN_55a930() && FUN_46c3e0() && !(car->f4 & 0x84000000) && !car->bb6c)
    {
        EndShift_4736d0(car);
        return;
    }
    float t = (float)(car->fb18 - car->fb14) / (float)car->fb18;
    car->wb50++;
    car->fb14--;
    signed char lane = car->spot.lane;
    float k = t * 4.5f;
    if (car->fc5c & 0x400)
    {
        car->fb08 = (1.0f - t) * car->fb08 + k * t;
        if (++lane >= 6)
            lane = 5;
    }
    else if (car->fc5c & 0x200)
    {
        lane--;
        car->fb08 = (1.0f - t) * car->fb08 - k * t;
        if (lane < 0)
            lane = 0;
    }
    if ((g_780258 != 2 || FUN_45c440() != 0x14) && (!g_7f9460.FUN_55a930() || !FUN_46c3c0()))
    {
        if (car->f280 < 0)
        {
            if (!g_80fb14 || !(car->f4 & 0x20))
                EndShift_4736d0(car);
        }
        else if ((!g_80fb14 || !(car->f4 & 0x20)) && (sp->lanes & (1 << lane)))
            EndShift_4736d0(car);
        else if (!FUN_46c7e0(car, sp, car->spot.lane))
        {
            if (!FUN_471380(car, lane, (Gap_471380 *)lim))
                car->fb14++;
            else if (((unsigned char *)&car->f4)[2] & 1)
            {
                Car_46c6e0 *o = g_799b38[car->fdd4].car;
                if (((car->fc5c & 0x200) && car->f268 > o->f268) || ((car->fc5c & 0x400) && o->f268 > car->f268))
                    EndShift_4736d0(car);
            }
            else if ((!car->spot.block && car->spot.line < 10) || (car->spot.block && car->spot.line >= FUN_43d470(car->spot.block) - 5))
                EndShift_4736d0(car);
        }
    }
    if (car->fb14 <= 0)
    {
        if (car->fc5c & 0x600)
        {
            car->fc5c &= 0xfffff9ff;
            car->spot.lane = lane;
        }
        car->fb14 = 0;
        car->wb50 = 0;
        car->fb08 = FUN_473620(car);
        if (!(car->f4 & 0x20) || !g_80fb14)
        {
            if (car->fb08 > 4.0f)
                car->fb08 = 4.0f;
            if (-4.0f > car->fb08)
                car->fb08 = -4.0f;
        }
    }
}

// NONMATCHING: register allocation and block order differ (0.90)
void FUN_4739f0(Car_46c6e0 *car, Lim_47dc10 *lim, Mask_46c7e0 *sp)
{
    if (car->f2c8 == 0.0f)
    {
        if (g_7f95fc && !(car->f4 & 0x84000000) && !car->bb6c)
            FUN_473460((Table_473460 *)lim, car);
        else
            car->speed = 1.1666666f;
    }
    int n = car->fb14;
    if (n == 0)
    {
        short w = car->wb6e;
        if (w)
        {
            if (abs(w) < 0x266)
                car->wb6e = 0;
            else
                car->wb6e = w + (w > 0 ? -0x266 : 0x266);
        }
        if (car->wb70 % 0xb4 == 0)
        {
            if (car->f264 >= -4.0f)
            {
                FUN_470a30(car, 0xb4, sp);
                car->fb58 = 0x14;
            }
            else if (4.0f >= car->f268)
            {
                FUN_470ab0(car, 0xb4, sp);
                car->fb58 = 0x15;
            }
            else if (car->fb58 == 0x14)
                FUN_470a30(car, 0xb4, sp);
            else
                FUN_470ab0(car, 0xb4, sp);
        }
        car->wb70++;
        return;
    }
    if ((car->fc5c & 0x200) && car->wb6e > -0x4000)
        car->wb6e -= 0x266;
    else if ((car->fc5c & 0x400) && car->wb6e < 0x4000)
        car->wb6e += 0x266;
    car->fb14 = n - 1;
    FUN_4736d0(car, sp, lim);
    car->wb70++;
}

// NONMATCHING: register allocation and block order differ (0.78)
void FUN_473f30(Car_46c6e0 *car)
{
    if (car->fb58 == 0xb)
    {
        if (car->f268 > 0.0f && car->fb08 > -12.0f)
            car->fb08 -= 0.2f;
    }
    else if (car->fb58 == 0xc)
    {
        if (0.0f > car->f264 && 12.0f > car->fb08)
            car->fb08 += 0.2f;
    }
    if (--car->wb60 > 0)
        return;
    car->wb60 = 0;
    car->fb58 = 0;
    car->bb6c = 0;
    if (car->kind != 0 && car->kind != 1 && car->kind != 2 && g_800d4d <= 1)
        return;
    car->spot.lane += (int)(car->fb08 * 0.25f);
    signed char lo;
    signed char hi;
    if (car->spot.block)
    {
        if (car->spot.kind == 100)
        {
            lo = 0;
            hi = 2;
        }
        else
        {
            lo = 3;
            hi = 5;
        }
    }
    else if (!FUN_44f0f0(FUN_44dc50(car->spot.course), car->spot.line))
    {
        lo = 0;
        hi = 5;
    }
    else if (car->spot.lane >= 3)
    {
        lo = 3;
        hi = 5;
    }
    else
    {
        lo = 0;
        hi = 2;
    }
    if (car->spot.lane < lo)
        car->spot.lane = lo;
    if (car->spot.lane > hi)
        car->spot.lane = hi;
    car->fb08 = FUN_473620(car);
}

struct Range_5b3f10
{
    unsigned short lo;
    unsigned short hi;
};

struct Curve_5b3f50
{
    float x;
    float y;
};

struct Hold_45aff0
{
    char pad0[4];
    short start;
};

extern Range_5b3f10 g_5b3f10[];
extern Curve_5b3f50 g_5b3f50[6];
extern Accel_5b3e08 g_5b3ed0[];
extern Accel_5b3e08 g_5b3e94[];
Hold_45aff0 *FUN_45aff0();
char FUN_45b810();

// NONMATCHING: register allocation and block order differ (0.71)
void FUN_472a50(Car_46c6e0 *car, Lim_47dc10 *lim, float *out)
{
    float a = *out;
    float b = a;
    Car_46c6e0 *c1 = car->ahead;
    if (c1)
    {
        if ((float)lim->far_ > FUN_46e250(car, c1) && car->speed > car->ahead->speed)
            a = car->ahead->speed;
        if (car->ahead->ahead && (float)lim->far_ > FUN_46e250(car->ahead, car->ahead->ahead) && car->ahead->speed > car->ahead->ahead->speed)
            b = car->ahead->ahead->speed;
    }
    if (b > a)
    {
        if (*out > a)
            *out = a;
    }
    else if (*out > b)
        *out = b;
}

// NONMATCHING: register allocation and block order differ (0.91)
void FUN_472fe0(Car_46c6e0 *car, Lim_47dc10 *lim)
{
    signed char tier;
    if (FUN_45c440() != 0xe)
        tier = 2;
    else
    {
        unsigned short d = car->spot.line - FUN_45aff0()->start;
        if (d <= g_5b3f10[car->bb74].lo)
            tier = 2;
        else
            tier = g_5b3f10[car->bb74].hi >= d;
    }
    float a = FUN_449390(car->fb54);
    Car_46c6e0 *lead = g_799d18[0].car;
    car->out.speed = car->speed;
    car->out.slow = 0;
    car->out.flag = 0;
    car->f38 = 0;
    if (FUN_45b810() == 1)
        car->accel = g_5b3ed0[tier].a;
    else
        car->accel = g_5b3e94[tier].a;
    car->f10e0 = 1.0f;
    if (car->bb6c && car->wb60 <= 0 && g_800d4d <= 1)
    {
        car->out.flag = 0;
        car->out.slow = 1;
        car->out.speed = 0.0f;
    }
    else if ((lead->f2f0 & 2) || lead->spot.lane < 0)
    {
        car->out.speed = (float)lim->top[car->kind] * 0.0046142489f;
        car->f10e0 = (lead->f2f0 & 2) ? 0.5f : 0.2f;
        if (car->speed > car->out.speed)
            car->out.speed = car->speed;
    }
    else if (tier >= 1)
    {
        car->out.speed = (float)lim->top[car->kind] * 0.0046142489f;
        if (car->speed > car->out.speed)
            car->out.speed = car->speed;
    }
    else
    {
        float b = (float)lim->base[car->kind] * 0.0046142489f;
        car->out.speed = b;
        float v = b;
        for (int i = 0; i < 5; i++)
        {
            if (a >= g_5b3f50[i].x && g_5b3f50[i + 1].x > a)
            {
                float t = (g_5b3f50[i + 1].x - a) / (g_5b3f50[i + 1].x - g_5b3f50[i].x);
                v = (1.0f - t) * g_5b3f50[i + 1].y + g_5b3f50[i].y * t;
                break;
            }
        }
        if (b > v)
        {
            car->out.speed = v;
            car->out.slow = 0;
            car->out.flag = 1;
        }
        FUN_472a50(car, lim, &car->out.speed);
        float d = FUN_46e250(lead, car);
        if (-4.0f > d)
        {
            if (-50.0f > d)
                car->out.speed *= 1.2f;
            else if (car->speed > lead->speed * 0.94999999f && 4.0f > fabs(car->f268 - lead->f268))
                car->out.speed = car->out.speed * lead->speed * 0.94999999f;
        }
    }
    float m = (float)lim->minSpeed * 0.0046142489f;
    if (m > car->out.speed)
        car->out.speed = m;
    int dist = FUN_46f990(&car->spot, &lead->spot);
    if (dist >= 0 && dist < lim->end && tier < 1)
    {
        if (car->speed > car->out.speed)
        {
            if ((int)(fabs(car->f268 - lead->f268) * 0.25f) < 1 && dist <= 3)
            {
                car->out.slow = 1;
                car->out.flag = 0;
                car->f10e0 = car->f10e0 * 0.050000001f;
            }
            else
            {
                car->f10e0 = (float)dist * car->f10e0 * 0.33333334f;
                if (car->f10e0 > 1.0f)
                    car->f10e0 = 1.0f;
            }
        }
        else if (lead->speed > 0.0099999998f)
        {
            car->f10e0 = (1.5f - car->speed / lead->speed) * car->f10e0;
            if (car->f10e0 > 1.0f)
                car->f10e0 = 1.0f;
            if (0.25f > car->f10e0)
                car->f10e0 = 0.25f;
        }
    }
    FUN_472090(car->accel, car, &car->out, car->f10e0);
}

struct Follow_5b40e0
{
    float dist;
    short angle;
    float ratio;
};

struct Info_80fb0c
{
    char pad0[0x30];
    unsigned int flags;
};

struct Team_80fb00
{
    char pad0[0x98];
    int f98;
    int level;
    char pada0[4];
};

struct Params_2b4
{
    char pad0[0x134c];
    float f134c;
    char pad1350[0x2438 - 0x1350];
    float f2438;
};

extern Follow_5b40e0 g_5b40e0[][6];
extern Follow_5b40e0 g_5b4200[][6];
extern float g_5b40b0[];
extern Curve_5b3f50 g_5b3f80[6];
extern Info_80fb0c *g_80fb0c;
extern Team_80fb00 *g_80fb00;
extern int g_8037b8;
float FUN_449370(float x);
float FUN_449360(float x);
int FUN_487750(float ax, float ay, float bx, float by);

inline float Half_472b60(Car_46c6e0 *c)
{
    return FUN_449390(FUN_449360(FUN_4493a0(c->wc2c) * 9.58738e-05f * 0.5f));
}

// NONMATCHING: register allocation and block order differ (0.86)
float FUN_472b60(Car_46c6e0 *car, Car_46c6e0 *o, float v, float *out)
{
    float d = g_802af0[car->id][o->id];
    if ((float)(unsigned int)FUN_44fdf0() > 361.20001f)
    {
        if (30.0f > d && !(car->f8 & 8) && (!(o->f4 & 1) || !(((unsigned char *)&car->fc)[2] & 1)) && (!(d > 20.0f) || !(o->f8 & 8)))
        {
            float raw = o->f268 - car->f268;
            float ab = FUN_449390(raw);
            if (3.5f > ab)
            {
                if (!(raw > 0.0f))
                    car->fbe4 = 3.5f - ab;
                else
                    car->fbe4 = 0.0f - (3.5f - ab);
                car->f8 |= 8;
            }
        }
        if (o->speed > car->speed)
            return v;
    }
    Follow_5b40e0 *t;
    float m;
    if (o->f4 & 0x20)
    {
        t = g_5b4200[o->f320];
        if (d >= t[5].dist)
            return v;
        m = Half_472b60(car) * Half_472b60(o);
    }
    else
    {
        t = g_5b40e0[o->f320];
        if (d >= t[5].dist)
            return v;
        m = Half_472b60(car);
    }
    short ang = (short)FUN_487750(car->pos.x, car->pos.z, o->pos.x, o->pos.z);
    unsigned int diff = (unsigned short)abs(car->rotY + car->wc2c - ang);
    int n = (int)((float)diff * (1.0f - m));
    if (0.0f > (car->f268 - o->f268) * car->fbb8)
        n += (int)(fabs(car->fbb8) * 1024.0f);
    for (int i = 0; i < 6; i++, t++)
    {
        if (t->dist > d && (unsigned short)n < t->angle)
        {
            if (out)
                *out = d;
            if (1.0f > t->ratio)
            {
                car->fc |= 0x8000;
                if (o->f4 & 1)
                    return o->speed * 0.99000001f;
                return o->speed * 0.99900001f;
            }
            return o->speed * t->ratio;
        }
    }
    return v;
}

// NONMATCHING: register allocation and block order differ (0.86)
void FUN_472e60(Car_46c6e0 *car, float *out, float *near_)
{
    car->fbe4 = 0.0f;
    car->f8 &= ~8;
    if (car->f318 && (!(car->f318->f4 & 1) || !(car->fc & 0x10600)) && (float)(unsigned int)FUN_44fdf0() > 361.20001f && 8.0f > g_802af0[car->id][car->f318->id])
    {
        float raw = car->f268 - car->f318->f268;
        float ab = FUN_449390(raw);
        if (3.5f > ab)
        {
            float k = 3.5f - ab;
            if (raw > 0.0f)
                car->fbe4 = k;
            else
                car->fbe4 = 0.0f - k;
            car->f8 |= 8;
        }
    }
    Car_46c6e0 *a = car->ahead;
    float s1;
    float s2;
    if (a)
    {
        if ((a->f4 & 1) && (car->fc & 0x600))
            return;
        s1 = FUN_472b60(car, a, *out, near_);
        if (car->ahead->ahead)
            s2 = FUN_472b60(car, car->ahead->ahead, *out, near_);
        else
            s2 = *out;
    }
    else
    {
        s1 = *out;
        s2 = s1;
    }
    if (s2 >= s1)
    {
        if (*out > s1)
            *out = s1;
    }
    else if (*out > s2)
        *out = s2;
}

// NONMATCHING: register allocation and block order differ (0.96)
float FUN_474080(Car_46c6e0 *car)
{
    float r = 1.0f;
    if (!(car->fc & 0x20000))
        return r;
    if (FUN_449390(FUN_4493a0(car->w162) * 0.0054931641f) > 15.0f)
        return 1.0f;
    car->fc08[0] = 3.4028235e+38f;
    car->fc08[1] = 3.4028235e+38f;
    car->fc08[2] = 3.4028235e+38f;
    car->fc08[3] = 3.4028235e+38f;
    car->fc08[4] = 3.4028235e+38f;
    car->fc08[5] = 3.4028235e+38f;
    car->fc &= 0xff7fffff;
    Car_46c6e0 *o = car->ahead;
    for (int i = 9; i < 0x20 && o; i++, o = o->ahead)
    {
        float d = g_802af0[car->id][o->id];
        if (d > 60.0f)
            break;
        if (o->f4 & 1)
            continue;
        float m = car->speed * 0.69999999f;
        if (!(m > 1.0f) || !(o->speed > m))
            continue;
        if (5.0f > fabs(o->f268 - car->f268))
        {
            if (d > 10.0f)
            {
                car->fc |= 0x40000;
                car->fc3c = o->id;
                r = m;
            }
            break;
        }
        if (d > 15.0f)
        {
            car->fc08[o->bc32] = d;
            car->fc |= 0x800000;
        }
    }
    return r;
}

// NONMATCHING: register allocation and block order differ (0.79)
void FUN_47a7c0(Car_46c6e0 *car, Lim_47dc10 *lim)
{
    Car_46c6e0 *lead = g_799d18[0].car;
    float *out = &car->out.speed;
    *out = car->speed;
    car->out.slow = 0;
    car->out.flag = 0;
    car->f38 = 0;
    car->accel = g_5b40b0;
    float a;
    if (g_80fb0c && (g_80fb0c->flags & 3) == 3)
        a = FUN_449390(car->fbb4);
    else
        a = FUN_449390(car->fb54);
    car->f10e0 = 1.0f;
    if (car->bb6c && car->wb60 <= 0 && g_800d4d <= 1)
    {
        car->out.flag = 0;
        car->out.slow = 1;
        *out = 0.0f;
    }
    else if ((lead->f2f0 & 2) || lead->spot.lane < 0)
    {
        *out = (float)lim->top[car->kind] * 0.0046142489f;
        car->f10e0 = (lead->f2f0 & 2) ? 0.5f : 0.2f;
        if (car->speed > *out)
            *out = car->speed;
    }
    else
    {
        *out = (float)lim->top[car->kind] * 0.0046142489f * car->fb78 * car->fbc0;
        if (g_8037b8)
            *out = g_64df64[5] * *out;
        else if (0.73827982f > lead->speed && FUN_44fdf0() >= 0x5e1)
            *out = g_64df64[4] * *out;
        *out = ((float)g_80fb00[car->bc38].level * 0.0016666667f * 0.17f + 1.0f) * *out;
        float cap;
        *out = cap = (FUN_449370(((float)(unsigned int)FUN_44fdf0() + car->fb84) / car->fb80 * 6.2831855f) - 1.0f) * car->fb7c + *out;
        for (int i = 0; i < 5; i++)
        {
            if (a >= g_5b3f80[i].x && g_5b3f80[i + 1].x > a)
            {
                float t = (g_5b3f80[i + 1].x - a) / (g_5b3f80[i + 1].x - g_5b3f80[i].x);
                cap = ((1.0f - t) * g_5b3f80[i + 1].y + g_5b3f80[i].y * t) * 0.0046142489f * car->fb88 * car->fbc0;
                cap = FUN_449370(((float)(unsigned int)FUN_44fdf0() + car->fb94) / car->fb90 * 6.2831855f) * car->fb8c + cap;
                break;
            }
        }
        if (*out > cap)
        {
            *out = cap;
            car->out.slow = 0;
            car->out.flag = 1;
        }
        FUN_472e60(car, out, 0);
        float m = lead->speed * 0.69999999f;
        if (m > 1.0f && car->speed > m)
        {
            float dx = fabs(car->f268 - lead->f268);
            float w = 4.0f;
            if (car->fc & 0x400)
                w = 0.0f;
            if (12.0f > dx && dx > w)
            {
                float d = g_802af0[car->id][lead->id];
                if (100.0f > d)
                    d = FUN_46e250(lead, car);
                if (-4.0f > d && d > -60.0f)
                {
                    *out = *out * m;
                    car->fc |= 0x40000;
                    car->fc3c = lead->id;
                    goto limits;
                }
            }
        }
        *out = FUN_474080(car) * *out;
    }
limits:
    float mn = (float)lim->minSpeed * 0.0046142489f;
    if (mn > *out)
        *out = mn;
    else
    {
        Params_2b4 *p = car->params;
        float mx = ((p->f134c - 2.3f) * -131.38678f + 318.0f) * 1.025f / (p->f2438 * 216.72f);
        if (*out > mx)
            *out = mx;
    }
    if (((unsigned char *)&car->fc)[3] & 1)
        *out *= 0.5f;
    int dist = FUN_46f990(&car->spot, &lead->spot);
    if (dist >= 0 && dist < lim->end && car->speed > *out)
    {
        if ((int)(fabs(car->f268 - lead->f268) * 0.25f) < 1 && dist <= 3)
        {
            car->out.slow = 1;
            car->out.flag = 0;
            car->f10e0 = car->f10e0 * 0.050000001f;
        }
        else
        {
            car->f10e0 = (float)dist * car->f10e0 * 0.33333334f;
            if (car->f10e0 > 1.0f)
                car->f10e0 = 1.0f;
        }
    }
    FUN_472090(car->accel, car, &car->out, car->f10e0);
}

// NONMATCHING: register allocation and block order differ (0.68)
int FUN_474200(Car_46c6e0 *car, signed char want)
{
    if (car->fc & 0x40000)
    {
        Car_46c6e0 *o = g_799b38[car->fc3c].car;
        if (o->f4 & 1)
            return 0;
        car->bc30 = o->bc32;
        return 1;
    }
    if (!(car->fc & 0x800000))
        return 0;
    signed char cur = car->bc32;
    signed char best = -1;
    signed char c;
    if (want < 0)
        want = car->bc30;
    signed char t = want - cur;
    if (t == 0)
    {
        for (int i = 0; i < 6; i++)
        {
            c = i + cur;
            if (c < 6 && car->fc08[c] != 3.4028235e+38f)
            {
                best = c;
                break;
            }
            c = cur - i;
            if (c >= 0 && car->fc08[c] != 3.4028235e+38f)
            {
                best = c;
                break;
            }
        }
        if (best < 0)
            return 0;
    }
    else
    {
        if (t > 0)
        {
            for (c = cur; c < 6; c++)
            {
                if (car->fc08[c] != 3.4028235e+38f)
                    break;
            }
            if (c < 6 && c >= 0)
                best = c;
            else
            {
                for (c = cur - 1; c >= 0; c--)
                {
                    if (car->fc08[c] != 3.4028235e+38f)
                    {
                        best = c;
                        break;
                    }
                }
            }
        }
        else
        {
            for (c = cur; c >= 0; c--)
            {
                if (car->fc08[c] != 3.4028235e+38f)
                    break;
            }
            if (c >= 0)
                best = c;
            else
            {
                for (c = cur + 1; c < 6; c++)
                {
                    if (car->fc08[c] != 3.4028235e+38f)
                    {
                        best = c;
                        break;
                    }
                }
            }
        }
        if (best < 0)
            return 0;
    }
    car->bc30 = best;
    car->fbe8 = (float)(signed char)abs(car->bc32 - best) * 0.050000001f + 1.0f;
    return 1;
}

// NONMATCHING: register allocation and block order differ (0.60)
int FUN_4743b0(Car_46c6e0 *car, Car_46c6e0 *lead, signed char want, signed char max, int wide, int slow, int wave)
{
    signed char ll = lead->bc32;
    signed char cl = car->bc32;
    signed char diff = cl - ll;
    signed char lo = 0;
    signed char hi = 5;
    signed char gap = 2;
    int block = car->spot.block;
    if (block == 1)
    {
        if (cl >= 3)
        {
            if (ll < 3)
                return 0;
        }
        else if (ll >= 3)
            return 0;
        if (max > 2)
            max = 2;
        if (cl > 2)
            lo = 3;
        else
            hi = 2;
        gap = 1;
    }
    if (abs(diff) >= max)
        return 0;
    signed char t;
    bool right;
    if (diff == 0)
    {
        if (want < 0)
            right = car->f268 > lead->f268;
        else
        {
            signed char d = want - car->bc32;
            if (d == 0)
                right = want < 3;
            else
                right = d > 0;
        }
    }
    else
        right = diff > 0;
    if (right)
    {
        t = ll + max;
        if (t > hi)
        {
            t = hi;
            if (wide && hi - ll < gap)
            {
                t = ll - max;
                if (t < lo)
                    t = lo;
            }
        }
    }
    else
    {
        t = ll - max;
        if (t < lo)
        {
            t = lo;
            if (wide && ll - lo < gap)
            {
                t = ll + max;
                if (t > hi)
                    t = hi;
            }
        }
    }
    if (t < 0)
        return 0;
    if (slow && lead->speed - car->speed > 0.0099999998f)
        car->fc |= 0x1000000;
    float k = 0.0f;
    if (wave && !(((unsigned char *)&car->fc)[3] & 1))
    {
        float f = (float)car->spot.line * 0.1f;
        int n = (int)(f * 0.15915494f);
        signed char o = (signed char)(int)(sin(f - (float)n * 6.2831855f) * 2.5f);
        if (o)
        {
            o += t;
            if (block == 1)
            {
                if (car->bc32 >= 3)
                {
                    if (o >= 3)
                        t = o > 5 ? 10 - o : o;
                    else
                        t = 6 - o;
                }
                else if (o < 0)
                    t = -o;
                else if (o <= 2)
                    t = o;
                else
                    t = 4 - o;
            }
            else if (o >= 0)
                t = o > 5 ? 10 - o : o;
            else
                t = -o;
        }
        k = 0.025f;
    }
    car->fbe8 = (float)(signed char)abs(t - car->bc32) * 0.0125f + k + 1.0f;
    car->bc30 = t;
    return 1;
}

// NONMATCHING: register allocation and block order differ (0.81)
int FUN_474640(Car_46c6e0 *car, signed char want)
{
    Car_46c6e0 *lead = g_799d18[0].car;
    int r = FUN_46f990(&car->spot, &lead->spot);
    if (r < -2)
        return FUN_4743b0(car, lead, want, 4, 1, 0, 0);
    if (r < 5)
    {
        float d = FUN_46e250(lead, car);
        if (d > 4.0f)
            return FUN_4743b0(car, lead, want, 4, 1, 0, 1);
        if (d > 0.0f || d > -4.0f)
            return FUN_4743b0(car, lead, want, 4, 0, 1, 0);
        return FUN_4743b0(car, lead, want, 4, 1, 0, 0);
    }
    if (r < 10)
        return FUN_4743b0(car, lead, want, 2, 1, 0, 0);
    return 0;
}

// NONMATCHING: register allocation and block order differ (0.71)
int FUN_474700(Car_46c6e0 *car)
{
    Car_46c6e0 *lead = g_799d18[0].car;
    int n = FUN_46f990(&car->spot, &lead->spot);
    if (n <= -2)
        return 0;
    if (n >= 8)
        return 0;
    if (!(car->speed > 1.25f))
        return 0;
    float d = FUN_46e250(lead, car);
    if (d > 4.0f)
    {
        float dv = lead->speed - car->speed;
        if (!(dv > -0.25f))
            return 0;
        if (!(0.5f > dv))
            return 0;
        car->bc30 = lead->bc32;
        signed char k = (signed char)abs(car->bc32 - lead->bc32);
        car->fbe8 = (float)(8 - n) * (float)k * 0.025f * car->fbd4 * 0.25f + 1.0f;
        if (k == 0)
            car->fb10 = lead->f268 - car->f268;
        car->fc |= 0x800;
        return 1;
    }
    if (!(d > -4.0f))
        return 0;
    if (car->fc & 0x400)
    {
        car->bc30 = lead->bc32;
        signed char k = (signed char)abs(car->bc32 - lead->bc32);
        car->fbe8 = (float)(n + 8) * (float)k * 0.025f * car->fbd8 * 0.89999998f + 1.0f;
        car->fc |= 0x4000;
        if (k == 0)
            car->fb10 = lead->f268 - car->f268;
        return 1;
    }
    signed char c = lead->bc32;
    signed char k = (signed char)abs(car->bc32 - c);
    if (k < 0)
        c--;
    else if (k > 0)
        c++;
    else if (car->f268 > lead->f268)
        c++;
    else
        c--;
    car->bc30 = c;
    if (c < 0)
        car->bc30 = 0;
    else if (c > 5)
        car->bc30 = 5;
    car->fbe8 = (float)abs(k) * (float)(8 - n) * 0.025f * car->fbd4 * 0.25f + 1.0f;
    car->fc |= 0x800;
    return 1;
}

struct Node_470050;
struct Car_46f730;
struct Car_47b890;
int FUN_450380(int i);
int FUN_44c940(int key);
int FUN_451350(int i);
Car_46c6e0 *FUN_4773f0();
Car_46c6e0 *FUN_477390();
float FUN_40efd0(const Vec3_ai *a, const Vec3_ai *b);
float FUN_479ba0(Key_43d4d0 *spot, Vec3_ai *pos, int sub, int lane);
char FUN_476280(int flag, Node_470050 *out, int which, unsigned short id);
int FUN_495880();
struct Node_46f7a0
{
    short x;
    short z;
    short y;
};

struct Route_46f7a0
{
    short magic;
    short pad;
    Node_46f7a0 nodes[(0x1030 - 4) / 6];
};
extern Route_46f7a0 g_804480_r[6];

struct Car_46f7a0
{
    char pad0[0x5c];
    int f5c;
    char pad60[4];
    unsigned short w64;
};

static inline bool same_46f7a0(const Node_46f7a0 &p, const Node_46f7a0 &q)
{
    return p.x == q.x && !((p.y ^ q.y) & 0x7fff) && p.z == q.z;
}

// Bit set of the route pairs (0..2 and 3..5) that share their node at the car's index.
// NONMATCHING: the EXE walks the routes with pointers and down-counters (0.31)
unsigned char FUN_46f7a0(Car_47b890 *car)
{
    Car_46f7a0 *c = (Car_46f7a0 *)car;
    unsigned short w = c->w64;
    unsigned char same = 0;
    if (c->f5c)
        return 0;
    for (int i = 0; i < 2; i++)
    {
        for (int j = i + 1; j < 3; j++)
        {
            if (!(same & (1 << (j + 3))) && same_46f7a0(g_804480_r[2 - i].nodes[w], g_804480_r[2 - j].nodes[w]))
                same |= 1 << (j + 3);
            if (!(same & (1 << (2 - j))) && same_46f7a0(g_804480_r[3 + i].nodes[w], g_804480_r[3 + j].nodes[w]))
                same |= 1 << (2 - j);
        }
    }
    return same;
}
KEEP_FUNCTION(FUN_46f7a0)
signed char FUN_479f50(Car_46c6e0 *car, int lane);
int FUN_4762e0(Car_46c6e0 *car);
void FUN_40f180(Vec3_ai *out, const Vec3_ai *a, float s, const Vec3_ai *b, float t);
unsigned char FUN_46f730(Car_46f730 *car, unsigned char gear);

// NONMATCHING: register allocation and block order differ (0.69)
void FUN_47ad30(Car_46c6e0 *car)
{
    Vec3_ai p1;
    Vec3_ai p2;
    Vec3_ai p3;
    Vec3_ai t;
    int n = FUN_44fdf0();
    signed char want = -1;
    int mode = FUN_450380(car->id);
    if (361.20001f > (float)(unsigned int)n)
        return;
    car->fb10 = 0.0f;
    car->fbe8 = 1.0f;
    car->bc33 = 0;
    car->fc &= 0xfeffb7ff;
    Key_43d4d0 k = car->spot;
    if (FUN_46fe70(&k, 0x1e) && car->spot.block == 0 && k.block == 1 && !(car->f8 & 2))
    {
        int m = FUN_451350(FUN_44c940(mode));
        if (m != 2)
            car->bc30 = m ? 4 : 1;
        else if (!car->bc36)
            car->bc30 = (n & 1) ? 1 : 4;
        else
        {
            Car_46c6e0 *o = FUN_4773f0();
            if (o)
            {
                if (!(o->f4 & 1))
                    car->bc30 = o->bc30;
            }
            else
            {
                o = FUN_477390();
                if (o && !(o->f4 & 1) && o != car)
                    car->bc30 = o->bc30;
            }
        }
        car->f8 |= 2;
        goto ends;
    }
    car->f8 &= ~0x24;
    if (car->spot.block == 1)
    {
        int m = FUN_451350(FUN_44c940(mode));
        car->f8 &= ~2;
        short line = car->spot.line;
        if ((line < 0x35 && !(((unsigned char *)&car->f4)[3] & 3)) || (line >= 0x35 && car->spot.kind == 100))
        {
            if (m)
            {
                car->f8 |= 4;
                if (line < 0x26)
                {
                    car->bc30 = 2;
                    goto ends;
                }
                car->bc30 = 4;
                goto speedup;
            }
            car->bc30 = 1;
        }
        else if ((line >= 0x35 && car->spot.kind == 0x65) || (line < 0x35 && (((unsigned char *)&car->f4)[3] & 3) == 1))
        {
            if (m == 1)
                car->bc30 = 4;
            else
            {
                car->f8 |= 4;
                if (line < 0x26)
                {
                    car->bc30 = 3;
                    goto ends;
                }
                car->bc30 = 1;
            speedup:
                car->fbe8 = 1.035f;
                if (car->spot.line <= 0x35)
                    car->f8 |= 0x20;
                goto ends;
            }
        }
    }
    car->f8 &= ~0x10;
    if (car->fc48)
    {
        FUN_40efa0(&t, car->fc48, &car->pos);
        if (FUN_40efd0(&t, &car->fc4c) > 0.0f)
        {
            float r = FUN_479ba0(&car->spot, car->fc48, car->bd20, (unsigned char)car->spot.lane);
            if (r != 3.4028235e+38f && 30.0f > FUN_449390(r))
            {
                car->fb04 = r;
                car->fb00 = 0.0f;
                car->f8 |= 0x10;
                goto done;
            }
        }
    }
    if (!(car->f8 & 0x22))
    {
        if (g_80fb0c && (g_80fb0c->flags & 1))
        {
            int ahead = (int)(car->speed * 10.0f + 5.0f);
            int type = FUN_44dc50(mode);
            int a1 = FUN_44f0f0(type, car->spot.line + ahead);
            int a2 = FUN_44f0f0(type, car->spot.line);
            if ((a2 | a1) && car->bc32 >= 3)
                car->bc42 = 1;
            else
                car->bc42 = 0;
            want = FUN_476280(car->spot.block, 0, car->bc42, car->spot.line + ahead);
            if (want >= 0)
            {
                car->bc30 = want;
                goto picked;
            }
        }
        float a = FUN_449390(car->fbb4);
        if (1000.0f > a)
        {
            if (0.0f > car->fbb4)
                car->bc30 = 0;
            else
                car->bc30 = 5;
        }
        else if (4000.0f > a)
        {
            if (0.0f > car->fbb4)
                car->bc30 = car->bc30 > 2;
            else
                car->bc30 = (car->bc30 >= 3) + 4;
        }
        else if (car->bc30 == 0)
            car->bc30 = 2;
        else if (car->bc30 == 5)
            car->bc30 = 3;
    }
picked:
    car->fc |= 0x8000000;
    if (g_80fb0c && (g_80fb0c->flags & 0x18))
    {
        int r = FUN_495880();
        if (r && g_80fb00[car->bc38].f98 > r)
            car->fc &= ~0x8000000;
    }
    car->bc33 = FUN_46f7a0((Car_47b890 *)car);
    signed char v = FUN_479f50(car, (unsigned char)car->bc30);
    if (v != car->bc30)
        car->bc30 = v;
    else
    {
        int r = 0;
        if (car->fc & 0x200000)
            r = FUN_474640(car, want);
        if (!r)
        {
            if ((car->fc & 0x20000) && (car->fc & 0x8000000))
                r = FUN_474200(car, want);
            if (!r && (car->fc & 0x200) && !(car->fc & 0x200000))
                r = FUN_474700(car);
        }
        if (want >= 0 && !r && FUN_4762e0(car))
        {
            int blk = car->spot.block;
            if (FUN_476280(blk, (Node_470050 *)&p1, car->bc42, car->spot.line + 1) >= 0)
            {
                FUN_409f90((const D3DXMATRIX *)FUN_44bed0(blk));
                if (FUN_476280(car->spot.block, (Node_470050 *)&p2, car->bc42, car->spot.line + 2) < 0)
                    FUN_40a7d0((D3DXVECTOR3 *)&p3, (const D3DXVECTOR3 *)&p1);
                else
                {
                    FUN_40a7d0((D3DXVECTOR3 *)&p1, (const D3DXVECTOR3 *)&p1);
                    FUN_40a7d0((D3DXVECTOR3 *)&p2, (const D3DXVECTOR3 *)&p2);
                    FUN_40f180(&p3, &p1, car->fbdc, &p2, 1.0f - car->fbdc);
                }
                FUN_40a010();
                float r2 = FUN_479ba0(&car->spot, &p3, car->bd20, (unsigned char)car->spot.lane);
                if (r2 != 3.4028235e+38f)
                    car->fb10 = r2;
            }
        }
    }
    if (car->spot.block == 1 && car->spot.kind >= 100)
    {
        int s = ((unsigned char *)&car->f4)[3] & 3;
        if (s == 1)
        {
            if (car->bc30 < 3)
                car->bc30 += 3;
        }
        else if (s == 0 && car->bc30 >= 3)
            car->bc30 -= 3;
    }
    if ((car->f8 & 8) && !(car->fc & 0x600))
    {
        if (0.0f > car->fbe4)
        {
            if (car->bc30 > car->bc32)
            {
                car->bc30 = car->bc32;
                car->fb10 = 0.0f;
            }
        }
        else if (car->bc30 < car->bc32)
        {
            car->bc30 = car->bc32;
            car->fb10 = 0.0f;
        }
    }
ends:
    if ((car->spot.block == 0 && car->spot.line < 5) || (car->spot.block == 1 && car->spot.line > 0xe6))
    {
        if (car->bc30 < 1)
        {
            car->bc30 = 1;
            car->fb04 = 0.0f;
            car->fb00 = 0.0f;
            car->f8 = (car->f8 & 0xffdfffff) | 0x100000;
        }
        else if (car->bc30 > 4)
        {
            car->bc30 = 4;
            car->fb04 = 0.0f;
            car->fb00 = 0.0f;
            car->f8 = (car->f8 & 0xffefffff) | 0x200000;
        }
        if (car->spot.block == 0 && car->spot.line < 8)
        {
            if (car->bc30 > 3)
            {
                car->bc30 = 3;
                car->f8 = (car->f8 & 0xffefffff) | 0x200000;
                car->fb04 = 0.0f;
                car->fb00 = 0.0f;
            }
            else if (car->bc30 < 2)
            {
                car->bc30 = 2;
                car->f8 = (car->f8 & 0xffdfffff) | 0x100000;
                car->fb04 = 0.0f;
                car->fb00 = 0.0f;
            }
        }
    }
    else if (car->spot.block == 1 && car->spot.line < 5)
    {
        if (car->bc30 == 2)
            car->bc30 = 1;
        else if (car->bc30 == 3)
            car->bc30 = 4;
        car->fb00 = 0.0f;
        car->f8 |= 0x80000;
    }
    else
        car->f8 &= 0xffc7ffff;
    car->bc30 = FUN_46f730((Car_46f730 *)car, (unsigned char)car->bc30);
    if (car->bc30 >= 0 && car->spot.lane != car->bc30)
    {
        signed char nl;
        if (car->spot.lane < car->bc30)
            nl = car->spot.lane + 1;
        else
            nl = car->spot.lane - 1;
        float r = FUN_479ba0(&car->spot, &car->pos, car->bd20, nl);
        if (r != 3.4028235e+38f)
        {
            car->fb08 = r;
            car->spot.lane = nl;
        }
    }
done:
    if (car->f8 & 2)
        car->f8 |= 0x10;
}

struct Pose_47bc00
{
    int block;
    int kind;
    short line;
    signed char lane;
    char padb;
    int course;
};

struct Span_47bc00
{
    Vec3_ai pos;
    char padc[8];
};

struct Vec3_46e250;
struct Node_474e70;
struct Gear_474f10;
struct Car_m3co;
struct Car_46e4b0;
struct Car_479830;
struct Car_479670;
extern short *g_780228[];
void FUN_474e70(Vec3_46e250 *out, Car_46c6e0 *car, float dist, Node_474e70 *n);
int FUN_474f10(Gear_474f10 *g, Car_46c6e0 *car);
short FUN_43d440(int i, int k);
int FUN_44bdd0();
void FUN_504e70(Car_m3co *car);
int FUN_46e4b0(Car_46e4b0 *car);
void FUN_46e740(Car_46c6e0 *car);
void FUN_479830(Car_479830 *c);
void FUN_479670(Car_479670 *car);
void FUN_4754f0(Car_46c6e0 *car);

// NONMATCHING: register allocation and block order differ (0.85)
int FUN_47b600(Car_47e780 *self, Pose_47bc00 *key, Span_47bc00 *b, Span_47bc00 *a)
{
    Car_46c6e0 *car = (Car_46c6e0 *)self;
    int back = 1;
    int step = 2;
    if ((car->f4 & 0x20) && g_80fb14 && !car->bb6c && !car->spot.block && (!g_80fb0c || !(g_80fb0c->flags & 0x10)) && (2.0f > car->f268 || car->f264 > -2.0f))
    {
        step = 1;
        back = 0;
    }
    *(Key_43d4d0 *)key = car->spot;
    if (!FUN_46fe70((Key_43d4d0 *)key, step))
        return 0;
    for (;;)
    {
        unsigned short idx = key->line - back + step;
        unsigned short mx = FUN_43d470(key->block);
        if (idx >= mx)
            idx = mx - 1;
        if (!FUN_470120(key->block, car->bd20, key->lane, idx, (Out_470120 *)b))
            return 0;
        FUN_409f90((const D3DXMATRIX *)FUN_44bed0(key->block));
        FUN_40a7d0((D3DXVECTOR3 *)b, (const D3DXVECTOR3 *)b);
        FUN_40a010();
        if (car->speed < FUN_40f140(&car->pos, &b->pos) || step >= 0x7fff)
            break;
        *(Key_43d4d0 *)key = car->spot;
        step++;
        if (!FUN_46fe70((Key_43d4d0 *)key, step))
            return 0;
    }
    car->faf4 = b->pos;
    FUN_474e70((Vec3_46e250 *)b, car, car->fb08, (Node_474e70 *)key);
    Pose_47bc00 k2 = *key;
    *a = *b;
    if (!(car->f2f0 & 2))
    {
        if (car->kind == 5 || car->kind == 6)
            step = FUN_474f10((Gear_474f10 *)&car->faf0, car);
        if (FUN_46fe70((Key_43d4d0 *)&k2, step))
        {
            unsigned short idx = k2.line + step - 1;
            unsigned short mx = FUN_43d470(k2.block);
            if (idx >= mx)
                idx = mx - 1;
            if (FUN_470120(k2.block, car->bd20, k2.lane, idx, (Out_470120 *)a))
            {
                FUN_409f90((const D3DXMATRIX *)FUN_44bed0(k2.block));
                FUN_40a7d0((D3DXVECTOR3 *)a, (const D3DXVECTOR3 *)a);
                FUN_40a010();
                FUN_474e70((Vec3_46e250 *)a, car, car->fb08, (Node_474e70 *)&k2);
            }
        }
    }
    return 1;
}

void FUN_47ba30(Car_47e780 *self, Pose_47bc00 *pose)
{
    Car_46c6e0 *car = (Car_46c6e0 *)self;
    Vec3_ai v = car->pos;
    int i1 = car->f230;
    int i2 = car->f248;
    int block = FUN_43eb60(0x100, &v, &i1, 0, &i2);
    if (i2 != 1)
    {
        car->pos = v;
        car->f230 = i1;
        car->f248 = i2;
        car->spot.block = block;
        if (i2 & 0xf00002)
            car->f1c0 = i1;
    }
    if ((car->f4 & 0x20) && g_80fb14)
        car->w25c = FUN_43d440(car->spot.block, car->f230);
    short line;
    if (car->f230 == -1)
        line = 0;
    else
        line = g_780228[car->spot.block][car->f230];
    car->spot.line = line;
    if (car->spot.block == pose->block)
        car->spot.lane = pose->lane;
    int kind;
    signed char lane = car->spot.lane;
    if (!car->spot.block)
        kind = 0;
    else if (lane < 3)
        kind = 100;
    else if (lane < 6)
        kind = 0x65;
    else
        kind = (lane >= 9) + 0x66;
    car->spot.kind = kind;
    if (car->block2 && !car->spot.block && car->f190 == car->spot.course)
        car->spot.course = FUN_44bdd0();
    if (car->f190 > car->spot.course)
        car->spot.course = car->f190;
    car->f4 &= ~0x20000;
    FUN_504e70((Car_m3co *)car);
    if (car->spot.block || (!(car->f300 >= -100.0f) && car->f320 != 0 && car->f320 != 1) || !FUN_46e4b0((Car_46e4b0 *)car))
        FUN_46e740(car);
    if ((car->f4 & 0x20) && g_80fb14)
        FUN_479830((Car_479830 *)car);
    FUN_479670((Car_479670 *)car);
    FUN_4754f0(car);
}

struct Vec3_449800;
struct Vec3_40f480;
struct Vec3_46e380;
void FUN_449800(Vec3_ai *out, const Vec3_ai *v);
int __stdcall FUN_4493b0(float x);
void FUN_40a3e0(float angle);
void FUN_40a820(D3DXVECTOR3 *out, const D3DXVECTOR3 *v);
void FUN_40ef10(Vec3_ai *a, const Vec3_ai *b);
float FUN_46e380(const Vec3_ai *a, const Vec3_ai *b);
float FUN_449330(float y, float x);
float FUN_449470(float a);
void FUN_40f050(Vec3_ai *out, const Vec3_ai *v, float s);
float FUN_40f0e0(const Vec3_ai *v);

int __stdcall FUN_4493b0_o(float x);
// NONMATCHING: the EXE passes the car in ebx; its caller 47bc00 (Matching 4) still declares this without the car
void FUN_475040(Car_47e780 *self, Span_47bc00 *b, Span_47bc00 *a)
{
    Car_46c6e0 *car = (Car_46c6e0 *)self;
    Vec3_ai v;
    Vec3_ai ang;
    Vec3_ai ov;
    float k;
    FUN_40efa0(&v, &car->pos, &b->pos);
    FUN_449800(&ang, &v);
    car->w160 = (short)FUN_4493b0_o(ang.y * 10430.378f);
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = -1.0f;
    FUN_409f30();
    FUN_40a410(ang.y);
    FUN_40a3e0(ang.x);
    FUN_40a820((D3DXVECTOR3 *)&v, (const D3DXVECTOR3 *)&v);
    FUN_40a010();
    FUN_40f050(&v, &v, car->speed);
    if ((car->spot.line < 10 && FUN_44c940(car->spot.course)) || car->spot.line >= FUN_43d470(car->spot.block) - 5)
    {
        ov = car->vel;
        float off = FUN_473620(car) - car->fb08;
        if (car->fb14 == 0 && car->f268 > 0.0f && 0.0f > car->f264)
        {
            car->fb08 = off * 0.02f + car->fb08;
            if (car->fb08 > 4.0f)
                car->fb08 = 4.0f;
            else if (-4.0f > car->fb08)
                car->fb08 = -4.0f;
        }
        float a2 = fabs(off);
        if (a2 > 4.0f)
            a2 = 4.0f;
        float r = FUN_46e380(&v, &ov);
        if (0.0f > r)
            r = 0.0f;
        float s = sqrt(r);
        k = (1.0f - s) * a2 * car->speed * 0.039999999f + s * 0.02f;
        if (k > 1.0f)
            k = 1.0f;
        FUN_40f050(&v, &v, k);
        FUN_40f050(&ov, &ov, 1.0f - k);
        FUN_40ef10(&v, &ov);
        float len = FUN_40f0e0(&v);
        if (len > 1.1920929e-07f)
            FUN_40f050(&v, &v, car->speed / len);
        FUN_449800(&ang, &v);
        if (ang.y > 0.0f)
            ang.y -= 3.1415927f;
        else
            ang.y += 3.1415927f;
        car->w160 = (short)FUN_4493b0_o(ang.y * 10430.378f);
        FUN_40efa0(&b->pos, &car->pos, &v);
    }
    else
        k = 1.0f;
    FUN_40ef10(&car->pos, &v);
    car->vel = v;
    car->rotX = (short)FUN_4493b0_o(ang.x * 10430.378f);
    car->rotZ = (short)FUN_4493b0_o(ang.z * 10430.378f);
    float r = 0.0f;
    if (FUN_449390(car->speed) > 1.1920929e-07f)
    {
        Vec3_ai d;
        FUN_40efa0(&d, &b->pos, &a->pos);
        float h;
        if (d.z * d.z + d.x * d.x > 1.1920929e-07f)
            h = FUN_449330(d.x, d.z);
        else
            h = ang.y;
        r = FUN_449470(h - FUN_4493a0(car->rotY) * 9.58738e-05f) * k;
        float f = FUN_40f140(&car->pos, &b->pos) / car->speed;
        if (f > 1.0f)
            r /= f;
        if (r > 0.069813170f)
            r = 0.069813170f;
        else if (-0.069813170f > r)
            r = -0.069813170f;
    }
    car->rotY += (short)FUN_4493b0_o(r * 0.80000001f * 10430.378f);
    car->w162 = car->w160 - car->rotY;
}
KEEP_FUNCTION(FUN_475040)

struct Vec3;
struct Box_470570
{
    Vec3_ai max;
    Vec3_ai min;
    float f18;
};
struct Vec3_520bd0;
int FUN_450680();
void FUN_440bd0(int i, int v);
void FUN_40a170(const D3DXMATRIX *m);
void FUN_40a240();
void FUN_40a440(float angle);
void FUN_40a310(const Vec3 *v);
void FUN_483e90(Vec3_520bd0 *out);

void FUN_40a240_o();
int FUN_450680_o();
// NONMATCHING: register allocation and block order differ (0.83)
void FUN_470570(Car_47e780 *self)
{
    Car_46c6e0 *car = (Car_46c6e0 *)self;
    if (car->f320 == 3)
        return;
    int id = car->id;
    if ((FUN_450680_o() & 1) != id % 2)
        return;
    car->f4 &= ~4;
    FUN_440bd0(id, 0x40);
    for (int i = 0; i < car->b335; i++)
    {
        Box_470570 box = *(Box_470570 *)((char *)car + 0x338 + i * 0x1ec);
        Vec3_ai p;
        if (car->fd24 > 1.1920929e-07f)
        {
            box.max.z += car->fd24;
            box.min.z += car->fd24;
        }
        FUN_409f30();
        if (i == 1)
        {
            FUN_40a170((const D3DXMATRIX *)car->fc90);
            FUN_40a240_o();
        }
        FUN_40a410(0.0f - car->f2e8);
        FUN_40a440(-(FUN_4493a0(car->rotZ) * 9.58738e-05f));
        FUN_40a3e0(-(FUN_4493a0(car->rotX) * 9.58738e-05f));
        FUN_40a410(-(FUN_4493a0(car->wc2c + car->rotY) * 9.58738e-05f));
        FUN_40a310((const Vec3 *)&car->pos);
        FUN_483e90((Vec3_520bd0 *)&p);
        FUN_40a7d0((D3DXVECTOR3 *)&p, (const D3DXVECTOR3 *)&p);
        FUN_40a010();
        if (p.y > box.max.y || box.min.y > p.y || p.x > box.max.x || box.min.x > p.x || p.z > box.max.z || box.min.z > p.z)
            continue;
        car->f4 |= 4;
        FUN_440bd0(car->id, 0x100);
        return;
    }
}

// NONMATCHING: register allocation and block order differ (0.96)
void FUN_470760(Car_47e780 *self)
{
    Car_46c6e0 *car = (Car_46c6e0 *)self;
    float d = FUN_4493a0(car->rotY) * 9.58738e-05f;
    d = FUN_449470(d - FUN_4493a0(car->w17e) * 9.58738e-05f);
    if (car->kind == 5 || car->kind == 6)
    {
        if (car->speed >= 0.92284977f && FUN_449390(FUN_4493a0(car->w162) * 0.0054931641f) >= 10.0f)
            d *= -50.0f;
        else
            d *= 30.0f;
        if (d > 0.52359879f)
            d = 0.52359879f;
        else if (-0.52359879f > d)
            d = -0.52359879f;
    }
    else
    {
        d *= 15.0f;
        if (d > 0.2617994f)
            d = 0.2617994f;
        else if (-0.2617994f > d)
            d = -0.2617994f;
    }
    d = FUN_449470(d - FUN_4493a0(car->w32) * 9.58738e-05f) * 0.5f;
    if (d > 0.034906585f)
        d = 0.034906585f;
    else if (-0.034906585f > d)
        d = -0.034906585f;
    float f = FUN_449470(FUN_4493a0(car->w32) * 9.58738e-05f + d);
    car->w32 = (short)FUN_4493b0(f * 10430.378f);
    float g = f * -6.0f;
    if (-3.1415927f > g)
        g = -3.1415927f;
    else if (!(3.1415927f > g))
        g = 3.1415927f;
    car->w202 = (short)FUN_4493b0(g * 10430.378f);
}

struct Model_4866c0
{
    int ***inner;
    unsigned int rate;
    float scale;
};

struct Car_45abc0;
struct Car_49f860;
struct Car_470360;
struct Car_4a25f0;
struct Car6_m3gs;
struct Car9_m3gs;
struct Car8_m3gs;
struct Car_4a2ee0;
Model_4866c0 *FUN_4866c0(int i);
void FUN_4755c0(Car_46c6e0 *car);
int FUN_45abc0(Car_45abc0 *c);
void FUN_49f860(Car_49f860 *c);
void FUN_470360(Car_470360 *car);
void FUN_4a25f0(Car_4a25f0 *c);
void FUN_4a2400(Car6_m3gs *c);
void FUN_4a2650(Car9_m3gs *c);
void FUN_4a2910(Car8_m3gs *c);
void FUN_4a2ee0(Car_4a2ee0 *c);

int __stdcall FUN_4493b0_o(float x);
// NONMATCHING: register allocation and block order differ (0.66)
void FUN_4758c0(Car_46c6e0 *car)
{
    Model_4866c0 *m = FUN_4866c0(car->b11);
    FUN_4755c0(car);
    int i;
    for (i = 29; i > 0; i--)
    {
        car->histX[i] = car->histX[i - 1];
        car->histY[i] = car->histY[i - 1];
        car->histZ[i] = car->histZ[i - 1];
    }
    car->histX[0] = car->vel.x;
    car->histY[0] = car->vel.y;
    car->histZ[0] = car->vel.z;
    if (!FUN_45abc0((Car_45abc0 *)car))
    {
        car->pos.x += car->vel.x;
        car->pos.y += car->vel.y;
        car->pos.z += car->vel.z;
    }
    Vec3_ai v = car->vel;
    float len = FUN_40f0e0(&v);
    car->speed = len;
    if (0.92284977f > len && len > 1.1920929e-07f)
    {
        FUN_40f050(&v, &v, 0.92284977f / len);
        car->vel = v;
        car->speed = 0.92284977f;
    }
    car->speedUnits = (unsigned int)(car->speed * 216.72f);
    float sx = 0.0f;
    float sy = 0.0f;
    float sz = 0.0f;
    for (i = 0; i < 30; i++)
    {
        sx += car->histX[i];
        sy += car->histY[i];
        sz += car->histZ[i];
    }
    car->vel.x = sx * 0.033333335f;
    car->vel.y = sy * 0.033333335f;
    car->vel.z = sz * 0.033333335f;
    FUN_49f860((Car_49f860 *)car);
    car->vel = v;
    unsigned int c = car->fc5c;
    car->fc5c = (((c >> 1 | c) >> 7 ^ c) & 4) ^ c;
    if (car->fc5c & 4)
        car->wb50++;
    else
        car->wb50 = 0;
    car->f48 = (unsigned int)((float)car->speedUnits / g_5b3e08[car->kind].a[0] * (float)m->rate);
    if (car->f48 < 0x5dc)
        car->f48 = 0x5dc;
    if (car->f48 > 0x2710)
        car->f48 = 0x2710;
    if ((car->f4 & 0x20) && !(car->fc5c & 0x1000))
        car->f34 = 0x80;
    else
        car->f34 = 0x100;
    if (car->bd22 > 0)
        car->bd22--;
    if (car->bd23 > 0)
        car->bd23--;
    car->w40 += (short)FUN_4493b0_o(car->speed / m->scale * 10430.378f);
    car->w44 += (short)FUN_4493b0_o(car->speed / m->scale * 10430.378f);
    FUN_4a25f0((Car_4a25f0 *)car);
    if ((*FUN_4866c0(car->b11)->inner)[1])
        FUN_470360((Car_470360 *)car);
    car->f4 &= ~0x20000;
    FUN_504e70((Car_m3co *)car);
    if (car->spot.block || (!(car->f300 >= -100.0f) && car->f320 != 0 && car->f320 != 1) || !FUN_46e4b0((Car_46e4b0 *)car))
        FUN_46e740(car);
    FUN_470570((Car_47e780 *)car);
    FUN_470760((Car_47e780 *)car);
    FUN_4a2400((Car6_m3gs *)car);
    FUN_4a2650((Car9_m3gs *)car);
    FUN_4a2910((Car8_m3gs *)car);
    FUN_4a2ee0((Car_4a2ee0 *)car);
    if (car->wb62 > 0)
        car->wb62--;
    if (car->wb64 > 0 || car->bb6c)
        car->wb64--;
}
KEEP_FUNCTION(FUN_4758c0)

struct Course_44c8d0
{
    char pad0[0xc];
    unsigned int flags;
    char pad10[0x54];
    int blocks[4];
};

struct Script_4ef880
{
    int course;
    int block;
    short line;
    signed char lane;
    char padb;
    int model;
    unsigned char color;
    char used;
    char pad12[2];
};

extern signed char g_800d28;
Course_44c8d0 *FUN_44c8d0(int key);
Script_4ef880 *FUN_4ef880(int i);
void FUN_4401d0(int i);

// NONMATCHING: register allocation and block order differ (0.62)
char FUN_478b90(Car_477f60 *self)
{
    Car_46c6e0 *car = (Car_46c6e0 *)self;
    char lo;
    char hi;
    char force = 0;
    if (g_7f9460.FUN_55a930() && g_800ab0)
        return 0;
    if (FUN_4b00d0() && FUN_4b00e0())
        return 0;
    if (g_7f9460.FUN_55a930() || g_80fb14)
    {
        Course_44c8d0 *c = FUN_44c8d0(car->spot.course);
        if (c->blocks[car->spot.block])
            return 0;
        if (c->flags & 0x100)
            return 0;
        if (c->flags & 0x200)
            force = 1;
    }
    int type = FUN_44dc50(car->spot.course);
    Script_4ef880 *e = FUN_4ef880(type);
    while (e->course < 0x42)
    {
        if ((force || e->course == type) && e->block == car->spot.block && e->line == car->spot.line && !e->used)
            break;
        e++;
    }
    if (e->course == 0x42)
        return 0;
    int model = e->model;
    unsigned char color = e->color;
    int k;
    if (model >= 0 && model < 0x1e)
    {
        if (g_7f9460.FUN_55a930() || g_80fb14)
        {
            model = 0x21;
            k = 0x59;
        }
        else
        {
            if ((g_780258 == 3 || g_780258 == 4) && FUN_456d60() > 1)
                return 0;
            if (g_780258 == 2)
                return 0;
            if (g_800d28 >= 2)
                return 0;
            k = 0x55;
        }
    }
    else
    {
        if (g_780258 == 2 && (model == 0x27 || model == 0x28 || model == 0x29 || model == 0x2a || model == 0x2b))
            return 0;
        k = 0x59;
    }
    int id = FUN_46ef40();
    if (id == 0x19a)
        return 0;
    Key_43d4d0 spot = car->spot;
    short step = 0x32;
    if (spot.block && car->spot.line >= 0x78 && car->spot.line <= FUN_43d470(spot.block) - 0xf)
        step = 0x23;
    if (!FUN_46fe70(&spot, step))
        return 0;
    FUN_46d0c0(car, &lo, &hi);
    if (e->lane < lo)
        spot.lane = lo;
    else
    {
        spot.lane = hi;
        if (e->lane <= hi)
            spot.lane = e->lane;
    }
    Vec3_ai pos;
    Vec3_ai dir;
    float w;
    if (!FUN_470240(&spot, 0, &pos, &dir, &w))
        return 0;
    Vec3_ai at = pos;
    int hit;
    FUN_43eb60(0x100, &at, 0, 0, &hit);
    if (hit == 1)
        return 0;
    FUN_440110(id, k);
    Car_46c6e0 *nc = g_799b38[id].car;
    if (0.46142489f > car->speed)
        w = 0.0f;
    FUN_46e830(nc, id, model, color, pos, dir, w, &spot, 0, car->w260 + step, 1);
    nc->speed = FUN_4f0030(&nc->spot, 0)->wc * 0.0046142489f;
    nc->speedUnits = (unsigned int)(nc->speed * 216.72f);
    Vec3_ai vel;
    FUN_46d060(&dir.x, nc->speed, &vel);
    nc->vel = vel;
    if (spot.block == 0)
        g_803718[spot.lane]++;
    if (++g_800d9c >= 5)
        g_800d9c = 0;
    g_804450[model]++;
    g_800d50 = car->spot.line;
    if (FUN_456d60() > 1)
    {
        nc->fc5c |= 0x4000;
        FUN_4401d0(id);
    }
    e->used = 1;
    return 1;
}

struct Lamp_476ca0
{
    float tune[8];
    float f20;
    char pad24[0x38 - 0x24];
    float f38;
    unsigned int dist;
    float pos;
    float rate;
    char pad48[4];
    int owner;
    int ahead;
    char pad54[0x60 - 0x54];
    int f60;
    char pad64[0x6c - 0x64];
    int off;
    signed char team;
    char pad71;
    signed char model;
    unsigned char color;
    unsigned char level;
    char pad75;
    signed char f76;
    unsigned char f77;
};

struct Car_47c8a0;
struct Ai_4764d0;
struct TrafficA;
struct TrafficB;
struct Car_m3bf;
struct Car_487570;
struct Setup_47bc90
{
    char pad0[0x26];
    short top;
};

extern int g_78026c;
extern int g_800d98;
extern int g_80a5a0;
extern short g_804388;
short FUN_49b2d0();
int FUN_476350();
int FUN_44be00();
int FUN_44be10();
void FUN_451140(int i, int v);
void FUN_440180(int i, int k);
int FUN_46c870(signed char key);
void FUN_5051d0(Car_m3bf *c, char gear);
void FUN_487570(Car_487570 *car);
void FUN_470930(Car_46c6e0 *car);
void FUN_46c6e0(Car_46c6e0 *car);
int FUN_476300();
int FUN_476320();
int FUN_4a20f0(unsigned short x);
int FUN_4a2120();
void FUN_476480(TrafficB *b, TrafficA *a, float x);
void FUN_4764d0(Ai_4764d0 *ai, Car_46c6e0 *car, float x);

__forceinline Car_46c6e0 *Spawn_47bc90(Lamp_476ca0 *o, int id, Vec3_ai *pos, Vec3_ai *dir, float w, Key_43d4d0 *spot, int lane)
{
    o->owner = id;
    Car_46c6e0 *nc = g_799b38[id].car;
    FUN_440180(id, 0x55);
    FUN_46e830(nc, id, o->model, o->color, *pos, *dir, w, spot, 0, lane, 0);
    nc->fb78 = o->tune[0];
    nc->fb88 = o->tune[1];
    nc->fb7c = o->tune[2];
    nc->fb80 = o->tune[3];
    nc->fb84 = o->tune[4];
    nc->fb8c = o->tune[5];
    nc->fb90 = o->tune[6];
    nc->fb94 = o->tune[7];
    nc->bc38 = o->team;
    nc->fbd0 = o->f20;
    nc->bc36 = o->level;
    nc->bc37 = o->level;
    nc->fbcc = o->f38;
    return nc;
}

inline void Finish_47bc90(Car_46c6e0 *nc)
{
    nc->f4 |= 0xa0;
    nc->f8 &= ~5;
    FUN_5051d0((Car_m3bf *)nc, (char)FUN_46c870(nc->b11));
    FUN_487570((Car_487570 *)nc);
    FUN_470930(nc);
    FUN_46c6e0(nc);
    if (FUN_476300())
        nc->fc |= 0x20000;
    else
        nc->fc &= ~0x20000;
    if (FUN_476320())
        nc->f8 |= 0x80000000;
    else
        nc->f8 &= 0x7fffffff;
    unsigned int c = nc->fc & 0xfdebffff;
    nc->fc = ((c >> 4 ^ c) & 0x200000) ^ c;
}

// NONMATCHING: register allocation and block order differ (0.43)
void FUN_47bc90(Lamp_476ca0 *o, Car_47c8a0 *self, float scale, float fade)
{
    Car_46c6e0 *car = (Car_46c6e0 *)self;
    if (g_78026c == 0x10 && FUN_49b2d0() < 0x3c)
    {
        o->pos = o->rate * scale * fade + o->pos;
        o->dist = (unsigned short)(int)o->pos;
    }
    else
    {
        g_800d98 = 0;
        g_80a5a0 = 0;
    }
    if (!car || o->off)
        return;
    int base = car->w260;
    int d0 = o->dist;
    int diff;
    if (g_804388 > 0)
    {
        int m = g_804388;
        base = d0 / m * m + base % m;
        diff = d0 - base;
        if (diff > 0)
        {
            if (diff > m >> 1)
            {
                diff -= m;
                base = d0 - diff;
                o->ahead = 0;
            }
            else
                o->ahead = 1;
        }
        else if (diff < -(m >> 1))
        {
            diff += m;
            base = d0 - diff;
            o->ahead = 1;
        }
        else
            o->ahead = 0;
    }
    else
        diff = d0 - base;
    Key_43d4d0 spot;
    Vec3_ai pos;
    Vec3_ai dir;
    Vec3_ai at;
    Vec3_ai vel;
    float w;
    int hit;
    int step;
    char a;
    char b;
    if (diff > 0)
    {
        if (!o->ahead)
        {
            FUN_476480((TrafficB *)car, (TrafficA *)o, (float)base);
            return;
        }
        if (diff >= 0x3c)
            return;
        int id = FUN_476350();
        if (g_800d98 || id == 0x19a)
        {
            FUN_476480((TrafficB *)car, (TrafficA *)o, (float)base);
            return;
        }
        int report = 0;
        spot = car->spot;
        step = 0;
        short line = (short)(diff + spot.line);
        unsigned short mx = FUN_43d470(spot.block);
        if (line > mx)
        {
            int c = FUN_44bdd0();
            b = (char)FUN_44be00();
            a = (char)FUN_44c940(c);
            if (spot.block == 1)
            {
                spot.block = 0;
                if (a <= b && g_804388 <= 0)
                    goto fail;
                line += -1 - mx;
                unsigned short m0 = FUN_43d470(0);
                if (!m0 || line > m0)
                    goto fail;
                spot.line = line;
                spot.course = c;
            }
            else
            {
                spot.block = 1;
                if (a != b)
                    goto fail;
                line += -1 - mx;
                unsigned short m1 = FUN_43d470(1);
                if (!m1 || line > m1)
                    goto fail;
                spot.line = line;
                spot.course = c;
                int t = FUN_451350(b);
                signed char lane;
                if (t == 1)
                    lane = 4;
                else if (t == 0)
                {
                    spot.lane = 1;
                    g_800d38 = 1;
                    goto placed;
                }
                else
                {
                    lane = g_800d38;
                    if (lane > 5)
                        lane -= 6;
                    report = 1;
                }
                spot.lane = lane;
                g_800d38 = lane;
            }
        }
    placed:
        if (!FUN_46fe70(&spot, step))
            goto fail;
        if (!FUN_478640(&spot, car, FUN_4efb90(&car->spot), 0))
            goto fail;
        if (g_78026c == 0x10)
        {
            if (spot.lane > 5)
                goto fail;
        }
        else
        {
            g_800d38 = (o->f77 & 1) + 2;
            spot.lane = g_800d38;
        }
        if (!FUN_470240(&spot, 0, &pos, &dir, &w))
            goto fail;
        at = pos;
        FUN_43eb60(0x100, &at, 0, 0, &hit);
        if (hit == 1)
            goto fail;
        Car_46c6e0 *nc = Spawn_47bc90(o, id, &pos, &dir, w, &spot, base);
        nc->fc &= ~0x10;
        g_800d98 = FUN_4b00d0() ? 0 : 0x5a;
        nc->speed = ((Setup_47bc90 *)FUN_4f0030(&nc->spot, 0))->top * 0.0046142489f * nc->fbc0 * nc->fb78;
        if (car->speed > 1.0f && nc->speed > car->speed)
            nc->speed = car->speed * 0.75f;
        nc->speedUnits = (unsigned int)(nc->speed * 216.72f);
        if (o->f60)
        {
            nc->bc35 = o->f76;
            nc->fc |= 0x100;
        }
        else
        {
            nc->bc35 = -1;
            nc->fc &= ~0x100;
        }
        FUN_46d060(&dir.x, nc->speed, &vel);
        nc->vel = vel;
        nc->w25e = (short)(d0 - *(int *)&spot.line);
        Finish_47bc90(nc);
        if (report)
        {
            signed char lane = nc->spot.lane;
            if (lane < 3)
                FUN_451140(a, 0);
            else if (lane < 6)
                FUN_451140(a, 1);
            else if (lane < 9)
                FUN_451140(a, 0);
            else
                FUN_451140(a, 1);
        }
        return;
    fail:
        FUN_476480((TrafficB *)car, (TrafficA *)o, (float)base);
        return;
    }
    if (o->ahead)
    {
        FUN_4764d0((Ai_4764d0 *)o, car, (float)base);
        return;
    }
    if (diff < -10)
        return;
    int id = FUN_476350();
    if (g_80a5a0 || id == 0x19a)
    {
        if (g_804388 > 0)
        {
            float v = (float)d0 - (float)diff - 10.0f - 1.0f - (float)(o->level - car->bc36) * 0.0f;
            if (v > 0.0f && o->pos > v)
            {
                o->pos = v;
                o->dist = (unsigned short)(int)v;
            }
            return;
        }
        FUN_4764d0((Ai_4764d0 *)o, car, (float)base);
        return;
    }
    spot = car->spot;
    short line = (short)(spot.line + diff);
    if (line < 0)
    {
        int c = FUN_44bdd0();
        a = (char)FUN_44c940(c);
        b = (char)FUN_44be00();
        if (spot.block == 1)
        {
            spot.block = 0;
            if (a != b)
                goto fail2;
            unsigned short m0 = FUN_43d470(0);
            if (!m0 || m0 + 1 < -line)
                goto fail2;
            spot.line = m0 + 1 + line;
            spot.course = c;
        }
        else
        {
            spot.block = 1;
            if (a <= b && g_804388 <= 0)
                goto fail2;
            unsigned short m1 = FUN_43d470(1);
            if (!m1 || m1 + 1 < -line)
                goto fail2;
            spot.line = m1 + 1 + line;
            spot.course = FUN_44be10();
            g_800d38 = FUN_451350(b) == 1 ? 4 : 1;
            spot.lane = g_800d38;
        }
        step = 0;
    }
    else
        step = diff;
    if (!FUN_46fe70(&spot, step))
        goto fail2;
    if (!FUN_478640(&spot, car, FUN_4efb90(&car->spot), 0))
        goto fail3;
    if (spot.block == 1)
    {
        if (spot.kind == 100)
            spot.lane &= 3;
        else if (spot.kind == 0x65)
            spot.lane = (spot.lane & 3) + 3;
    }
    if (spot.lane >= 6)
        spot.lane -= 6;
    if (!FUN_470240(&spot, 0, &pos, &dir, &w))
        goto fail3;
    at = pos;
    FUN_43eb60(0x100, &at, 0, 0, &hit);
    if (hit == 1)
        goto fail3;
    {
        Car_46c6e0 *nc = Spawn_47bc90(o, id, &pos, &dir, w, &spot, base + diff);
        g_80a5a0 = 0x5a;
        nc->speed = ((Setup_47bc90 *)FUN_4f0030(&nc->spot, 0))->top * 0.0046142489f * nc->fbc0 * nc->fb78;
        nc->speedUnits = (unsigned int)(nc->speed * 216.72f);
        if (o->f60)
        {
            nc->bc35 = o->f76;
            nc->fc |= 0x100;
        }
        else
        {
            nc->bc35 = -1;
            nc->fc &= ~0x100;
        }
        FUN_46d060(&dir.x, nc->speed, &vel);
        nc->vel = vel;
        int n = FUN_4a20f0((unsigned short)o->dist);
        if (n < 0)
        {
            if (!(g_804388 > 0))
                n = FUN_4a2120();
            else
                n = d0 - *(int *)&spot.line;
        }
        nc->w25e = (short)n;
        Finish_47bc90(nc);
    }
    return;
fail3:
    FUN_4764d0((Ai_4764d0 *)o, car, (float)base);
    return;
fail2:
    FUN_4764d0((Ai_4764d0 *)o, car, (float)base);
}
