#include "matching.h"
#include <stdlib.h>

struct Obj_48cbb0
{
    char FUN_48cbb0();
};

struct Obj_48cad0
{
    float FUN_48cae0();
    float FUN_48cad0();
};

struct Obj_48cac0
{
    void FUN_48cac0(int v);
};

struct Pos_48e260
{
    void FUN_4ed8a0(float a, float b);
};

struct List_4ed360
{
    int FUN_4ed810();
};

struct List_4eda60
{
    void FUN_4ed250();
};

struct List_4ed2a0
{
    void FUN_4ed2a0();
};

struct Menu_4def50
{
    int FUN_4def50();
};

struct Scr_4def10
{
    void FUN_4def10();
};

struct Obj_4942b0
{
    void FUN_4942b0();
};

struct Net_m3ha
{
    bool FUN_4164f0();
    bool FUN_48fc70(int flag);
};

struct Pad_m3ha
{
    char pad0[0x518];
    int f518;
};

struct Screen_m3ha
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int a);

    int f4;
    char pad8[0x34 - 0x8];
    int count;
    int state;
    char pad3c[0x500 - 0x3c];
    char member[0x17b0 - 0x500];
    char ready;
    char pad17b1[3];
    int step;

    int FUN_4df120();
};

extern int g_63aa6c;
extern int g_7d68d8;
extern int g_659948;
extern char g_84b21c;
extern char g_830c30;
extern char g_7d68ca;
extern Obj_4942b0 g_83612c;
extern Net_m3ha g_659930_ha;

Pad_m3ha *FUN_4035f0();
void FUN_454b00(int idx, char keep);

// NONMATCHING: shrink-wrapped ebx push and duplicated return tails differ
int Screen_m3ha::FUN_4df120()
{
    if (!((Obj_48cbb0 *)member)->FUN_48cbb0())
        return 0;
    if (ready)
    {
        if (!step)
        {
            int r = ((Menu_4def50 *)this)->FUN_4def50();
            if (r == 1)
            {
                int n = state - 1;
                int sel;
                if (n > 0 && n <= count)
                    sel = n - 1;
                else
                    sel = -1;
                if (g_63aa6c == 0)
                    g_7d68d8 = 6;
                else if (g_63aa6c == 1)
                    g_7d68d8 = 7;
                else if (g_63aa6c == 2)
                    g_7d68d8 = 8;
                g_659948 = sel;
                FUN_454b00(sel, 0);
                step = 2;
            }
            else if (r == 2 || r == 3)
            {
                step = 4;
                g_84b21c = r == 3;
                f4 = 0x1e;
            }
            else if (r == 4)
            {
                f4 = 0x1d;
                step = 4;
            }
        }
        return step;
    }
    ((Pos_48e260 *)&state)->FUN_4ed8a0(((Obj_48cad0 *)member)->FUN_48cad0(), ((Obj_48cad0 *)member)->FUN_48cae0() + 6.0f);
    ((Obj_48cac0 *)member)->FUN_48cac0((int)(((List_4ed360 *)&state)->FUN_4ed810() * 17.0f));
    if (FUN_4035f0()->f518 > 0)
        return 0;
    switch (v5(1))
    {
    case 0:
    {
        int r = ((Menu_4def50 *)this)->FUN_4def50();
        if (r)
            g_659930_ha.FUN_4164f0();
        switch (r)
        {
        case 1:
            if (g_830c30)
            {
                if (!g_7d68ca)
                {
                    g_7d68d8 = 2;
                    g_83612c.FUN_4942b0();
                }
                step = 0;
                ((Scr_4def10 *)this)->FUN_4def10();
                return 0;
            }
            if (g_659930_ha.FUN_48fc70(1))
                return 0;
            break;
        case 0:
            if (g_63aa6c == 0)
            {
                f4 = 1;
                step = 1;
                ((Scr_4def10 *)this)->FUN_4def10();
                return 0;
            }
            if (g_63aa6c == 1)
            {
                f4 = 6;
                step = 2;
                ((Scr_4def10 *)this)->FUN_4def10();
                return 0;
            }
            if (g_63aa6c == 2)
            {
                step = 2;
                ((Scr_4def10 *)this)->FUN_4def10();
                return 0;
            }
            break;
        case 2:
        case 3:
            if (g_830c30)
            {
                step = 4;
                g_84b21c = r == 3;
                f4 = 0x1e;
                ((Scr_4def10 *)this)->FUN_4def10();
                return 0;
            }
            if (g_659930_ha.FUN_48fc70(1))
                return 0;
            break;
        case 4:
            if (g_830c30)
            {
                f4 = 0x1d;
                step = 4;
                ((Scr_4def10 *)this)->FUN_4def10();
                return 0;
            }
            if (g_659930_ha.FUN_48fc70(1))
                return 0;
            break;
        }
        ((Scr_4def10 *)this)->FUN_4def10();
        return 0;
    }
    case 1:
        if (g_63aa6c == 0)
            step = 2;
        else if (g_63aa6c == 1)
        {
            f4 = 6;
            step = 2;
        }
        else if (g_63aa6c == 2)
            step = 2;
        ((Scr_4def10 *)this)->FUN_4def10();
        return 0;
    case 2:
        ((List_4eda60 *)&state)->FUN_4ed250();
        return 0;
    case 4:
        ((List_4ed2a0 *)&state)->FUN_4ed2a0();
        return 0;
    }
    return 0;
}

