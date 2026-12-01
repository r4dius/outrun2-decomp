// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x482f20 upwards (twenty-second batch).
#include "matching.h"
#include <string.h>

struct Label_4edd50
{
    void FUN_4edcf0(const char *);
};
struct Label_4edaf0
{
    void FUN_4edaf0(const char *, int, int, int, int);
};
struct Obj_4f1ce0
{
    void FUN_4f1ce0(int);
};
struct Game_440f70
{
    void FUN_440f70(char, int, int);
};
struct Game_m5a
{
    char pad0[0x518];
    int f518;
};
Game_m5a *FUN_4035f0_m5a();
struct Names_438900
{
    void FUN_438900(char (*)[16]);
};
extern Names_438900 g_98ab00;
extern char g_659952[][16];
extern int g_98ab18;
extern char g_84b21c;
int FUN_465eb0(int);
struct Text_4687c0
{
    void FUN_4687c0(int, float);
};
struct Box_48d0c0
{
    void FUN_48d0c0(int, int, int, float, float, float, float, int, int);
};
struct Obj_48ca90
{
    int FUN_48ca90();
};
struct Box_48cef0
{
    void FUN_48cef0(char, int);
};
struct Obj_48caf0
{
    float FUN_48caf0();
};
struct Obj_48cad0
{
    float FUN_48cad0();
};
struct Field_4ecfb0
{
    void FUN_4ecfb0(int, float, char, char, int);
};
struct Pos_48e260
{
    void FUN_4ed8a0(float, float);
    void FUN_48e530(float, float);
};
struct Obj_48e250
{
    void FUN_4ed880(float);
};
struct Obj_4ed8c0
{
    void FUN_4ed8c0(int);
};
struct List_4ed9b0
{
    int FUN_4ed9b0(int, int);
};

extern char g_6255d5[];
extern char g_5cdaf8[];
extern float g_697d74;
extern int g_697d88;
extern int g_697d84;
extern float g_697d8c;
extern float g_697d90;
extern float g_697d94;
extern float g_697d98;

struct Scr_4e0170
{
    char pad0[0x34];
    int f34;
    char field;
    char pad39[0x64 - 0x39];
    int f64;
    char pad68[0x74 - 0x68];
    Text_4687c0 text;
    char pad75[0x780 - 0x75];
    char box;
    char pad781[0x1a30 - 0x781];
    char label1;
    char pad1a31[0x1abc - 0x1a31];
    char label2;
    char pad1abd[0x1b48 - 0x1abd];
    char f1b48[0x10];
    char f1b58[8];
    char f1b60;
    char f1b61;
    char f1b62;
    char f1b63;

    bool FUN_4e0170();
};

bool Scr_4e0170::FUN_4e0170()
{
    f1b63 = 0;
    f1b60 = 1;
    f34 = 0;
    f1b61 = 0;
    f1b62 = 0;
    memset(f1b48, 0, 0x11);
    ((Label_4edd50 *)&label1)->FUN_4edcf0(f1b48);
    memset(f1b58, 0, 9);
    ((Label_4edd50 *)&label2)->FUN_4edcf0(f1b58);
    ((Label_4edaf0 *)&label1)->FUN_4edaf0(g_6255d5, 0x150, (int)g_697d74, g_697d88, 0xff3f474a);
    ((Obj_4f1ce0 *)&label1)->FUN_4f1ce0(10);
    ((Label_4edaf0 *)&label2)->FUN_4edaf0(g_6255d5, 0x150, (int)(g_697d74 + 17.0f), g_697d88, 0xff3f474a);
    ((Obj_4f1ce0 *)&label2)->FUN_4f1ce0(10);
    text.FUN_4687c0(0, 60.0f);
    ((Game_440f70 *)FUN_4035f0_m5a())->FUN_440f70(1, 0x1e, 7);
    g_98ab00.FUN_438900(g_659952);
    f34 = g_98ab18;
    int s1;
    int s2;
    if (g_84b21c)
    {
        s1 = FUN_465eb0(0x3d5);
        s2 = FUN_465eb0(0x3d8);
    }
    else
    {
        s1 = FUN_465eb0(0x39a);
        s2 = FUN_465eb0(0x3b2);
    }
    ((Box_48d0c0 *)&box)->FUN_48d0c0(s1, s2, 0, g_697d8c, g_697d90, g_697d94, g_697d98, 8, 0);
    ((Field_4ecfb0 *)&field)->FUN_4ecfb0((int)g_5cdaf8, (float)((Obj_48ca90 *)&box)->FUN_48ca90(), 1, 0, 0);
    ((Box_48cef0 *)&box)->FUN_48cef0(1, 0x44);
    ((Pos_48e260 *)&field)->FUN_4ed8a0(((Obj_48cad0 *)&box)->FUN_48cad0(), ((Obj_48caf0 *)&box)->FUN_48caf0() + 34.0f);
    ((Obj_48e250 *)&field)->FUN_4ed880(17.0f);
    ((Obj_4ed8c0 *)&field)->FUN_4ed8c0(9);
    f64 = g_697d84;
    if (g_84b21c)
    {
        ((List_4ed9b0 *)&field)->FUN_4ed9b0(3, 0);
        ((List_4ed9b0 *)&field)->FUN_4ed9b0(4, 0);
        ((List_4ed9b0 *)&field)->FUN_4ed9b0(5, 0);
    }
    else
    {
        ((List_4ed9b0 *)&field)->FUN_4ed9b0(0, 0);
        ((List_4ed9b0 *)&field)->FUN_4ed9b0(1, 0);
        ((List_4ed9b0 *)&field)->FUN_4ed9b0(2, 0);
    }
    return true;
}
KEEP_METHOD(bool, Scr_4e0170, FUN_4e0170, ())

