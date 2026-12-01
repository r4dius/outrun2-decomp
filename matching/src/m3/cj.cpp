// Game functions of the m3 share (eighty-eighth batch).
#include "matching.h"

struct Text_m3cj
{
    float FUN_48cae0();
};

struct List_m3cj
{
    void FUN_4edaf0(const char *, int, int, int, int);
};

struct Cursor_m3cj
{
    int FUN_446080();
};

struct Id_m3cj
{
    int FUN_564c90();
};

extern int g_6a1e80;
extern float g_6a1e94;
const char *FUN_465eb0(int);

struct Page_4ec2d0
{
    char pad0[0x34];
    int names0[0x1f];
    int names1[0x1f];
    int names2[0x1f];
    char pad1a8[0x1e4 - 0x1a8];
    Text_m3cj text;
    char pad1e5[0x1494 - 0x1e5];
    List_m3cj list0;
    char pad1495[0x1520 - 0x1495];
    List_m3cj list3;
    char pad1521[0x15ac - 0x1521];
    List_m3cj list1;
    char pad15ad[0x1638 - 0x15ad];
    List_m3cj list2;
    char pad1639[0x16ec - 0x1639];
    Cursor_m3cj cur0;
    char pad16ed[0x1704 - 0x16ed];
    Id_m3cj id3;
    char pad1705[0x171c - 0x1705];
    Cursor_m3cj cur1;
    char pad171d[0x1734 - 0x171d];
    Cursor_m3cj cur2;

    void FUN_4ec2d0(int which);
};

void Page_4ec2d0::FUN_4ec2d0(int which)
{
    int a = cur0.FUN_446080();
    int b = cur1.FUN_446080();
    int c = cur2.FUN_446080();
    switch (which)
    {
    case 0:
        list0.FUN_4edaf0(FUN_465eb0(names0[a] + 0x1a5), (int)g_6a1e94, (int)(text.FUN_48cae0() + 5.0f), g_6a1e80, 0xff3f474a);
        break;
    case 2:
        list1.FUN_4edaf0(FUN_465eb0(names1[b] + 0x1c9), (int)g_6a1e94, (int)(text.FUN_48cae0() + 39.0f), g_6a1e80, 0xff3f474a);
        break;
    case 3:
        list2.FUN_4edaf0(FUN_465eb0(names2[c] + 0x1d3), (int)g_6a1e94, (int)(text.FUN_48cae0() + 56.0f), g_6a1e80, 0xff3f474a);
        break;
    case 1:
        list3.FUN_4edaf0(FUN_465eb0(id3.FUN_564c90()), (int)g_6a1e94, (int)(text.FUN_48cae0() + 22.0f), g_6a1e80, 0xff3f474a);
        break;
    }
}
KEEP_METHOD(void, Page_4ec2d0, FUN_4ec2d0, (int))
