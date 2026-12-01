// Car model node names and race timer display.
#include "matching.h"
#include <string.h>
#include <stdio.h>

struct Node_4b6510
{
    unsigned int flags;
    int f4;
    int id;
    const char *name;
    char pad10[0x24];
    int f34;
    int f38;
    int count;
    Node_4b6510 *children;
};

struct Ctx_4b6510
{
    char pad0[0x80];
    int nodes;
};

int FUN_448cd0(int);

void FUN_4b5ff0(Node_4b6510 *n)
{
    if (!strstr(n->name, "CAR"))
        return;
    if (strstr(n->name, "_BODY"))
        n->id = 0xbd0000;
    else if (strstr(n->name, "_DOOR_L"))
        n->id = 0xbd0001;
    else if (strstr(n->name, "_DOOR_R"))
        n->id = 0xbd0002;
    else if (strstr(n->name, "_BRLP_OFF1"))
        n->id = 0xbd0003;
    else if (strstr(n->name, "_BRLP_OFF2"))
        n->id = 0xbd0004;
    else if (strstr(n->name, "_BRLP_ON"))
        n->id = 0xbd0005;
    else if (strstr(n->name, "_LIHT_ON"))
        n->id = 0xbd0006;
    else if (strstr(n->name, "_RTRA"))
        n->id = 0xbd001a;
    else if (strstr(n->name, "_BRCL_FL"))
        n->id = 0xbd0007;
    else if (strstr(n->name, "_TIRE_FL"))
        n->id = 0xbd0008;
    else if (strstr(n->name, "_BRDC_OFF_FL"))
        n->id = 0xbd0009;
    else if (strstr(n->name, "_BRDC_ON_FL"))
        n->id = 0xbd000a;
    else if (strstr(n->name, "_BRCL_FR"))
        n->id = 0xbd000b;
    else if (strstr(n->name, "_TIRE_FR"))
        n->id = 0xbd000c;
    else if (strstr(n->name, "_BRDC_OFF_FR"))
        n->id = 0xbd000d;
    else if (strstr(n->name, "_BRDC_ON_FR"))
        n->id = 0xbd000e;
    else if (strstr(n->name, "_BRCL_RL"))
        n->id = 0xbd000f;
    else if (strstr(n->name, "_TIRE_RL"))
        n->id = 0xbd0010;
    else if (strstr(n->name, "_BRDC_OFF_RL"))
        n->id = 0xbd0011;
    else if (strstr(n->name, "_BRDC_ON_RL"))
        n->id = 0xbd0012;
    else if (strstr(n->name, "_BRCL_RR"))
        n->id = 0xbd0013;
    else if (strstr(n->name, "_TIRE_RR"))
        n->id = 0xbd0014;
    else if (strstr(n->name, "_BRDC_OFF_RR"))
        n->id = 0xbd0015;
    else if (strstr(n->name, "_BRDC_ON_RR"))
        n->id = 0xbd0016;
    else if (strstr(n->name, "_SHFT"))
        n->id = 0xbd0017;
    else if (strstr(n->name, "_STRG"))
        n->id = 0xbd0018;
    else if (strstr(n->name, "_WING_U"))
        n->id = 0xbd0019;
}

void FUN_4b6320(Node_4b6510 *n)
{
    if (!strstr(n->name, "EYE"))
        return;
    if (strstr(n->name, "_MAL_L"))
        n->id = 0xbd001c;
    else if (strstr(n->name, "_MAL_R"))
        n->id = 0xbd001d;
    else if (strstr(n->name, "_FAL_L"))
        n->id = 0xbd001e;
    else if (strstr(n->name, "_FAL_R"))
        n->id = 0xbd001f;
    else if (strstr(n->name, "_GAL_L"))
        n->id = 0xbd001e;
    else if (strstr(n->name, "_GAL_R"))
        n->id = 0xbd001f;
}

void FUN_4b6510(Ctx_4b6510 *c, Node_4b6510 *n)
{
    int i;
    if (n->f34 != -1)
        c->nodes++;
    if (n->name)
    {
        n->id = FUN_448cd0((int)n->name);
        FUN_4b5ff0(n);
        FUN_4b6320(n);
        if (strstr(n->name, "KEM"))
            n->id = 0xbd0020;
    }
    for (i = 0; i < n->count; i++)
        FUN_4b6510(c, &n->children[i]);
    n->flags |= 0x100;
    if (!(n->flags & 0x200))
        n->flags |= 0x200;
}
KEEP_FUNCTION(FUN_4b6510)

extern int g_844630;
extern int g_844634;
extern int g_844638;
extern int g_84463c;
extern int g_844640;
extern int g_844644;
extern int g_844648;
extern int g_84464c;
extern int g_844650;
extern int g_844654;
extern int g_844658;
extern int g_84465c;
extern int g_844660;
extern int g_844664;
extern int g_844668;
extern int g_84466c;
extern int g_844670;
extern int g_844674;
extern int g_844678;
extern int g_84467c;
extern int g_844680;
extern int g_844684;
extern int g_844688;
extern int g_84468c;
extern int g_844690;
extern int g_844694;
extern int g_844698;
extern int g_84469c;
extern int g_8446a0;
extern int g_8446a4;
extern int g_8446a8;
extern int g_8446ac;