struct Rules_4cece0
{
    char pad0[0x208];
    union
    {
        struct
        {
            unsigned int b0 : 2;
            unsigned int b2 : 3;
            unsigned int mode : 3;
        };
        unsigned int flags;
    };
};

struct Game_m5e
{
    Rules_4cece0 *FUN_535ef0();
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5e *FUN_4035f0_m5e();

float FUN_4af500();

struct Style_48f2d0
{
    char pad0[0x400];
    int f400;
    int f404;
    char pad408[0x41c - 0x408];
    char f41c;
    char pad41d[3];
    int f420;
    char pad424[0x438 - 0x424];

    void FUN_48d570();
};

struct Text_48f2d0
{
    virtual void v0();
    virtual void v1();

    void FUN_48f2d0(Style_48f2d0 *);
};
struct Text_48ee80;
void FUN_48ee80(Text_48ee80 *, const char *, ...);

struct Board_51c440
{
    void FUN_51c440(int, int);
};
struct Panel_51ec80
{
    void FUN_51ec80();
};
struct Tbl_659930
{
    int FUN_48fb40(int, char, char);
};
extern Tbl_659930 g_659930;
extern char g_7d68bc;
extern int g_690e7c;
extern char g_85b318;
extern char g_85b324;
extern char g_85b317;

struct Menu_4ce420
{
    void FUN_4ce420();
};
struct Menu_4ce230
{
    void FUN_4ce230();
};
struct Menu_4ce8e0
{
    void FUN_4ce8e0(int);
};

struct Race_4cece0
{
    char pad0[4];
    int f4;
    char pad8[0x291 - 8];
    char f291;
    char f292;
    char f293;
    char pad294[0x298 - 0x294];
    char board;
    char pad299[0x263b5 - 0x299];
    char f263b5;
    char pad263b6[0x2713c - 0x263b6];
    int f2713c;
    char f27140;
    char pad27141[3];
    Text_48f2d0 t1;
    char pad27148[0x275d0 - 0x27148];
    Text_48f2d0 t2;
    char pad275d4[0x27a5c - 0x275d4];
    float f27a5c;
    int f27a60;
    char pad27a64;
    char f27a65;

