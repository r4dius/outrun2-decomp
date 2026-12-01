#include "matching.h"

struct Mode_443c30
{
    virtual ~Mode_443c30();
    virtual char v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Menus_443c30
{
    void FUN_447090();
    void FUN_4464f0();
};

struct Sprite_443c30
{
    void FUN_465250();
};

struct Game_443c30
{
    char pad0[0x214];
    int f214;
    int mode;
    char pad21c[4];
    char depth;
    char a[32];
    char b[32];
    char pad261[0x284 - 0x261];
    Mode_443c30 *stack[0x80];
    int count;
    Mode_443c30 *current;
    char started;
    char pad48d[3];
    Mode_443c30 *next;
    char queued;
    char pad495[3];
    Mode_443c30 *items[32];
    int item_count;
    Menus_443c30 menus;
    char pad51d[0xba8 - 0x51d];
    Sprite_443c30 title_sprite;
    char padba9[0xcf4 - 0xba9];
    Sprite_443c30 banner;

    void Destroy(Mode_443c30 *m)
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
    }

    void FUN_443c30();
};

void FUN_428600();
void FUN_4299c0(int);
void FUN_42dfb0(int);

void Game_443c30::FUN_443c30()
{
    menus.FUN_447090();
    depth = 0;
    for (int i = 0; i < 32; i++)
    {
        a[i] = 0;
        b[i] = 0;
    }
    for (int k = 0; k < count; k++)
    {
        Mode_443c30 *m = stack[k];
        if (m)
            Destroy(m);
    }
    count = 0;
    for (char j = 0; j < item_count; j++)
    {
        Mode_443c30 *m = items[j];
        if (m)
            Destroy(m);
    }
    item_count = 0;
    if (queued)
    {
        if (next)
        {
            Destroy(next);
            next = 0;
        }
        queued = 0;
    }
    if (started)
    {
        if (current)
        {
            Destroy(current);
            current = 0;
        }
        started = 0;
    }
    title_sprite.FUN_465250();
    banner.FUN_465250();
    mode = 4;
    f214 = 0;
    FUN_428600();
    FUN_4299c0(0x44);
    FUN_4299c0(0x47);
    FUN_42dfb0(0x44);
    FUN_42dfb0(0x47);
}

KEEP_METHOD(void, Game_443c30, FUN_443c30, ())

struct Mode_4448c0
{
    virtual ~Mode_4448c0();
    virtual char v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();

    int FUN_48f4e0();
    int FUN_564c90();
};

struct List_4448c0
{
    Mode_4448c0 *items[32];
    int count;

    void FUN_441410(int index);
};

struct Menus_4448c0
{
    void FUN_4464f0();
};

struct Sprite_4448c0
{
    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha,
                    int shared);
    void FUN_465970();
    void FUN_465250();
};

struct Game_4448c0
{
    char pad0[0x220];
    char depth;
    char a[32];
    char b[32];
    char pad261[0x284 - 0x261];
    Mode_4448c0 *stack[0x80];
    int count;
    Mode_4448c0 *current;
    char started;
    char pad48d[3];
    Mode_4448c0 *next;
    char queued;
    char pad495[3];
    List_4448c0 list;
    Menus_4448c0 menus;
    char pad51d[0xce8 - 0x51d];
    int title;
    char padcec[4];
    char has_title;
    char title_shown;
    char padcf2[2];
    Sprite_4448c0 banner;

    void Destroy(Mode_4448c0 *m)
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
    }

    void FUN_4430b0();
    void FUN_441200(Mode_4448c0 *m);
    int FUN_4432b0(int id);
    int FUN_443ff0(int id);
    void FUN_442fd0();
    int FUN_4448c0(int cmd, int arg);
};

