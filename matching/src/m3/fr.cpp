// Game functions of the m3 share (batch fr).
#include "matching.h"

struct Msg_m3fr
{
    int kind;
    int sub;
    signed char b8;
};

void FUN_45bcc0();
void FUN_45bd30(int, int, int);

void __stdcall FUN_521420(Msg_m3fr *m)
{
    FUN_45bcc0();
    switch (m->kind)
    {
    case 1:
        FUN_45bd30(0x177, 0x3c, 0xf);
        break;
    case 2:
        FUN_45bd30(0xe5, 0x3c, 0xf);
        break;
    case 3:
        if (!m->sub)
            FUN_45bd30(0xe7, 0x3c, 0xf);
        else if (m->sub == 1)
            FUN_45bd30(0x18c, 0x3c, 0xf);
        break;
    case 4:
        FUN_45bd30(0x178, 0x3c, 0xf);
        break;
    case 5:
        if (!m->sub)
            FUN_45bd30(0xea, 0x3c, 0xf);
        else if (m->sub == 1)
            FUN_45bd30(0xeb, 0x3c, 0xf);
        else if (m->sub == 2)
            FUN_45bd30(0x190, 0x3c, 0xf);
        break;
    case 6:
        FUN_45bd30(0x191, 0x3c, 0xf);
        break;
    case 7:
        FUN_45bd30(0xe0, 0x3c, 0xf);
        break;
    case 8:
        FUN_45bd30(0x195, 0x3c, 0xf);
        break;
    case 10:
        FUN_45bd30(0x194, 0x3c, 0xf);
        break;
    case 11:
        if (!m->sub)
            FUN_45bd30(0x1a6, 0x3c, 0xf);
        else if (m->sub == 1)
            FUN_45bd30(0x196, 0x3c, 0xf);
        break;
    case 12:
        FUN_45bd30(0x197, 0x3c, 0xf);
        break;
    case 13:
        FUN_45bd30(0x193, 0x3c, 0xf);
        break;
    case 14:
        FUN_45bd30(0x19e, 0x3c, 0xf);
        break;
    case 15:
        FUN_45bd30(0x19a, 0x3c, 0xf);
        break;
    case 16:
        switch (m->sub)
        {
        case 0:
            FUN_45bd30(0x1a1, 0x3c, 0xf);
            break;
        case 1:
            FUN_45bd30(0x19f, 0x3c, 0xf);
            break;
        case 2:
            FUN_45bd30(0x1a2, 0x3c, 0xf);
            break;
        case 3:
            FUN_45bd30(0x1a3, 0x3c, 0xf);
            break;
        case 4:
            FUN_45bd30(0x1a0, 0x3c, 0xf);
            break;
        case 5:
            FUN_45bd30(0x19d, 0x3c, 0xf);
            break;
        case 6:
            switch (m->b8)
            {
            case 0:
                FUN_45bd30(0x1c7, 0x3c, 0xf);
                break;
            case 1:
                FUN_45bd30(0x1c9, 0x3c, 0xf);
                break;
            case 2:
                FUN_45bd30(0x1c8, 0x3c, 0xf);
                break;
            }
            break;
        }
        break;
    case 17:
        FUN_45bd30(0xea, 0x3c, 0xf);
        break;
    case 18:
        FUN_45bd30(0x23e, 0x3c, 0xf);
        break;
    case 19:
        FUN_45bd30(0x198, 0x3c, 0xf);
        break;
    case 20:
        FUN_45bd30(0xde, 0x3c, 0xf);
        break;
    case 21:
        FUN_45bd30(0x19c, 0x3c, 0xf);
        break;
    case 22:
        FUN_45bd30(0x1a4, 0x3c, 0xf);
        break;
    case 23:
        FUN_45bd30(0x199, 0x3c, 0xf);
        break;
    case 24:
        FUN_45bd30(0x1a5, 0x3c, 0xf);
        break;
    }
}
KEEP_FUNCTION(FUN_521420)