    bool FUN_4cece0();
};

// NONMATCHING: the EXE keeps the 0x800 mask in ebp and tests it with test ebp,ecx; 3052 emits test ch,8
bool Race_4cece0::FUN_4cece0()
{
    f291 = 0;
    f293 = 0;
    f4 = 0x53;
    f292 = 0;
    f27140 = 0;
    f27a60 = 0;
    f27a5c = FUN_4af500();
    Style_48f2d0 st;
    st.FUN_48d570();
    st.f400 = 9;
    st.f404 = 0xd;
    st.f41c = 0;
    st.f420 = 0xff3f474a;
    t1.v1();
    t1.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t1, g_6255d5);
    ((Pos_48e260 *)&t1)->FUN_48e530(60.0f, 342.0f);
    t2.v1();
    t2.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t2, g_6255d5);
    ((Pos_48e260 *)&t2)->FUN_48e530(60.0f, 82.0f);
    ((Menu_4ce420 *)this)->FUN_4ce420();
    f2713c = 0;
    if (FUN_4035f0_m5e()->FUN_535ef0()->mode == 5)
    {
        if ((FUN_4035f0_m5e()->FUN_535ef0()->flags & 0x800))
            ((Board_51c440 *)&board)->FUN_51c440(5, 0);
        else
            ((Board_51c440 *)&board)->FUN_51c440(1, 0);
        f27a65 = 5;
        g_690e7c = 4;
    }
    else if ((FUN_4035f0_m5e()->FUN_535ef0()->flags & 0x800))
    {
        ((Board_51c440 *)&board)->FUN_51c440(6, 0);
        f27a65 = 6;
        g_690e7c = 5;
    }
    else
    {
        ((Board_51c440 *)&board)->FUN_51c440(1, 0);
        f27a65 = 5;
        g_690e7c = 4;
    }
    f263b5 = 0;
    if (g_7d68bc)
        ((Menu_4ce230 *)this)->FUN_4ce230();
    else
    {
        int f = FUN_4035f0_m5e()->FUN_535ef0()->flags & 0x800;
        g_85b318 = 0;
        g_85b324 = 0;
        g_85b317 = 0;
        if (!f)
            g_85b317 = 1;
        ((Menu_4ce8e0 *)this)->FUN_4ce8e0(1);
    }
    if (g_7d68bc)
    {
        Game_m5e *g = FUN_4035f0_m5e();
        g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(f263b5, 0, 0), -1, -1, 8, 0x296);
    }
    else
        FUN_4035f0_m5e()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    ((Panel_51ec80 *)&board)->FUN_51ec80();
    return true;
}
KEEP_METHOD(bool, Race_4cece0, FUN_4cece0, ())

struct Txt_4e0dd0
{
    virtual void v0();
    virtual void v1();

    char pad4[0x48c - 4];
};
struct Text_48f280;
void FUN_48f280(Text_48f280 *, const char *, int, int, ...);
int FUN_4eeee0(float);
void FUN_449b30(unsigned short *, unsigned short *, unsigned short *, unsigned short *, unsigned int, float);
struct Obj_440de0
{
    void FUN_48ef40(int);
};
struct Sprite_465860
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
};
struct Sound_465970
{
    void FUN_465970();
};

struct Info_4e0dd0
{
    char name[0x40];
    float f40;
    float f44;
    float f48;
    char pad4c[0x60 - 0x4c];
    float f60;
    unsigned int f64;
    int f68;
    int f6c;
    int f70;
};
struct Rec_4e0dd0
{
    char pad0[0x20];
    Info_4e0dd0 info;
};
struct Hdr_4e0dd0
{
    char pad0[0x18];
    Rec_4e0dd0 *recs[1];
};
extern Hdr_4e0dd0 *g_7d68ac;
extern int g_659940;
extern char g_626468[];
extern char g_5cdc70[];
extern char g_5cdc68[];
extern char g_5cdc58[];
extern char g_5cdc50[];
extern char g_44006a[];
extern char g_440077[];
extern char g_440078[];

struct Scr_4e0dd0
{
    char pad0[0x132c];
    Txt_4e0dd0 t[6];
    char pad2e74[0x3300 - 0x2e74];
    char fx1;
    char pad3301[0x33a0 - 0x3301];
    char fx2;
    char pad33a1[0x3440 - 0x33a1];
    char fx3;

    void FUN_4e0dd0();
};

