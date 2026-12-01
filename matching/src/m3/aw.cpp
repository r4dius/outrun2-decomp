// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x4b99e0 upwards (forty-ninth batch).
#include "matching.h"

void FUN_429530(int, float, float, int, int);
int FUN_44c980();
unsigned int FUN_476340();

struct Stats_m3aw
{
    char pad0[0x3c];
    unsigned int time;
};
Stats_m3aw *FUN_47da80();

struct Car_4b9b40
{
    char pad0[0x260];
    unsigned short distance;
};

void FUN_4b9b40(Car_4b9b40 *c)
{
    Stats_m3aw *s;
    switch (FUN_44c980())
    {
    case 1:
        FUN_429530(0x2c0118, 0.0f, 0.0f, 1, 0);
        break;
    case 2:
        FUN_429530(0x2c0119, 0.0f, 0.0f, 1, 0);
        break;
    case 3:
        FUN_429530(0x2c011a, 0.0f, 0.0f, 1, 0);
        break;
    case 4:
        FUN_429530(0x2d0001, 0.0f, 0.0f, 1, 0);
        break;
    case 14:
        FUN_429530(0x2d0002, 0.0f, 0.0f, 1, 0);
        break;
    }
    s = FUN_47da80();
    if (s)
    {
        float t = (float)s->time;
        FUN_429530(0x2c011b, 0.0f, 0.0f, 0, (int)(1.8e+02f * (t / (float)FUN_476340())));
    }
    float d = (float)c->distance;
    FUN_429530(0x2c011c, 0.0f, 0.0f, 0, (int)(1.8e+02f * (d / (float)FUN_476340())));
}
KEEP_FUNCTION(FUN_4b9b40)

struct Desc_m3aw_48d570
{
    Desc_m3aw_48d570();
    char b0;
    char pad1[0x3ff];
    int f400;
    int f404;
    char pad408[0x14];
    char b41c;
    char pad41d[3];
    int color;
    char pad424[0x438 - 0x424];
};

struct Text_m3aw_48f2d0
{
    virtual void v0();
    virtual void v1();
    void FUN_48f2d0(Desc_m3aw_48d570 *);
    void FUN_48e530(float, float);
};

struct Label_m3aw_51b7b0
{
    void FUN_51b7b0(const char *, int, int);
    void FUN_51bdb0(int);
};

struct Panel_m3aw_51c440
{
    void FUN_51c440(int, int);
};
extern char g_6255d5[];
extern char g_5ca198[];
extern char g_5ca250[];
extern char g_84b0f6;
extern signed char g_84b0f7;
extern int g_85b31c;
extern int g_85b320;
float FUN_4af500();
void FUN_48ee80(void *, const char *);

struct Screen_4cdc10
{
    int f0;
    int state;
    char pad8[0x2c];
    Label_m3aw_51b7b0 label;
    char pad35[0x1ec - 0x35];
    char b1ec;
    char pad1ed[7];
    Panel_m3aw_51c440 panel;
    char pad1f5[0x26311 - 0x1f5];
    char b26311;
    char pad26312[0x27098 - 0x26312];
    char b27098;
    char pad27099[7];
    Text_m3aw_48f2d0 title;
    char pad270a4[0x2752c - 0x270a4];
    Text_m3aw_48f2d0 subtitle;
    char pad27530[0x279b8 - 0x27530];
    float start;
    int f279bc;

    bool FUN_4cdc10();
};

bool Screen_4cdc10::FUN_4cdc10()
{
    g_85b320 = 0;
    g_85b31c = 0;
    state = 0x53;
    b1ec = 0;
    b27098 = 0;
    f279bc = 0;
    start = FUN_4af500();
    Desc_m3aw_48d570 d;
    d.f400 = 9;
    d.f404 = 13;
    d.b41c = 0;
    d.color = 0xff3f474a;
    title.v1();
    title.FUN_48f2d0(&d);
    FUN_48ee80(&title, g_6255d5);
    title.FUN_48e530(60.0f, 342.0f);
    subtitle.v1();
    subtitle.FUN_48f2d0(&d);
    FUN_48ee80(&subtitle, g_6255d5);
    subtitle.FUN_48e530(60.0f, 82.0f);
    if (!g_84b0f6)
        label.FUN_51b7b0(g_5ca198, 0, 9);
    else
        label.FUN_51b7b0(g_5ca250, 0, 5);
    label.FUN_51bdb0(g_84b0f7);
    panel.FUN_51c440(6, 0);
    b26311 = 0;
    return true;
}
KEEP_METHOD(bool, Screen_4cdc10, FUN_4cdc10, ())

struct Cursor_m3aw_446080
{
    int FUN_446080();
    void FUN_445fe0(int, int, int, int);
    void FUN_446100(int);
};

struct Save_m3aw_7c23e0
{
    bool FUN_447730(int, int);
};
extern Save_m3aw_7c23e0 g_7c23e0_obj;
int FUN_4bfa70(int, int);
char FUN_46bd20(char);

static inline int find_m3aw(const int *list, int count, int value)
{
    for (int i = 0; i < count; i++)
    {
        if (list[i] == value)
            return i;
    }
    return -1;
}

struct Picker_4ec470
{
    char pad0[0x34];
    int ids[0x1f];
    int list[0x1e];
    int count;
    char pad12c[0x16cc - 0x12c];
    char online;
    char pad16cd[0x16ec - 0x16cd];
    Cursor_m3aw_446080 car;
    char pad16ed[0x171c - 0x16ed];
    Cursor_m3aw_446080 colour;
    char pad171d[0x297c - 0x171d];
    signed char current;

    int find(int value)
    {
        for (int i = 0; i < count; i++)
        {
            if (list[i] == value)
                return i;
        }
        return -1;
    }
    void FUN_4ec470();
};

// NONMATCHING: search loop keeps the count in a register and indexes the list in the EXE
void Picker_4ec470::FUN_4ec470()
{
    int i;
    int id;
    int idx;
    count = 0;
    i = 1;
    if (online == 1)
    {
        for (; i < 9; i++)
        {
            id = ids[car.FUN_446080()];
            if (FUN_4bfa70(id, i))
                list[count++] = i;
        }
    }
    else
    {
        for (; i < 9; i++)
        {
            id = ids[car.FUN_446080()];
            if (g_7c23e0_obj.FUN_447730(id, i))
                list[count++] = i;
        }
    }
    colour.FUN_445fe0(0, count - 1, 0, 7);
    idx = find(current);
    if (idx != -1)
        colour.FUN_446100(idx);
    else if (online == 1)
        colour.FUN_446100(find(FUN_46bd20((char)ids[car.FUN_446080()])));
    else
        colour.FUN_446100(0);
    current = list[colour.FUN_446080()];
}
KEEP_METHOD(void, Picker_4ec470, FUN_4ec470, ())