KEEP_METHOD(int, Screen_m3ha, FUN_4df120, ())

struct Options_m3ha
{
    char pad0[0x208];
    unsigned int flags;
};

struct App_m3ha
{
    Options_m3ha *FUN_535ef0();
};

struct Board_m3ha
{
    void FUN_51e140(int kind, int i, int a, int b, int c, int d, int e, unsigned short value, int j, int f, int g, int count);
};

struct Gears_m3ha
{
    char pad0[0xec];
    int gear;
    char padf0[0x334 - 0xf0];
    char manual;
    char pad335[0x33c - 0x335];
    Board_m3ha board;

    void FUN_4d94a0();
};

extern char g_85b317;
extern char g_85b318;
extern char g_85b324;



// NONMATCHING: this/base register roles (ebp/edi) swapped
void Gears_m3ha::FUN_4d94a0()
{
    int base = 0;
    g_85b317 = 0;
    g_85b324 = 0;
    g_85b318 = 0;
    int mode = (((App_m3ha *)FUN_4035f0())->FUN_535ef0()->flags >> 5) & 7;
    if (mode == 4)
    {
        if (manual)
        {
            if (gear < 5)
            {
                g_85b317 = 0;
                g_85b324 = 1;
                g_85b318 = 0;
                base = gear;
            }
            if (gear == 5)
            {
                g_85b317 = 0;
                g_85b324 = 1;
                g_85b318 = 1;
                base = 0;
            }
            if (gear <= 5)
                goto draw;
            g_85b324 = 1;
        }
        else
        {
            if (gear < 5)
            {
                g_85b317 = 0;
                g_85b324 = 0;
                g_85b318 = 0;
                base = gear;
            }
            if (gear == 5)
            {
                g_85b317 = 0;
                g_85b324 = 0;
                g_85b318 = 1;
                base = 0;
            }
            if (gear <= 5)
                goto draw;
            g_85b324 = 0;
        }
        g_85b317 = 1;
        g_85b318 = 0;
        base = gear - 6;
    }
    else if (mode == 5)
    {
        if (manual)
        {
            if (gear < 5)
            {
                g_85b317 = 0;
                g_85b324 = 1;
                g_85b318 = 0;
                base = gear;
                if (gear < 5)
                    goto draw;
            }
            g_85b317 = 1;
            g_85b324 = 1;
        }
        else
        {
            if (gear < 5)
            {
                g_85b317 = 0;
                g_85b324 = 0;
                g_85b318 = 0;
                base = gear;
                if (gear < 5)
                    goto draw;
            }
            g_85b317 = 1;
            g_85b324 = 0;
        }
        g_85b318 = 0;
        base = gear - 5;
    }
    else if (mode == 1)
    {
        g_85b324 = 0;
        g_85b317 = 0;
        if (gear == 5)
            g_85b318 = 1;
        else
            g_85b318 = 0;
    }
    else if (mode == 2 || mode == 3)
    {
        g_85b317 = 0;
        g_85b324 = 0;
        g_85b318 = 0;
    }
draw:
    for (int i = 0; i < 10; i++)
    {
        if (mode == 4 || mode == 5)
        {
            if (!g_85b317)
                board.FUN_51e140(6, i, 0, 0, 0, 0, 0, base, i, 0, 0, -1);
            else
                board.FUN_51e140(7, i, 0, 0, 0, 0, 0, base, i, 0, 0, -1);
        }
        else
        {
            g_85b318 = gear == 5;
            if (!g_85b317)
                board.FUN_51e140(6, i, 0, 0, 0, 0, 0, gear, i, 0, 0, -1);
            else
                board.FUN_51e140(7, i, 0, 0, 0, 0, 0, gear, i, 0, 0, -1);
        }
    }
}