void Scr_4e0dd0::FUN_4e0dd0()
{
    unsigned short b;
    unsigned short c;
    unsigned short d;
    unsigned short a;
    t[0].v1();
    t[1].v1();
    t[2].v1();
    t[3].v1();
    t[4].v1();
    t[5].v1();
    if (g_659940 < 0 || !g_7d68ac)
        return;
    Rec_4e0dd0 *r = g_7d68ac->recs[g_659940];
    if (!r)
        return;
    Info_4e0dd0 *p = &r->info;
    if (!p)
        return;
    FUN_48f280((Text_48f280 *)&t[0], g_626468, 9, -1, p);
    FUN_48f280((Text_48f280 *)&t[1], g_5cdc70, 9, 0xff3f474a, p->f40);
    FUN_48f280((Text_48f280 *)&t[2], g_5cdc68, 9, 0xff3f474a, FUN_4eeee0(p->f60), (int)p->f60);
    FUN_48f280((Text_48f280 *)&t[3], g_5cdc70, 9, 0xff3f474a, p->f44);
    FUN_449b30(&d, &c, &b, &a, p->f64, 0.0f);
    FUN_48f280((Text_48f280 *)&t[4], g_5cdc58, 9, 0xff3f474a, d, c, b);
    FUN_48f280((Text_48f280 *)&t[5], g_5cdc50, 9, 0xff3f474a, p->f48);
    ((Obj_440de0 *)&t[0])->FUN_48ef40(3);
    ((Obj_440de0 *)&t[1])->FUN_48ef40(3);
    ((Obj_440de0 *)&t[2])->FUN_48ef40(3);
    ((Obj_440de0 *)&t[3])->FUN_48ef40(3);
    ((Obj_440de0 *)&t[4])->FUN_48ef40(3);
    ((Obj_440de0 *)&t[5])->FUN_48ef40(3);
    ((Sprite_465860 *)&fx1)->FUN_465860((int)g_44006a, p->f6c, p->f6c, 2, 0, -120.0f, -8.0f, 1.0f, 1.0f, 1.0f, 0);
    ((Sound_465970 *)&fx1)->FUN_465970();
    ((Sprite_465860 *)&fx2)->FUN_465860((int)g_440077, p->f68, p->f68, 2, 0, -137.0f, 44.0f, 1.0f, 1.0f, 1.0f, 0);
    ((Sound_465970 *)&fx2)->FUN_465970();
    ((Sprite_465860 *)&fx3)->FUN_465860((int)g_440078, p->f70, p->f70, 2, 0, -103.0f, 44.0f, 1.0f, 1.0f, 1.0f, 0);
    ((Sound_465970 *)&fx3)->FUN_465970();
}
KEEP_METHOD(void, Scr_4e0dd0, FUN_4e0dd0, ())

struct Rules_4ccbc0
{
    char pad0[0x208];
    union
    {
        struct
        {
            unsigned int b0 : 2;
            unsigned int b2 : 3;
            unsigned int mode : 3;
        };
        unsigned int flags;
    };
};
struct Game_m5f
{
    Rules_4ccbc0 *FUN_535ef0();
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5f *FUN_4035f0_m5f();
struct List_51b7b0
{
    void FUN_51b7b0(const void *, int, int);
};
struct Scroll_51bdb0
{
    int FUN_51bdb0(int);
};
struct Board_51f280
{
    void FUN_51f280(int, int, int);
};
struct Menu_4cc170
{
    void FUN_4cc170(int, int, int);
};
struct Menu_4cc410
{
    void FUN_4cc410();
};
extern char g_5ca0a0[];
extern int g_85b31c;
extern int g_85b320;
extern char g_84b0f6;

struct Menu_4ccbc0
{
    char pad0[4];
    int f4;
    char pad8[0x34 - 8];
    int f34;
    char list;
    char pad39[0xec - 0x39];
    int fec;
    char padf0[0x332 - 0xf0];
    char f332;
    char f333;
    char f334;
    char pad335[0x33c - 0x335];
    char board;
    char pad33d[0x26459 - 0x33d];
    char f26459;
    char pad2645a[0x271e0 - 0x2645a];
    char f271e0;
    char pad271e1[3];
    Text_48f2d0 t1;
    char pad271e8[0x27afc - 0x271e8];
    Text_48f2d0 t2;
    char pad27b00[0x27f88 - 0x27b00];
    float f27f88;
    int f27f8c;
    char pad27f90[0x27f98 - 0x27f90];
    int f27f98;

