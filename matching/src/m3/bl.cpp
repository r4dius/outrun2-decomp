// Game functions from 0x4b99e0 upwards (sixty-fourth batch).
#include "matching.h"

struct Entry_m3bl
{
    int id;
    int f4;
};
extern Entry_m3bl g_5cbd80[30];
extern int g_68ea10[30];
extern char g_5cae00[];
void FUN_482e70(int);
char FUN_4c8f90(int);
bool FUN_4c8fc0(int, int);
char FUN_46bd20(char);

struct Rec_m3bl
{
    char sel;
    char pad1[3];
    int id;
    int f4;
    int idx;
    char pad10;
    char kind;
    char bits[8];
    char extra;
    char pad1b;
};

struct List_m3bl_48c170
{
    void FUN_48c170(int, unsigned char);
    void FUN_48c290(int, unsigned char, int);
};

struct Menu_m3bl_48d970
{
    void FUN_48d970(const char *, int, int, int, int, int, int, int);
    void FUN_48e250(float);
    void FUN_48e260(float, float);
    void FUN_48e2a0(int);
    void FUN_48e390(int);
};

struct Cursor_m3bl_446710
{
    void FUN_446710(int, int, int, int, int);
};

struct Screen_4d4d00
{
    char pad0[0x34];
    Rec_m3bl recs[30];
    int f37c;
    Menu_m3bl_48d970 menu;
    char pad381[0x9d8 - 0x381];
    Cursor_m3bl_446710 cursor;
    char pad9d9[0xaa4 - 0x9d9];
    List_m3bl_48c170 list;
    char padaa5[0xbe0 - 0xaa5];
    int fbe0;

    void FUN_4d43f0();
    void FUN_4d3de0(int);
    void FUN_4d4430();
    bool FUN_4d4d00();
};

bool Screen_4d4d00::FUN_4d4d00()
{
    int k;
    int i;
    FUN_482e70(1);
    fbe0 = -1;
    for (k = 0; k < 30; k++)
    {
        int idx = 0;
        for (int n = 0; n < 30; n++)
        {
            if (g_68ea10[n] == g_5cbd80[k].id)
            {
                idx = n;
                break;
            }
        }
        recs[k].idx = idx;
        recs[k].sel = FUN_4c8f90(idx);
        for (i = 0; i < 8; i++)
        {
            if (FUN_4c8fc0(recs[k].idx, i))
                recs[k].bits[i] = i + 1;
            else
                recs[k].bits[i] = -1;
        }
        recs[k].extra = 0;
        recs[k].kind = FUN_46bd20((char)g_5cbd80[k].id);
        recs[k].id = g_5cbd80[k].id;
        recs[k].f4 = g_5cbd80[k].f4;
    }
    FUN_4d43f0();
    list.FUN_48c170(recs[0].idx, recs[0].sel);
    list.FUN_48c290(recs[0].idx, recs[0].kind, 1);
    menu.FUN_48d970(g_5cae00, 1, 2, 1, 1, 7, 0, 0);
    menu.FUN_48e250(19.0f);
    menu.FUN_48e260(-180.0f, -50.0f);
    menu.FUN_48e2a0(1);
    for (i = 0x2d; i <= 0x48; i++)
        menu.FUN_48e390(i);
    cursor.FUN_446710(0x44005f, 0x1b, 10, 10, 1);
    FUN_4d3de0(0x13);
    f37c++;
    FUN_4d4430();
    return true;
}
KEEP_METHOD(bool, Screen_4d4d00, FUN_4d4d00, ())
