// Game functions of the m3 share (batch fq).
#include "matching.h"

struct Sprite_m3fq
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465250();
    char pad[0xa0];
};

struct Msg_m3fq
{
    int kind;
    int sub;
    signed char b8;
    char pad9[0x67];
    int f70;
    int f74;
    int f78;
};

extern float g_850b90;

struct Hud_4fc9a0
{
    char pad0[0x5828];
    Sprite_m3fq a;
    Sprite_m3fq b;
    Sprite_m3fq c;
    Sprite_m3fq d;
    Sprite_m3fq e;
    Sprite_m3fq f;
    Sprite_m3fq g;
    char pad5c88[0x759c - 0x5c88];
    int f759c;

    void FUN_4fc9a0(Msg_m3fq *m);
};

void Hud_4fc9a0::FUN_4fc9a0(Msg_m3fq *m)
{
    int kind = m->kind;
    int sub = m->sub;
    c.FUN_465250();
    b.FUN_465250();
    a.FUN_465250();
    d.FUN_465860(0x2b0020, -1, -1, 2, 1, 170.0f, -20.0f, 1.0f, 4.0f, 1.0f, 0);
    e.FUN_465860(0x2b003e, -1, -1, 3, 1, 170.0f, -20.0f, 1.0f, 4.0f, 1.0f, 0);
    f.FUN_465860(0x2b0020, -1, -1, 2, 0, 170.0f, -20.0f, 1.0f, 4.0f, 1.0f, 0);
    int id = 0;
    bool hi = false;
    switch (kind)
    {
    case 1:
        id = 0x460050;
        hi = true;
        break;
    case 2:
        switch (sub)
        {
        case 0:
            id = 0x2b0029;
            break;
        case 1:
            id = 0x2b0028;
            break;
        case 2:
            id = 0x2b002a;
            break;
        }
        break;
    case 3:
        switch (sub)
        {
        case 0:
            id = 0x2b0039;
            break;
        case 1:
            id = 0x2b0035;
            break;
        }
        break;
    case 4:
        id = 0x2b0022;
        break;
    case 5:
    {
        int v = m->f78;
        switch (sub)
        {
        case 0:
            id = v ? 0x2b0027 : 0x2b0037;
            break;
        case 1:
            id = v ? 0x2b0024 : 0x2b0036;
            break;
        case 2:
            id = 0x460051;
            break;
        }
        break;
    }
    case 6:
        id = (m->f70 != 0) * 2 + 0x2b0023;
        break;
    case 7:
        id = 0x2b0021;
        break;
    case 8:
        id = m->f74 ? 0x2b0026 : 0x2b003b;
        break;
    case 9:
        id = 0x460048;
        break;
    case 10:
        id = 0x460054;
        break;
    case 11:
        switch (sub)
        {
        case 0:
        case 2:
            id = 0x460053;
            break;
        case 1:
            id = 0x2b0033;
            break;
        }
        break;
    case 12:
        id = 0x46004f;
        break;
    case 13:
        id = 0x46004b;
        hi = true;
        break;
    case 14:
        id = 0x460045;
        hi = true;
        break;
    case 15:
        id = 0x46004d;
        break;
    case 16:
        switch (sub)
        {
        case 0:
            id = 0x460043;
            break;
        case 1:
            id = 0x46003f;
            break;
        case 2:
            id = 0x460042;
            break;
        case 3:
            id = 0x460041;
            break;
        case 4:
            id = 0x460044;
            hi = true;
            break;
        case 5:
            id = 0x460040;
            break;
        case 6:
            switch (m->b8)
            {
            case 0:
                id = 0x46005e;
                break;
            case 1:
                id = 0x46005d;
                break;
            case 2:
                id = 0x46005f;
                break;
            }
            break;
        }
        break;
    case 17:
        id = 0x460052;
        break;
    case 18:
        id = 0x46004e;
        break;
    case 19:
        id = 0x460049;
        break;
    case 21:
        id = 0x460046;
        break;
    case 22:
        id = 0x46003e;
        break;
    case 23:
        id = 0x46004a;
        break;
    case 24:
        id = 0x460047;
        break;
    default:
        id = 0x2b003a;
        break;
    }
    if (hi)
        g.FUN_465860(id, -1, -1, 3, 1, 170.0f, -20.0f, 1.0f, 4.0f, 1.0f, 0);
    else
        g.FUN_465860(id, -1, -1, 3, 0, 170.0f, -20.0f, 1.0f, 4.0f, 1.0f, 0);
    f759c = 0;
    g_850b90 = 0.0f;
}
KEEP_METHOD(void, Hud_4fc9a0, FUN_4fc9a0, (Msg_m3fq *))