    bool FUN_4ccbc0();
};

bool Menu_4ccbc0::FUN_4ccbc0()
{
    f332 = 0;
    f334 = 0;
    g_85b31c = 0;
    g_85b320 = 0;
    f4 = 0x53;
    f333 = 0;
    f271e0 = 0;
    g_85b324 = 0;
    f27f8c = 0;
    f27f88 = FUN_4af500();
    Style_48f2d0 st;
    st.FUN_48d570();
    st.f400 = 9;
    st.f404 = 0xd;
    st.f41c = 0;
    st.f420 = 0xff3f474a;
    t1.v1();
    t1.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t1, g_6255d5);
    ((Pos_48e260 *)&t1)->FUN_48e530(60.0f, 342.0f);
    t2.v1();
    t2.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t2, g_6255d5);
    ((Pos_48e260 *)&t2)->FUN_48e530(60.0f, 82.0f);
    ((List_51b7b0 *)&list)->FUN_51b7b0(g_5ca0a0, 0, 4);
    if (FUN_4035f0_m5f()->FUN_535ef0()->b0 < 2)
        ((Scroll_51bdb0 *)&list)->FUN_51bdb0(FUN_4035f0_m5f()->FUN_535ef0()->b0);
    if (f27f98 == 5)
        ((Board_51c440 *)&board)->FUN_51c440(5, 0);
    else
        ((Board_51c440 *)&board)->FUN_51c440(6, 0);
    if (!g_7d68bc && (FUN_4035f0_m5f()->FUN_535ef0()->flags & 0xe0) == 0x80 && g_84b0f6)
        f26459 = 7;
    else
        f26459 = 0;
    f34 = 0;
    if (g_7d68bc)
        ((Menu_4cc170 *)this)->FUN_4cc170(fec, 0, 5);
    else
    {
        ((Menu_4cc410 *)this)->FUN_4cc410();
        ((Board_51f280 *)&board)->FUN_51f280(0, 0, 0);
    }
    if (g_7d68bc)
    {
        Game_m5f *g = FUN_4035f0_m5f();
        g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(f26459, 0, 0), -1, -1, 8, 0x296);
    }
    else if ((FUN_4035f0_m5f()->FUN_535ef0()->flags & 0xe0) == 0x80 && g_84b0f6)
    {
        Game_m5f *g = FUN_4035f0_m5f();
        g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(f26459, 0, 0), -1, -1, 8, 0x296);
    }
    else
        FUN_4035f0_m5f()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    ((Panel_51ec80 *)&board)->FUN_51ec80();
    return true;
}
KEEP_METHOD(bool, Menu_4ccbc0, FUN_4ccbc0, ())

struct Mode_4d9750
{
    void FUN_4d9750(int);
};
struct Mode_4d9230
{
    void FUN_4d9230(int, int, int);
};
struct List_51e140
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
};
extern char g_84b20e;

struct Mode_4d9d70
{
    char pad0[4];
    int f4;
    char pad8[0x330 - 8];
    char f330;
    char f331;
    char f332;
    char f333;
    char pad334[0x33c - 0x334];
    char board;
    char pad33d[0x26459 - 0x33d];
    char f26459;
    char pad2645a[0x271e0 - 0x2645a];
    int f271e0;
    char f271e4;
    char pad271e5[3];
    Text_48f2d0 t1;
    char pad271ec[0x27674 - 0x271ec];
    Text_48f2d0 t2;
    char pad27678[0x27b00 - 0x27678];
    float f27b00;
    int f27b04;

    bool FUN_4d9d70();
};

bool Mode_4d9d70::FUN_4d9d70()
{
    g_84b20e = 1;
    f333 = 0;
    f331 = 0;
    f330 = 0;
    g_85b31c = 0;
    g_85b320 = 0;
    f4 = 0x53;
    f332 = 0;
    f271e4 = 0;
    f27b04 = 0;
    f27b00 = FUN_4af500();
    Style_48f2d0 st;
    st.FUN_48d570();
    st.f400 = 9;
    st.f404 = 0xd;
    st.f41c = 0;
    st.f420 = 0xff3f474a;
    t1.v1();
    t1.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t1, g_6255d5);
    ((Pos_48e260 *)&t1)->FUN_48e530(60.0f, 342.0f);
    t2.v1();
    t2.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t2, g_6255d5);
    ((Pos_48e260 *)&t2)->FUN_48e530(60.0f, 82.0f);
    ((Mode_4d9750 *)this)->FUN_4d9750(0);
    f271e0 = 0;
    ((Board_51c440 *)&board)->FUN_51c440(1, 1);
    if (!g_7d68bc && FUN_4035f0_m5f()->FUN_535ef0()->mode == 4 && g_84b0f6)
        f26459 = 7;
    else
        f26459 = 0;
    if (g_7d68bc)
        ((Mode_4d9230 *)this)->FUN_4d9230(0, 0, 5);
    else
    {
        g_85b317 = 0;
        g_85b324 = 0;
        g_85b318 = 0;
        int i;
        for (i = 0; i < 10; i++)
            ((List_51e140 *)&board)->FUN_51e140(6, i, 0, 0, 0, 0, 0, 0, i, 0, 0, -1);
        ((Board_51f280 *)&board)->FUN_51f280(0, 0, 0);
    }
    if (g_7d68bc)
    {
        Game_m5f *g = FUN_4035f0_m5f();
        g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(f26459, 1, 0), -1, -1, 8, 0x296);
    }
    else if (FUN_4035f0_m5f()->FUN_535ef0()->mode == 4 && g_84b0f6)
    {
        Game_m5f *g = FUN_4035f0_m5f();
        g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(f26459, 1, 0), -1, -1, 8, 0x296);
    }
    else
        FUN_4035f0_m5f()->FUN_440ea0(-1, -1, -1, -1, -1, -1, 8, 0x296);
    ((Panel_51ec80 *)&board)->FUN_51ec80();
    return true;
}
KEEP_METHOD(bool, Mode_4d9d70, FUN_4d9d70, ())

