#include "matching.h"

struct Entry_4436c0
{
    int id;
    int (*fn)();
};

struct Menus_4436c0
{
    void FUN_4470f0();
};

struct Sprite_4436c0
{
    void FUN_465250();
};

struct Game_4436c0
{
    int state;
    int f4;
    int f8;
    int cars[0x80];
    char pad20c[0x214 - 0x20c];
    int f214;
    int mode;
    char pad21c[4];
    char depth;
    char a[32];
    char b[32];
    char pad261[0x488 - 0x261];
    int current;
    char started;
    char pad48d[3];
    int next;
    char queued;
    char pad495[0x51c - 0x495];
    Menus_4436c0 menus;
    char pad51d[0xba8 - 0x51d];
    Sprite_4436c0 title_sprite;
    char padba9[0xce8 - 0xba9];
    int title;
    int shown_title;
    char has_title;
    char title_up;
    char padcf2[0xd94 - 0xcf2];
    char menus_on;

    char FUN_4436c0();
};

extern Entry_4436c0 g_7b11d8_t[0x53];
extern char g_6319a1;
int FUN_441450();
int FUN_4414b0();
int FUN_441510();
int FUN_441570();
int FUN_4415d0();
int FUN_441630();
int FUN_441690();
int FUN_4416f0();
int FUN_441750();
int FUN_4417b0();
int FUN_441810();
int FUN_441870();
int FUN_4418d0();
int FUN_441930();
int FUN_441990();
int FUN_4419f0();
int FUN_441a50();
int FUN_441ab0();
int FUN_441b10();
int FUN_441b70();
int FUN_441bd0();
int FUN_441c30();
int FUN_441c90();
int FUN_441cf0();
int FUN_441d50();
int FUN_441db0();
int FUN_441e10();
int FUN_441e70();
int FUN_441ed0();
int FUN_441f30();
int FUN_441f90();
int FUN_441ff0();
int FUN_442050();
int FUN_4420b0();
int FUN_442110();
int FUN_442170();
int FUN_4421d0();
int FUN_442230();
int FUN_442290();
int FUN_4422f0();
int FUN_442350();
int FUN_4423b0();
int FUN_442410();
int FUN_442470();
int FUN_4424d0();
int FUN_442530();
int FUN_442590();
int FUN_4425f0();
int FUN_442650();
int FUN_4426b0();
int FUN_442710();
int FUN_442770();
int FUN_4427d0();
int FUN_442830();
int FUN_442890();
int FUN_4428f0();
int FUN_442950();
int FUN_4434c0();
int FUN_443520();

