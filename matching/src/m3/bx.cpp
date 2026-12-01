// Game functions of the m3 share (seventy-sixth batch).
#include "matching.h"

struct Cursor_m3bx_445fe0
{
    void FUN_445fe0(int, int, int, int);
    void FUN_446100(int);
};
char FUN_48b140();

struct Picker_4ecb90
{
    char pad0[0x34];
    int ids[30];
    int count;
    char padb0[0x16cc - 0xb0];
    char online;
    char pad16cd[0x16ec - 0x16cd];
    Cursor_m3bx_445fe0 car;

    bool FUN_4ebf90(int);
    void FUN_4ec470();
    void FUN_4ecb90();
};

// NONMATCHING: EXE re-reads the count after clearing it and rotates index registers
void Picker_4ecb90::FUN_4ecb90()
{
    int i;
    int idx;
    count = 0;
    if (online == 1)
    {
        for (i = 0; i < 10; i++)
            ids[count++] = i;
    }
    else
    {
        for (i = 0; i < 30; i++)
        {
            if (FUN_4ebf90(i))
                ids[count++] = i;
        }
    }
    car.FUN_445fe0(0, count - 1, 0, 7);
    char cur = FUN_48b140();
    idx = -1;
    for (i = 0; i < count; i++)
    {
        if (ids[i] == cur)
        {
            idx = i;
            break;
        }
    }
    if (idx != -1)
        car.FUN_446100(idx);
    else
        car.FUN_446100(0);
    FUN_4ec470();
}
KEEP_METHOD(void, Picker_4ecb90, FUN_4ecb90, ())
