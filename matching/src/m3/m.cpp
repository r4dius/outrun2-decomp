// Game functions from 0x4b99e0 upwards (thirteenth batch).
#include "matching.h"
#include <stdio.h>

struct Sprite_m3m_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Icon_m3m_5cae00
{
    int a;
    int b;
    int c;
};
extern Icon_m3m_5cae00 g_5cae00[];

struct Panel_4d3ee0
{
    char pad0[0x898];
    Sprite_m3m_465860 frame;
    Sprite_m3m_465860 icon;

    void FUN_4d3ee0(int);
};

void Panel_4d3ee0::FUN_4d3ee0(int k)
{
    icon.FUN_465250();
    icon.FUN_465860(g_5cae00[k].a, g_5cae00[k].b, g_5cae00[k].c, 0, 1, 0.0f, 0.0f, 1.0f, 1.0f, -1.0f, 0);
    icon.FUN_465970();
    frame.FUN_465250();
    frame.FUN_465860(0x44009a, 0, 0x1e, 0, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    frame.FUN_465970();
}
KEEP_METHOD(void, Panel_4d3ee0, FUN_4d3ee0, (int))

struct Label_m3m_4edcf0
{
    void FUN_4edcf0(const char *);
    char data[0x8c];
};
extern char g_5c9828[];
const char *FUN_465eb0(int);

struct Menu_4c67c0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    char pad4[0x30];
    char dirty;
    char pad35[0xd8 - 0x35];
    Label_m3m_4edcf0 rows[5];
    Label_m3m_4edcf0 time;
    char pad420[0x4c0 - 0x420];
    int minutes;
    int seconds;

    int FUN_4ede20(char);
    void FUN_4c67c0();
};

void Menu_4c67c0::FUN_4c67c0()
{
    char buf[0x100];
    char i;
    v8();
    if (dirty)
    {
        for (i = 0; i < 7; i++)
        {
            if (i == 5)
            {
                sprintf(buf, g_5c9828, minutes, seconds);
                time.FUN_4edcf0(buf);
            }
            else if (i != 6)
                rows[i].FUN_4edcf0(FUN_465eb0(FUN_4ede20(i)));
        }
    }
    dirty = 0;
}
KEEP_METHOD(void, Menu_4c67c0, FUN_4c67c0, ())

struct Text_m3m_48ef30
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    void FUN_48ef30(int);
};

extern float g_7c2404;
extern char g_5cbf00[];
void FUN_48ee80(Text_m3m_48ef30 *, const char *, int);
int FUN_4ef4d0(int);

struct Entry_4d4350
{
    int value;
    char pad[0x18];
};

struct Screen_4d4350
{
    char pad0[0x3c];
    Entry_4d4350 entries[0x10];
    char pad[0x380 - 0x3c - 0x10 * 0x1c];
    int index;
    char pad384[0xb38 - 0x384];
    int mode;
    char padb3c[0xbe0 - 0xb3c];
    int offset;
    char padbe4[0x1fe0 - 0xbe4];
    Text_m3m_48ef30 score;
    char pad1fe4[0x246c - 0x1fe4];
    Text_m3m_48ef30 money;

    void FUN_4d4350();
};

void Screen_4d4350::FUN_4d4350()
{
    int v;
    FUN_48ee80(&money, g_5cbf00, (int)g_7c2404);
    money.FUN_48ef30(-1);
    money.v3();
    v = 0;
    if (offset != 0xcf)
    {
        if (offset < 0)
            v = entries[index].value;
        else
            v = index + offset;
    }
    FUN_48ee80(&score, g_5cbf00, FUN_4ef4d0(v));
    score.FUN_48ef30(-1);
    if (mode != 1 && offset != 0xcf)
        score.v3();
}
KEEP_METHOD(void, Screen_4d4350, FUN_4d4350, ())

struct Def_5092a0
{
    int id;
};

struct Ent_5092a0
{
    char pad0[8];
    int kind;
    char padc[0x4c];
    Def_5092a0 *def;
};

struct Obj_5092a0
{
    char pad0[0x80];
    Ent_5092a0 *ent;
    char pad84[0x7684 - 0x84];
    int x;
    float y;
};
void FUN_429530(int, int, float, int, int);

struct Hook_5092a0
{
    int f0;
    Obj_5092a0 *obj;
    int id;
    char padc[0x24 - 0xc];
    int target;
    char pad28[8];
    int frame;
    int last;

    void FUN_49a650();
    void FUN_5092a0();
};

void Hook_5092a0::FUN_5092a0()
{
    Obj_5092a0 *o;
    Ent_5092a0 *e;
    int k;
    FUN_49a650();
    o = obj;
    if (!o)
        return;
    e = o->ent;
    if (!e || !e->def || e->def->id != id)
        return;
    k = e->kind;
    if (k < 2 || k >= 5)
        return;
    if (target != -1)
    {
        if (last == -1)
            frame = 0;
        FUN_429530(0x460066, o->x, o->y - 30.0f, 9, frame);
        if (++frame > 0x1c)
            frame = 0;
    }
    last = target;
}
KEEP_METHOD(void, Hook_5092a0, FUN_5092a0, ())