struct Menu_4ca400
{
    void FUN_4ca400(int, int, int);
};
struct Menu_4ca740
{
    void FUN_4ca740();
};
extern char g_5c9f98[];
extern char g_5c9f58[];
extern char g_7d68d2;

struct Menu_4caf80
{
    char pad0[4];
    int f4;
    char pad8[0x34 - 8];
    int f34;
    char list;
    char pad39[0xec - 0x39];
    int fec;
    char padf0[0x330 - 0xf0];
    char f330;
    char pad331[2];
    char f333;
    char f334;
    char pad335[0x33c - 0x335];
    char board;
    char pad33d[0x26459 - 0x33d];
    char f26459;
    char pad2645a[0x271e0 - 0x2645a];
    char f271e0;
    char pad271e1[3];
    Text_48f2d0 t1;
    char pad271e8[0x27afc - 0x271e8];
    Text_48f2d0 t2;
    char pad27b00[0x27f88 - 0x27b00];
    float f27f88;
    int f27f8c;
    char pad27f90[0x27f98 - 0x27f90];
    int f27f98;

    bool FUN_4caf80();
};

bool Menu_4caf80::FUN_4caf80()
{
    f330 = 0;
    f4 = 0x53;
    f334 = 0;
    f271e0 = 0;
    f333 = 0;
    g_85b324 = 0;
    f27f8c = 0;
    f27f88 = FUN_4af500();
    Style_48f2d0 st;
    st.FUN_48d570();
    st.f400 = 9;
    st.f404 = 0xd;
    st.f41c = 0;
    st.f420 = 0xff3f474a;
    t1.v1();
    t1.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t1, g_6255d5);
    ((Pos_48e260 *)&t1)->FUN_48e530(60.0f, 342.0f);
    t2.v1();
    t2.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t2, g_6255d5);
    ((Pos_48e260 *)&t2)->FUN_48e530(60.0f, 82.0f);
    if (FUN_4035f0_m5f()->FUN_535ef0()->mode == 1)
    {
        ((List_51b7b0 *)&list)->FUN_51b7b0(g_5c9f98, 0, 8);
        ((Scroll_51bdb0 *)&list)->FUN_51bdb0(FUN_4035f0_m5f()->FUN_535ef0()->b0);
        if (FUN_4035f0_m5f()->FUN_535ef0()->b0 == 0 || FUN_4035f0_m5f()->FUN_535ef0()->b0 == 2)
            FUN_4035f0_m5f()->FUN_535ef0()->b0 = 0;
        else
            FUN_4035f0_m5f()->FUN_535ef0()->b0 = 1;
    }
    else
    {
        ((List_51b7b0 *)&list)->FUN_51b7b0(g_5c9f58, 0, 4);
        if (FUN_4035f0_m5f()->FUN_535ef0()->b0 < 2)
            ((Scroll_51bdb0 *)&list)->FUN_51bdb0(FUN_4035f0_m5f()->FUN_535ef0()->b0);
    }
    if (f27f98 == 5)
    {
        if (fec > 1)
            ((Board_51c440 *)&board)->FUN_51c440(1, 0);
        else
            ((Board_51c440 *)&board)->FUN_51c440(5, 0);
    }
    else
        ((Board_51c440 *)&board)->FUN_51c440(6, 0);
    f26459 = 0;
    f34 = 0;
    if (g_7d68bc && !g_7d68d2)
        ((Menu_4ca400 *)this)->FUN_4ca400(fec, 0, 5);
    else
    {
        ((Menu_4ca740 *)this)->FUN_4ca740();
        ((Board_51f280 *)&board)->FUN_51f280(0, 0, 0);
    }
    if (g_7d68bc && !g_7d68d2)
    {
        Game_m5f *g = FUN_4035f0_m5f();
        g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(f26459, 0, 0), -1, -1, 8, 0x296);
    }
    else
        FUN_4035f0_m5f()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    ((Panel_51ec80 *)&board)->FUN_51ec80();
    return true;
}
KEEP_METHOD(bool, Menu_4caf80, FUN_4caf80, ())

