// Game functions of the m3 share (record list rows).
#include "matching.h"

struct Text_m3hg
{
    virtual void v0();
    virtual void v1();
    void FUN_48ef40(int);
    void FUN_48e530(float, float);
    char data[0x48c - 4];
};

struct Sprite_m3hg
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Row_m3hg
{
    Text_m3hg text[7];
    Sprite_m3hg icon[3];
    char pad21b4[0x225c - 0x21b4];
};

struct Time_m3hg
{
    float value;
    const char *FUN_4eee50(int);
};

struct Rec_m3hg
{
    char name[0x18];
    int f18;
    int f1c;
    int f20;
    float f24;
    char pad28[0x104 - 0x28];
    float f104;
    float f108;
    int f10c;
    Time_m3hg time;
    char pad114[0x40c - 0x114];

    float FUN_447400();
};

struct Entry_m3hg
{
    int id;
    int rank;
    char flag;
    char pad9[3];
};

struct Gauge_4ef260
{
    float value;
    int f4;
    int level;

    __declspec(dllexport) Gauge_4ef260();
};

extern Rec_m3hg *g_7b17f0;
extern int g_7b17f8;
extern Rec_m3hg g_7c23e0;
extern char g_5cdcbc[];
extern char g_5cdcb8[];
extern char g_5cbf04[];
extern char g_6255d5[];
extern char g_626468[];
extern char g_62646c[];
extern char g_5cdc70[];
extern char g_5cdc68[];
extern char g_5cdc58[];
extern char g_5cdc50[];

const char *FUN_465eb0(int);
void FUN_48f280(Text_m3hg *, const char *, int, int, ...);
void FUN_449b30(unsigned short *, unsigned short *, unsigned short *, int *, int, int);

struct Board_m3hg
{
    char pad0[0x3c];
    int sel;
    int count;
    int top;
    char pad48[0xa08 - 0x48];
    Text_m3hg title;
    Text_m3hg hint;
    char b1320;
    char b1321;
    char b1322;
    char pad1323[0x3588 - 0x1323];
    char rows[0x9c94 - 0x3588];
    Entry_m3hg entries[1];

    void FUN_4e2150();
};

// NONMATCHING: register allocation differs: EXE keeps this in esi (spilled) and the row base in ebp, 3052 builds a second induction pointer to the third text
void Board_m3hg::FUN_4e2150()
{
    int i = 0;
    int y = 0;
    Row_m3hg *row = (Row_m3hg *)rows;
    do
    {
        int idx = top + i;
        if (!(idx == sel))
        {
            if (idx >= count)
                break;
            int id = entries[idx].id;
            if (id == g_7b17f8)
                g_7b17f0[id] = g_7c23e0;
            Rec_m3hg *r = &g_7b17f0[id];
            unsigned short h, m, s;
            int frac;
            FUN_449b30(&h, &m, &s, &frac, r->f10c, 0);
            FUN_48f280(&row->text[0], g_626468, 9, -1, r);
            FUN_48f280(&row->text[1], g_5cdc70, 9, 0xff3f474a, (double)r->FUN_447400());
            float ratio;
            if (0.0f >= r->f108)
            {
                FUN_48f280(&row->text[2], g_5cdcb8, 9, 0xff3f474a);
                ratio = 0.0f;
                if (r->f108 != 0.0f)
                    ratio = r->f104 / r->f108 * 1e+02f;
                FUN_48f280(&row->text[3], g_5cdcb8, 9, 0xff3f474a, (double)ratio);
            }
            else
            {
                FUN_48f280(&row->text[2], g_5cdc68, 9, 0xff3f474a, r->time.FUN_4eee50((int)r->time.value));
                ratio = 0.0f;
                if (r->f108 != 0.0f)
                    ratio = r->f104 / r->f108 * 1e+02f;
                FUN_48f280(&row->text[3], g_5cdc70, 9, 0xff3f474a, (double)ratio);
            }
            FUN_48f280(&row->text[4], g_5cdc58, 9, 0xff3f474a, h, m, s);
            FUN_48f280(&row->text[5], g_5cdc50, 9, 0xff3f474a, (double)r->f24);
            row->text[0].FUN_48ef40(3);
            row->text[1].FUN_48ef40(3);
            row->text[2].FUN_48ef40(3);
            row->text[3].FUN_48ef40(3);
            row->text[4].FUN_48ef40(3);
            row->text[5].FUN_48ef40(3);
            float fy = (float)y;
            row->icon[0].FUN_465860(0x44006a, r->f20, r->f20, 2, 0, fy - 1.2e+02f, -8.0f, 1.0f, 1.0f, 1.0f, 0);
            row->icon[0].FUN_465970();
            row->icon[1].FUN_465860(0x440077, r->f1c, r->f1c, 2, 0, fy - 137.0f, 44.0f, 1.0f, 1.0f, 1.0f, 0);
            row->icon[1].FUN_465970();
            row->icon[2].FUN_465860(0x440078, r->f18, r->f18, 2, 0, fy - 103.0f, 44.0f, 1.0f, 1.0f, 1.0f, 0);
            row->icon[2].FUN_465970();
        }
        else
        {
            Gauge_4ef260 g;
            FUN_48f280(&row->text[0], FUN_465eb0(0x218), 9, -1);
            FUN_48f280(&row->text[1], g_5cdcbc, 9, 0xff3f474a);
            FUN_48f280(&row->text[2], g_5cdcb8, 9, 0xff3f474a);
            FUN_48f280(&row->text[3], g_5cdcb8, 9, 0xff3f474a);
            FUN_48f280(&row->text[4], g_5cbf04, 9, 0xff3f474a);
            FUN_48f280(&row->text[5], g_5cbf04, 9, 0xff3f474a);
            FUN_48f280(&row->text[6], g_6255d5, 9, 0xff3f474a);
        }
        y += 480;
        i++;
        row++;
    } while (y < 1440);
    title.v1();
    title.FUN_48ef40(3);
    FUN_48f280(&title, g_626468, 9, 0xff3f474a, g_62646c);
    title.FUN_48e530(400.0f, 100.0f);
    hint.v1();
    b1320 = 0;
    b1321 = 0;
    b1322 = 0;
    if (top != sel)
    {
        Entry_m3hg *e = &entries[top];
        if (e->rank >= 0 || e->flag)
        {
            if (e->flag)
                b1321 = 1;
            else if (e->rank >= 0)
                b1322 = 1;
        }
    }
}
KEEP_METHOD(void, Board_m3hg, FUN_4e2150, ())
