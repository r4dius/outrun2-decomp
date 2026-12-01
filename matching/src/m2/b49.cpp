#include "matching.h"
#include <string.h>

extern int g_80fb48[];
extern int g_810128;
extern int g_81043c;
extern char g_810444;
extern char g_78024c_c;
extern int g_8101bc;
extern int g_8101c0;
extern int g_810258;
extern int g_81025c;
extern int g_8102f4;
extern int g_8102f8;
extern int g_810390;
extern int g_810394;
extern int g_81042c;
extern int g_810430;
extern char g_81044c;
extern int g_810438;
extern int g_810124;
extern char g_810445;
extern char g_810446;
extern char g_810447;
extern unsigned char g_810450;
extern unsigned char g_80fb44;
extern unsigned char g_80fb45;
extern unsigned char g_813738;
extern char g_813730;
extern int g_813734;
extern int g_80fb40;
extern char *g_64e87c[];
extern char *g_64e888[];
extern char g_5b44ac[];
extern char g_5b44d8[];
extern char g_5b44e4[];
extern char g_5b44e8[];
extern char g_6255d5[];
void FUN_440d90();
void FUN_47eca0();
int FUN_43f960();
int FUN_5802dd(char *, const char *, ...);
int FUN_416700(char, char, unsigned char, unsigned char, char, unsigned char, unsigned char);

// NONMATCHING: the EXE passes the course in bl (register convention 3052 does not pick here)
void FUN_480ad0(int lane, char course)
{
    char name[0x100];
    FUN_43f960();
    int ghost = 0;
    if (g_810444 == 0 || g_810444 == 2)
        ghost = 1;
    char l = (char)lane;
    g_813738 = l;
    g_813730 = ghost;
    g_810450 = 0;
    g_80fb45 = course;
    g_80fb44 = 0;
    g_813734 = 0;
    FUN_5802dd(name, g_5b44ac, g_5b44d8, ghost ? g_5b44e8 : g_5b44e4, g_64e87c[course], (&(*g_64e888[l])), 0, 0, g_6255d5);
    g_80fb40 = FUN_416700(1, g_813730 != 0, g_80fb45, g_813738, g_813734 != 0, g_80fb44, g_810450);
}

void FUN_480fe0(char a, char b, int lane)
{
    FUN_440d90();
    FUN_47eca0();
    FUN_440d90();
    FUN_440d90();
    memset(g_80fb48, 0, 0x908);
    g_810128 = 2;
    g_81043c = 0;
    g_810444 = g_78024c_c;
    g_8101bc = 0;
    g_8101c0 = 0;
    g_810258 = 0;
    g_81025c = 0;
    g_8102f4 = 0;
    g_8102f8 = 0;
    g_810390 = 0;
    g_810394 = 0;
    g_81042c = 0;
    g_810430 = 0;
    g_81044c = 0;
    g_810438 = 0;
    g_810124 = 0;
    FUN_440d90();
    FUN_440d90();
    g_810446 = b;
    g_810445 = a;
    g_810447 = (char)lane;
    FUN_480ad0(lane, b);
}

KEEP_FUNCTION(FUN_480fe0)

extern int g_78024c;
extern int g_780258;
extern int g_8367f4;
void FUN_401030(int);
void FUN_452c50();
int FUN_452ef0(int);
void FUN_452cb0(int);
void FUN_452d00(int);
void FUN_452d90(int, int);
void FUN_452e00(int, int);
void FUN_453370();
int FUN_48b1f0();
void FUN_452c90(int);
void FUN_453050(int);
void FUN_453330();
void FUN_49ad00();
void FUN_49a650();
void FUN_42dfb0(int);
void FUN_4299c0(int);

// NONMATCHING: the EXE loads g_8367f4 into esi before calling FUN_48b1f0
void FUN_49aed0()
{
    int course = g_78024c;
    int variant = g_780258;
    FUN_401030(0);
    FUN_401030(1);
    FUN_452c50();
    FUN_452cb0(FUN_452ef0(course));
    FUN_452d00(FUN_452ef0(0));
    FUN_452d90(variant, course);
    FUN_452e00(variant, course);
    FUN_453370();
    FUN_452c90(FUN_48b1f0() + g_8367f4);
    if (g_780258 == 3 || g_780258 == 4)
        FUN_453050(FUN_48b1f0() + g_8367f4);
    FUN_453330();
    FUN_49ad00();
    FUN_49a650();
    FUN_42dfb0(0x34);
    FUN_4299c0(0x34);
}

KEEP_FUNCTION(FUN_49aed0)