struct Obj_4e1230
{
    void FUN_4e1230();
};

struct Screen_4e1680
{
    void FUN_4e1680();
};

struct List_48e490
{
    void FUN_48e440();
};

struct Game_4412c0
{
    int FUN_442ec0();
};

struct Rect_4dd590
{
    int a, b, c, d;
};

struct Obj_4dd590
{
    void FUN_4dd590(const Rect_4dd590 *r);
};

struct Part_m3hb
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Song_m3hb
{
    int id;
    int f4;
    char used;
    char pad9[3];
};

struct Vec3_m3hb
{
    float x;
    float y;
    float z;
};

struct Select_m3hb
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int a);

    int next;
    char pad8[0x36 - 0x8];
    char busy;
    char pad37[0x3c - 0x37];
    int count;
    int pad40;
    int sel;
    int cur;
    char pad4c[0x578 - 0x4c];
    int mode;
    char pad57c[0x1323 - 0x57c];
    char played;
    char pad1324[0x9c94 - 0x1324];
    Song_m3hb songs[16];
    Part_m3hb list;
    char pad9d58[0xb004 - 0x9d58];
    int state;
    char padb008[0xb016 - 0xb008];
    char preview;
    char padb017[0xb040 - 0xb017];
    Part_m3hb player;
    char padb044[0xc2f0 - 0xb044];
    char bar[4];

    int FUN_4e17e0();
    void FUN_4e16a0();
    int FUN_4e1cf0(Vec3_m3hb *out);
};

extern int g_7b17f8;
extern char g_698af9;
extern char g_84b214;
extern char g_7c27d4;
extern Obj_4dd590 g_7c23e0_hb;

void FUN_416500(int);
void FUN_448520(int);
void FUN_416420();
void FUN_4164d0();
const char *FUN_465eb0(int);