// NONMATCHING: the EXE keeps the id in its argument slot and pushes ebx/ebp late
int Game_4448c0::FUN_4448c0(int cmd, int arg)
{
    switch (cmd)
    {
    case 0:
        cmd = stack[count - 1]->FUN_48f4e0();
        break;
    case 1:
        cmd = current->FUN_48f4e0();
        FUN_4430b0();
        break;
    case 2:
        cmd = next->FUN_48f4e0();
        FUN_441200(next);
        next = 0;
        queued = 0;
        FUN_4430b0();
        break;
    case 3:
        cmd = list.items[0]->FUN_48f4e0();
        FUN_441200(list.items[0]);
        list.FUN_441410(0);
        break;
    default:
        return 0;
    }
    if (cmd == -1)
        return 0;
    int i;
    for (i = 0; i < count; i++)
    {
        if (cmd == stack[i]->FUN_564c90())
            goto found;
    }
    return 0;
found:
    int n = count - i - 1;
    if (n < 0)
        return 0;
    for (int k = n; k; k--)
    {
        Mode_4448c0 *m = stack[count - 1];
        if (m)
            Destroy(m);
        count--;
    }
    if (n > 0 && !stack[count - 1]->v1())
        return 1;
    int top = stack[count - 1]->FUN_564c90();
    title = FUN_4432b0(top);
    has_title = title != -1;
    title_shown = 0;
    int sprite = FUN_443ff0(top);
    if (sprite == -1)
    {
        banner.FUN_465250();
        FUN_442fd0();
        return 0;
    }
    banner.FUN_465250();
    banner.FUN_465860(sprite, 0, 0, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    banner.FUN_465970();
    FUN_442fd0();
    return 0;
}

KEEP_METHOD(int, Game_4448c0, FUN_4448c0, (int, int))

struct Cars_444b20
{
    int id[0x80];
};

struct Menus_444b20
{
    void FUN_4464f0();
    void FUN_446fc0();
};

struct Game_444b20
{
    int state;
    int f4;
    int f8;
    Cars_444b20 cars;
    unsigned int options;
    char pad210[0x220 - 0x210];
    char depth;
    char a[32];
    char b[32];
    char pad261[0x284 - 0x261];
    Mode_4448c0 *stack[0x80];
    int count;
    Mode_4448c0 *current;
    char started;
    char pad48d[0x51c - 0x48d];
    Menus_444b20 menus;
    char pad51d[0xce8 - 0x51d];
    int title;
    char padcec[4];
    char has_title;
    char title_shown;

    void Destroy(Mode_4448c0 *m)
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
    }

    void Push(int id, char fa, char fb)
    {
        stack[count] = FUN_443eb0(id);
        count++;
        a[depth] = fa;
        b[depth] = fb;
    }

    Mode_4448c0 *FUN_443eb0(int id);
    void FUN_441200(Mode_4448c0 *m);
    void FUN_441130();
    void FUN_442e70();
    int FUN_4432b0(int id);
    void FUN_4447d0(int id);
    void FUN_444b20(char quick, char setup_only, char drop);
};

extern Cars_444b20 g_7b15e0;

// NONMATCHING: count increments go through registers here (EXE: inc on memory); the EXE duplicates the tail per branch
void Game_444b20::FUN_444b20(char quick, char setup_only, char drop)
{
    for (unsigned int n = count; n > 0; n--)
    {
        Mode_4448c0 *m = stack[count - 1];
        if (m)
            Destroy(m);
        count--;
    }
    if (drop && started)
    {
        if (current)
        {
            FUN_441200(current);
            current = 0;
        }
        started = 0;
        FUN_441130();
    }
    stack[count] = FUN_443eb0(0);
    count++;
    a[depth] = 0;
    b[depth] = 0;
    stack[count] = FUN_443eb0(1);
    count++;
    a[depth] = 1;
    b[depth] = 1;
    stack[count] = FUN_443eb0(6);
    count++;
    a[depth] = 1;
    b[depth] = 1;
    f4 = 1;
    options = (options & ~0x18) | 4;
    if (!quick)
    {
        Mode_4448c0 *m;
        if (!f8)
            m = FUN_443eb0(8);
        else
            m = FUN_443eb0(7);
        a[depth] = 1;
        b[depth] = 1;
        stack[count] = m;
        count++;
    }
    if (setup_only)
    {
        FUN_442e70();
        g_7b15e0 = cars;
    }
    else
    {
        stack[count - 1]->v1();
        int top = stack[count - 1]->FUN_564c90();
        title = FUN_4432b0(top);
        has_title = title != -1;
        title_shown = 0;
        FUN_4447d0(top);
    }
    if (depth < 0x20)
    {
        depth++;
        a[depth] = a[depth - 1];
        b[depth] = b[depth - 1];
        menus.FUN_446fc0();
    }
}

KEEP_METHOD(void, Game_444b20, FUN_444b20, (char, char, char))