// NONMATCHING: the EXE loads g_6319a1 into cl before comparing (2 bytes longer)
char Game_4436c0::FUN_4436c0()
{
    g_7b11d8_t[0].id = 0;
    g_7b11d8_t[0].fn = FUN_441450;
    g_7b11d8_t[1].id = 0x1;
    g_7b11d8_t[1].fn = FUN_4414b0;
    g_7b11d8_t[2].id = 0x2;
    g_7b11d8_t[2].fn = FUN_441510;
    g_7b11d8_t[6].id = 0x6;
    g_7b11d8_t[6].fn = FUN_441570;
    g_7b11d8_t[7].id = 0x7;
    g_7b11d8_t[7].fn = FUN_4415d0;
    g_7b11d8_t[8].id = 0x8;
    g_7b11d8_t[8].fn = FUN_441630;
    g_7b11d8_t[11].id = 0xb;
    g_7b11d8_t[11].fn = FUN_441690;
    g_7b11d8_t[12].id = 0xc;
    g_7b11d8_t[12].fn = FUN_4416f0;
    g_7b11d8_t[13].id = 0xd;
    g_7b11d8_t[13].fn = FUN_441750;
    g_7b11d8_t[10].id = 0xa;
    g_7b11d8_t[10].fn = FUN_4417b0;
    g_7b11d8_t[4].id = 0x4;
    g_7b11d8_t[4].fn = FUN_441810;
    g_7b11d8_t[36].id = 0x24;
    g_7b11d8_t[36].fn = FUN_441870;
    g_7b11d8_t[57].id = 0x39;
    g_7b11d8_t[57].fn = FUN_4418d0;
    g_7b11d8_t[51].id = 0x33;
    g_7b11d8_t[51].fn = FUN_441930;
    g_7b11d8_t[37].id = 0x25;
    g_7b11d8_t[37].fn = FUN_441990;
    g_7b11d8_t[38].id = 0x26;
    g_7b11d8_t[38].fn = FUN_4419f0;
    g_7b11d8_t[39].id = 0x27;
    g_7b11d8_t[39].fn = FUN_441a50;
    g_7b11d8_t[43].id = 0x2b;
    g_7b11d8_t[43].fn = FUN_441ab0;
    g_7b11d8_t[44].id = 0x2c;
    g_7b11d8_t[44].fn = FUN_441b10;
    g_7b11d8_t[48].id = 0x30;
    g_7b11d8_t[48].fn = FUN_4418d0;
    g_7b11d8_t[49].id = 0x31;
    g_7b11d8_t[49].fn = FUN_441b70;
    g_7b11d8_t[50].id = 0x32;
    g_7b11d8_t[50].fn = FUN_441bd0;
    g_7b11d8_t[53].id = 0x35;
    g_7b11d8_t[53].fn = FUN_441bd0;
    g_7b11d8_t[52].id = 0x34;
    g_7b11d8_t[52].fn = FUN_441c30;
    g_7b11d8_t[46].id = 0x2e;
    g_7b11d8_t[46].fn = FUN_441c90;
    g_7b11d8_t[45].id = 0x2d;
    g_7b11d8_t[45].fn = FUN_441cf0;
    g_7b11d8_t[14].id = 0xe;
    g_7b11d8_t[14].fn = FUN_441d50;
    g_7b11d8_t[15].id = 0xf;
    g_7b11d8_t[15].fn = FUN_441db0;
    g_7b11d8_t[16].id = 0x10;
    g_7b11d8_t[16].fn = FUN_441e10;
    g_7b11d8_t[24].id = 0x18;
    g_7b11d8_t[24].fn = FUN_441e70;
    g_7b11d8_t[61].id = 0x3d;
    g_7b11d8_t[61].fn = FUN_441ed0;
    g_7b11d8_t[20].id = 0x14;
    g_7b11d8_t[20].fn = FUN_441f30;
    g_7b11d8_t[22].id = 0x16;
    g_7b11d8_t[22].fn = FUN_441f90;
    g_7b11d8_t[29].id = 0x1d;
    g_7b11d8_t[29].fn = FUN_441ff0;
    g_7b11d8_t[30].id = 0x1e;
    g_7b11d8_t[30].fn = FUN_442050;
    g_7b11d8_t[31].id = 0x1f;
    g_7b11d8_t[31].fn = FUN_4420b0;
    g_7b11d8_t[21].id = 0x15;
    g_7b11d8_t[21].fn = FUN_442110;
    g_7b11d8_t[32].id = 0x20;
    g_7b11d8_t[32].fn = FUN_442170;
    g_7b11d8_t[33].id = 0x21;
    g_7b11d8_t[33].fn = FUN_4421d0;
    g_7b11d8_t[40].id = 0x28;
    g_7b11d8_t[40].fn = FUN_442230;
    g_7b11d8_t[41].id = 0x29;
    g_7b11d8_t[41].fn = FUN_442290;
    g_7b11d8_t[42].id = 0x2a;
    g_7b11d8_t[42].fn = FUN_4422f0;
    g_7b11d8_t[47].id = 0x2f;
    g_7b11d8_t[47].fn = FUN_442350;
    g_7b11d8_t[25].id = 0x19;
    g_7b11d8_t[25].fn = FUN_4423b0;
    g_7b11d8_t[26].id = 0x1a;
    g_7b11d8_t[26].fn = FUN_442410;
    g_7b11d8_t[17].id = 0x11;
    g_7b11d8_t[17].fn = FUN_4434c0;
    g_7b11d8_t[19].id = 0x13;
    g_7b11d8_t[19].fn = FUN_443520;
    g_7b11d8_t[27].id = 0x1b;
    g_7b11d8_t[27].fn = FUN_442470;
    g_7b11d8_t[28].id = 0x1c;
    g_7b11d8_t[28].fn = FUN_4424d0;
    g_7b11d8_t[34].id = 0x22;
    g_7b11d8_t[34].fn = FUN_442530;
    g_7b11d8_t[58].id = 0x3a;
    g_7b11d8_t[58].fn = FUN_442590;
    g_7b11d8_t[59].id = 0x3b;
    g_7b11d8_t[59].fn = FUN_4425f0;
    g_7b11d8_t[60].id = 0x3c;
    g_7b11d8_t[60].fn = FUN_442650;
    g_7b11d8_t[65].id = 0x41;
    g_7b11d8_t[65].fn = FUN_4426b0;
    g_7b11d8_t[66].id = 0x42;
    g_7b11d8_t[66].fn = FUN_442710;
    g_7b11d8_t[68].id = 0x44;
    g_7b11d8_t[68].fn = FUN_442770;
    g_7b11d8_t[70].id = 0x46;
    g_7b11d8_t[70].fn = FUN_4427d0;
    g_7b11d8_t[71].id = 0x47;
    g_7b11d8_t[71].fn = FUN_442830;
    g_7b11d8_t[72].id = 0x48;
    g_7b11d8_t[72].fn = FUN_442890;
    g_7b11d8_t[73].id = 0x49;
    g_7b11d8_t[73].fn = FUN_4428f0;
    g_7b11d8_t[74].id = 0x4a;
    g_7b11d8_t[74].fn = FUN_442950;
    depth = 0;
    for (int i = 0; i < 32; i++)
    {
        a[i] = 0;
        b[i] = 0;
    }
    menus.FUN_4470f0();
    f8 = 0;
    f214 = 0;
    f4 = 5;
    for (int j = 0; j < 0x80; j++)
        cars[j] = 0x53;
    state = g_6319a1 ? 0 : 3;
    started = 0;
    current = 0;
    queued = 0;
    next = 0;
    title_sprite.FUN_465250();
    menus_on = 1;
    title = -1;
    shown_title = -1;
    has_title = 0;
    title_up = 0;
    mode = 0;
    return 1;
}

KEEP_METHOD(char, Game_4436c0, FUN_4436c0, ())