struct Mgr_m3m_7c23e0
{
    bool FUN_4474e0(int);
};
extern Mgr_m3m_7c23e0 g_7c23e0;
extern int g_5c9ab0[];
char FUN_48b1e0();

struct Spin_445fe0
{
    void FUN_445fe0(int, int, int, int);
    void FUN_446100(int);
};

struct Menu_4ec5b0
{
    char pad0[0x12c];
    int items[0x1e];
    int count;
    char pad1a8[0x1734 - 0x1a8];
    Spin_445fe0 spin;

    void FUN_4ec5b0();
};

// NONMATCHING: the EXE indexes the item list from this and keeps the count in edx.
void Menu_4ec5b0::FUN_4ec5b0()
{
    int i;
    int sel;
    char cur;
    count = 0;
    for (i = 0; i < 0x1c; i++)
    {
        if (i <= 6 || g_7c23e0.FUN_4474e0(g_5c9ab0[i]))
        {
            items[count] = i;
            count++;
        }
    }
    cur = FUN_48b1e0();
    for (i = 0; i < count; i++)
    {
        if (items[i] == cur)
        {
            sel = i;
            goto found;
        }
    }
    sel = -1;
found:
    spin.FUN_445fe0(0, count - 1, 0, 7);
    spin.FUN_446100(sel);
}
KEEP_METHOD(void, Menu_4ec5b0, FUN_4ec5b0, ())

struct Cell_51d050
{
    virtual void v0();
    int f4;
    int f8;
    short wc;
    short we;
    short w10;
    short w12;
    short w14;
    short w16;
    short w18;
    short w1a;
    int f1c;
    int f20;
    int f24;
    int f28;
    char b2c;
    char b2d;
    char b2e;
    char b2f;
    char b30;
    char b31;
    char b32;
    char b33;

    Cell_51d050 *FUN_51d050(const Cell_51d050 *);
};

Cell_51d050 *Cell_51d050::FUN_51d050(const Cell_51d050 *o)
{
    f4 = o->f4;
    f8 = o->f8;
    wc = o->wc;
    we = o->we;
    w10 = o->w10;
    w12 = o->w12;
    w14 = o->w14;
    w16 = o->w16;
    w18 = o->w18;
    w1a = o->w1a;
    f1c = o->f1c;
    f20 = o->f20;
    f24 = o->f24;
    f28 = o->f28;
    b2c = o->b2c;
    b2d = o->b2d;
    b2e = o->b2e;
    b2f = o->b2f;
    b30 = o->b30;
    b31 = o->b31;
    b32 = o->b32;
    b33 = o->b33;
    return this;
}
KEEP_METHOD(Cell_51d050 *, Cell_51d050, FUN_51d050, (const Cell_51d050 *))

extern char g_5c210c[];
void FUN_450650(int *, int *);
int FUN_495500(int);
void FUN_428980(int, int, int);
void FUN_4ba9d0(int, int, int, const char *, int, float);

void FUN_4be0b0()
{
    int count;
    int unused;
    int sounds[4];
    char buf[0x10];
    int i;
    int y;
    sounds[0] = 0x2c004a;
    sounds[1] = 0x2c0047;
    sounds[2] = 0x2c0048;
    sounds[3] = 0x2c0049;
    FUN_450650(&unused, &count);
    i = 0;
    y = 0x14c;
    if (count >= 0)
    {
        do
        {
            int p = FUN_495500(i);
            if (p)
            {
                sprintf(buf, g_5c210c, p);
                FUN_428980(sounds[i], 5, 0);
                FUN_4ba9d0(9, 0x1d7, y, buf, 9, 1.0f);
            }
            i++;
            y += 0x11;
        } while (i <= count);
    }
}
KEEP_FUNCTION(FUN_4be0b0)

struct Text_m3m_48cbb0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    bool FUN_48cbb0();
};

struct Part_51bfd0
{
    void FUN_51bfd0();
};

struct Slot_4e3930
{
    void FUN_4e3930();
    char data[0x9e4];
};

struct Screen_4e4060
{
    char pad0[0x38];
    int count;
    char pad3c[0xf4 - 0x3c];
    Part_51bfd0 part;
    char padf5[0x130 - 0xf5];
    Text_m3m_48cbb0 list;
    char pad134[0x13e0 - 0x134];
    Slot_4e3930 slots[3];
    char closed;
    char pad318d[0x3194 - 0x318d];
    Text_m3m_48cbb0 title;
    char pad3198[0x4482 - 0x3198];
    char hasTitle;

    void FUN_4e36f0();
    void FUN_4e37a0();
    void FUN_4e4060();
};

void Screen_4e4060::FUN_4e4060()
{
    int i;
    list.v3();
    if (closed)
        return;
    if (hasTitle && title.FUN_48cbb0())
        FUN_4e36f0();
    if (list.FUN_48cbb0())
    {
        part.FUN_51bfd0();
        FUN_4e37a0();
        for (i = 0; i < count; i++)
        {
            if (i >= 3)
                break;
            slots[i].FUN_4e3930();
        }
    }
    title.v3();
}
KEEP_METHOD(void, Screen_4e4060, FUN_4e4060, ())
