#include "matching.h"

struct Mode_445500
{
    virtual ~Mode_445500();
    virtual char v1();
    virtual int v2();
};

struct List_445500
{
    Mode_445500 *items[32];
    int count;

    void FUN_441410(int index);
};

struct Menus_445500
{
    void FUN_447000(char on, char force);
    void FUN_4470f0();
};

struct Loader_83039c
{
    void FUN_48bf20();
};

struct Pad_445500
{
    void FUN_4edce0(int);
};

struct Game_445500
{
    int state;
    char pad4[0x284 - 4];
    Mode_445500 *stack[0x80];
    int count;
    char pad488[0x498 - 0x488];
    List_445500 list;
    Menus_445500 menus;

    void FUN_441200(Mode_445500 *m);
    Mode_445500 *FUN_443eb0(int id);
    void FUN_443c30();
    void FUN_444e10();
    void FUN_440ef0();
    void FUN_445500();
};

extern Loader_83039c g_83039c_l;
extern Pad_445500 g_659930_g;
extern int g_631b38;
extern char g_6319a1;
extern char g_7b17ec;
extern int g_7b17f8;
extern unsigned char g_7c27d4;
extern char g_59daec[];
extern char g_62563c[];
extern char g_844a08[];
void FUN_42deb0(int, int);
int FUN_42df90();
void FUN_429920(int, int);
int FUN_4299a0();
void FUN_4176d0();
int FUN_428320(int, int, int);
void FUN_4afea0(int);
int FUN_448980();
bool FUN_49e580();
void *FUN_4239c0(const char *, const char *);
void FUN_423cb0(char *, int, int, void *);
void FUN_423bd0(void *);
int FUN_427700(int);
void FUN_496170();
void FUN_4e85e0();
char FUN_496180();
char FUN_4e8620();
int FUN_428880(int index);
void FUN_4285a0(int index);
void FUN_4999f0();
void FUN_401000(int, int, int);
void FUN_48c370();
void FUN_416420();

void Game_445500::FUN_445500()
{
    if (state >= 3 && list.count > 0)
    {
        if (list.items[0]->v2() == 2)
        {
            FUN_441200(list.items[0]);
            list.FUN_441410(0);
        }
        return;
    }
    switch (state)
    {
    case 0:
        menus.FUN_447000(0, 0);
        FUN_42deb0(0x47, 2);
        state = 1;
        return;
    case 1:
        menus.FUN_447000(0, 0);
        if (!FUN_42df90())
            return;
        FUN_429920(0x47, 2);
        state = 2;
        return;
    case 2:
        if (!FUN_4299a0())
            return;
        FUN_4176d0();
        g_631b38 = FUN_428320(0x470000, 0, 1);
        FUN_4afea0(1);
        state = 3;
    case 3:
        g_83039c_l.FUN_48bf20();
        state = 4;
        return;
    case 4:
        if (!FUN_448980())
            return;
        state = 5;
    case 5:
        if (!FUN_49e580())
            return;
        FUN_42deb0(0x44, 9);
        state = 6;
        return;
    case 6:
    {
        if (!FUN_42df90())
            return;
        void *f = FUN_4239c0(g_59daec, g_62563c);
        if (f)
        {
            FUN_423cb0(g_844a08, 0xb0, 0x80, f);
            FUN_423bd0(f);
        }
        if (FUN_427700(0))
            return;
        FUN_496170();
        FUN_4e85e0();
        FUN_429920(0x44, 9);
        state = 7;
    }
    case 7:
        if (!FUN_4299a0())
            return;
        if (!FUN_496180())
            return;
        if (!FUN_4e8620())
            return;
        state = 8;
    case 8:
        if (!FUN_448980())
            return;
        state = 9;
    case 9:
        state = 10;
    case 10:
        state = 11;
    case 11:
        state = 12;
    case 12:
        if (g_6319a1)
        {
            if (FUN_428880(g_631b38) != 3)
                return;
            FUN_4285a0(g_631b38);
        }
        FUN_4999f0();
        menus.FUN_4470f0();
        menus.FUN_447000(0, 0);
        if (g_7b17ec)
        {
            FUN_444e10();
            FUN_401000(0, 0x1e, 1);
        }
        else
        {
            Mode_445500 *m = FUN_443eb0(0);
            if (!m)
                return;
            if (!m->v1())
            {
                FUN_441200(m);
                FUN_443c30();
                return;
            }
            stack[count] = m;
            count++;
        }
        g_6319a1 = 0;
        FUN_440ef0();
        FUN_48c370();
        g_659930_g.FUN_4edce0(2);
        state = 13;
    case 13:
        if (g_7b17f8 != -1 && (g_7c27d4 & 2))
            FUN_416420();
        state = 14;
    }
}

KEEP_METHOD(void, Game_445500, FUN_445500, ())