// NONMATCHING: EXE pushes ebp up front and keeps 1 in ebx for the mode stores (3052 shrink-wraps and uses sbb)
int Select_m3hb::FUN_4e1cf0(Vec3_m3hb *out)
{
    if (busy)
    {
        int r = FUN_4e17e0();
        player.v2();
        if (r == -1)
        {
            busy = 0;
            player.v4();
            ((List_48e490 *)bar)->FUN_48e440();
            return 0;
        }
        if (r == 1)
        {
            busy = 0;
            player.v4();
            ((List_48e490 *)bar)->FUN_48e440();
            played = 1;
            FUN_416500(songs[sel].id);
            if (songs[sel].id == g_7b17f8)
            {
                if (sel > 0)
                {
                    sel--;
                    FUN_448520(songs[sel].id);
                }
                else
                {
                    sel++;
                    if (count == sel)
                        FUN_448520(-1);
                    else
                        FUN_448520(songs[sel].id);
                }
            }
            FUN_416420();
            v4();
            v1();
            return 0;
        }
        return 0;
    }
    list.v2();
    switch (v5(1))
    {
    case 0:
        switch (state)
        {
        case 0:
            if (songs[sel].used)
                return 0;
            FUN_448520(songs[sel].id);
            if (count == sel)
            {
                g_7c27d4 |= 1;
                g_7c23e0_hb.FUN_4dd590((const Rect_4dd590 *)FUN_465eb0(0x219));
                next = 0x18;
                mode = 4;
            }
            else if (sel != cur)
            {
                next = 1;
                if (((Game_4412c0 *)FUN_4035f0())->FUN_442ec0())
                    mode = 3;
                else
                    mode = 1;
            }
            else if (!((Game_4412c0 *)FUN_4035f0())->FUN_442ec0())
            {
                mode = 1;
                next = 1;
            }
            else
                mode = 2;
            FUN_4164d0();
            ((Screen_4e1680 *)this)->FUN_4e1680();
            out->x = 0.0f;
            out->y = -38.0f;
            out->z = -380.0f;
            ((Obj_4e1230 *)this)->FUN_4e1230();
            return 0;
        case 1:
            next = 0x18;
            mode = 4;
            g_84b214 = 1;
            if (songs[sel].id != g_7b17f8)
            {
                g_698af9 = (char)g_7b17f8;
                FUN_448520(songs[sel].id);
            }
            out->x = 0.0f;
            out->y = -38.0f;
            out->z = -380.0f;
            ((Screen_4e1680 *)this)->FUN_4e1680();
            ((Obj_4e1230 *)this)->FUN_4e1230();
            return 0;
        case 2:
            preview = 1;
            FUN_4e16a0();
            busy = 1;
            return 0;
        }
        return 0;
    case 1:
        return 2;
    case 2:
        ((List_4eda60 *)&state)->FUN_4ed250();
        return 0;
    case 4:
        ((List_4ed2a0 *)&state)->FUN_4ed2a0();
        return 0;
    }
    return 0;
}

KEEP_METHOD(int, Select_m3hb, FUN_4e1cf0, (Vec3_m3hb *))

struct D3DXMATRIX
{
    float m[16];
};

extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);

struct Pt_m3ha
{
    float x;
    float y;
};

extern int g_8420fc;
extern int g_8420e0;
extern int g_8420e4;
extern int g_8420e8;
extern int g_8420ec;
extern int g_8420f0;
extern int g_8420f4;
extern int g_8420b0[];
extern int g_8420b4[];
extern Pt_m3ha g_842050[];
extern int g_6840f0;
extern int g_6840ec;
extern float g_6840f4;

void FUN_428770(int h, int mode);
void FUN_4285a0(int h);
int FUN_428440(int id, int a, int b, int c);
void FUN_428800(int h, float v);
void FUN_4287b0(int h, const D3DXMATRIX *m);
int FUN_428460(int id, int a, int b, int c, int d);
int FUN_428320(int id, int a, int b);

