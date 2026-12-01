// Game functions from 0x482f20 upwards (thirty-third batch).
#include "matching.h"

void FUN_440d90();
void FUN_42deb0(int, int);
int FUN_42df90();
int FUN_427700(int);
void FUN_429920(int, int);
int FUN_4299a0();
int FUN_46bbe0(int);
void FUN_448ad0(int, int);
int FUN_448980();
void FUN_440110(int, int);
void FUN_49ba50();
void FUN_44c0b0();
void FUN_4b7630();
void FUN_49ba80();
void FUN_440200(int);
int FUN_45a920();
void FUN_43f8c0(int);
int FUN_43f980();
void FUN_43f990(int);
extern int g_83037c;
extern int g_830368;
extern int g_830380;
extern int g_655b5c;
extern int g_655b5c_arr[];
extern unsigned char g_79fb4c;

struct Sel_48ae90
{
    int *list;
    int f4;
    char pad8[2];
    unsigned char fa;
    char padb[0xa];
    signed char f15;
};
extern Sel_48ae90 *g_799c28;

inline bool ready_48ae90()
{
    if ((g_79fb4c & 3) == 0 || ((g_79fb4c & 3) != 1 && (g_799c28->fa & 2)))
        return true;
    return false;
}

// NONMATCHING: the EXE keeps the ready flag in dl and compares it with 1
void FUN_48ae90()
{
    FUN_440d90();
    g_83037c++;
    switch (g_830368)
    {
    case 0:
        FUN_42deb0(0x2e, 8);
        FUN_42deb0(0x12, 8);
        FUN_42deb0(0x15, 8);
        FUN_42deb0(0x2f, 2);
        g_830368 = 1;
    case 1:
        if (!FUN_42df90() || FUN_427700(0))
            break;
        FUN_429920(0x2f, 2);
        FUN_429920(0x2e, 9);
        if (!FUN_4299a0())
            break;
        g_830368 = 2;
    case 2:
        FUN_448ad0(FUN_46bbe0(0), 8);
        g_830368 = 3;
    case 3:
        if (!FUN_448980())
            break;
    case 4:
    case 5:
        g_830368 = 6;
    case 6:
        FUN_440110(4, g_655b5c);
        FUN_440110(0x17f, 0x17);
        FUN_49ba50();
        FUN_44c0b0();
        FUN_4b7630();
        g_830368 = 7;
    case 7:
    {
        if (g_830380)
            FUN_49ba80();
        if ((g_79fb4c & 3) == 2)
        {
            Sel_48ae90 *s = g_799c28;
            if (s->fa & 1)
            {
                FUN_440200(4);
                s->f4 = s->list[s->f15];
                FUN_440110(4, g_655b5c_arr[s->f4]);
            }
        }
        int r = FUN_45a920();
        if (ready_48ae90() != true || !r)
            break;
    }
    case 8:
        g_830368 = 9;
    case 9:
        FUN_43f8c0(0xb);
        break;
    }
    if (FUN_43f980())
        FUN_43f990(0xc);
}
KEEP_FUNCTION(FUN_48ae90)

extern char g_65e72c[];
extern char g_65e748[];
extern char g_65e818[];
extern char g_65e848[];
extern char g_65e860[];
extern char g_65e880[];
extern char g_65e898[];
extern char g_65e940[];
extern char g_65e968[];
extern char g_65e988[];
extern char g_65e9a0[];
extern char g_65e9d0[];
extern char g_65e9e8[];
extern char g_65ea00[];
extern int g_8360e8;
extern int g_8360d8[];
int FUN_465eb0(int);

struct Bar_4931e0
{
    char pad0[0x14];

    void FUN_446120(const void *, int, int, int);
    void FUN_4461e0(int);
    int FUN_4461d0();
    int FUN_4461c0();
};

struct Txt_4931e0
{
    char pad0[0x8c];

    void FUN_4edaf0(int, int, int, int, unsigned int);
    void FUN_4f1ce0(int);
};

struct Scr_4931e0
{
    char pad0[0x4f];
    char f4f;
    char pad50[0x9d8 - 0x50];
    Bar_4931e0 bars[10];
    Txt_4931e0 txts[10];
    char pad[0x22cc - 0xaa0 - 10 * 0x8c];
    char f22cc;

    void FUN_4931e0();
};

void Scr_4931e0::FUN_4931e0()
{
    const void *tbl;
    int n;
    int i;
    for (i = 0; i < 10; i++)
    {
        switch (i)
        {
        case 0:
            tbl = g_65e72c;
            n = 3;
            break;
        case 1:
            tbl = g_65e748;
            n = 0x1a;
            break;
        case 2:
            tbl = g_65e818;
            n = 6;
            break;
        case 3:
            tbl = g_65e848;
            n = 3;
            break;
        case 4:
            tbl = g_65e860;
            n = 4;
            break;
        case 5:
            switch (g_8360e8)
            {
            default:
                tbl = g_65e880;
                n = 3;
                break;
            case 1:
                tbl = g_65e880;
                n = 3;
                break;
            case 2:
                tbl = g_65e898;
                n = 0x15;
                break;
            case 3:
                tbl = g_65e940;
                n = 5;
                break;
            case 4:
                tbl = g_65e968;
                n = 4;
                break;
            }
            break;
        case 6:
            tbl = g_65e988;
            n = 3;
            break;
        case 7:
            if (((Bar_4931e0 *)((char *)this + 0xa50))->FUN_4461c0() != 3)
            {
                tbl = g_65e9a0;
                n = 6;
            }
            else
            {
                tbl = g_65e9d0;
                n = 3;
            }
            break;
        case 8:
            tbl = g_65e9e8;
            n = 3;
            break;
        case 9:
            tbl = g_65ea00;
            n = 3;
            break;
        }
        Bar_4931e0 *bar = &bars[i];
        bar->FUN_446120(tbl, n, 0, 10);
        bar->FUN_4461e0(g_8360d8[i]);
        Txt_4931e0 *t = &txts[i];
        t->FUN_4edaf0(FUN_465eb0(bar->FUN_4461d0()), 0x140, (int)(i * 17.0f), 0x86, 0xff3f474a);
        t->FUN_4f1ce0(10);
    }
    f22cc = 0;
    f4f = 0;
}
KEEP_METHOD(void, Scr_4931e0, FUN_4931e0, ())