void FUN_4b8e40()
{
    g_844630 = -1;
    g_844634 = -1;
    g_844638 = -1;
    g_84463c = -1;
    g_844640 = -1;
    g_844644 = -1;
    g_844648 = -1;
    g_84464c = -1;
    g_844650 = -1;
    g_844654 = -1;
    g_844658 = -1;
    g_84465c = -1;
    g_844660 = -1;
    g_844664 = -1;
    g_844668 = -1;
    g_84466c = -1;
    g_844670 = -1;
    g_844674 = -1;
    g_844678 = -1;
    g_84467c = -1;
    g_844680 = -1;
    g_844684 = -1;
    g_844688 = -1;
    g_84468c = -1;
    g_844690 = -1;
    g_844694 = -1;
    g_844698 = -1;
    g_84469c = -1;
    g_8446a0 = -1;
    g_8446a4 = -1;
    g_8446a8 = -1;
    g_8446ac = -1;
}

extern int g_78026c;
extern int g_8446c0;
extern float g_8446c4;

struct Car_4b96f0
{
    char pad0[0x1f8];
    float speed;
    char pad1fc[0x244 - 0x1fc];
    unsigned char flags;
    char pad245[0x260 - 0x245];
    unsigned short course;
};

int FUN_4b96f0(Car_4b96f0 *c)
{
    if (g_78026c != 0x10)
        return 0;
    if (!(c->flags & 0x9c))
    {
        g_8446c4 += c->speed * 0.00915f;
        if (g_8446c0 != c->course)
        {
            g_8446c0 = c->course;
            g_8446c4 = 0.0f;
        }
    }
    return (int)g_8446c4 % 10;
}

struct Key_4b5230
{
    float t;
    float v[3];
};

struct Curve_4b5230
{
    int f0;
    int count;
    Key_4b5230 *keys;
};

struct Obj_4b5230
{
    int f0;
    float t;
    char pad8[0x28];
    float value;
    char pad34[0x30];
    Curve_4b5230 *curve;
};

float FUN_513650_f(int *count, float t);

int FUN_4b5230(Obj_4b5230 *o)
{
    int frame = (int)(o->t * 60.0f + 0.1f);
    Curve_4b5230 *c = o->curve;
    if (c)
    {
        int i;
        int n;
        Key_4b5230 *k;
        o->value = FUN_513650_f(&c->count, o->t);
        n = c->count;
        k = c->keys;
        i = 0;
        for (n = n - 1; i < n; i++, k++)
        {
            int a = (int)(k[0].t * 60.0f + 0.1f);
            int b = (int)(k[1].t * 60.0f + 0.1f);
            if (a <= frame && frame <= b && a + 1 == b)
                return 1;
        }
    }
    return 0;
}

void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42ccb0(int);
void FUN_42cca0(int);
void FUN_4297f0(int);
void FUN_4b9200(const char *text, int x, int y, int size);
void FUN_429530(int id, float x, float y, int a, int b);
extern char g_8448a5;
extern short g_8446e8;
unsigned int FUN_43fa00_u();
int FUN_428460(int, int, int, int, int);
struct Mat_4b9320
{
    float m[16];
};
Mat_4b9320 *__stdcall FUN_4393a6(Mat_4b9320 *out, float x, float y, float z);
void FUN_4287b0_m(int index, const Mat_4b9320 *m);
void FUN_424940(int);
int FUN_450580();
void FUN_449ac0(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, unsigned int t);

void FUN_4b9250(unsigned short *t, int x, int color)
{
    unsigned short ms;
    char text[0x20];
    unsigned short h = t[0];
    unsigned short sec = t[2];
    unsigned short min = t[1];
    ms = t[3];
    FUN_42ca60(3);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42ccb0(2);
    FUN_42cca0(color);
    FUN_4297f0(color);
    if (h > 0 || min >= 10)
    {
        min = 9;
        sec = 59;
        ms = 999;
    }
    sprintf(text, "% 2d %02d %03d", min, sec, ms);
    FUN_4b9200(text, x + 0xda, 0xce, 0x14);
    FUN_429530(0x2c00bc, (float)x, 30.0f, 2, 1);
    FUN_4297f0(-1);
}

void FUN_4b9320(int hidden, unsigned short *t)
{
    Mat_4b9320 m;
    int blink;
    int color;
    if (!hidden && g_8448a5)
    {
        blink = 1;
        color = 0xff00ff00;
    }
    else
    {
        blink = 0;
        color = -1;
    }
    int left = g_8446e8;
    if (0xf0 - left < FUN_43fa00_u() && blink)
    {
        int s = FUN_428460(0x2c00bd, 2, 3, 0, 0xf0);
        FUN_4393a6(&m, 387.0f, 162.0f, 0.0f);
        FUN_4287b0_m(s, &m);
        FUN_424940(0xaf);
    }
    FUN_449ac0(&t[0], &t[1], &t[2], &t[3], FUN_450580());
    FUN_4b9250(t, 0, color);
}