// NONMATCHING: register allocation differs (EXE keeps 1 in ebx and the waypoint offset in ecx)
void FUN_4ae960()
{
    D3DXMATRIX m;
    float sp;
    if (g_8420fc)
        return;
    int i = g_8420e0;
    if ((-9e+03f) > g_842050[i + 1].x)
    {
        g_842050[i + 1] = g_842050[i];
        g_8420fc = 1;
        FUN_428770(g_8420f4, 2);
        i = g_8420e0;
    }
    int n = g_8420e8;
    int s = g_8420e4;
    if (g_6840f0 != -1)
    {
        int lim;
        if (!g_6840ec)
            lim = g_6840f0 * 2;
        else
            lim = g_6840f0 * 2 + 1;
        if (i >= lim && ((float)s / n >= g_6840f4 || i > lim))
        {
            g_8420fc = 1;
            FUN_428770(g_8420ec, 2);
            FUN_428770(g_8420f4, 2);
            return;
        }
    }
    if (s == n - 14 && !((-9e+03f) > g_842050[i + 2].x) && !g_8420fc)
    {
        int a;
        int b;
        switch (g_8420b4[i])
        {
        case 0:
            if (!(g_8420b0[i] == 2))
            {
                sp = 1.0f;
                a = 0x3d;
                b = 0x4b;
            }
            else
            {
                sp = -1.0f;
                a = 0x97;
                b = 0xa5;
            }
            break;
        case 1:
            sp = -1.0f;
            a = 0x3d;
            b = 0x4b;
            break;
        case 2:
            sp = 1.0f;
            a = 0x97;
            b = 0xa5;
            break;
        default:
            a = *(int *)&sp;
            b = *(int *)&sp;
            break;
        }
        FUN_4285a0(g_8420ec);
        g_8420ec = FUN_428440(g_8420f0, 4, a, b);
        FUN_428800(g_8420ec, sp);
        n = g_8420e8;
        s = g_8420e4;
        i = g_8420e0;
    }
    float t = (float)s / n;
    float x = (g_842050[i + 1].x - g_842050[i].x) * t + g_842050[i].x;
    D3DXMatrixTranslation(&m, x, 0.0f - ((g_842050[i + 1].y - g_842050[i].y) * t + g_842050[i].y), 0.0f);
    FUN_4287b0(g_8420ec, &m);
    if (!g_8420e4 && i < 9)
    {
        int a;
        int b;
        switch (g_8420b0[g_8420e0])
        {
        case 1:
            a = 0x29;
            b = 0x50;
            break;
        case 2:
            a = 0x51;
            b = 0x78;
            break;
        default:
            a = 1;
            b = 0x28;
            break;
        }
        int h = FUN_428460(0x34001b, 2, 1, a, b);
        FUN_4287b0(h, &m);
        g_8420f4 = h;
        if (i && i % 2 == 0)
            FUN_4287b0(FUN_428320(0x34001c, 3, 0), &m);
    }
    if (++g_8420e4 >= g_8420e8 - 1)
    {
        int k = ++g_8420e0;
        int a;
        int b;
        switch (g_8420b0[k])
        {
        case 0:
            a = 0x5b;
            b = 0x95;
            break;
        case 1:
            a = 1;
            b = 0x3c;
            break;
        case 2:
            a = 0xb5;
            b = 0xf0;
            break;
        default:
            return;
        }
        Pt_m3ha *p = &g_842050[k];
        FUN_4285a0(g_8420ec);
        g_8420ec = FUN_428440(g_8420f0, 4, a, b);
        g_8420e4 = 0;
        D3DXMatrixTranslation(&m, p->x, 0.0f - p->y, 0.0f);
        FUN_4287b0(g_8420ec, &m);
    }
}

KEEP_FUNCTION(FUN_4ae960)

struct Text_m3hc
{
    void FUN_465250();
    void FUN_465860(int a, int b, int c, int layer, int d, float x, float y, float sx, float sy, float sz, int e);
    void FUN_465970();
};

struct Cursor_m3hc
{
    void FUN_51f580(float x, float y, int w, int layer);
    void FUN_51f6a0(int on);
    void FUN_51f5b0();
};

struct Label_m3hc
{
    void FUN_4edcc0(int x, int y);
    void FUN_4f1ce0(int layer);
    void FUN_4edce0(int w);
    void FUN_4edb90();
};

