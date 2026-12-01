#include "matching.h"

struct Pair_448b10
{
    int key;
    int value;
};

struct Dict_448b10
{
    Pair_448b10 e[0xc80];
    int count;
    char sorted;

    int FUN_448a70(const char *s);
    int FUN_448b10(const char *s);
};

void FUN_580cb0(void *, unsigned int, unsigned int, int(__cdecl *)(const void *, const void *));
int __cdecl FUN_448a50(const void *, const void *);

int Dict_448b10::FUN_448b10(const char *s)
{
    if (!sorted)
    {
        FUN_580cb0(this, count, 8, FUN_448a50);
        sorted = 1;
    }
    int h = FUN_448a70(s);
    int lo = -1;
    int hi = count;
    while (hi - lo > 1)
    {
        int mid = (hi + lo) >> 1;
        if (h <= e[mid].key)
            hi = mid;
        else
            lo = mid;
    }
    if (h == e[hi].key)
        return e[hi].value;
    return -1;
}

KEEP_METHOD(int, Dict_448b10, FUN_448b10, (const char *))

struct Sprite_465860
{
    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha, int shared);
    void FUN_465970();
    char pad[0xa0];
};

struct Menu_446930
{
    int first;
    int last;
    int cur;
    int count;
    char wrap;
    char pad11[0x18 - 0x11];
    Sprite_465860 sprite;
    int image;
    int step;
    int base;

    void FUN_446930();
    void FUN_4468a0();
};

void FUN_4249f0(int);

// NONMATCHING: the EXE loads the menu fields before the first push
void Menu_446930::FUN_446930()
{
    sprite.FUN_465860(image, cur * step + base, (cur + 1) * step, 4, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    sprite.FUN_465970();
    if (cur > first)
    {
        cur--;
        FUN_4249f0(1);
    }
    else if (wrap)
    {
        cur = last;
        FUN_4249f0(1);
    }
}

KEEP_METHOD(void, Menu_446930, FUN_446930, ())

// NONMATCHING: the EXE loads the menu fields before the first push
void Menu_446930::FUN_4468a0()
{
    sprite.FUN_465860(image, cur * step + base, (cur + 1) * step, 4, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    sprite.FUN_465970();
    if (cur < first + count)
    {
        cur++;
        FUN_4249f0(1);
    }
    else if (wrap)
    {
        cur = first;
        FUN_4249f0(1);
    }
}

KEEP_METHOD(void, Menu_446930, FUN_4468a0, ())

struct Game_442c20
{
    int mode;
    char pad4[0x214 - 4];
    int f214;
    int f218;
    int f21c;
    char f220;
    char a[32];
    char b[32];
    char pad261[0xd98 - 0x261];
    float f98;
    float f9c;
    float fa0;

    bool FUN_442c20();
};

extern char g_6319a1;
extern float g_62812c;
double FUN_4af500();

bool Game_442c20::FUN_442c20()
{
    char quick = g_6319a1;
    f214 = 0;
    f218 = 1;
    if (quick)
    {
        mode = 0;
        f98 = 0.0f;
        f9c = 0.0f;
        fa0 = 0.0f;
    }
    else
    {
        mode = 3;
        double v = FUN_4af500() * g_62812c;
        fa0 = g_62812c;
        f98 = f9c = v;
    }
    f21c = -1;
    f220 = 0;
    for (int i = 0; i < 32; i++)
    {
        a[i] = 0;
        b[i] = 0;
    }
    return true;
}

KEEP_METHOD(bool, Game_442c20, FUN_442c20, ())

struct Part_50d150
{
    void FUN_465790();
    char pad[0xa0];
};

struct Board_50d150
{
    char pad[0x8a4];
    int score[7];
    char turn;
    char started;
    char pad8c2[0x8c8 - 0x8c2];
    unsigned char players;
    char pad8c9[0x1208 - 0x8c9];
    Part_50d150 parts[10];
    int f1848;

    void FUN_50d150(int);
};

int FUN_580f40();

// NONMATCHING: the EXE tests the player count as an int before the clear loop
void Board_50d150::FUN_50d150(int)
{
    for (int i = 0; i < 10; i++)
        parts[i].FUN_465790();
    int n = players;
    f1848 = 0;
    char first = FUN_580f40() % n;
    started = 0;
    turn = first;
    for (int k = 0; k < players; k++)
        score[k] = 0;
}

KEEP_METHOD(void, Board_50d150, FUN_50d150, (int))

struct Save_481100
{
    char pad[0x2f];
    signed char course;
    char pad30[2];
    char busy;
    char pad33[0xfd4 - 0x33];
};

struct Rec_813740
{
    int magic;
    int pad4;
    unsigned int best;
    char padc[0x24 - 0xc];
    short version;
};

extern char *g_81373c;
extern char *g_813740;
unsigned int FUN_451180_u(int);
int FUN_450780();
void FUN_480df0(int, int);

// NONMATCHING: register allocation of the save pointer differs
void FUN_481100()
{
    unsigned int t = FUN_451180_u(0);
    int idx = FUN_450780();
    Save_481100 *s = (Save_481100 *)(g_81373c + idx * 0xfd4);
    int course = s->course;
    if (!t)
        return;
    Rec_813740 *r = (Rec_813740 *)(g_813740 + course * 0x1fa8 + 0xfd4);
    if (r && r->magic == 0x544f4851 && r->version == 0x132 && t >= r->best)
        return;
    s->busy = 1;
    FUN_480df0(course, 1);
    ((Save_481100 *)(g_81373c + idx * 0xfd4))->busy = 0;
}

KEEP_FUNCTION(FUN_481100)
