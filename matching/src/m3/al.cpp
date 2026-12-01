// Game functions from 0x4b99e0 upwards (thirty-eighth batch).
#include "matching.h"

extern int g_84b800[];
extern int g_84b878;
extern int g_84b880[];
extern int g_84b8f8;
extern int g_84b390;
extern int g_84b394;
extern char g_65a7ac;
void FUN_4ee720();
void FUN_4ee7d0(int);
char FUN_48b140();
char FUN_48b160();
char FUN_48b180();
void FUN_48b130(char);
void FUN_48b150(char);
void FUN_48b170(int);
void FUN_48b190(int);
char FUN_46bd20(int);

static inline int find_m3al(const int *list, int count, int value)
{
    for (int i = 0; i < count; i++)
    {
        if (list[i] == value)
            return i;
    }
    return -1;
}

bool FUN_4ee930()
{
    int sel;
    int idx;
    int r;
    FUN_4ee720();
    sel = find_m3al(g_84b800, g_84b878, FUN_48b140());
    if (sel != -1)
        FUN_48b130(g_84b800[sel]);
    else
    {
        FUN_48b130(g_84b800[0]);
        sel = 0;
        FUN_48b150(1);
    }
    if (g_84b390 == 1)
    {
        if (g_84b394 == 1)
            FUN_48b190(1);
        else
            FUN_48b190(0);
    }
    else if (FUN_48b140() >= 15)
        FUN_48b190(1);
    else
        FUN_48b190(0);
    FUN_4ee7d0(g_84b800[sel]);
    idx = find_m3al(g_84b880, g_84b8f8, FUN_48b160());
    if (idx != -1)
        FUN_48b150(g_84b880[idx]);
    else if (g_65a7ac == 1)
        FUN_48b150(FUN_46bd20(sel));
    else
        FUN_48b150(g_84b880[0]);
    r = FUN_48b180();
    if (r != 1 && r != 0)
        FUN_48b170(0);
    return false;
}
KEEP_FUNCTION(FUN_4ee930)

struct Choice_m3al_48dda0
{
    int value;
    void FUN_48dda0();
    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Cursor_m3al_4469c0
{
    void FUN_4469c0();
    int FUN_446420();
    void FUN_446a20();
    void FUN_4469f0();
};
extern unsigned char g_7c27d4;
extern char g_7c24cb;
void FUN_4249f0(int);
void FUN_49a650(int);

struct Screen_4d8890
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x30];
    Choice_m3al_48dda0 choice;
    char pad38[0x73c - 0x38];
    Cursor_m3al_4469c0 cursor;
    char pad73d[0x9ac - 0x73d];
    int f9ac;
    int f9b0;
    int f9b4;

    int FUN_4d8890();
};

int Screen_4d8890::FUN_4d8890()
{
    int v;
    choice.FUN_48dda0();
    cursor.FUN_4469c0();
    switch (v5(1))
    {
    case 0:
        if (choice.value == 0)
        {
            f9b4 = 0x15;
            f9b0 = 1;
            f9ac++;
            FUN_4249f0(0x40);
        }
        return 0;
    case 1:
        v = cursor.FUN_446420();
        g_7c27d4 |= 2;
        g_7c24cb = v;
        FUN_49a650(cursor.FUN_446420());
        f9ac++;
        f9b4 = 0;
        f9b0 = 1;
        return 0;
    case 2:
        choice.FUN_48dc10(1);
        return 0;
    case 4:
        choice.FUN_48dc60(1);
        return 0;
    case 3:
        switch (choice.value)
        {
        case 1:
            cursor.FUN_446a20();
        }
        return 0;
    case 5:
        switch (choice.value)
        {
        case 1:
            cursor.FUN_4469f0();
        }
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4d8890, FUN_4d8890, ())
