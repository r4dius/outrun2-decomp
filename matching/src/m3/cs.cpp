// Game functions of the m3 share (ninety-seventh batch).
#include "matching.h"

struct Vec3_m3cs
{
    float x, y, z;
};

struct Text_51efc0
{
    int words[0x48c / 4];

    Text_51efc0 &operator=(const Text_51efc0 &);
};

struct Line_m3cs
{
    char bytes[0xa0];
};

struct Page_m3cs_51f0d0
{
    int f0;
    int f4;
    int f8;
    Vec3_m3cs b;
    Vec3_m3cs c;
    Vec3_m3cs d;
    int f30;
    int f34;
    int f38;
    int f3c;
    int f40;
    int f44;
    int f48;
    int f4c;
    int f50;
    int f54;
    int f58;
    int f5c;
    char b60;
    short w62;
    char b64;
    Text_51efc0 text0;
    Text_51efc0 text1;
    Text_51efc0 text2;
    Line_m3cs lines[10];
};
Page_m3cs_51f0d0 &(Page_m3cs_51f0d0::*keep_Page_m3cs_51f0d0_assign)(const Page_m3cs_51f0d0 &) = &Page_m3cs_51f0d0::operator=;
