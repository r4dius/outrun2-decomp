// Game functions from 0x4b99e0 upwards (thirty-second batch).
#include "matching.h"

struct Text_m3af_48e530
{
    virtual void v0();
    virtual void v1();
    void FUN_48e530(float, float);
    void FUN_48ef40(int);
    char pad4[0x48c - 4];
};
extern char g_626468[];
extern char g_5cdf54[];
extern float g_69c6a4;
extern float g_69c6a8;
void FUN_48f280(Text_m3af_48e530 *, const char *, int, int, ...);
int FUN_44be80(int);

inline unsigned cell_m3af(unsigned i, unsigned cols)
{
    return i % cols * 30 + i / cols;
}

struct Screen_4e76f0
{
    char pad0[0x34];
    int f34;
    Text_m3af_48e530 texts[0x42];
    char pad12c10[0x40];
    Text_m3af_48e530 title;

    bool FUN_4e76f0();
};

// NONMATCHING: EXE divides by 2 with div (no strength reduction); count/line registers swapped
bool Screen_4e76f0::FUN_4e76f0()
{
    int i;
    int count;
    int last;
    int line;
    Text_m3af_48e530 *t;
    count = 0;
    last = 0;
    line = 8;
    t = texts;
    for (i = 0; i < 0x42; i++)
    {
        if (count >= last + 5)
        {
            last = count;
            line++;
        }
        count++;
        t->v1();
        FUN_48f280(t, g_626468, 9, -1, FUN_44be80(i < 60 ? cell_m3af(i, 2) : i));
        t->FUN_48e530(75.0f, (float)i * g_69c6a4 + g_69c6a8);
        t->FUN_48ef40(line);
        t++;
    }
    title.v1();
    FUN_48f280(&title, g_626468, 0, 0xff0000ff, g_5cdf54);
    title.FUN_48e530(285.0f, g_69c6a8);
    title.FUN_48ef40(10);
    f34 = 0;
    return true;
}
KEEP_METHOD(bool, Screen_4e76f0, FUN_4e76f0, ())