struct Obj_48caa0
{
    int FUN_48caa0();
};
struct Obj_48cae0
{
    float FUN_48cae0();
};
struct Field_4ed160
{
    void FUN_4ed160(int, int);
};
struct Cursor_4ed930
{
    char FUN_4ed930(int);
};
struct Box_4927b0
{
    virtual void v0();
    virtual void v1();

    void FUN_48d0c0(int, int, int, float, float, float, float, int, int);
};

extern int g_65d008;
extern char g_65d00c[];
extern int g_65e00c;
extern int g_65e010;
extern char g_65e014;
extern int g_65e018;
extern float g_65cff4;
extern float g_65cff8;
extern float g_65cffc;
extern float g_65d000;
extern char g_65cfc4[];

struct Dlg_4927b0
{
    char pad0[4];
    int f4;
    char pad8[0x34 - 8];
    char field;
    char pad35[0x47 - 0x35];
    char f47;
    char pad48[0x70 - 0x48];
    Box_4927b0 box;
    char pad74[0x1320 - 0x74];
    char f1320;
    char f1321;
    char f1322;

    bool FUN_4927b0();
};

// NONMATCHING: register choice: the EXE keeps this in ebp and the field in edi, 3052 swaps them
bool Dlg_4927b0::FUN_4927b0()
{
    f1320 = 0;
    f1321 = 0;
    f4 = g_65d008;
    box.v1();
    if (strlen(g_65d00c) >= 0x400)
    {
        box.FUN_48d0c0((int)g_6255d5, (int)g_6255d5, 0, 80.0f, 129.0f, 480.0f, 222.0f, g_65e010, 0);
        f1322 = 1;
        g_65e014 = 1;
        g_65e018 = 0;
    }
    else
    {
        f1322 = 0;
        box.FUN_48d0c0((int)g_6255d5, (int)g_65d00c, 0, g_65cff4, g_65cff8, g_65cffc, g_65d000, g_65e010, 0);
    }
    ((Field_4ecfb0 *)&field)->FUN_4ecfb0((int)g_65cfc4, (float)((Obj_48ca90 *)&box)->FUN_48ca90(), 1, 0, 0x60);
    f47 = 0;
    double y;
    if (g_65e00c >= 0x18)
    {
        if (!f1322)
        {
            ((Box_48cef0 *)&box)->FUN_48cef0(1, 0xc);
            y = ((Obj_48caf0 *)&box)->FUN_48caf0() + 13.0f;
        }
        else
        {
            ((Box_48cef0 *)&box)->FUN_48cef0(0, 0xc);
            y = (float)((Obj_48caa0 *)&box)->FUN_48caa0() + ((Obj_48cae0 *)&box)->FUN_48cae0() - 12.0f;
        }
    }
    else
    {
        if (!f1322)
        {
            ((Box_48cef0 *)&box)->FUN_48cef0(1, 0x1e);
            y = ((Obj_48caf0 *)&box)->FUN_48caf0() + 13.0f;
        }
        else
        {
            ((Box_48cef0 *)&box)->FUN_48cef0(0, 0x1e);
            y = (float)((Obj_48caa0 *)&box)->FUN_48caa0() + ((Obj_48cae0 *)&box)->FUN_48cae0() - 17.0f;
        }
    }
    ((Pos_48e260 *)&field)->FUN_4ed8a0(((Obj_48cad0 *)&box)->FUN_48cad0(), y);
    ((Obj_48e250 *)&field)->FUN_4ed880(17.0f);
    ((Obj_4ed8c0 *)&field)->FUN_4ed8c0(g_65e010 + 1);
    if (g_65e00c >= 0x1e)
        ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x20f), 0);
    else if (g_65e00c >= 0x18)
        ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x1f3), 0);
    else if (g_65e00c == 3 || g_65e00c == 0xd)
    {
        ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x1f1), 0);
        ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x1f2), 0);
        ((Cursor_4ed930 *)&field)->FUN_4ed930(1);
    }
    else
    {
        ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x1f1), 0);
        ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x1f2), 0);
    }
    return true;
}
KEEP_METHOD(bool, Dlg_4927b0, FUN_4927b0, ())