struct Item_m3hc
{
    char pad0[4];
    int off;
    int enabled;
    char padc[0x10 - 0xc];
    int kind;
    Text_m3hc text;
    char pad15[0xb4 - 0x15];
    Cursor_m3hc cursor;
    char padb5[0xe8 - 0xb5];
    Label_m3hc label;
    char pade9[0x174 - 0xe9];
    Item_m3hc *next;
};

struct Frame_m3hc
{
    int a;
    int b;
    int c;
};

struct List_m3hc
{
    int sel;
    int count;
    Item_m3hc *head;
    Frame_m3hc *frames;
    char horiz;
    char down;
    char hidden;
    char nocursor;
    char pad14;
    char arrows;
    char pad16[2];
    float width;
    float step;
    float x;
    float y;
    int layer;
    int indent;
    char scroll;
    char pad31[3];
    int top;
    int visible;

    void FUN_4ed3e0();
};

float FUN_4af500();
void FUN_42d280(int id, int x, int y, int a, float layer, int colour);

// NONMATCHING: stack slots of the next pointer and the arrow x swapped; loop rotation differs
void List_m3hc::FUN_4ed3e0()
{
    float cx = x;
    float cy = y;
    if (scroll)
    {
        if (top + visible <= sel)
        {
            if (sel < count)
                top++;
        }
        else if (sel < top)
            top--;
        else if (top < 0)
            top = 0;
    }
    else
    {
        visible = 0x60;
        top = 0;
    }
    float ax = cx - 10.0f;
    int drawn = 0;
    int skipped = 0;
    int alpha = abs((int)FUN_4af500() * 4 % 256 - 128) + 127;
    if (arrows && top && !hidden)
        FUN_42d280(0x3004b, (int)ax, (int)(cy + 2.0f), 0, layer + 1.0f, alpha << 24 | 0xffffff);
    int i = 0;
    for (Item_m3hc *n = head; n;)
    {
        Item_m3hc *next = n->next;
        n->text.FUN_465250();
        if (i >= top && i < top + visible)
        {
            if (n->enabled && !hidden)
            {
                drawn++;
                if (horiz)
                {
                    if (n->kind == -1)
                    {
                        n->label.FUN_4edcc0((int)(n->off + cx + 7.0f), (int)cy);
                        n->label.FUN_4f1ce0(layer + 1);
                        n->label.FUN_4edce0((int)(width - 14.0f));
                        n->label.FUN_4edb90();
                    }
                    else
                    {
                        Frame_m3hc *f = &frames[n->kind];
                        n->text.FUN_465860(f->a, f->b, f->c, layer + 1, 1, width * 0.5f + cx - 320.0f - indent + n->off, cy + 7.0f - 240.0f, 1.0f, 1.0f, 1.0f, 0);
                        n->text.FUN_465970();
                    }
                    n->cursor.FUN_51f580((float)((int)cx + n->off), (float)(int)cy, (int)(width - n->off), layer);
                    if (i == sel && !nocursor)
                    {
                        n->cursor.FUN_51f6a0(1);
                        n->cursor.FUN_51f5b0();
                    }
                    else
                    {
                        n->cursor.FUN_51f6a0(0);
                        n->cursor.FUN_51f5b0();
                    }
                }
                else
                {
                    int on = (i == sel) + 1;
                    n->text.FUN_465860(frames[n->kind].a, on, on, layer + 1, 1, n->off + cx, cy, 1.0f, 1.0f, 1.0f, 0);
                    n->text.FUN_465970();
                }
                if (down)
                    cy += step;
                else
                    cx += step;
            }
            else
                skipped++;
        }
        else if (!n->enabled || hidden)
            skipped++;
        i++;
        n = next;
    }
    if (arrows && i - skipped > top + drawn && !hidden)
        FUN_42d280(0x3004b, (int)ax, (int)cy, 2, layer + 1.0f, alpha << 24 | 0xffffff);
}

KEEP_METHOD(void, List_m3hc, FUN_4ed3e0, ())
