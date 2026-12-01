#include "matching.h"

struct Sprite_443110
{
    char pad0[8];
    int handle;
    char padc[0xa0 - 0xc];

    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha,
                    int shared);
    void FUN_465970();
    void FUN_465250();
    void FUN_4659f0();
    int FUN_4652e0();
};

struct Game_443110
{
    char pad0[0xba8];
    Sprite_443110 title_sprite;
    Sprite_443110 hint_sprite;
    int title;
    int shown_title;
    char has_title;
    char title_up;

    void FUN_441370();
    void FUN_443110();
};

void Game_443110::FUN_443110()
{
    if (has_title)
    {
        if (title != -1 && !title_up)
        {
            title_sprite.FUN_465250();
            title_sprite.FUN_465860(shown_title, 0x14, 0, 6, 3, 0, 0, 1.0f, 1.0f, -1.0f, 0);
            title_sprite.FUN_465970();
            title_up = 1;
        }
        title_sprite.FUN_4659f0();
        hint_sprite.FUN_4659f0();
        FUN_441370();
        if (!title_sprite.FUN_4652e0())
            return;
        if (title_up)
        {
            hint_sprite.FUN_465250();
            title_sprite.FUN_465250();
            title_sprite.FUN_465860(title, 0, 0x14, 6, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            title_sprite.FUN_465970();
            shown_title = title;
            title = -1;
            title_up = 0;
            return;
        }
        title_sprite.FUN_465250();
        title_sprite.FUN_465860(shown_title, 0x19, 0x96, 6, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        title_sprite.FUN_465970();
        if (hint_sprite.handle == -1)
        {
            hint_sprite.FUN_465860(0x4400d3, 0, 0xf, 6, 5, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            hint_sprite.FUN_465970();
        }
    }
    else
    {
        title_sprite.FUN_465250();
        hint_sprite.FUN_465250();
    }
}

KEEP_METHOD(void, Game_443110, FUN_443110, ())

struct Mode_445810
{
    int FUN_564c90();
};

struct Menus_445810
{
    char FUN_446f30(int key, char v);
};

struct Game_445810
{
    char pad0[0x218];
    int mode;
    int next_mode;
    char depth;
    char a[32];
    char b[32];
    char pad261[0x284 - 0x261];
    Mode_445810 *stack[0x80];
    int count;
    Mode_445810 *current;
    char started;
    char pad48d[0x518 - 0x48d];
    int busy;
    Menus_445810 menus;

    void FUN_444fe0(int id);
    void FUN_443fa0(int id);
    void FUN_445810();
};

Game_445810 *FUN_4035f0_g();
char FUN_4999c0();
int FUN_450240();
unsigned int FUN_4536f0(unsigned int bits);
void FUN_43f9e0(int);
void FUN_440930();
extern int g_78026c;
extern int g_780258;
extern char g_7d68bc;
extern int g_63aa6c;

// NONMATCHING: the EXE keeps the constant 2 in ebx
void Game_445810::FUN_445810()
{
    int key = -1;
    Game_445810 *g = FUN_4035f0_g();
    if (g->current && g->started && g->current->FUN_564c90() == 0x1b)
        return;
    if (busy > 0)
        return;
    if (FUN_4999c0())
        return;
    if (FUN_450240() == 7)
        return;
    if (FUN_450240() == 6)
        return;
    if (FUN_4536f0(0x20))
    {
        if (mode == 2)
            menus.FUN_446f30(0x4000, 1);
        key = 0x4000;
    }
    else if (FUN_4536f0(0x10))
    {
        if (mode == 2)
            menus.FUN_446f30(0x8000, 1);
        key = 0x8000;
    }
    if (mode == 2 && b[depth] && key != -1 && key == 0x4000)
    {
        if (stack[count - 1]->FUN_564c90() != 0x15)
            FUN_444fe0(0x15);
        return;
    }
    if (!a[depth] || key != 0x8000)
        return;
    if (mode == 3)
    {
        if (g_78026c != 0x10 && g_78026c != 0xa)
            return;
        FUN_43f9e0(1);
        if (g_780258 != 4)
            FUN_440930();
        if (g_78026c != 0xa && g_78026c != 0x12)
            next_mode = 0x12;
    }
    if (current && (current->FUN_564c90() == 0x20 || current->FUN_564c90() == 0x16 ||
                    current->FUN_564c90() == 0x21))
        return;
    if (g_7d68bc)
        FUN_443fa0(0x21);
    else
    {
        g_63aa6c = 2;
        FUN_443fa0(0x16);
    }
}

KEEP_METHOD(void, Game_445810, FUN_445810, ())

#pragma pack(push, 1)
struct Invite_988f58
{
    int kind;
    int pad4;
    int a;
    int b;
    char name[0x11];
    int c;
    int d;
    char seen;
    char pad2a[6];
};
#pragma pack(pop)

struct Lobby_988f40
{
    int pad0;
    int state;
    char pad8[0x18 - 8];
    Invite_988f58 invites[20];
    int busy;

    char FUN_434de0();
};

struct Game_445a50
{
    char pad0[0x218];
    int mode;
    char pad21c[0x494 - 0x21c];
    char queued;

    char FUN_441260();
    void FUN_4459f0(char queue);
    void FUN_445a50();
};

Game_445a50 *FUN_4035f0_m();
extern Lobby_988f40 g_988f40_l;
extern char g_7d68d2;
extern char g_7d68cb;
extern char g_98a5f4;
extern int g_989320;
extern int g_989324;
extern int g_989328;
extern int g_98932c;
int FUN_465eb0(int i);
char FUN_492690(int a, const char *text, int id, int b);
int sprintf(char *, const char *, ...);

// NONMATCHING: invite fields are loaded before the global stores (0.94 once FUN_465eb0 is no-GL)
void Game_445a50::FUN_445a50()
{
    char buf[0x400];
    if (g_7d68d2 || !g_7d68bc || FUN_4035f0_m()->mode != 2 || !g_988f40_l.FUN_434de0() || queued ||
        FUN_441260() || g_7d68cb || g_988f40_l.state == 1 || g_988f40_l.busy || g_98a5f4)
        return;
    for (int i = 0; i < 20; i++)
    {
        if (g_988f40_l.invites[i].seen)
            continue;
        g_988f40_l.invites[i].seen = 1;
        g_98a5f4 = 1;
        switch (g_988f40_l.invites[i].kind)
        {
        case 5:
            g_989320 = g_988f40_l.invites[i].a;
            g_989324 = g_988f40_l.invites[i].b;
            g_989328 = g_988f40_l.invites[i].c;
            g_98932c = g_988f40_l.invites[i].d;
        {
            const char *fmt = (const char *)FUN_465eb0(0x341);
            sprintf(buf, fmt, g_988f40_l.invites[i].name);
        }
            FUN_492690(1, buf, -1, 10);
            FUN_4459f0(0);
            return;
        case 1:
            g_989320 = g_988f40_l.invites[i].a;
            g_989324 = g_988f40_l.invites[i].b;
        {
            const char *fmt = (const char *)FUN_465eb0(0x340);
            sprintf(buf, fmt, g_988f40_l.invites[i].name);
        }
            FUN_492690(0, buf, -1, 10);
            FUN_4459f0(0);
            return;
        }
    }
}

KEEP_METHOD(void, Game_445a50, FUN_445a50, ())

struct Mode_4440f0
{
    virtual ~Mode_4440f0();
    virtual char v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual int v6(int id);
    virtual char v7(int id);

    int FUN_564c90();
    char FUN_48d870(void *p);
};

struct Menus_4440f0
{
    void FUN_4464f0();
};

struct Game_4440f0
{
    char pad0[0x220];
    char depth;
    char a[32];
    char b[32];
    char pad261[0x498 - 0x261];
    Mode_4440f0 *items[32];
    int count;
    Menus_4440f0 menus;

    Mode_4440f0 *FUN_443420(int id);
    Mode_4440f0 *FUN_4440f0(int id);
};

// NONMATCHING: the insert loop is strength-reduced to a pointer here, indexed in the EXE
Mode_4440f0 *Game_4440f0::FUN_4440f0(int id)
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (items[i]->FUN_564c90() == id)
            return 0;
    }
    for (i = 0; i < count; i++)
    {
        if (items[i]->v7(id))
            return 0;
    }
    int pos = -1;
    for (i = 0; i < count; i++)
        pos = items[i]->v6(id);
    Mode_4440f0 *m = 0;
    switch (pos)
    {
    case -1:
    case 0:
        m = FUN_443420(id);
        items[count] = m;
        count++;
        break;
    case 1:
    {
        m = FUN_443420(id);
        count++;
        int at = i - 1;
        for (int k = count - 1; k > at; k--)
            items[k] = items[k - 1];
        items[at] = m;
        break;
    }
    case 2:
        m = FUN_443420(id);
        items[i - 1]->FUN_48d870(m);
        break;
    }
    if (m && !m->v1())
    {
        m->v4();
        delete m;
        if (depth > 0)
        {
            a[depth] = 0;
            b[depth] = 0;
            depth--;
            menus.FUN_4464f0();
        }
        m = 0;
    }
    return m;
}

KEEP_METHOD(Mode_4440f0 *, Game_4440f0, FUN_4440f0, (int))

struct Mode_445160
{
    int FUN_564c90();
};

struct List_445160
{
    Mode_445160 *items[32];
    int count;

    void FUN_441410(int index);
};

struct Game_445160
{
    char pad0[0x218];
    int mode;
    int next_mode;
    char pad220[0x490 - 0x220];
    Mode_445160 *next;
    char queued;
    char pad495[3];
    List_445160 list;

    void FUN_444f40();
    void FUN_442fd0();
    void FUN_4430b0();
    void FUN_441200(Mode_445160 *m);
    char FUN_443060();
    int FUN_445160(int cmd, char close);
};

char FUN_43f9c0();
void FUN_4409c0();
int FUN_43f8f0();

int Game_445160::FUN_445160(int cmd, char close)
{
    if (close)
    {
        switch (cmd)
        {
        case 1:
            FUN_4430b0();
            break;
        case 2:
            FUN_441200(next);
            next = 0;
            queued = 0;
            break;
        case 3:
            FUN_441200(list.items[0]);
            list.FUN_441410(0);
            break;
        }
        if (mode == 3 && !FUN_443060())
        {
            while (FUN_43f9c0() == 1)
                FUN_4409c0();
            FUN_43f9e0(0);
            if (g_78026c == 0x12 && next_mode == -1)
            {
                if (FUN_43f8f0() == 0x12)
                    next_mode = 0x10;
                else
                    next_mode = FUN_43f8f0();
            }
        }
    }
    else
    {
        switch (cmd)
        {
        case 0:
            FUN_444f40();
            FUN_442fd0();
            return 0;
        case 1:
            FUN_4430b0();
            FUN_442fd0();
            return 0;
        case 2:
            FUN_441200(next);
            next = 0;
            queued = 0;
            FUN_442fd0();
            return 0;
        case 3:
            if (list.items[0]->FUN_564c90() == 0x46 || list.items[0]->FUN_564c90() == 0x48 ||
                list.items[0]->FUN_564c90() == 0x47)
                FUN_4430b0();
            FUN_441200(list.items[0]);
            list.FUN_441410(0);
            break;
        }
        FUN_442fd0();
        return 0;
    }
    return 0;
}

KEEP_METHOD(int, Game_445160, FUN_445160, (int, char))

struct Obj_447520
{
    bool FUN_4474e0(int bit);
    bool FUN_447520(int id);
};

bool Obj_447520::FUN_447520(int id)
{
    switch (id)
    {
    case 1:
    case 4:
        return true;
    case 2:
        return FUN_4474e0(2);
    case 3:
        return FUN_4474e0(7);
    case 0:
        return FUN_4474e0(0);
    case 5:
        return FUN_4474e0(9);
    case 6:
        return FUN_4474e0(3);
    case 7:
        return FUN_4474e0(1);
    case 8:
        return FUN_4474e0(8);
    case 9:
        return FUN_4474e0(6);
    case 10:
        return FUN_4474e0(4);
    case 11:
        return FUN_4474e0(5);
    case 12:
        return FUN_4474e0(10);
    case 13:
        return FUN_4474e0(11);
    case 14:
        return FUN_4474e0(12);
    case 15:
        return FUN_4474e0(15);
    case 16:
        return FUN_4474e0(13);
    case 17:
        return FUN_4474e0(17);
    case 18:
        return FUN_4474e0(22);
    case 19:
        return FUN_4474e0(14);
    case 20:
        return FUN_4474e0(24);
    case 21:
        return FUN_4474e0(18);
    case 22:
        return FUN_4474e0(16);
    case 23:
        return FUN_4474e0(23);
    case 24:
        return FUN_4474e0(21);
    case 25:
        return FUN_4474e0(19);
    case 26:
        return FUN_4474e0(20);
    case 27:
        return FUN_4474e0(25);
    case 28:
        return FUN_4474e0(26);
    case 29:
        return FUN_4474e0(27);
    }
    return false;
}

KEEP_METHOD(bool, Obj_447520, FUN_447520, (int))