struct Rules_4d2100
{
    char pad0[0x208];
    unsigned int b0 : 2;
    unsigned int b2 : 3;
    unsigned int mode : 3;
    unsigned int b8 : 4;
    unsigned int course : 6;
};
struct Game_m5g
{
    Rules_4d2100 *FUN_535ef0();
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5g *FUN_4035f0_m5g();
struct List_4d2100
{
    void FUN_51e140(int, int, int, int, int, int, int, short, int, int, int, int);
};
struct Lobby_4d1aa0
{
    void FUN_4d1aa0(int, int);
};
extern char g_84b0f9;
extern int g_691c3c;
extern char g_5cabe0[];
extern char g_5caa68[];
extern char g_5ca8a8[];
extern char g_5ca6e8[];
extern char g_4400cf[];
extern char g_4400be[];
extern char g_4400ce[];
extern char g_4400bd[];

struct Menu_4d2100
{
    char pad0[4];
    int f4;
    char pad8[0x34 - 8];
    char f34;
    char pad35[3];
    char list;
    char pad39[0xec - 0x39];
    char fec;
    char packed[0x330 - 0xed];
    char fx;
    char pad331[0x511 - 0x331];
    char f511;
    char f512;
    char f513;
    char f514;
    char pad515[0x51c - 0x515];
    char board;
    char pad51d[0x26639 - 0x51d];
    char f26639;
    char pad2663a[0x273c0 - 0x2663a];
    int f273c0;
    char f273c4;
    char f273c5;
    char pad273c6[2];
    Text_48f2d0 t1;
    char pad273cc[0x27854 - 0x273cc];
    Text_48f2d0 t2;
    char pad27858[0x27ce0 - 0x27858];
    float f27ce0;
    int f27ce4;

    bool FUN_4d2100();
};

// NONMATCHING: the EXE pushes the constant arguments before choosing the sprite name, 3052 chooses it first
bool Menu_4d2100::FUN_4d2100()
{
    f34 = 0;
    f511 = 0;
    f513 = 0;
    f273c5 = 0;
    g_85b317 = 1;
    g_691c3c = 5;
    f4 = 0x53;
    f512 = 0;
    f273c4 = 0;
    f27ce4 = 0;
    f27ce0 = FUN_4af500();
    Style_48f2d0 st;
    st.FUN_48d570();
    st.f400 = 9;
    st.f404 = 0xd;
    st.f41c = 0;
    st.f420 = 0xff3f474a;
    t1.v1();
    t1.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t1, g_6255d5);
    ((Pos_48e260 *)&t1)->FUN_48e530(60.0f, 342.0f);
    t2.v1();
    t2.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&t2, g_6255d5);
    ((Pos_48e260 *)&t2)->FUN_48e530(60.0f, 82.0f);
    f514 = g_84b0f9;
    const char *tbl;
    if (FUN_4035f0_m5g()->FUN_535ef0()->b0)
        tbl = f514 ? g_5cabe0 : g_5caa68;
    else
        tbl = f514 ? g_5ca8a8 : g_5ca6e8;
    ((List_51b7b0 *)&list)->FUN_51b7b0(tbl, 0, 0x1e);
    if (f514)
        FUN_4035f0_m5g()->FUN_535ef0()->course -= 15;
    if (FUN_4035f0_m5g()->FUN_535ef0()->course < 15)
        ((Scroll_51bdb0 *)&list)->FUN_51bdb0(FUN_4035f0_m5g()->FUN_535ef0()->course);
    f273c0 = 0;
    char *bd = &board;
    ((Board_51c440 *)bd)->FUN_51c440(1, 1);
    f26639 = 0;
    if (g_7d68bc && !g_7d68d2)
        ((Lobby_4d1aa0 *)this)->FUN_4d1aa0(0, 5);
    else
    {
        g_85b324 = f514 != 0;
        char c = fec;
        short k = c;
        int i;
        for (i = 0; i < 10; i++)
            ((List_4d2100 *)bd)->FUN_51e140(7, i, 0, 0, 0, 0, 0, k, i, 0, 0, -1);
        ((Board_51f280 *)bd)->FUN_51f280(0, 0, 0);
    }
    if (f273c5)
    {
        ((Sprite_465860 *)&fx)->FUN_465860(FUN_4035f0_m5g()->FUN_535ef0()->b0 ? (f514 ? (int)g_4400cf : (int)g_4400be) : (f514 ? (int)g_4400ce : (int)g_4400bd), 0, 0xf, 1, 5, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        ((Sound_465970 *)&fx)->FUN_465970();
    }
    if (g_7d68bc && !g_7d68d2)
    {
        Game_m5g *g = FUN_4035f0_m5g();
        g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(f26639, 1, 0), -1, -1, 8, 0x296);
    }
    else
        FUN_4035f0_m5g()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    ((Panel_51ec80 *)bd)->FUN_51ec80();
    return true;
}
KEEP_METHOD(bool, Menu_4d2100, FUN_4d2100, ())
